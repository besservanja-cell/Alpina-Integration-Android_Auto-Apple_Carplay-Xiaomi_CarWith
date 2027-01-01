#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "alpina/carwith.hpp"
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
    p2.push_back(0x05);
    p2.push_back(0x00);
    p2.push_back(0x01);
    p2.push_back(0xE0);
    p2.push_back(60);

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
    disp.select(core::Source::Projection);
    CHECK(disp.z_order() == qnx_hal::NBT_ZORDER_PROJECTION);
    CHECK(disp.can_show_projection());
    disp.set_oem_video_active(true);
    CHECK(!disp.can_show_projection());
    CHECK(disp.z_order() == qnx_hal::NBT_ZORDER_BEHIND_POPUP);
    CHECK(disp.present(vf));
    CHECK(disp.presented_frames() == 0);
    disp.set_oem_video_active(false);
    CHECK(disp.can_show_projection());
    CHECK(disp.z_order() == qnx_hal::NBT_ZORDER_PROJECTION);
    CHECK(disp.present(vf));
    CHECK(disp.presented_frames() == 1);
    disp.select(core::Source::Oem);
    CHECK(disp.z_order() == qnx_hal::NBT_ZORDER_BEHIND_POPUP);

    qnx_hal::QnxIoAudioOut aud;
    core::AudioPcm pcm(0, qnx_hal::NBT_AUDIO_SAMPLE_RATE_HZ, 2);
    pcm.samples.push_back(1);
    pcm.samples.push_back(-1);
    aud.route(core::Source::Projection);
    CHECK(aud.play(pcm));
    CHECK(aud.played_packets() == 0);
    aud.set_online_ent_active(true);
    CHECK(aud.play(pcm));
    CHECK(aud.played_packets() == 1);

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

} // namespace

int main() {
    test_session_fsm_invariants();
    test_idrive_hmi_and_cursor_clamping();
    test_carlife_wire_and_pcm();
    test_iccoa_wire_and_handover();
    test_oem_replay_parity();
    test_launcher_media_triple_and_favorite_buttons();
    std::cout << "All 6 C++98 parity tests passed.\n";
    return 0;
}
