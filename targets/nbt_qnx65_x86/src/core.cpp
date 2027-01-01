#include "alpina/core.hpp"

namespace alpina {
namespace core {

const char* state_name(SessionState state) {
    switch (state) {
        case SessionState::Idle: return "Idle";
        case SessionState::Discovering: return "Discovering";
        case SessionState::Handshaking: return "Handshaking";
        case SessionState::Streaming: return "Streaming";
        case SessionState::Backgrounded: return "Backgrounded";
        case SessionState::Disconnected: return "Disconnected";
    }
    return "Unknown";
}

Session::Session(ProtocolId protocol, TransportKind transport)
    : protocol_(protocol),
      transport_(transport),
      phase_(SessionState::Idle),
      has_failure_(false),
      failure_(ConnectionError::Timeout),
      requested_(false),
      pdc_(false),
      reverse_(false),
      warning_(false) {}

void Session::finish(bool has_reason, ConnectionError reason) {
    if (phase_ != SessionState::Idle && phase_ != SessionState::Disconnected) {
        phase_ = SessionState::Disconnected;
        has_failure_ = has_reason;
        failure_ = reason;
        requested_ = false;
    }
}

Session Session::next(const SessionEvent& event) const {
    Session out = *this;
    switch (event.kind) {
        case SessionEventKind::Project:
            if (!blocked()) {
                switch (phase_) {
                    case SessionState::Idle:
                        out.phase_ = SessionState::Discovering;
                        out.requested_ = true;
                        break;
                    case SessionState::Discovering:
                    case SessionState::Handshaking:
                        out.requested_ = true;
                        break;
                    case SessionState::Backgrounded:
                        out.phase_ = SessionState::Streaming;
                        break;
                    case SessionState::Streaming:
                    case SessionState::Disconnected:
                        break;
                }
            }
            break;
        case SessionEventKind::Discovered:
            if (phase_ == SessionState::Discovering) {
                out.phase_ = SessionState::Handshaking;
            }
            break;
        case SessionEventKind::HandshakeComplete:
            if (phase_ == SessionState::Handshaking) {
                out.phase_ = requested_ ? SessionState::Streaming : SessionState::Backgrounded;
                out.requested_ = false;
            }
            break;
        case SessionEventKind::Disconnect:
            out.finish(false, ConnectionError::Timeout);
            break;
        case SessionEventKind::Failed:
            out.finish(true, event.error);
            break;
        case SessionEventKind::Reset:
            // A link reset cannot clear a physical sensor latch.
            if (phase_ == SessionState::Disconnected) {
                out.phase_ = SessionState::Idle;
                out.has_failure_ = false;
            }
            break;
        case SessionEventKind::Pdc:
            out.pdc_ = event.active;
            break;
        case SessionEventKind::Reverse:
            out.reverse_ = event.active;
            break;
        case SessionEventKind::Warning:
            out.warning_ = event.active;
            break;
        case SessionEventKind::Menu:
            break;
    }

    // Safety takes precedence over every protocol and in-flight handshake.
    if (out.blocked() || event.kind == SessionEventKind::Menu) {
        out.requested_ = false;
        if (out.phase_ == SessionState::Streaming) {
            out.phase_ = SessionState::Backgrounded;
        }
    }
    return out;
}

void Session::dispatch(const SessionEvent& event, const Hal& hal) {
    SessionState before = phase_;
    *this = next(event);
    if (before == phase_) {
        return;
    }
    if (before == SessionState::Streaming || phase_ == SessionState::Streaming) {
        Source src = (phase_ == SessionState::Streaming) ? Source::Projection : Source::Oem;
        if (hal.display != nullptr) {
            hal.display->select(src);
        }
        if (hal.audio != nullptr) {
            hal.audio->route(src);
        }
    }
    if (hal.log != nullptr) {
        uint64_t at_ms = (hal.clock != nullptr) ? hal.clock->monotonic_ms() : 0;
        hal.log->transition(at_ms, before, phase_, event);
    }
}

bool Session::present(const VideoFrame& frame, const Hal& hal) const {
    if (phase_ != SessionState::Streaming) {
        return true;
    }
    if (hal.display == nullptr) {
        return true;
    }
    return hal.display->present(frame);
}

bool Session::play(const AudioPcm& pcm, const Hal& hal) const {
    if (phase_ != SessionState::Streaming) {
        return true;
    }
    if (hal.audio == nullptr) {
        return true;
    }
    return hal.audio->play(pcm);
}

} // namespace core
} // namespace alpina
