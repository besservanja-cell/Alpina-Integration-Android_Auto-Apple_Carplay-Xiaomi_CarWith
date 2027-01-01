#include "alpina/qnx_hal.hpp"

#include <time.h>

namespace alpina {
namespace qnx_hal {

QnxScreenDisplay::QnxScreenDisplay()
    : active_source_(core::Source::Oem), presented_frames_(0) {}

void QnxScreenDisplay::select(core::Source source) {
    active_source_ = source;
#ifdef __QNXNTO__
    // Bind QNX 6.5 Screen / GF layer visibility switch on HU_NBT here.
#endif
}

bool QnxScreenDisplay::present(const core::VideoFrame& frame) {
    (void)frame;
    if (active_source_ != core::Source::Projection) {
        return true;
    }
    ++presented_frames_;
#ifdef __QNXNTO__
    // Submit H.264 access unit to HU_NBT hardware decoder / Screen buffer here.
#endif
    return true;
}

QnxIoAudioOut::QnxIoAudioOut()
    : active_source_(core::Source::Oem), played_packets_(0) {}

void QnxIoAudioOut::route(core::Source source) {
    active_source_ = source;
#ifdef __QNXNTO__
    // Switch io-audio routing/ducking focus on HU_NBT here.
#endif
}

bool QnxIoAudioOut::play(const core::AudioPcm& pcm) {
    (void)pcm;
    if (active_source_ != core::Source::Projection) {
        return true;
    }
    ++played_packets_;
#ifdef __QNXNTO__
    // Write interleaved LE i16 PCM frames via snd_pcm_plugin_write here.
#endif
    return true;
}

bool QnxIdriveInput::poll(core::InputEvent& out_event) {
    (void)out_event;
#ifdef __QNXNTO__
    // Poll BMW HU_NBT HMI / MOST / CAN controller queue with PDC/MENU priority.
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
