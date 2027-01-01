#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
#include "alpina/carlife_client.hpp"
#include "alpina/carlife_pb.hpp"
#include "alpina/carwith.hpp"
#include "alpina/config.hpp"
#include "alpina/core.hpp"
#include "alpina/idrive_hmi.hpp"
#include "alpina/qnx_hal.hpp"
#include "alpina/replay.hpp"

#define CHECK(expr)                                                                   \
    do {                                                                              \
        if (!(expr)) {                                                                \
            std::cerr << "CHECK failed at " << __FILE__ << ":" << __LINE__            \
                      << ": " #expr "\n";                                             \
            std::exit(1);                                                             \
        }                                                                             \
    } while (0)

using namespace alpina;

namespace {

class MockHal : public core::IDisplay, public core::IAudioOut, public core::IClock, public core::ILog {
public:
    MockHal() : screen(core::Source::Oem), audio(core::Source::Oem), now_ms(1000), transitions(0) {}
    void select(core::Source::Value source) { screen = source; }
    bool present(const core::VideoFrame&) { return true; }
    void route(core::Source::Value source) { audio = source; }
    bool play(const core::AudioPcm&) { return true; }
    uint64_t monotonic_ms() const { return now_ms; }
    void transition(uint64_t, core::SessionState::Value, core::SessionState::Value, const core::SessionEvent&) {
        ++transitions;
    }

