#ifndef ALPINA_QNX_HAL_HPP
#define ALPINA_QNX_HAL_HPP

#include <cstdint>
#include "alpina/core.hpp"

namespace alpina {
namespace qnx_hal {

/// QNX 6.5 Screen/GF display adapter stub (host no-op until bound to real HU_NBT SDK).
class QnxScreenDisplay : public core::IDisplay {
public:
    QnxScreenDisplay();
    void select(core::Source source);
    bool present(const core::VideoFrame& frame);

    core::Source active_source() const { return active_source_; }
    uint64_t presented_frames() const { return presented_frames_; }

private:
    core::Source active_source_;
    uint64_t presented_frames_;
};

/// QNX 6.5 io-audio output adapter stub.
class QnxIoAudioOut : public core::IAudioOut {
public:
    QnxIoAudioOut();
    void route(core::Source source);
    bool play(const core::AudioPcm& pcm);

    core::Source active_source() const { return active_source_; }
    uint64_t played_packets() const { return played_packets_; }

private:
    core::Source active_source_;
    uint64_t played_packets_;
};

/// QNX 6.5 iDrive 4 controller input adapter stub.
class QnxIdriveInput : public core::IInputSource {
public:
    QnxIdriveInput() {}
    bool poll(core::InputEvent& out_event);
};

/// Monotonic clock using POSIX `clock_gettime(CLOCK_MONOTONIC)` on QNX 6.5 and Linux.
class QnxMonotonicClock : public core::IClock {
public:
    uint64_t monotonic_ms() const;
};

} // namespace qnx_hal
} // namespace alpina

#endif // ALPINA_QNX_HAL_HPP
