#include "alpina/idrive_hmi.hpp"

namespace alpina {
namespace hmi {

namespace {

Action make_session_action(const core::SessionEvent& ev) {
    Action a;
    a.kind = ActionKind::Session;
    a.session_event = ev;
    a.key = Key::Select;
    return a;
}

Action make_key_action(Key::Value k) {
    Action a;
    a.kind = ActionKind::Key;
    a.session_event = core::SessionEvent::menu();
    a.key = k;
    return a;
}

} // namespace

Action translate(const core::InputEvent& input, Navigation::Value mode) {
    switch (input.kind) {
        case core::InputEventKind::Pdc:
            return make_session_action(core::SessionEvent::pdc(input.active));
        case core::InputEventKind::Reverse:
            return make_session_action(core::SessionEvent::reverse(input.active));
        case core::InputEventKind::Warning:
            return make_session_action(core::SessionEvent::warning(input.active));
        case core::InputEventKind::Menu:
            return make_session_action(core::SessionEvent::menu());
        case core::InputEventKind::BackLong:
            return make_session_action(core::SessionEvent::project());
        case core::InputEventKind::TurnLeft:
            return make_key_action(mode == Navigation::Rotary ? Key::PreviousFocus : Key::Left);
        case core::InputEventKind::TurnRight:
            return make_key_action(mode == Navigation::Rotary ? Key::NextFocus : Key::Right);
        case core::InputEventKind::Press:
            return make_key_action(Key::Select);
        case core::InputEventKind::TiltLeft:
            return make_key_action(Key::Left);
        case core::InputEventKind::TiltRight:
            return make_key_action(Key::Right);
        case core::InputEventKind::TiltUp:
            return make_key_action(Key::Up);
        case core::InputEventKind::TiltDown:
            return make_key_action(Key::Down);
        case core::InputEventKind::BackShort:
            return make_key_action(Key::Back);
        case core::InputEventKind::Media:
            return make_key_action(Key::Media);
        case core::InputEventKind::Tel:
            return make_key_action(Key::Telephone);
        case core::InputEventKind::Nav:
            return make_key_action(Key::Navigation);
        case core::InputEventKind::WheelPrevious:
            return make_key_action(Key::PreviousTrack);
        case core::InputEventKind::WheelNext:
            return make_key_action(Key::NextTrack);
        case core::InputEventKind::WheelVoice:
            return make_key_action(Key::Voice);
    }
    return make_key_action(Key::Back);
}

bool handle(core::Session& session,
            const core::Hal& hal,
            const core::InputEvent& input,
            Navigation::Value mode,
            Key::Value& out_key) {
    Action action = translate(input, mode);
    if (action.kind == ActionKind::Session) {
        session.dispatch(action.session_event, hal);
        return false;
    }
    if (session.state() == core::SessionState::Streaming) {
        out_key = action.key;
        return true;
    }
    return false;
}

bool poll(core::Session& session,
          const core::Hal& hal,
          core::IInputSource& source,
          Navigation::Value mode,
          Key::Value& out_key) {
    core::InputEvent ev;
    if (!source.poll(ev)) {
        return false;
    }
    return handle(session, hal, ev, mode, out_key);
}

} // namespace hmi
} // namespace alpina
