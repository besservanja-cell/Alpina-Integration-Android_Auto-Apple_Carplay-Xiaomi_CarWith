#ifndef ALPINA_IDRIVE_HMI_HPP
#define ALPINA_IDRIVE_HMI_HPP

#include <stdint.h>
#include <vector>
#include "alpina/core.hpp"

namespace alpina {
namespace hmi {

const uint8_t MIN_FAVORITE_BUTTON = 1;
const uint8_t MAX_FAVORITE_BUTTON = 8;
const uint64_t DEFAULT_MEDIA_INTERVAL_MS = 750;

bool is_valid_favorite(uint8_t button);

struct Navigation {
    enum Value {
        Rotary = 0,
        Dpad = 1
    };
};

struct Key {
    enum Value {
        PreviousFocus = 0,
        NextFocus = 1,
        Select = 2,
        Left = 3,
        Right = 4,
        Up = 5,
        Down = 6,
        Back = 7,
        Media = 8,
        Telephone = 9,
        Navigation = 10,
        PreviousTrack = 11,
        NextTrack = 12,
        Voice = 13
    };
};

struct ActionKind {
    enum Value {
        Session = 0,
        Key = 1,
        Ignore = 2
    };
};

struct Action {
    ActionKind::Value kind;
    core::SessionEvent session_event;
    Key::Value key;

    Action() : kind(ActionKind::Key), key(Key::Select) {}
};

/// 1-to-1 C++98 port of `packages/idrive_hmi/controller.blood`.
Action translate(const core::InputEvent& input, Navigation::Value mode);

bool handle(core::Session& session,
            const core::Hal& hal,
            const core::InputEvent& input,
            Navigation::Value mode,
            Key::Value& out_key);

bool poll(core::Session& session,
          const core::Hal& hal,
          core::IInputSource& source,
          Navigation::Value mode,
          Key::Value& out_key);

/// 1-to-1 C++98 port of `packages/idrive_hmi/launcher.blood`.
struct LauncherConfig {
    bool media_triple_press;
    uint64_t media_press_interval_ms;
    bool has_favorite_button;
    uint8_t favorite_button;
    bool favorite_long_also_launches;
    bool allow_live_rebind_on_long_press;
    bool back_long_enabled;

    LauncherConfig()
        : media_triple_press(true),
          media_press_interval_ms(DEFAULT_MEDIA_INTERVAL_MS),
          has_favorite_button(true),
          favorite_button(6),
          favorite_long_also_launches(true),
          allow_live_rebind_on_long_press(true),
          back_long_enabled(true) {}
};

struct LaunchOutcomeKind {
    enum Value {
        TriggeredProject = 0,
        BoundFavorite = 1,
        ForwardedKey = 2,
        Consumed = 3
    };
};

struct LaunchOutcome {
    LaunchOutcomeKind::Value kind;
    uint8_t button;
    Key::Value key;

    LaunchOutcome() : kind(LaunchOutcomeKind::Consumed), button(0), key(Key::Select) {}
    LaunchOutcome(LaunchOutcomeKind::Value k, uint8_t btn, Key::Value ky)
        : kind(k), button(btn), key(ky) {}

    static LaunchOutcome triggered() { return LaunchOutcome(LaunchOutcomeKind::TriggeredProject, 0, Key::Select); }
    static LaunchOutcome bound(uint8_t btn) { return LaunchOutcome(LaunchOutcomeKind::BoundFavorite, btn, Key::Select); }
    static LaunchOutcome forwarded(Key::Value ky) { return LaunchOutcome(LaunchOutcomeKind::ForwardedKey, 0, ky); }
    static LaunchOutcome consumed() { return LaunchOutcome(LaunchOutcomeKind::Consumed, 0, Key::Select); }
};

class Launcher {
public:
    explicit Launcher(const LauncherConfig& config);

    const LauncherConfig& config() const { return config_; }
    void reset_media_counter();

    LaunchOutcome handle(core::Session& session,
                         const core::Hal& hal,
                         const core::InputEvent& input,
                         Navigation::Value mode);

    void poll_batch(core::Session& session, const core::Hal& hal, core::IInputSource& source,
                    Navigation::Value mode, std::vector<Key::Value>& keys);

private:
    LauncherConfig config_;
    uint8_t media_press_count_;
    uint64_t last_media_ms_;
    bool has_last_media_;
    bool draining_;
};

} // namespace hmi
} // namespace alpina

#endif // ALPINA_IDRIVE_HMI_HPP
