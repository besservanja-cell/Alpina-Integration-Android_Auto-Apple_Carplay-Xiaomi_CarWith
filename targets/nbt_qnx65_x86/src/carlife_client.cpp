#include "alpina/carlife_client.hpp"
#include "probe_socket.hpp"
#include <time.h>

namespace alpina {
namespace carlife_client {
namespace {

typedef std::vector<uint8_t> Bytes;
typedef carwith::CarLifeMsgType Msg;
typedef carwith::WireError Error;

size_t marker(const Bytes& bytes, size_t at) {
    for (; bytes.size() - at >= 3; ++at)
        if (bytes[at] == 0 && bytes[at + 1] == 0 && bytes[at + 2] == 1) return at;
    return bytes.size();
}

// Only inspect Annex B record boundaries and NAL headers. No slice decoding.
// Match the Blood video lane: discard late records, account for parameter sets
// in the next access unit and wait for an IDR after a new foreground grant.
class VideoProbe {
public:
    VideoProbe() : have_time_(false), last_(0), prefix_(0) {}
    bool accept(const carwith::WireFrame& frame, bool& found) {
        found = false;
        if (frame.msg_type == Msg::VideoHeartbeat) return frame.payload.empty();
        if (frame.msg_type != Msg::VideoData) return false;
        const uint32_t stamp = frame.timestamp_ms;
        if (have_time_ && static_cast<uint32_t>(stamp - last_) >= 0x80000000UL) return true;
        have_time_ = true;
        last_ = stamp;
        const Bytes& bytes = frame.payload;
        size_t pos = marker(bytes, 0);
        if (pos == bytes.size() || pos > 1 || (pos == 1 && bytes[0] != 0)) return false;
        bool picture = false, idr = false;
        size_t count = 0;
        while (pos < bytes.size()) {
            const size_t start = pos + 3;
            if (start >= bytes.size() || ++count > 1024) return false;
            pos = marker(bytes, start);
            size_t end = pos;
            if (pos < bytes.size() && end > start && bytes[end - 1] == 0) --end;
            if (end - start < 2) return false;
            const uint8_t kind = bytes[start] & 31;
            if ((bytes[start] & 128) || !kind || kind > 12 || (kind == 9 && picture)) return false;
            if (kind <= 5) picture = true;
            if (kind == 5) idr = true;
        }
        if (!picture) {
            if (bytes.size() > 65536 - prefix_) return false;
            prefix_ += bytes.size();
        }
        if (idr && bytes.size() > carwith::MAX_MEDIA_PAYLOAD - prefix_) return false;
        found = idr;
        return true;
    }
private:
    bool have_time_;
    uint32_t last_;
    size_t prefix_;
};

class Probe {
public:
    Probe(const CarLifeProbeConfig& cfg, CarLifeProbeReport& report, std::string& error)
        : cfg_(cfg), report_(report), error_(error), commands_(carwith::CarLifeChannel::Cmd),
          media_(carwith::CarLifeChannel::Video), features_(false), next_heartbeat_(0) {}

    bool run() {
        if (!cfg_.cmd_port || !cfg_.video_port || cfg_.cmd_port == cfg_.video_port ||
            !cfg_.timeout_ms || cfg_.timeout_ms > MAX_PROBE_TIMEOUT_MS || !cfg_.prefer_exact_resolution ||
            cfg_.width != carwith::NBT_WIDTH || cfg_.height != carwith::NBT_HEIGHT ||
            (cfg_.fps != 30 && cfg_.fps != carwith::NBT_FPS))
            return reject("invalid CarLife probe configuration");
        if (!limit_.start(cfg_.timeout_ms, error_)) return false;
        if (!cmd_.connect_to(cfg_.host, cfg_.cmd_port, limit_, error_)) {
            error_ = "command channel: " + error_;
            return false;
        }
        if (!video_.connect_to(cfg_.host, cfg_.video_port, limit_, error_)) {
            error_ = "video channel: " + error_;
            return false;
        }
        report_.connected = true;
        Bytes version;
        carlife_pb::pb_encode_protocol_version(carlife_pb::ProtocolVersion(4, 1), version);
        if (!send_command(Msg::ProtocolVersion, version)) return false;
        next_heartbeat_ = limit_.expires;
        while (!report_.video_frames_received) {
            bool command_ready = false, video_ready = false;
            if (!io::wait_readable(cmd_, video_, limit_, next_heartbeat_, command_ready, video_ready, error_))
                return false;
            if (command_ready && !receive(cmd_, commands_, true)) return false;
            if (video_ready && !receive(video_, media_, false)) return false;
            uint64_t now = 0;
            if (!limit_.remaining(now, error_)) return false;
            if (!report_.video_frames_received && now >= next_heartbeat_) {
                Bytes bytes;
                // CarWith HU heartbeat timestamps are seconds, unlike media PTS.
                const time_t seconds = time(NULL);
                if (seconds == static_cast<time_t>(-1)) return reject("heartbeat clock failed");
                if (carwith::encode_media(Msg::VideoHeartbeat, static_cast<uint32_t>(seconds),
                                          Bytes(), bytes) != Error::None) return reject("invalid heartbeat");
                if (!video_.send_all(bytes, limit_, error_)) return false;
                schedule_heartbeat(now);
            }
        }
        report_.status_note = "CarLife version, display and Annex B IDR header verified (no decode)";
        return true;
    }

private:
    const CarLifeProbeConfig& cfg_;
    CarLifeProbeReport& report_;
    std::string& error_;
    io::Deadline limit_;
    io::Socket cmd_, video_;
    carwith::ChannelDecoder commands_, media_;
    VideoProbe video_probe_;
    bool features_;
    uint64_t next_heartbeat_;

