#include "alpina/replay.hpp"

#include <fstream>
#include <sstream>
#include "alpina/core.hpp"
#include "alpina/idrive_hmi.hpp"

namespace alpina {
namespace replay {

namespace {

bool extract_json_string(const std::string& line, const std::string& key, std::string& out) {
    std::string needle = "\"" + key + "\":\"";
    size_t pos = line.find(needle);
    if (pos == std::string::npos) {
        return false;
    }
    pos += needle.size();
    size_t end = line.find('"', pos);
    if (end == std::string::npos) {
        return false;
    }
    out = line.substr(pos, end - pos);
    return true;
}

bool extract_json_bool(const std::string& line, const std::string& key, bool& out) {
    std::string needle_t = "\"" + key + "\":true";
    if (line.find(needle_t) != std::string::npos) {
        out = true;
        return true;
    }
    std::string needle_f = "\"" + key + "\":false";
    if (line.find(needle_f) != std::string::npos) {
        out = false;
        return true;
    }
    return false;
}

class ReplayHal : public core::IDisplay, public core::IAudioOut, public core::IClock, public core::ILog {
public:
    ReplayHal() : video_(core::Source::Oem), audio_(core::Source::Oem) {}
    void select(core::Source::Value source) { video_ = source; }
    bool present(const core::VideoFrame&) { return true; }
    void route(core::Source::Value source) { audio_ = source; }
    bool play(const core::AudioPcm&) { return true; }
    uint64_t monotonic_ms() const { return 0; }
    void transition(uint64_t, core::SessionState::Value, core::SessionState::Value, const core::SessionEvent&) {}

    bool video_active() const { return video_ == core::Source::Projection; }
    bool audio_active() const { return audio_ == core::Source::Projection; }

private:
    core::Source::Value video_;
    core::Source::Value audio_;
};

} // namespace

bool verify_oem_replay(const std::string& path, size_t& out_event_count, std::string& out_error) {
    std::ifstream in(path.c_str());
    if (!in.is_open()) {
        out_error = "cannot open replay file: " + path;
        return false;
    }

    ReplayHal hal_impl;
    core::Hal hal(&hal_impl, &hal_impl, &hal_impl, &hal_impl);
    core::Session session(core::ProtocolId::XiaomiCarWith, core::TransportKind::Usb);

    out_event_count = 0;
    std::string line;
    size_t line_no = 0;
    while (std::getline(in, line)) {
        ++line_no;
        if (line.find("\"event\":") == std::string::npos) {
            continue;
        }
        std::string ev_name;
        std::string expected_state;
        bool exp_pdc = false;
        bool exp_rev = false;
        bool exp_warn = false;
        bool exp_video = false;
        bool exp_audio = false;
        if (!extract_json_string(line, "event", ev_name) ||
            !extract_json_string(line, "state", expected_state) ||
            !extract_json_bool(line, "pdc", exp_pdc) ||
            !extract_json_bool(line, "reverse", exp_rev) ||
            !extract_json_bool(line, "warning", exp_warn) ||
            !extract_json_bool(line, "video", exp_video) ||
            !extract_json_bool(line, "audio", exp_audio)) {
            std::ostringstream oss;
            oss << "malformed event line " << line_no;
            out_error = oss.str();
            return false;
        }

        hmi::Key::Value key = hmi::Key::Select;
        if (ev_name == "BackLong") {
            hmi::handle(session, hal, core::InputEvent::simple(core::InputEventKind::BackLong), hmi::Navigation::Rotary, key);
        } else if (ev_name == "Found") {
            session.dispatch(core::SessionEvent::discovered(), hal);
        } else if (ev_name == "Ready") {
            session.dispatch(core::SessionEvent::handshake_complete(), hal);
        } else if (ev_name == "TurnRight") {
            hmi::handle(session, hal, core::InputEvent::simple(core::InputEventKind::TurnRight), hmi::Navigation::Rotary, key);
        } else if (ev_name == "TurnLeft") {
            hmi::handle(session, hal, core::InputEvent::simple(core::InputEventKind::TurnLeft), hmi::Navigation::Rotary, key);
        } else if (ev_name == "Press") {
            hmi::handle(session, hal, core::InputEvent::simple(core::InputEventKind::Press), hmi::Navigation::Rotary, key);
        } else if (ev_name == "Back") {
            hmi::handle(session, hal, core::InputEvent::simple(core::InputEventKind::BackShort), hmi::Navigation::Rotary, key);
        } else if (ev_name == "Menu") {
            hmi::handle(session, hal, core::InputEvent::simple(core::InputEventKind::Menu), hmi::Navigation::Rotary, key);
        } else if (ev_name == "Pdc") {
            hmi::handle(session, hal, core::InputEvent::pdc(exp_pdc), hmi::Navigation::Rotary, key);
        } else if (ev_name == "Reverse") {
            hmi::handle(session, hal, core::InputEvent::reverse(exp_rev), hmi::Navigation::Rotary, key);
        } else if (ev_name == "Warning") {
            hmi::handle(session, hal, core::InputEvent::warning(exp_warn), hmi::Navigation::Rotary, key);
        } else if (ev_name == "Disconnect") {
            session.dispatch(core::SessionEvent::disconnect(), hal);
        } else if (ev_name == "Reset") {
            session.dispatch(core::SessionEvent::reset(), hal);
        } else if (ev_name == "End") {
            // Terminal marker in oem.json.
        } else {
            out_error = "unknown replay event: " + ev_name;
            return false;
        }

        std::string actual_state = core::state_name(session.state());
        if (actual_state != expected_state ||
            session.pdc_active() != exp_pdc ||
            session.reverse_active() != exp_rev ||
            session.warning_active() != exp_warn ||
            hal_impl.video_active() != exp_video ||
            hal_impl.audio_active() != exp_audio) {
            std::ostringstream oss;
            oss << "parity mismatch at line " << line_no << " (" << ev_name << "): "
                << "got state=" << actual_state
                << " pdc=" << session.pdc_active()
                << " rev=" << session.reverse_active()
                << " warn=" << session.warning_active()
                << " video=" << hal_impl.video_active()
                << " audio=" << hal_impl.audio_active()
                << ", expected state=" << expected_state
                << " pdc=" << exp_pdc
                << " rev=" << exp_rev
                << " warn=" << exp_warn
                << " video=" << exp_video
                << " audio=" << exp_audio;
            out_error = oss.str();
            return false;
        }
        ++out_event_count;
    }

    if (out_event_count == 0) {
        out_error = "replay contained zero events";
        return false;
    }
    return true;
}

} // namespace replay
} // namespace alpina