    core::Source::Value screen;
    core::Source::Value audio;
    uint64_t now_ms;
    size_t transitions;
};

uint32_t read_u32_be(const std::vector<uint8_t>& buf, size_t at) {
    return (static_cast<uint32_t>(buf[at]) << 24) |
           (static_cast<uint32_t>(buf[at + 1]) << 16) |
           (static_cast<uint32_t>(buf[at + 2]) << 8) |
           static_cast<uint32_t>(buf[at + 3]);
}

void test_session_fsm_invariants() {
    MockHal mock;
    core::Hal hal(&mock, &mock, &mock, &mock);
    core::Session s(core::ProtocolId::XiaomiCarWith, core::TransportKind::Usb);

    CHECK(s.state() == core::SessionState::Idle);
    const core::Session muted = s.next(core::SessionEvent::project()).next(core::SessionEvent::menu())
        .next(core::SessionEvent::project()).next(core::SessionEvent::discovered())
        .next(core::SessionEvent::project()).next(core::SessionEvent::handshake_complete());
    CHECK(muted.state() == core::SessionState::Backgrounded);
    s.dispatch(core::SessionEvent::project(), hal);
    CHECK(s.state() == core::SessionState::Discovering);
    s.dispatch(core::SessionEvent::discovered(), hal);
    CHECK(s.state() == core::SessionState::Handshaking);
    s.dispatch(core::SessionEvent::handshake_complete(), hal);
    CHECK(s.state() == core::SessionState::Streaming);
    CHECK(mock.screen == core::Source::Projection);
    CHECK(mock.audio == core::Source::Projection);

    s.dispatch(core::SessionEvent::pdc(true), hal);
    CHECK(s.state() == core::SessionState::Backgrounded);
    CHECK(mock.screen == core::Source::Oem);
    CHECK(mock.audio == core::Source::Oem);

    s.dispatch(core::SessionEvent::disconnect(), hal);
    CHECK(s.state() == core::SessionState::Disconnected);
    s.dispatch(core::SessionEvent::reset(), hal);
    CHECK(s.state() == core::SessionState::Idle);
    CHECK(s.pdc_active());
    s.dispatch(core::SessionEvent::project(), hal);
    CHECK(s.state() == core::SessionState::Idle);

    s.dispatch(core::SessionEvent::pdc(false), hal);
    s.dispatch(core::SessionEvent::project(), hal);
    s.dispatch(core::SessionEvent::discovered(), hal);
    s.dispatch(core::SessionEvent::warning(true), hal);
    s.dispatch(core::SessionEvent::handshake_complete(), hal);
    CHECK(s.state() == core::SessionState::Backgrounded);
    CHECK(mock.screen == core::Source::Oem);
}

void test_idrive_hmi_and_cursor_clamping() {
    MockHal mock;
    core::Hal hal(&mock, &mock, &mock, &mock);
    core::Session s(core::ProtocolId::XiaomiCarWith, core::TransportKind::Usb);
    hmi::Key::Value key = hmi::Key::Select;

    CHECK(hmi::translate(core::InputEvent::simple(core::InputEventKind::TurnRight), hmi::Navigation::Rotary).key == hmi::Key::NextFocus);
    CHECK(hmi::translate(core::InputEvent::simple(core::InputEventKind::TurnRight), hmi::Navigation::Dpad).key == hmi::Key::Right);

    CHECK(!hmi::handle(s, hal, core::InputEvent::simple(core::InputEventKind::Press), hmi::Navigation::Rotary, key));

    s.dispatch(core::SessionEvent::project(), hal);
    s.dispatch(core::SessionEvent::discovered(), hal);
    s.dispatch(core::SessionEvent::handshake_complete(), hal);
    CHECK(hmi::handle(s, hal, core::InputEvent::simple(core::InputEventKind::TurnRight), hmi::Navigation::Rotary, key));
    CHECK(key == hmi::Key::NextFocus);

    carwith::Cursor cursor(40);
    CHECK(carwith::map_key(hmi::Key::NextFocus, carwith::InputMode::HardKey, cursor).key_code == 6);
    CHECK(carwith::map_key(hmi::Key::PreviousFocus, carwith::InputMode::HardKey, cursor).key_code == 7);
    CHECK(carwith::map_key(hmi::Key::Select, carwith::InputMode::HardKey, cursor).key_code == 20);
    CHECK(carwith::map_key(hmi::Key::Back, carwith::InputMode::HardKey, cursor).key_code == 14);

    cursor.move_by(-5000, -5000);
    CHECK(cursor.x == 0 && cursor.y == 0);
    cursor.move_by(5000, 5000);
    CHECK(cursor.x == carwith::NBT_WIDTH - 1 && cursor.y == carwith::NBT_HEIGHT - 1);
}

void test_carlife_wire_and_pcm() {
    std::vector<uint8_t> p1;
    p1.push_back(0x08);
    p1.push_back(0x04);
    p1.push_back(0x10);
    p1.push_back(0x01);
    std::vector<uint8_t> p2;
    carlife_pb::pb_encode_video_format(carlife_pb::VideoFormat(1280, 480, 60), p2);
    std::vector<uint8_t> f1;
    std::vector<uint8_t> f2;
    CHECK(carwith::encode_ctrl(carwith::CarLifeMsgType::ProtocolVersion, p1, f1) == carwith::WireError::None);
    CHECK(carwith::encode_ctrl(carwith::CarLifeMsgType::VideoEncoderInit, p2, f2) == carwith::WireError::None);
    CHECK(read_u32_be(f1, 4) == 0x00018001);
    CHECK(read_u32_be(f2, 4) == 0x00018007);

    std::vector<uint8_t> combined(f1);
    combined.insert(combined.end(), f2.begin(), f2.end());

    carwith::ChannelDecoder dec(carwith::CarLifeChannel::Cmd);
    std::vector<carwith::WireFrame> decoded;
    for (size_t pos = 0; pos < combined.size(); pos += 3) {
        size_t chunk = (pos + 3 <= combined.size()) ? 3 : (combined.size() - pos);
        CHECK(dec.push(&combined[pos], chunk) == carwith::WireError::None);
        bool has = false;
        carwith::WireFrame wf;
        while (true) {
            CHECK(dec.next_frame(has, wf) == carwith::WireError::None);
            if (!has) break;
            decoded.push_back(wf);
        }
    }
    CHECK(decoded.size() == 2);
    CHECK(decoded[0].msg_type == carwith::CarLifeMsgType::ProtocolVersion);
    CHECK(decoded[1].msg_type == carwith::CarLifeMsgType::VideoEncoderInit);

    // Exact CarLife 4.0 12-byte media header order (>III): [0..4]=len, [4..8]=ts, [8..12]=msg_type.
    std::vector<uint8_t> vbody;
    vbody.push_back(0);
    vbody.push_back(0);
    vbody.push_back(0);
    vbody.push_back(1);
    vbody.push_back(0x67);
    std::vector<uint8_t> vframe;
    CHECK(carwith::encode_media(carwith::CarLifeMsgType::VideoData, 42, vbody, vframe) == carwith::WireError::None);
    CHECK(read_u32_be(vframe, 0) == 5);
    CHECK(read_u32_be(vframe, 4) == 42);
    CHECK(read_u32_be(vframe, 8) == 0x00020001);

    carwith::ChannelDecoder vdec(carwith::CarLifeChannel::Video);
    CHECK(vdec.push(&vframe[0], 7) == carwith::WireError::None);
    bool has = false;
    carwith::WireFrame vout;
    CHECK(vdec.next_frame(has, vout) == carwith::WireError::None && !has);
    CHECK(vdec.push(&vframe[7], vframe.size() - 7) == carwith::WireError::None);
    CHECK(vdec.next_frame(has, vout) == carwith::WireError::None && has);
    CHECK(vout.msg_type == carwith::CarLifeMsgType::VideoData);
    CHECK(vout.timestamp_ms == 42);

    // Non-zero reserved bytes must fail.
    carwith::ChannelDecoder bad(carwith::CarLifeChannel::Cmd);
    uint8_t bad_hdr[8] = {0, 0, 0, 1, 0x00, 0x01, 0x80, 0x01};
    CHECK(bad.push(bad_hdr, 8) == carwith::WireError::None);
    carwith::WireFrame out;
    CHECK(bad.next_frame(has, out) == carwith::WireError::InvalidHeader);

    // LE i16 PCM decode.
    uint8_t pcm_bytes[4] = {0x64, 0x00, 0x38, 0xFF}; // 100, -200
    std::vector<int16_t> samples;
    CHECK(carwith::decode_pcm_i16(pcm_bytes, 4, samples) == carwith::WireError::None);
    CHECK(samples.size() == 2 && samples[0] == 100 && samples[1] == -200);
    uint8_t odd[3] = {1, 2, 3};
    CHECK(carwith::decode_pcm_i16(odd, 3, samples) == carwith::WireError::TruncatedFrame);
}

void test_iccoa_wire_and_handover() {
    carwith::WifiHandover hw;
    hw.session_id = 0x11223344;
    hw.ssid = "TEST-CARLINK-5G";
    hw.passphrase = "synthetic-test-key";
    hw.ip = carwith::Ipv4Addr::localhost();
    hw.control_port = 9001;
    hw.media_ports.push_back(9002);
    hw.media_ports.push_back(9003);
    hw.band = carwith::WifiBand::Ghz5;
    CHECK(hw.validate() == carwith::WireError::None);

    hw.passphrase = "short";
    CHECK(hw.validate() == carwith::WireError::InvalidHandover);
    hw.passphrase = "synthetic-test-key";
    hw.ip = carwith::Ipv4Addr(0, 0, 0, 0);
    CHECK(hw.validate() == carwith::WireError::InvalidHandover);
    hw.ip = carwith::Ipv4Addr::localhost();
    hw.media_ports.clear();
    hw.media_ports.push_back(9001);
    CHECK(hw.validate() == carwith::WireError::InvalidHandover);

    std::vector<uint8_t> auth;
    auth.push_back(0x11);
    auth.push_back(0x22);
    auth.push_back(0x33);
    auth.push_back(0x44);
    std::vector<uint8_t> frame;
    CHECK(carwith::encode_iccoa_frame(carwith::IccoaMsgType::AuthHello, 0, auth, frame) == carwith::WireError::None);

    carwith::IccoaDecoder dec;
    CHECK(dec.push(&frame[0], 5) == carwith::WireError::None);
    bool has = false;
    carwith::IccoaFrame decoded;
    CHECK(dec.next_frame(has, decoded) == carwith::WireError::None && !has);
    CHECK(dec.push(&frame[5], frame.size() - 5) == carwith::WireError::None);
    CHECK(dec.next_frame(has, decoded) == carwith::WireError::None && has);
    CHECK(decoded.msg_type == carwith::IccoaMsgType::AuthHello);
    CHECK(decoded.payload == auth);

    // Bad magic rejected.
    carwith::IccoaDecoder bad;
    uint8_t bad_magic[12] = {0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0};
    CHECK(bad.push(bad_magic, 12) == carwith::WireError::None);
    CHECK(bad.next_frame(has, decoded) == carwith::WireError::InvalidHeader);

    // Input mapping reuse.
    carwith::Cursor cursor(40);
    carwith::CarLifeInput mv = carwith::map_key(hmi::Key::Right, carwith::InputMode::VirtualCursor, cursor);
    std::vector<uint8_t> encoded;
    CHECK(carwith::encode_iccoa_input(mv, has, encoded) == carwith::WireError::None && !has);
    carwith::CarLifeInput click = carwith::map_key(hmi::Key::Select, carwith::InputMode::VirtualCursor, cursor);
    CHECK(carwith::encode_iccoa_input(click, has, encoded) == carwith::WireError::None && has);

    // HU_NBT HAL stub invariants (valinet/nbt-aacp Z-order, camera-stream interlock, and 0xF3 audio gating).
    qnx_hal::QnxScreenDisplay disp;
    core::VideoFrame vf(0, carwith::NBT_WIDTH, carwith::NBT_HEIGHT);
    vf.data.push_back(0x00);
    vf.data.push_back(0x00);
    vf.data.push_back(0x00);
    vf.data.push_back(0x01);
    CHECK(disp.z_order() == qnx_hal::NBT_ZORDER_BEHIND_POPUP);
    CHECK(qnx_hal::NBT_ZORDER_PROJECTION == 64 && qnx_hal::NBT_ZORDER_IDRIVE == 256);
    CHECK(qnx_hal::NBT_ZORDER_BEHIND_POPUP == 300);
    disp.select(core::Source::Projection);
    CHECK(!disp.camera_state_known() && !disp.can_show_projection());
    disp.set_oem_video_active(false);
    CHECK(disp.camera_state_known() && !disp.can_show_projection());
    disp.select(core::Source::Projection);
    CHECK(disp.z_order() == qnx_hal::NBT_ZORDER_PROJECTION);
    CHECK(disp.can_show_projection());
    disp.set_oem_video_active(true);
    CHECK(!disp.can_show_projection());
    CHECK(disp.z_order() == qnx_hal::NBT_ZORDER_BEHIND_POPUP);
    CHECK(disp.present(vf));
    CHECK(disp.presented_frames() == 0);
    disp.select(core::Source::Projection);
    disp.set_oem_video_active(false);
    CHECK(!disp.can_show_projection());
    disp.select(core::Source::Projection);
    CHECK(disp.can_show_projection());
    CHECK(disp.z_order() == qnx_hal::NBT_ZORDER_PROJECTION);
    CHECK(disp.present(vf));
    CHECK(disp.presented_frames() == 1);
    vf.width = 1;
    CHECK(!disp.present(vf));
    vf.width = carwith::NBT_WIDTH;
    vf.data.clear();
    CHECK(!disp.present(vf) && disp.presented_frames() == 1);
    disp.select(core::Source::Oem);
    CHECK(disp.z_order() == qnx_hal::NBT_ZORDER_BEHIND_POPUP);

    qnx_hal::QnxIoAudioOut aud(disp);
    core::AudioPcm pcm(0, qnx_hal::NBT_AUDIO_SAMPLE_RATE_HZ, 2);
    pcm.samples.push_back(1);
    pcm.samples.push_back(-1);
    aud.route(core::Source::Projection);
    CHECK(aud.play(pcm));
    CHECK(aud.played_packets() == 0);
    aud.set_a2i_source(0xf3);
    CHECK(aud.play(pcm) && aud.played_packets() == 0);
    disp.select(core::Source::Projection);
    aud.set_a2i_source(0xf6);
    CHECK(aud.play(pcm) && aud.played_packets() == 0);
    aud.set_a2i_source(0xf3);
    CHECK(aud.play(pcm) && aud.played_packets() == 1);
    pcm.samples.pop_back();
    CHECK(!aud.play(pcm) && aud.played_packets() == 1);
    pcm.samples.push_back(0);
    disp.set_oem_video_active(true);
    CHECK(aud.play(pcm) && aud.played_packets() == 1);
    disp.invalidate_oem_video();
    CHECK(!disp.can_show_projection() && !disp.camera_state_known());
    CHECK(aud.play(pcm) && aud.played_packets() == 1);

    qnx_hal::QnxMonotonicClock clk;
    (void)clk.monotonic_ms();
}

void test_oem_replay_parity() {
    size_t events = 0;
    std::string err;
    std::string replay_path = ALPINA_OEM_REPLAY_PATH;
    bool ok = replay::verify_oem_replay(replay_path, events, err);
    if (!ok) {
        std::cerr << "oem.json replay failed: " << err << "\n";
    }
    CHECK(ok);
    CHECK(events == 19);
}

void test_launcher_media_triple_and_favorite_buttons() {
    MockHal mock;
    core::Hal hal(&mock, &mock, &mock, &mock);
    hmi::LauncherConfig cfg;
    cfg.has_favorite_button = false;
    hmi::Launcher launcher(cfg);
    core::Session s(core::ProtocolId::XiaomiCarWith, core::TransportKind::BluetoothWifi);

    {
        core::Session t(core::ProtocolId::XiaomiCarWith, core::TransportKind::Usb);
        hmi::Launcher other(cfg);
        const uint64_t last = static_cast<uint64_t>(-1);
        const uint64_t times[] = {last - 1, last, 0, 0, 0, 751, 1501, 2251};
        for (size_t i = 0; i < 8; ++i) {
            mock.now_ms = times[i];
            const core::InputEvent media = core::InputEvent::simple(core::InputEventKind::Media);
            CHECK(other.handle(t, hal, media, hmi::Navigation::Rotary).kind ==
                (i == 7 ? hmi::LaunchOutcomeKind::TriggeredProject : hmi::LaunchOutcomeKind::Consumed));
        }
        CHECK(t.state() == core::SessionState::Discovering);
        t.dispatch(core::SessionEvent::discovered(), hal);
        other.handle(t, hal, core::InputEvent::simple(core::InputEventKind::Menu), hmi::Navigation::Rotary);
        other.handle(t, hal, core::InputEvent::simple(core::InputEventKind::BackLong), hmi::Navigation::Rotary);
        t.dispatch(core::SessionEvent::handshake_complete(), hal);
        CHECK(t.state() == core::SessionState::Backgrounded);
    }

    // Slow/partial MEDIA taps must not launch; 3 taps within 750 ms launch.
    mock.now_ms = 1000;
    CHECK(launcher.handle(s, hal, core::InputEvent::simple(core::InputEventKind::Media), hmi::Navigation::Rotary).kind == hmi::LaunchOutcomeKind::Consumed);
    mock.now_ms = 1300;
    CHECK(launcher.handle(s, hal, core::InputEvent::simple(core::InputEventKind::Media), hmi::Navigation::Rotary).kind == hmi::LaunchOutcomeKind::Consumed);
    mock.now_ms = 2200;
    CHECK(launcher.handle(s, hal, core::InputEvent::simple(core::InputEventKind::Media), hmi::Navigation::Rotary).kind == hmi::LaunchOutcomeKind::Consumed);
    mock.now_ms = 2600;
    CHECK(launcher.handle(s, hal, core::InputEvent::simple(core::InputEventKind::Media), hmi::Navigation::Rotary).kind == hmi::LaunchOutcomeKind::Consumed);
    mock.now_ms = 3000;
    CHECK(launcher.handle(s, hal, core::InputEvent::simple(core::InputEventKind::Media), hmi::Navigation::Rotary).kind == hmi::LaunchOutcomeKind::TriggeredProject);
    CHECK(s.state() == core::SessionState::Discovering);

    s.dispatch(core::SessionEvent::discovered(), hal);
    s.dispatch(core::SessionEvent::handshake_complete(), hal);
    CHECK(s.state() == core::SessionState::Streaming);

    // Long-press favorite button 6 while Streaming binds it (like Sportanzeigen on 8).
    hmi::LaunchOutcome bound = launcher.handle(s, hal, core::InputEvent::favorite_long(6), hmi::Navigation::Rotary);
    CHECK(bound.kind == hmi::LaunchOutcomeKind::BoundFavorite && bound.button == 6);
    CHECK(launcher.config().has_favorite_button && launcher.config().favorite_button == 6);

    for (unsigned n = 0; n < 256; ++n) {
        if (n > 0 && n < 8) continue;
        const uint8_t btn = static_cast<uint8_t>(n);
        CHECK(launcher.handle(s, hal, core::InputEvent::favorite_long(btn), hmi::Navigation::Rotary).kind ==
            hmi::LaunchOutcomeKind::Consumed);
        CHECK(launcher.config().favorite_button == 6);
    }
    // MENU hides projection; button 8 (Sportanzeigen) is untouched; button 6 launches.
    CHECK(launcher.handle(s, hal, core::InputEvent::simple(core::InputEventKind::Menu), hmi::Navigation::Rotary).kind == hmi::LaunchOutcomeKind::Consumed);
    CHECK(s.state() == core::SessionState::Backgrounded);
    CHECK(launcher.handle(s, hal, core::InputEvent::favorite_short(8), hmi::Navigation::Rotary).kind == hmi::LaunchOutcomeKind::Consumed);
    CHECK(launcher.handle(s, hal, core::InputEvent::favorite_long(8), hmi::Navigation::Rotary).kind == hmi::LaunchOutcomeKind::Consumed);
    CHECK(s.state() == core::SessionState::Backgrounded);

    // PDC overrides and blocks both FavoriteShort(6) and FavoriteLong(6).
    CHECK(launcher.handle(s, hal, core::InputEvent::pdc(true), hmi::Navigation::Rotary).kind == hmi::LaunchOutcomeKind::Consumed);
    CHECK(launcher.handle(s, hal, core::InputEvent::favorite_short(6), hmi::Navigation::Rotary).kind == hmi::LaunchOutcomeKind::Consumed);
    CHECK(launcher.handle(s, hal, core::InputEvent::favorite_long(6), hmi::Navigation::Rotary).kind == hmi::LaunchOutcomeKind::Consumed);
    CHECK(s.state() == core::SessionState::Backgrounded);

    CHECK(launcher.handle(s, hal, core::InputEvent::pdc(false), hmi::Navigation::Rotary).kind == hmi::LaunchOutcomeKind::Consumed);
    CHECK(launcher.handle(s, hal, core::InputEvent::favorite_short(6), hmi::Navigation::Rotary).kind == hmi::LaunchOutcomeKind::TriggeredProject);
    CHECK(s.state() == core::SessionState::Streaming);
}

class QueueInput : public core::IInputSource {
public:
    QueueInput() : pos(0) {}
    std::vector<core::InputEvent> events;
    size_t pos;
    bool poll(core::InputEvent& input) {
        if (pos >= events.size()) return false;
        input = events[pos++];
        return true;
    }
};

void test_priority_batch() {
    MockHal mock;
    core::Hal hal(&mock, &mock, &mock, &mock);
    core::Session s(core::ProtocolId::XiaomiCarWith, core::TransportKind::Usb);
    const hmi::LauncherConfig cfg;
    hmi::Launcher launcher(cfg);
    QueueInput source;
    std::vector<hmi::Key::Value> keys;
    source.events.push_back(core::InputEvent::favorite_short(6));
    launcher.poll_batch(s, hal, source, hmi::Navigation::Rotary, keys);
    s.dispatch(core::SessionEvent::discovered(), hal);
    s.dispatch(core::SessionEvent::handshake_complete(), hal);
    CHECK(s.state() == core::SessionState::Streaming);
    source.events.push_back(core::InputEvent::simple(core::InputEventKind::Press));
    source.events.push_back(core::InputEvent::pdc(true));
    source.events.push_back(core::InputEvent::favorite_long(7));
    launcher.poll_batch(s, hal, source, hmi::Navigation::Rotary, keys);
    CHECK(keys.empty() && mock.screen == core::Source::Oem && launcher.config().favorite_button == 6);
    source.events.push_back(core::InputEvent::pdc(false));
    source.events.push_back(core::InputEvent::favorite_short(6));
    launcher.poll_batch(s, hal, source, hmi::Navigation::Rotary, keys);
    CHECK(s.state() == core::SessionState::Backgrounded);
    source.events.push_back(core::InputEvent::favorite_short(6));
    source.events.push_back(core::InputEvent::simple(core::InputEventKind::Press));
    launcher.poll_batch(s, hal, source, hmi::Navigation::Rotary, keys);
    CHECK(keys.size() == 1 && keys[0] == hmi::Key::Select);
    for (int i = 0; i < 64; ++i) source.events.push_back(core::InputEvent::simple(core::InputEventKind::Media));
    source.events.push_back(core::InputEvent::simple(core::InputEventKind::BackLong));
    launcher.poll_batch(s, hal, source, hmi::Navigation::Rotary, keys);
    CHECK(s.state() == core::SessionState::Backgrounded && keys.empty());
    launcher.poll_batch(s, hal, source, hmi::Navigation::Rotary, keys);
    CHECK(keys.empty() && mock.audio == core::Source::Oem && mock.screen == core::Source::Oem);
    source.events.push_back(core::InputEvent::favorite_short(6));
    launcher.poll_batch(s, hal, source, hmi::Navigation::Rotary, keys);
    CHECK(s.state() == core::SessionState::Streaming && keys.empty());
    source.events.push_back(core::InputEvent::favorite_short(6));
    source.events.push_back(core::InputEvent::simple(core::InputEventKind::Menu));
    launcher.poll_batch(s, hal, source, hmi::Navigation::Rotary, keys);
    CHECK(s.state() == core::SessionState::Backgrounded && keys.empty());
}

typedef std::vector<uint8_t> Bytes;
template<size_t N> Bytes bytes(const uint8_t (&array)[N]) { return Bytes(array, array + N); }

void test_wire_limits_and_input_golden() {
    typedef carwith::CarLifeMsgType Msg;
    typedef carwith::WireError Error;
    Bytes body(65535, 0), max_record;
    CHECK(carwith::encode_ctrl(Msg::HuInfo, body, max_record) == Error::None);
    Bytes next;
    CHECK(carwith::encode_ctrl(Msg::VideoEncoderStart, Bytes(), next) == Error::None);
    carwith::ChannelDecoder cmd(carwith::CarLifeChannel::Cmd);
    carwith::WireFrame f;
    bool has = false;
    CHECK(cmd.push(NULL, 1) == Error::InvalidHeader);
    CHECK(cmd.push(NULL, static_cast<size_t>(-1)) == Error::FrameTooLarge);
    CHECK(cmd.push(&max_record[0], 65536) == Error::None);
    CHECK(cmd.next_frame(has, f) == Error::None && !has);
    CHECK(cmd.push(&max_record[65536], max_record.size() - 65536) == Error::None);
    CHECK(cmd.push(&next[0], next.size()) == Error::None);
    CHECK(cmd.next_frame(has, f) == Error::None && has && f.payload == body);
    CHECK(cmd.push(&next[0], next.size()) == Error::None);
    CHECK(cmd.next_frame(has, f) == Error::None && has);
    CHECK(cmd.next_frame(has, f) == Error::None && has && cmd.buffered_len() == 0);
    body.push_back(0);
    CHECK(carwith::encode_ctrl(Msg::HuInfo, body, next) == Error::FrameTooLarge);
    CHECK(carwith::encode_ctrl(Msg::VideoData, Bytes(), next) == Error::WrongRoute);
    CHECK(carwith::encode_media(Msg::CarHardKey, 1, Bytes(), next) == Error::WrongRoute);

    carwith::Cursor cursor(40);
    cursor.move_by(2147483647, -2147483647 - 1);
    CHECK(cursor.x == 1279 && cursor.y == 0);
    CHECK(carwith::map_key(hmi::Key::Telephone, carwith::InputMode::HardKey, cursor).key_code == 29);
    CHECK(carwith::map_key(hmi::Key::Navigation, carwith::InputMode::HardKey, cursor).key_code == 11);
    carwith::CarLifeInput input = carwith::map_key(hmi::Key::NextFocus, carwith::InputMode::HardKey, cursor);
    const uint8_t key[] = {0,2,0,0,0,6,128,8,8,6};
    CHECK(carwith::encode_input(input, next) == Error::None && next == bytes(key));
    CHECK(cmd.push(&next[0], next.size()) == Error::None && cmd.next_frame(has, f) == Error::WrongRoute);
    input.kind = carwith::CarLifeInputKind::TouchClick;
    input.point = carwith::TouchPoint(680, 240);
    const uint8_t tap[] = {0,6,0,0,0,6,128,2,8,168,5,16,240,1,0,6,0,0,0,6,128,3,8,168,5,16,240,1};
    CHECK(carwith::encode_input(input, next) == Error::None && next == bytes(tap));
    input.point.y = 480;
    CHECK(carwith::encode_input(input, next) == Error::InvalidHeader);
    const uint8_t ver[] = {0,4,0,0,0,1,128,1,8,4,16,1};
    carlife_pb::pb_encode_protocol_version(carlife_pb::ProtocolVersion(4, 1), next);
    CHECK(carwith::encode_ctrl(Msg::ProtocolVersion, next, next) == Error::None && next == bytes(ver));
    const uint8_t pcm[] = {0,128,255,127};
    std::vector<int16_t> samples;
    CHECK(carwith::decode_pcm_i16(pcm, sizeof(pcm), samples) == Error::None);
    CHECK(samples.size() == 2 && samples[0] == -32768 && samples[1] == 32767);
    CHECK(carwith::decode_pcm_i16(NULL, 2, samples) == Error::InvalidHeader);
}

void test_protobuf_rejections() {
    using namespace carlife_pb;
    typedef carwith::WireError Error;
    uint8_t wide[] = {255,255,255,255,255,255,255,255,255,1};
    uint64_t n = 0;
    size_t pos = 0;
    CHECK(pb_decode_varint(wide, sizeof(wide), 0, n, pos) == Error::None);
    CHECK(n == ~static_cast<uint64_t>(0) && pos == 10);
    wide[9] = 2;
    CHECK(pb_decode_varint(wide, sizeof(wide), 0, n, pos) == Error::InvalidHeader);
    CHECK(pb_decode_varint(NULL, 1, 0, n, pos) == Error::InvalidHeader);
    CHECK(pb_decode_varint(wide, sizeof(wide), static_cast<size_t>(-1), n, pos) == Error::TruncatedFrame);
    const uint8_t overlong[] = {128,0};
    CHECK(pb_decode_varint(overlong, 2, 0, n, pos) == Error::InvalidHeader);
    uint32_t key = 0;
    const uint8_t extensions[] = {8,6,17,0,0,0,0,0,0,0,0,26,2,8,0,37,1,2,3,4,40,0};
    CHECK(pb_decode_hard_key(bytes(extensions), key) == Error::None && key == 6);
    const uint8_t missing[] = {8,6,18,255,255,255,255,255,255,255,255,255,1};
    CHECK(pb_decode_hard_key(bytes(missing), key) == Error::TruncatedFrame);
    const uint8_t duplicate[] = {8,6,8,6};
    CHECK(pb_decode_hard_key(bytes(duplicate), key) == Error::InvalidHeader);
    const uint8_t overflow[] = {8,128,128,128,128,16};
    CHECK(pb_decode_hard_key(bytes(overflow), key) == Error::InvalidHeader);
    const uint8_t tag[] = {8,6,128,128,128,128,16,0};
    CHECK(pb_decode_hard_key(bytes(tag), key) == Error::InvalidHeader);
    const uint8_t illegal[] = {0,19,20,22,23};
    for (size_t i = 0; i < sizeof(illegal); ++i) {
        const uint8_t bad[] = {8,6,illegal[i]};
        CHECK(pb_decode_hard_key(bytes(bad), key) == Error::InvalidHeader);
    }
    Bytes many;
    pb_encode_hard_key(6, many);
    for (size_t i = 0; i < 128; ++i) { many.push_back(16); many.push_back(0); }
    CHECK(pb_decode_hard_key(many, key) == Error::FrameTooLarge);
    CHECK(pb_decode_hard_key(Bytes(65536, 0), key) == Error::FrameTooLarge);
    const uint8_t invalid_text[] = {34,1,255};
    const uint8_t truncated[] = {34,16,65,66};
    DeviceInfo info;
    CHECK(pb_decode_device_info(bytes(invalid_text), info) == Error::InvalidHeader);
    CHECK(pb_decode_device_info(bytes(truncated), info) == Error::TruncatedFrame);
    const uint8_t match[] = {8,1,16,4};
    const uint8_t mismatch[] = {8,2};
    const uint8_t echo[] = {8,4,16,1};
    bool ok = false;
    CHECK(pb_version_matched(bytes(match), ok) == Error::None && ok);
    CHECK(pb_version_matched(bytes(mismatch), ok) == Error::None && !ok);
    CHECK(pb_version_matched(bytes(echo), ok) == Error::InvalidHeader);
    std::vector<FeatureInt> features(1, FeatureInt("DISABLE_RESOLUTION_OPTION", 1));
    Bytes encoded;
    const uint8_t exact[] = {8,1,18,29,10,25,68,73,83,65,66,76,69,95,82,69,83,79,76,85,84,73,79,78,95,79,80,84,73,79,78,16,1};
    CHECK(pb_encode_feature_map(features, encoded) == Error::None && encoded == bytes(exact));
    for (size_t i = 0; i < encoded.size(); ++i)
        CHECK(pb_decode_feature_map(Bytes(encoded.begin(), encoded.begin() + static_cast<ptrdiff_t>(i)), features) != Error::None);
    const uint8_t repeated[] = {8,2,18,5,10,1,65,16,1,18,5,10,1,65,16,2};
    const uint8_t count[] = {8,65};
    CHECK(pb_decode_feature_map(bytes(repeated), features) == Error::InvalidHeader);
    CHECK(pb_decode_feature_map(bytes(count), features) == Error::FrameTooLarge);
    features.push_back(features[0]);
    CHECK(pb_encode_feature_map(features, encoded) == Error::InvalidHeader);
    const uint8_t audio[] = {8,196,216,2,16,12,24,2};
    uint32_t rate = 0;
    uint8_t channels = 0;
    CHECK(pb_decode_audio_format(bytes(audio), rate, channels) == Error::None && rate == 44100 && channels == 2);
}

void test_carlife_pb_parity() {
    std::vector<uint8_t> ver_bytes;
    carlife_pb::pb_encode_protocol_version(carlife_pb::ProtocolVersion(4, 1), ver_bytes);
    CHECK(ver_bytes.size() == 4);
    CHECK(ver_bytes[0] == 0x08 && ver_bytes[1] == 0x04 && ver_bytes[2] == 0x10 && ver_bytes[3] == 0x01);
    carlife_pb::ProtocolVersion vdec;
    CHECK(carlife_pb::pb_decode_protocol_version(ver_bytes, vdec) == carwith::WireError::None);
    CHECK(vdec.major == 4 && vdec.minor == 1);

    std::vector<uint8_t> vid_bytes;
    carlife_pb::pb_encode_video_format(carlife_pb::VideoFormat(1280, 480, 60), vid_bytes);
    carlife_pb::VideoFormat vf;
    CHECK(carlife_pb::pb_decode_video_format(vid_bytes, vf) == carwith::WireError::None);
    CHECK(vf.width == 1280 && vf.height == 480 && vf.fps == 60);

    std::vector<uint8_t> pt_bytes;
    carlife_pb::pb_encode_touch_point(carwith::TouchPoint(680, 240), pt_bytes);
    carwith::TouchPoint pt;
    CHECK(carlife_pb::pb_decode_touch_point(pt_bytes, pt) == carwith::WireError::None);
    CHECK(pt.x == 680 && pt.y == 240);

    std::vector<uint8_t> hk_bytes;
    carlife_pb::pb_encode_hard_key(carwith::KEY_FOCUS_NEXT, hk_bytes);
    uint32_t hk = 0;
    CHECK(carlife_pb::pb_decode_hard_key(hk_bytes, hk) == carwith::WireError::None);
    CHECK(hk == 6);

    std::vector<uint8_t> info_bytes;
    carlife_pb::pb_encode_device_info(carlife_pb::DeviceInfo("Xiaomi", "18ProMax", "CarWith"), info_bytes);
    carlife_pb::DeviceInfo info;
    CHECK(carlife_pb::pb_decode_device_info(info_bytes, info) == carwith::WireError::None);
    CHECK(info.brand == "Xiaomi" && info.model == "18ProMax" && info.sdk == "CarWith");

    std::vector<carlife_pb::FeatureInt> feats;
    feats.push_back(carlife_pb::FeatureInt("DISABLE_RESOLUTION_OPTION", 1));
    feats.push_back(carlife_pb::FeatureInt("CONTENT_ENCRYPTION", 1));
    std::vector<uint8_t> fbytes;
    CHECK(carlife_pb::pb_encode_feature_map(feats, fbytes) == carwith::WireError::None);
    std::vector<carlife_pb::FeatureInt> fout;
    CHECK(carlife_pb::pb_decode_feature_map(fbytes, fout) == carwith::WireError::None);
    CHECK(fout.size() == 2 && fout[0].key == "DISABLE_RESOLUTION_OPTION" && fout[0].value == 1);

    uint8_t bad_varint[2] = {0x80, 0x80};
    uint64_t val = 0;
    size_t next = 0;
    CHECK(carlife_pb::pb_decode_varint(bad_varint, 2, 0, val, next) == carwith::WireError::TruncatedFrame);
}

void test_runtime_config_loader() {
    config::RuntimeConfig cfg;
    std::string err;
    CHECK(config::load_runtime_config(ALPINA_EXAMPLE_CONFIG_PATH, cfg, err));
    CHECK(cfg.display_width == 1280 && cfg.display_height == 480 && cfg.target_fps == 60);
    CHECK(cfg.launcher.media_triple_press && cfg.launcher.media_press_interval_ms == 750);
    CHECK(cfg.launcher.has_favorite_button && cfg.launcher.favorite_button == 6);
    CHECK(cfg.usb_carlife_enabled && cfg.wireless_ble_wifi_enabled);
    CHECK(cfg.pdc_override_enabled && cfg.menu_override_enabled && cfg.warning_override_enabled);

    // Safety invariant rejection: disabling PDC override must fail.
    CHECK(!config::parse_runtime_config_text("{\"pdc_reverse_camera_always_overrides\": false}", cfg, err));
    // Safety invariant rejection: favorite button outside 1..8 must fail.
    CHECK(!config::parse_runtime_config_text("{\"favorite_button\": 9}", cfg, err));
    CHECK(config::parse_runtime_config_text(
        " \n {\"_comment\":\"\\\"favorite_button\\\":9 \\uD83D\\uDE80\","
        "\"activation\": {\"favorite_\\u0062utton\" : null, \"media_press_interval_ms\": 900}} ", cfg, err));
    CHECK(!cfg.launcher.has_favorite_button && cfg.launcher.media_press_interval_ms == 900);
    const char* invalid[] = {
        "", "false", "{", "[]", "{}x", "{\"width\": 0}", "{\"width\":01}", "{\"width\":1.0}",
        "{\"favorite_button\": -1}", "{\"favorite_button\": 1e1}", "{\"favorite_button\": \"6\"}",
        "{\"favorite_button\":false}", "{\"favorite_button\":null!}", "{\"favorite_button\":7,}",
        "{\"media_press_interval_ms\":18446744073709551616}", "{\"media_press_interval_ms\":0}",
        "{\"activation\":{\"favorite_button\":6,\"favorite_\\u0062utton\":7}}",
        "{\"favorite_button\":6,\"activation\":{\"favorite_button\":7}}",
        "{\"safety\":{\"menu_key_returns_to_oem_idrive\":false}}",
        "{\"safety\":{\"menu_key_returns_to_oem_idrive\":trueX}}",
        "{\"safety\":{\"pdc_reverse_camera_always_overrides\":\"false\"}}",
        "{\"safety\":{\"pdc_reverse_camera_always_overrides\":true,\"pdc_reverse_camera_always_overrides\":false}}",
        "{\"safety\":{\"warning_always_overrides\":false}}",
        "{\"safety\":{\"deployer_default_mode\":\"apply\"}}",
        "{\"require_verified_backup_before_write\":false}", "{\"activation\":false}",
        "{\"display\":{\"favorite_button\":5}}", "{\"activation\":{\"favorite_button\":[]}}",
        "{\"transport\":{\"mode\":\"dual_auto\",\"usb_carlife_enabled\":false}}",
        "{\"transport\":{\"preferred_wireless_flow\":\"bt_only\"}}",
        "{\"protocols\":{\"priority_order\":[]}}",
        "{\"protocols\":{\"priority_order\":[\"android_auto\",\"xiaomi_carwith\"]}}",
        "{\"protocols\":{\"priority_order\":[\"xiaomi_carwith\",\"xiaomi_carwith\"]}}",
        "{\"protocols\":{\"xiaomi_carwith\":{\"enabled\":true,\"submodules\":[\"baidu_carlife\"]}}}",
        "{\"protocols\":{\"android_auto\":{\"enabled\":false,\"submodules\":[]}}}",
        "{\"target_fps\":30,\"fallback_fps\":60}",
        "{\"protocols\":{\"apple_carplay\":{\"enabled\":true}}}",
        "{\"_comment\":\"\\uDC00\"}", "{\"_comment\":\"\\uD800\"}", "{\"_comment\":\"\\z\"}",
        "{\"notes\":\"\xc0\x80\"}", "{\"notes\":\"\n\"}", "{\"notes\":[[[[[[[[[0]]]]]]]]]}"
    };
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        CHECK(!config::parse_runtime_config_text(invalid[i], cfg, err));
        CHECK(!err.empty() && !cfg.launcher.has_favorite_button);
    }
    CHECK(!config::parse_runtime_config_text(std::string(65537, ' '), cfg, err));
    CHECK(config::parse_runtime_config_text("{\"favorite_button\":8}", cfg, err));
    CHECK(cfg.launcher.favorite_button == 8 && err.empty());
}

