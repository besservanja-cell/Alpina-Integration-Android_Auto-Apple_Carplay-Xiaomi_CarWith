#include "alpina/replay.hpp"
#include "alpina/core.hpp"
#include "alpina/idrive_hmi.hpp"
#include "json.hpp"
#include <sstream>

namespace alpina {
namespace replay {
namespace {

using json::Value;
const size_t MAX_BYTES = 16777216;
const size_t MAX_EVENTS = 32768;
const uint64_t MAX_MS = 86400000;

bool number(const Value& row, const char* name, uint64_t expected) {
    const Value* v = row.get(name);
    return v && v->kind == Value::Unsigned && v->number == expected;
}

bool flag(const Value& row, const char* name, bool expected) {
    const Value* v = row.get(name);
    return v && v->kind == Value::Boolean && (v->number != 0) == expected;
}

bool text(const Value& row, const char* name, const char* expected) {
    const Value* v = row.get(name);
    return v && v->kind == Value::String && v->text == expected;
}

class ReplayHal : public core::IDisplay, public core::IAudioOut, public core::IClock, public core::ILog {
public:
    ReplayHal() : video(false), audio(false), ms(0), since(0) {}
    void select(core::Source::Value source) { video = source == core::Source::Projection; }
    bool present(const core::VideoFrame&) { return true; }
    void route(core::Source::Value source) { audio = source == core::Source::Projection; }
    bool play(const core::AudioPcm&) { return true; }
    uint64_t monotonic_ms() const { return ms; }
    void transition(uint64_t at, core::SessionState::Value, core::SessionState::Value, const core::SessionEvent&) {
        since = at;
    }
    bool video, audio;
    uint64_t ms, since;
};

// The tape contains expected outputs. Recompute every one, including the
// toggled sensor levels, from the same logical clock as nbt_sim.
class Simulation {
public:
    Simulation() : hal_(&board_, &board_, &board_, &board_),
        session_(core::ProtocolId::XiaomiCarWith, core::TransportKind::Usb), launcher_(hmi::LauncherConfig()),
        frames_(0), focus_(0), detail_(false), menu_(false), ended_(false), priority_(false), normal_(false) {}

    bool ended() const { return ended_; }

    bool apply(const Value& row) {
        const Value* time = row.get("ms");
        const Value* event = row.get("event");
        if (ended_ || row.fields.size() != 16 || !time || time->kind != Value::Unsigned ||
            time->number < board_.ms || time->number > MAX_MS || !event) return false;
        const uint64_t at = time->number;
        std::string cmd;
        uint8_t button = 0;
        if (event->kind == Value::String) {
            cmd = event->text;
            if (cmd == "FavoriteShort" || cmd == "FavoriteLong") return false;
        } else if (event->kind == Value::Object && event->fields.size() == 1) {
            cmd = event->fields.begin()->first;
            if (cmd != "FavoriteShort" && cmd != "FavoriteLong") return false;
            const Value& args = event->fields.begin()->second;
            const Value* key = args.get("button");
            if (args.fields.size() != 1 || !key || key->kind != Value::Unsigned || key->number > 255) return false;
            button = static_cast<uint8_t>(key->number);
        } else return false;
        if (at != board_.ms) priority_ = normal_ = false;
        const bool priority = cmd == "Menu" || cmd == "Reverse" || cmd == "Pdc" || cmd == "Warning";
        if (priority) {
            if (normal_) return false;
            priority_ = true;
        } else {
            normal_ = true;
            if (priority_ && cmd != "Found" && cmd != "Ready" && cmd != "End" &&
                cmd != "Disconnect" && cmd != "Timeout" && cmd != "Reset") return false;
        }
        const bool finding = session_.state() == core::SessionState::Discovering;
        const bool waiting = session_.state() == core::SessionState::Handshaking;
        const uint64_t due = board_.since + 1000;
        if (cmd == "Found" || cmd == "Ready") {
            if (at != due || (cmd == "Found" ? !finding : !waiting)) return false;
        } else if (finding || waiting) {
            if (at > due || (at == due && !priority)) return false;
        }
        if (session_.state() == core::SessionState::Streaming) {
            frames_ += (at - board_.since) * 60 / 1000 - (board_.ms - board_.since) * 60 / 1000;
        }
        board_.ms = at;
        if (!execute(cmd, button)) return false;
        if (session_.state() == core::SessionState::Idle || session_.state() == core::SessionState::Disconnected) {
            menu_ = detail_ = false;
            focus_ = 0;
        }
        const char* protocol = session_.protocol() == core::ProtocolId::XiaomiCarWith ? "Xiaomi CarWith" :
            session_.protocol() == core::ProtocolId::AndroidAuto ? "Android Auto" : "Apple CarPlay";
        const char* transport = session_.transport() == core::TransportKind::Usb ? "USB" : "BT → Wi-Fi";
        return text(row, "state", core::state_name(session_.state())) && text(row, "protocol", protocol) &&
            text(row, "transport", transport) && flag(row, "pdc", session_.pdc_active()) &&
            flag(row, "reverse", session_.reverse_active()) && flag(row, "warning", session_.warning_active()) &&
            flag(row, "menu", menu_) && flag(row, "video", board_.video) && flag(row, "audio", board_.audio) &&
            flag(row, "detail", detail_) && number(row, "focus", focus_) && number(row, "frames", frames_) &&
            number(row, "packets", frames_ * 2) && number(row, "samples", frames_ * 1600);
    }

private:
    ReplayHal board_;
    core::Hal hal_;
    core::Session session_;
    hmi::Launcher launcher_;
    uint64_t frames_;
    unsigned focus_;
    bool detail_, menu_, ended_, priority_, normal_;