    void schedule_heartbeat(uint64_t now) {
        next_heartbeat_ = limit_.expires - now > 1000 ? now + 1000 : limit_.expires;
    }

    bool reject(const char* reason) {
        error_ = reason;
        return false;
    }

    bool send_command(Msg::Value type, const Bytes& payload) {
        Bytes frame;
        if (carwith::encode_ctrl(type, payload, frame) != Error::None) return reject("command encoding failed");
        return cmd_.send_all(frame, limit_, error_);
    }

    bool negotiate_features(const Bytes& body) {
        std::vector<carlife_pb::FeatureInt> features;
        if (!body.empty()) {
            if (carlife_pb::pb_decode_feature_map(body, features) != Error::None)
                return reject("invalid feature request");
            for (size_t i = 0; i < features.size(); ++i) {
                if (features[i].key == "CONTENT_ENCRYPTION" && features[i].value != 0)
                    return reject("phone requires protected media; stopping before encryption");
            }
            features.clear();
        }
        features.push_back(carlife_pb::FeatureInt("DISABLE_RESOLUTION_OPTION", 1));
        Bytes response;
        if (carlife_pb::pb_encode_feature_map(features, response) != Error::None)
            return reject("feature encoding failed");
        if (!send_command(Msg::FeatureConfigResponse, response)) return false;
        features_ = true;
        return true;
    }

    bool command(const carwith::WireFrame& frame) {
        const Msg::Value type = frame.msg_type;
        const Bytes& body = frame.payload;
        if (type == Msg::AuthResponse || type == Msg::AuthResult || type == Msg::KeyRequest ||
            type == Msg::EncryptionSetup || type == Msg::EncryptionReady)
            return reject("phone requires authentication or encryption; unsupported, stopping");
        if (type == Msg::MdBackground || type == Msg::ReturnToCar)
            return reject("phone returned to OEM; probe stopped");
        if (type == Msg::MdForeground) return true; // never grants local foreground
        Bytes payload;
        if (!report_.version_matched) {
            if (type != Msg::ProtocolVersionMatch ||
                carlife_pb::pb_version_matched(body, report_.version_matched) != Error::None)
                return reject("invalid protocol match");
            if (!report_.version_matched) return reject("phone rejected protocol version");
            carlife_pb::pb_host_statistics(payload);
            if (!send_command(Msg::HuStatistics, payload)) return false;
            uint64_t now = 0;
            if (!limit_.remaining(now, error_)) return false;
            schedule_heartbeat(now);
            return true;
        }
        if (!report_.md_info_received || !features_) {
            if (type == Msg::MdInfo && !report_.md_info_received) {
                if (carlife_pb::pb_decode_device_info(body, report_.device_info) != Error::None)
                    return reject("invalid phone device info");
                carlife_pb::pb_encode_device_info(carlife_pb::DeviceInfo("HU_NBT", "AlpinaB3", "CarWith"), payload);
                if (!send_command(Msg::HuInfo, payload)) return false;
                report_.md_info_received = true;
            } else if (type == Msg::FeatureConfigRequest && !features_) {
                if (!negotiate_features(body)) return false;
            } else return reject("unexpected or duplicate handshake command");
            if (!features_ || !report_.md_info_received) return true;
            carlife_pb::pb_encode_video_format(carlife_pb::VideoFormat(cfg_.width, cfg_.height, cfg_.fps), payload);
            return send_command(Msg::VideoEncoderInit, payload);
        }
        if (type != Msg::VideoEncoderInitDone || report_.video_init_done)
            return reject("unexpected command during video negotiation");
        carlife_pb::VideoFormat fmt;
        if (carlife_pb::pb_decode_video_format(body, fmt) != Error::None ||
            fmt.width != cfg_.width || fmt.height != cfg_.height || (fmt.fps != 30 && fmt.fps != cfg_.fps))
            return reject("unsupported video format for NBT");
        if (!send_command(Msg::VideoEncoderStart, Bytes())) return false;
        report_.negotiated_video = fmt;
        report_.video_init_done = true;
        return true;
    }

    bool receive(io::Socket& socket, carwith::ChannelDecoder& decoder, bool control) {
        uint8_t data[8192];
        size_t count = 0;
        bool retry = false;
        if (!socket.receive(data, sizeof(data), count, retry, error_)) return false;
        if (retry) return true;
        if (!count) {
            if (decoder.buffered_len()) return reject(control ? "truncated command at EOF" : "truncated video at EOF");
            if (!control || !report_.video_init_done) return reject("unexpected EOF before handshake and video");
            // The independent video socket may still contain a multi-read IDR.
            socket.close_now();
            return true;
        }
        if (!control && !report_.video_init_done) return reject("video before encoder acknowledgement");
        if (decoder.push(data, count) != Error::None) return reject("CarLife receive buffer exceeded");
        for (;;) {
            bool has_frame = false;
            carwith::WireFrame frame;
            if (decoder.next_frame(has_frame, frame) != Error::None)
                return reject(control ? "invalid command frame" : "invalid video frame");
            if (!has_frame) return true;
            if (control) {
                if (!command(frame)) return false;
            } else {
                bool found = false;
                if (!video_probe_.accept(frame, found)) return reject("invalid Annex B video or heartbeat");
                if (found) {
                    ++report_.video_frames_received;
                    return true;
                }
            }
        }
    }
};

} // namespace

bool run_carlife_probe(const CarLifeProbeConfig& cfg, CarLifeProbeReport& report, std::string& error) {
    report = CarLifeProbeReport();
    error.clear();
    Probe probe(cfg, report, error);
    return probe.run();
}

} // namespace carlife_client
} // namespace alpina