int bind_ephemeral_loopback(uint16_t& out_port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    CHECK(fd >= 0);
    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;
    CHECK(bind(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) == 0);
    CHECK(listen(fd, 1) == 0);
    socklen_t len = sizeof(addr);
    CHECK(getsockname(fd, reinterpret_cast<struct sockaddr*>(&addr), &len) == 0);
    out_port = ntohs(addr.sin_port);
    return fd;
}

bool send_raw(int fd, const std::vector<uint8_t>& buf) {
    size_t sent = 0;
    while (sent < buf.size()) {
        ssize_t n = send(fd, &buf[sent], buf.size() - sent, 0);
        if (n <= 0) return false;
        sent += static_cast<size_t>(n);
    }
    return true;
}

void run_mock_carlife_server(int l_cmd, int l_vid) {
    int cmd_fd = accept(l_cmd, NULL, NULL);
    int vid_fd = accept(l_vid, NULL, NULL);
    close(l_cmd);
    close(l_vid);
    if (cmd_fd < 0 || vid_fd < 0) _exit(10);

    carwith::ChannelDecoder dec(carwith::CarLifeChannel::Cmd);
    uint8_t buf[4096];
    bool sent_handshake = false;
    bool sent_video = false;
    while (!sent_video) {
        ssize_t n = recv(cmd_fd, buf, sizeof(buf), 0);
        if (n <= 0) break;
        if (dec.push(buf, static_cast<size_t>(n)) != carwith::WireError::None) break;
        while (true) {
            bool has = false;
            carwith::WireFrame fr;
            if (dec.next_frame(has, fr) != carwith::WireError::None || !has) break;
            if (fr.msg_type == carwith::CarLifeMsgType::ProtocolVersion && !sent_handshake) {
                sent_handshake = true;
                std::vector<uint8_t> vp, ip, fp, out;
                vp.push_back(8);
                vp.push_back(1); // MD_PROTOCOL_MATCH: status=1
                carwith::encode_ctrl(carwith::CarLifeMsgType::ProtocolVersionMatch, vp, out);
                send_raw(cmd_fd, out);
                carlife_pb::pb_encode_device_info(carlife_pb::DeviceInfo("Xiaomi", "Mock18", "CarWith"), ip);
                carwith::encode_ctrl(carwith::CarLifeMsgType::MdInfo, ip, out);
                send_raw(cmd_fd, out);
                carwith::encode_ctrl(carwith::CarLifeMsgType::FeatureConfigRequest, fp, out);
                send_raw(cmd_fd, out);
            } else if (fr.msg_type == carwith::CarLifeMsgType::VideoEncoderInit) {
                carlife_pb::VideoFormat req;
                if (carlife_pb::pb_decode_video_format(fr.payload, req) != carwith::WireError::None) _exit(11);
                std::vector<uint8_t> dp, out;
                carlife_pb::pb_encode_video_format(req, dp);
                carwith::encode_ctrl(carwith::CarLifeMsgType::VideoEncoderInitDone, dp, out);
                send_raw(cmd_fd, out);
            } else if (fr.msg_type == carwith::CarLifeMsgType::VideoEncoderStart) {
                std::vector<uint8_t> h264, frame;
                h264.push_back(0x00);
                h264.push_back(0x00);
                h264.push_back(0x00);
                h264.push_back(0x01);
                h264.push_back(0x65);
                h264.push_back(0x88);
                carwith::encode_media(carwith::CarLifeMsgType::VideoData, 16, h264, frame);
                send_raw(vid_fd, frame);
                sent_video = true;
                break;
            }
        }
    }
    close(cmd_fd);
    close(vid_fd);
    _exit(sent_video ? 0 : 12);
}

