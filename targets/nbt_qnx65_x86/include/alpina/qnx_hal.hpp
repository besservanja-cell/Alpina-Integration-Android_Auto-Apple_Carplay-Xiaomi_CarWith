#ifndef ALPINA_QNX_HAL_HPP
#define ALPINA_QNX_HAL_HPP

#include <cstdint>
#include "alpina/core.hpp"

namespace alpina {
namespace qnx_hal {

// Documented HU_NBT video/window constants from `valinet/nbt-aacp` (`docs/DECODER.md`).
const int32_t NBT_WINDOW_EARLYVIDEO = 1024;
const int32_t NBT_WINDOW_VIDEO = 1052;
const int32_t NBT_EARLYVIDEO_STREAM_ID = -28;
const int32_t NBT_ZORDER_PROJECTION = 64;
const int32_t NBT_ZORDER_IDRIVE = 256;
const int32_t NBT_ZORDER_BEHIND_POPUP = 300;

// Documented HU_NBT Audiomanager / A2I constants from `valinet/nbt-aacp` (`docs/FORK-CHANGES.md`).
const uint32_t NBT_AUDIO_SAMPLE_RATE_HZ = 44100;
const uint8_t NBT_AUDIO_CHANNELS = 8;
const uint8_t NBT_AUDIO_SOURCE_ONLINE_ENT = 0xF3;
const uint8_t NBT_AUDIO_SOURCE_LEGACY = 0xF6;
const uint8_t NBT_AUDIO_INTERRUPT_TTS = 0xB8;

// Documented HU_NBT iDrive / PDC / camera-stream coordination constants (`valinet/nbt-aacp`).
const uint32_t NBT_BACK_LONG_THRESHOLD_MS = 700;
const int32_t NBT_PDC_STATUS_ON = 1;
const int32_t NBT_PDC_STATUS_OFF = 2;
const int32_t NBT_GEAR_REVERSE = 2;

extern const char* const NBT_INPUT_FIFO_PATH;
extern const char* const NBT_PDC_SIGNAL_PATH;
extern const char* const NBT_GEAR_SIGNAL_PATH;
extern const char* const NBT_HIDDEN_SIGNAL_PATH;

/// HU_NBT BMW/NVIDIA display adapter stub (`/lib/libnmsdk.so`, `/lib/libKD.so`, `/opt/sys/lib/libwal_nvidia.so`).
/// Includes an OEM camera-stream interlock modeling `wal::WalListener` to avoid headunit resets on unsafe transitions.
class QnxScreenDisplay : public core::IDisplay {
public:
    QnxScreenDisplay();
    void select(core::Source source);
    void set_oem_video_active(bool active);
    bool oem_video_active() const { return oem_video_active_; }
    bool can_show_projection() const {
        return active_source_ == core::Source::Projection && !oem_video_active_;
    }
    bool present(const core::VideoFrame& frame);

    core::Source active_source() const { return active_source_; }
    int32_t z_order() const { return z_order_; }
    uint64_t presented_frames() const { return presented_frames_; }

private:
    void update_z_order();

    core::Source active_source_;
    bool oem_video_active_;
    int32_t z_order_;
    uint64_t presented_frames_;
};

/// HU_NBT BMW Audiomanager / A2I output adapter stub (`input_multich_0`, gated on source `0xF3`).
class QnxIoAudioOut : public core::IAudioOut {
public:
    QnxIoAudioOut();
    void set_online_ent_active(bool active);
    bool online_ent_active() const { return source_f3_active_; }
    void route(core::Source source);
    bool play(const core::AudioPcm& pcm);

    core::Source active_source() const { return active_source_; }
    uint64_t played_packets() const { return played_packets_; }

private:
    core::Source active_source_;
    bool source_f3_active_;
    uint64_t played_packets_;
};

/// HU_NBT iDrive 4 MOST listener stub (`nbt_knob` style controller decoding + HMI coordination).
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
