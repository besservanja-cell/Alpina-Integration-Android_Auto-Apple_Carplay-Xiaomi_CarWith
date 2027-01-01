#ifndef ALPINA_IDRIVE_HMI_HPP
#define ALPINA_IDRIVE_HMI_HPP

#include <cstdint>
#include "alpina/core.hpp"

namespace alpina {
namespace hmi {

enum class Navigation : uint8_t {
    Rotary = 0,
    Dpad = 1
};

enum class Key : uint8_t {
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

enum class ActionKind : uint8_t {
    Session = 0,
    Key = 1
};

struct Action {
    ActionKind kind;
    core::SessionEvent session_event;
    Key key;
};

/// 1-to-1 C++11 port of `packages/idrive_hmi/controller.blood`.
Action translate(const core::InputEvent& input, Navigation mode);

/// Returns true and fills `out_key` only when projection is Streaming and the input is a phone key.
bool handle(core::Session& session,
            const core::Hal& hal,
            const core::InputEvent& input,
            Navigation mode,
            Key& out_key);

bool poll(core::Session& session,
          const core::Hal& hal,
          core::IInputSource& source,
          Navigation mode,
          Key& out_key);

} // namespace hmi
} // namespace alpina

#endif // ALPINA_IDRIVE_HMI_HPP
