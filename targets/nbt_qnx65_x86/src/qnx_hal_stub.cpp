#include "alpina/qnx_hal.hpp"
#include "alpina/carwith.hpp"

#include <time.h>

namespace alpina {
namespace qnx_hal {

const char* const NBT_INPUT_FIFO_PATH = "/fs/ram3/nbt-aa-native/input.fifo";
const char* const NBT_PDC_SIGNAL_PATH = "/fs/ram3/nbt-aa-pdc";
const char* const NBT_GEAR_SIGNAL_PATH = "/fs/ram3/nbt-aa-gear";
const char* const NBT_HIDDEN_SIGNAL_PATH = "/fs/ram3/nbt-aa-hidden";

QnxScreenDisplay::QnxScreenDisplay()
    : active_source_(core::Source::Oem),
      camera_known_(false),
      oem_video_active_(false),
      z_order_(NBT_ZORDER_BEHIND_POPUP),
      presented_frames_(0) {}

void QnxScreenDisplay::update_z_order() {
    z_order_ = can_show_projection() ? NBT_ZORDER_PROJECTION : NBT_ZORDER_BEHIND_POPUP;
}

void QnxScreenDisplay::select(core::Source::Value source) {
    active_source_ = camera_known_ && !oem_video_active_ ? source : core::Source::Oem;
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
    camera_known_ = true;
    oem_video_active_ = active;
    // A clear edge alone must never re-grant a previous projection request.
    if (active) select(core::Source::Oem);
}

void QnxScreenDisplay::invalidate_oem_video() {
    camera_known_ = false;
    select(core::Source::Oem);
}

bool QnxScreenDisplay::present(const core::VideoFrame& frame) {
    if (!can_show_projection()) {
        return true;
    }
    if (frame.width != carwith::NBT_WIDTH || frame.height != carwith::NBT_HEIGHT ||
        frame.data.empty() || frame.data.size() > carwith::MAX_MEDIA_PAYLOAD) return false;
    ++presented_frames_;
#ifdef __QNXNTO__
    // Bind HU_NBT video interface via /lib/libnmsdk.so and /lib/libKD.so (main thread inside NvKdLaunch):
    //   CNvVideoBase / INvVideo: VideoOpen -> VideoConfigure -> VideoDecode (method 6, H.264) / VideoFrame -> VideoRenderFrame
#endif
    return true;
}

QnxIoAudioOut::QnxIoAudioOut(QnxScreenDisplay& display)
    : active_source_(core::Source::Oem),
      display_(display),
      source_f3_active_(false),
      played_packets_(0) {}

void QnxIoAudioOut::set_a2i_source(uint8_t source) {
    source_f3_active_ = source == NBT_AUDIO_SOURCE_ONLINE_ENT;
}

void QnxIoAudioOut::route(core::Source::Value source) {
    active_source_ = source;
#ifdef __QNXNTO__
    // Bind BMW Audiomanager / A2I client (MOST ConnectionMaster 0x100E, FBlock 0x03).
    // `input_multich_0` (44.1 kHz, 16-bit, 8ch) is shared with Music Collection/CD/USB:
    // open it only when source 0xF3 (Online Entertainment) is active.
#endif
}

bool QnxIoAudioOut::play(const core::AudioPcm& pcm) {
    if (active_source_ != core::Source::Projection || !source_f3_active_ || !display_.can_show_projection()) {
        return true;
    }
    if (pcm.sample_rate_hz != NBT_AUDIO_SAMPLE_RATE_HZ || pcm.channels != 2 ||
        pcm.samples.empty() || pcm.samples.size() % pcm.channels != 0) return false;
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
#endif
    return false;
}

uint64_t QnxMonotonicClock::monotonic_ms() const {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }
    return static_cast<uint64_t>(ts.tv_sec) * static_cast<uint64_t>(1000) +
           static_cast<uint64_t>(ts.tv_nsec) / static_cast<uint64_t>(1000000);
}

} // namespace qnx_hal
} // namespace alpina
