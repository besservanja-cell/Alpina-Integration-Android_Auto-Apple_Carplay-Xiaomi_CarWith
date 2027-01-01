#include "alpina/qnx_hal.hpp"

#include <time.h>

namespace alpina {
namespace qnx_hal {

const char* const NBT_INPUT_FIFO_PATH = "/fs/ram3/nbt-aa-native/input.fifo";
const char* const NBT_PDC_SIGNAL_PATH = "/fs/ram3/nbt-aa-pdc";
const char* const NBT_GEAR_SIGNAL_PATH = "/fs/ram3/nbt-aa-gear";
const char* const NBT_HIDDEN_SIGNAL_PATH = "/fs/ram3/nbt-aa-hidden";

QnxScreenDisplay::QnxScreenDisplay()
    : active_source_(core::Source::Oem),
      oem_video_active_(false),
      z_order_(NBT_ZORDER_BEHIND_POPUP),
      presented_frames_(0) {}

void QnxScreenDisplay::update_z_order() {
    z_order_ = can_show_projection() ? NBT_ZORDER_PROJECTION : NBT_ZORDER_BEHIND_POPUP;
}

void QnxScreenDisplay::select(core::Source source) {
    active_source_ = source;
    update_z_order();
#ifdef __QNXNTO__
    // Bind HU_NBT window/Z-order control via /opt/sys/lib/libwal_nvidia.so:
    //   WalHmiInterface::setWindowPositionAndSize(...)
    //   WalHmiInterface::setZOrder(NBT_WINDOW_VIDEO or NBT_WINDOW_EARLYVIDEO, z_order_)
    //   WalHmiInterface::setVisible(can_show_projection())
    // Note: keep projection hidden until wal::WalListener confirms BMW camera video ended
    // to prevent headunit resets observed during unsafe stream transitions.
#endif
}

void QnxScreenDisplay::set_oem_video_active(bool active) {
    oem_video_active_ = active;
    update_z_order();
#ifdef __QNXNTO__
    // Triggered by wal::WalListener observing BMW camera / EARLYVIDEO stream lifecycle.
#endif
}

bool QnxScreenDisplay::present(const core::VideoFrame& frame) {
    (void)frame;
    if (!can_show_projection()) {
        return true;
    }
    ++presented_frames_;
#ifdef __QNXNTO__
    // Bind HU_NBT video interface via /lib/libnmsdk.so and /lib/libKD.so:
    //   CNvVideoBase / INvVideo: VideoOpen -> VideoConfigure -> VideoDecode (method 6, H.264) / VideoFrame -> VideoRenderFrame
#endif
    return true;
}

QnxIoAudioOut::QnxIoAudioOut()
    : active_source_(core::Source::Oem),
      source_f3_active_(false),
      played_packets_(0) {}

void QnxIoAudioOut::set_online_ent_active(bool active) {
    source_f3_active_ = active;
}

void QnxIoAudioOut::route(core::Source source) {
    active_source_ = source;
#ifdef __QNXNTO__
    // Bind BMW Audiomanager / A2I client (MOST ConnectionMaster 0x100E, FBlock 0x03).
    // `input_multich_0` (44.1 kHz, 16-bit, 8ch) is shared with Music Collection/CD/USB:
    // open it only when source 0xF3 (Online Entertainment) is active.
#endif
}

bool QnxIoAudioOut::play(const core::AudioPcm& pcm) {
    (void)pcm;
    if (active_source_ != core::Source::Projection || !source_f3_active_) {
        return true;
    }
    ++played_packets_;
#ifdef __QNXNTO__
    // Write interleaved LE i16 PCM into A2I `input_multich_0` (L/R channels 0/1 & 2/3, zero 4..7)
    // or use `input_stereo_3` (interrupting connection 0xB8) for TTS when another source owns focus.
#endif
    return true;
}

bool QnxIdriveInput::poll(core::InputEvent& out_event) {
    (void)out_event;
#ifdef __QNXNTO__
    // Monitor MOST rotary/controller traffic (`nbt_knob` pattern) and read IPC signals:
    //   - Input FIFO:  NBT_INPUT_FIFO_PATH  ("/fs/ram3/nbt-aa-native/input.fifo")
    //   - BackLong:    NBT_BACK_LONG_THRESHOLD_MS (700 ms)
    //   - PDC/Gear:    sensors.PDCStatus (1=on, 2=off), NBT_PDC_SIGNAL_PATH, NBT_GEAR_SIGNAL_PATH (2=reverse)
    //   - Visibility:  NBT_HIDDEN_SIGNAL_PATH
    // MENU hides projection and returns to iDrive (re-sending MENU after leaving TerminalUI if needed).
#endif
    return false;
}

uint64_t QnxMonotonicClock::monotonic_ms() const {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }
    return static_cast<uint64_t>(ts.tv_sec) * 1000ULL +
           static_cast<uint64_t>(ts.tv_nsec) / 1000000ULL;
}

} // namespace qnx_hal
} // namespace alpina
