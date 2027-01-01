#ifndef ALPINA_CARLIFE_CLIENT_HPP
#define ALPINA_CARLIFE_CLIENT_HPP

#include <stdint.h>
#include <string>
#include "alpina/carlife_pb.hpp"
#include "alpina/carwith.hpp"

namespace alpina {
namespace carlife_client {

const uint32_t MAX_PROBE_TIMEOUT_MS = 120000;

// Two sockets only. This probe does not open an audio, mic or input channel.
struct CarLifeProbeConfig {
    std::string host;
    uint16_t cmd_port;
    uint16_t video_port;
    uint32_t timeout_ms;
    uint16_t width;
    uint16_t height;
    uint8_t fps;
    bool prefer_exact_resolution;

    CarLifeProbeConfig()
        : host("127.0.0.1"),
          cmd_port(carwith::CARLIFE_PORT_CMD),
          video_port(carwith::CARLIFE_PORT_VIDEO),
          timeout_ms(5000),
          width(carwith::NBT_WIDTH),
          height(carwith::NBT_HEIGHT),
          fps(carwith::NBT_FPS),
          prefer_exact_resolution(true) {}
};

struct CarLifeProbeReport {
    bool connected;
    bool version_matched;
    bool md_info_received;
    bool video_init_done;
    uint32_t video_frames_received;
    carlife_pb::DeviceInfo device_info;
    carlife_pb::VideoFormat negotiated_video;
    std::string status_note;

    CarLifeProbeReport()
        : connected(false),
          version_matched(false),
          md_info_received(false),
          video_init_done(false),
          video_frames_received(0) {}
};

/// Diagnostic handshake and first IDR header only. QNX/phone integration requires hardware validation.
/// Note: intentionally performs protocol framing/negotiation without bypassing phone encryption/auth.
bool run_carlife_probe(const CarLifeProbeConfig& cfg, CarLifeProbeReport& out_report, std::string& out_error);

} // namespace carlife_client
} // namespace alpina

#endif // ALPINA_CARLIFE_CLIENT_HPP