void test_carlife_posix_tcp_loopback() {
    uint16_t cmd_port = 0;
    uint16_t vid_port = 0;
    int l_cmd = bind_ephemeral_loopback(cmd_port);
    int l_vid = bind_ephemeral_loopback(vid_port);

    pid_t pid = fork();
    CHECK(pid >= 0);
    if (pid == 0) {
        alarm(5);
        run_mock_carlife_server(l_cmd, l_vid);
    }
    close(l_cmd);
    close(l_vid);

    carlife_client::CarLifeProbeConfig pcfg;
    pcfg.host = "127.0.0.1";
    pcfg.cmd_port = cmd_port;
    pcfg.video_port = vid_port;
    pcfg.timeout_ms = 3000;
    pcfg.width = 1280;
    pcfg.height = 480;
    pcfg.fps = 60;
    pcfg.prefer_exact_resolution = true;

    carlife_client::CarLifeProbeReport report;
    std::string err;
    bool ok = carlife_client::run_carlife_probe(pcfg, report, err);
    int status = 0;
    CHECK(waitpid(pid, &status, 0) == pid);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    if (!ok) {
        std::cerr << "loopback probe failed: " << err << "\n";
    }
    CHECK(ok);
    CHECK(report.connected && report.version_matched && report.md_info_received && report.video_init_done);
    CHECK(report.video_frames_received == 1);
    CHECK(report.device_info.brand == "Xiaomi" && report.device_info.model == "Mock18");
    CHECK(report.negotiated_video.width == 1280 && report.negotiated_video.height == 480);
}

} // namespace

int main() {
    test_session_fsm_invariants();
    test_idrive_hmi_and_cursor_clamping();
    test_carlife_wire_and_pcm();
    test_iccoa_wire_and_handover();
    test_oem_replay_parity();
    test_launcher_media_triple_and_favorite_buttons();
    test_priority_batch();
    test_wire_limits_and_input_golden();
    test_protobuf_rejections();
    test_carlife_pb_parity();
    test_runtime_config_loader();
    test_carlife_posix_tcp_loopback();
    std::cout << "All 12 C++98 parity tests passed.\n";
    return 0;
}
