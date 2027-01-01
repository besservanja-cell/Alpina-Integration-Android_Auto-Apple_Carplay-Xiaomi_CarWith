#ifndef ALPINA_IDRIVE_HMI_HPP
#define ALPINA_IDRIVE_HMI_HPP

#include <stdint.h>
#include "alpina/core.hpp"

namespace alpina {
namespace hmi {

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
        Key = 1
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

} // namespace hmi
} // namespace alpina

#endif // ALPINA_IDRIVE_HMI_HPP
