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

Action make_ignore_action() {
    Action a;
    a.kind = ActionKind::Ignore;
    a.session_event = core::SessionEvent::menu();
    a.key = Key::Select;
    return a;
}

LaunchOutcome try_launch(core::Session& session, const core::Hal& hal) {
    if (session.blocked() ||
        (session.state() != core::SessionState::Idle && session.state() != core::SessionState::Backgrounded)) {
        return LaunchOutcome::consumed();
    }
    session.dispatch(core::SessionEvent::project(), hal);
    if (session.state() == core::SessionState::Discovering ||
        session.state() == core::SessionState::Streaming) {
        return LaunchOutcome::triggered();
    }
    return LaunchOutcome::consumed();
}

} // namespace

bool is_valid_favorite(uint8_t button) {
    return button >= MIN_FAVORITE_BUTTON && button <= MAX_FAVORITE_BUTTON;
}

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
        case core::InputEventKind::FavoriteShort:
        case core::InputEventKind::FavoriteLong:
            return make_ignore_action();
    }
    return make_ignore_action();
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
    if (action.kind == ActionKind::Ignore) {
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

Launcher::Launcher(const LauncherConfig& config)
    : config_(config),
      media_press_count_(0),
      last_media_ms_(0),
      has_last_media_(false),
      draining_(false) {}

void Launcher::reset_media_counter() {
    media_press_count_ = 0;
    last_media_ms_ = 0;
    has_last_media_ = false;
}

LaunchOutcome Launcher::handle(core::Session& session,
                               const core::Hal& hal,
                               const core::InputEvent& input,
                               Navigation::Value mode) {
    if (input.kind == core::InputEventKind::Pdc ||
        input.kind == core::InputEventKind::Reverse ||
        input.kind == core::InputEventKind::Warning ||
        input.kind == core::InputEventKind::Menu) {
        reset_media_counter();
        Key::Value unused_key = Key::Select;
        alpina::hmi::handle(session, hal, input, mode, unused_key);
        return LaunchOutcome::consumed();
    }
    if (input.kind == core::InputEventKind::BackLong) {
        reset_media_counter();
        if (config_.back_long_enabled) {
            return try_launch(session, hal);
        }
        return LaunchOutcome::consumed();
    }
    if (input.kind == core::InputEventKind::Media) {
        if (session.state() == core::SessionState::Streaming) {
            reset_media_counter();
            Key::Value key = Key::Select;
            if (alpina::hmi::handle(session, hal, input, mode, key)) {
                return LaunchOutcome::forwarded(key);
            }
            return LaunchOutcome::consumed();
        }
        if (config_.media_triple_press && config_.media_press_interval_ms > 0 && hal.clock && !session.blocked() &&
            (session.state() == core::SessionState::Idle || session.state() == core::SessionState::Backgrounded)) {
            const uint64_t now = hal.clock->monotonic_ms();
            if (has_last_media_ && now == last_media_ms_) return LaunchOutcome::consumed();
            if (has_last_media_ && now > last_media_ms_ &&
                (now - last_media_ms_) <= config_.media_press_interval_ms) {
                ++media_press_count_;
            } else {
                media_press_count_ = 1;
            }
            last_media_ms_ = now;
            has_last_media_ = true;
            if (media_press_count_ >= 3) {
                reset_media_counter();
                return try_launch(session, hal);
            }
            return LaunchOutcome::consumed();
        }
        reset_media_counter();
        return LaunchOutcome::consumed();
    }
    if (input.kind == core::InputEventKind::FavoriteShort) {
        reset_media_counter();
        if (is_valid_favorite(input.button) &&
            config_.has_favorite_button &&
            config_.favorite_button == input.button &&
            session.state() != core::SessionState::Streaming) {
            return try_launch(session, hal);
        }
        return LaunchOutcome::consumed();
    }
    if (input.kind == core::InputEventKind::FavoriteLong) {
        reset_media_counter();
        if (!is_valid_favorite(input.button) ||
            (input.button == 8 && (!config_.has_favorite_button || config_.favorite_button != 8))) {
            return LaunchOutcome::consumed();
        }
        if (session.state() == core::SessionState::Streaming &&
            config_.allow_live_rebind_on_long_press) {
            config_.has_favorite_button = true;
            config_.favorite_button = input.button;
            return LaunchOutcome::bound(input.button);
        }
        if (config_.favorite_long_also_launches &&
            config_.has_favorite_button &&
            config_.favorite_button == input.button &&
            session.state() != core::SessionState::Streaming) {
            return try_launch(session, hal);
        }
        return LaunchOutcome::consumed();
    }

    reset_media_counter();
    Key::Value key = Key::Select;
    if (alpina::hmi::handle(session, hal, input, mode, key)) {
        return LaunchOutcome::forwarded(key);
    }
    return LaunchOutcome::consumed();
}

void Launcher::poll_batch(core::Session& session, const core::Hal& hal, core::IInputSource& source,
                          Navigation::Value mode, std::vector<Key::Value>& keys) {
    keys.clear();
    core::InputEvent pending[64];
    size_t count = 0;
    // Discard stale shortcuts until a poll observes an empty input queue.
    bool priority = draining_;
    draining_ = false;
    for (size_t i = 0; i < 64; ++i) {
        core::InputEvent input;
        if (!source.poll(input)) break;
        if (input.kind == core::InputEventKind::Pdc || input.kind == core::InputEventKind::Reverse ||
            input.kind == core::InputEventKind::Warning || input.kind == core::InputEventKind::Menu) {
            handle(session, hal, input, mode);
            priority = true;
        } else pending[count++] = input;
        if (i == 63) {
            draining_ = true;
            handle(session, hal, core::InputEvent::simple(core::InputEventKind::Menu), mode);
            priority = true;
        }
    }
    if (priority) return;
    for (size_t i = 0; i < count; ++i) {
        const LaunchOutcome result = handle(session, hal, pending[i], mode);
        if (result.kind == LaunchOutcomeKind::ForwardedKey) keys.push_back(result.key);
    }
}

} // namespace hmi
} // namespace alpina