    bool execute(const std::string& cmd, uint8_t button) {
        typedef core::SessionEvent Event;
        if (cmd == "Found" || cmd == "Ready" || cmd == "Disconnect" || cmd == "Timeout" || cmd == "Reset" ||
            cmd == "CarWith" || cmd == "AndroidAuto" || cmd == "CarPlay" || cmd == "Transport")
            launcher_.reset_media_counter();
        if (cmd == "End") ended_ = true;
        else if (cmd == "Found") session_.dispatch(Event::discovered(), hal_);
        else if (cmd == "Ready") session_.dispatch(Event::handshake_complete(), hal_);
        else if (cmd == "Disconnect") session_.dispatch(Event::disconnect(), hal_);
        else if (cmd == "Timeout") session_.dispatch(Event::failed(core::ConnectionError::Timeout), hal_);
        else if (cmd == "Reset") session_.dispatch(Event::reset(), hal_);
        else if (cmd == "CarWith" || cmd == "AndroidAuto" || cmd == "CarPlay" || cmd == "Transport") {
            if (session_.state() == core::SessionState::Idle && !session_.blocked()) {
                core::ProtocolId::Value protocol = session_.protocol();
                core::TransportKind::Value link = session_.transport();
                if (cmd == "CarWith") protocol = core::ProtocolId::XiaomiCarWith;
                if (cmd == "AndroidAuto") protocol = core::ProtocolId::AndroidAuto;
                if (cmd == "CarPlay") protocol = core::ProtocolId::AppleCarPlay;
                if (cmd == "Transport") link = link == core::TransportKind::Usb ?
                    core::TransportKind::BluetoothWifi : core::TransportKind::Usb;
                session_ = core::Session(protocol, link);
            }
        } else {
            typedef core::InputEventKind Kind;
            core::InputEvent input;
            if (cmd == "Pdc") input = core::InputEvent::pdc(!session_.pdc_active());
            else if (cmd == "Reverse") input = core::InputEvent::reverse(!session_.reverse_active());
            else if (cmd == "Warning") input = core::InputEvent::warning(!session_.warning_active());
            else if (cmd == "Menu") { input = core::InputEvent::simple(Kind::Menu); menu_ = true; }
            else if (cmd == "BackLong") input = core::InputEvent::simple(Kind::BackLong);
            else if (cmd == "Media") input = core::InputEvent::simple(Kind::Media);
            else if (cmd == "FavoriteShort") input = core::InputEvent::favorite_short(button);
            else if (cmd == "FavoriteLong") input = core::InputEvent::favorite_long(button);
            else if (cmd == "Back") input = core::InputEvent::simple(Kind::BackShort);
            else if (cmd == "TurnRight") input = core::InputEvent::simple(Kind::TurnRight);
            else if (cmd == "TurnLeft") input = core::InputEvent::simple(Kind::TurnLeft);
            else if (cmd == "Press") input = core::InputEvent::simple(Kind::Press);
            else if (cmd == "Right") input = core::InputEvent::simple(Kind::TiltRight);
            else if (cmd == "Left") input = core::InputEvent::simple(Kind::TiltLeft);
            else if (cmd == "Up") input = core::InputEvent::simple(Kind::TiltUp);
            else if (cmd == "Down") input = core::InputEvent::simple(Kind::TiltDown);
            else return false;
            const hmi::Navigation::Value nav = session_.protocol() == core::ProtocolId::XiaomiCarWith ?
                hmi::Navigation::Dpad : hmi::Navigation::Rotary;
            const hmi::LaunchOutcome result = launcher_.handle(session_, hal_, input, nav);
            if (result.kind == hmi::LaunchOutcomeKind::TriggeredProject) menu_ = false;
            if (result.kind == hmi::LaunchOutcomeKind::ForwardedKey) {
                const hmi::Key::Value key = result.key;
                if (key == hmi::Key::Select) detail_ = true;
                else if (key == hmi::Key::Back) detail_ = false;
                else if (key == hmi::Key::Left || key == hmi::Key::Up || key == hmi::Key::PreviousFocus)
                    focus_ = (focus_ + 3) % 4;
                else if (key == hmi::Key::Right || key == hmi::Key::Down || key == hmi::Key::NextFocus)
                    focus_ = (focus_ + 1) % 4;
            }
        }
        return true;
    }
};

bool verify(json::Reader& reader, size_t& count) {
    if (!reader.take('{')) return false;
    bool version = false, events = false;
    Simulation sim;
    do {
        std::string key;
        if (!reader.key(key)) return false;
        if (!version && key == "version") {
            Value v;
            if (!reader.read(v) || v.kind != Value::Unsigned || v.number != 1) return false;
            version = true;
        } else if (!events && key == "events") {
            if (!reader.take('[')) return false;
            do {
                Value row;
                if (count >= MAX_EVENTS || !reader.read(row) || !sim.apply(row)) return false;
                ++count;
            } while (reader.take(','));
            if (!reader.take(']') || !sim.ended()) return false;
            events = true;
        } else return false;
    } while (reader.take(','));
    return version && events && reader.take('}') && reader.done();
}

} // namespace

bool verify_oem_replay(const std::string& path, size_t& out_event_count, std::string& out_error) {
    out_event_count = 0;
    out_error.clear();
    std::string tape;
    if (!json::read_file(path, MAX_BYTES, tape)) {
        out_error = "cannot read bounded regular replay file";
        return false;
    }
    json::Reader reader(tape);
    if (!verify(reader, out_event_count)) {
        std::ostringstream msg;
        msg << "invalid replay or checkpoint mismatch after " << out_event_count << " valid events";
        out_error = msg.str();
        return false;
    }
    return true;
}

} // namespace replay
} // namespace alpina
