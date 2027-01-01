#include "alpina/carlife_client.hpp"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#include <cstring>
#include <vector>

namespace alpina {
namespace carlife_client {

namespace {

uint64_t monotonic_ms() {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }
    return static_cast<uint64_t>(ts.tv_sec) * static_cast<uint64_t>(1000) +
           static_cast<uint64_t>(ts.tv_nsec) / static_cast<uint64_t>(1000000);
}

void close_quiet(int& fd) {
    if (fd >= 0) {
        close(fd);
        fd = -1;
    }
}

bool send_all(int fd, const std::vector<uint8_t>& buf) {
    size_t sent = 0;
    while (sent < buf.size()) {
        ssize_t n = send(fd, &buf[sent], buf.size() - sent, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        if (n == 0) return false;
        sent += static_cast<size_t>(n);
    }
    return true;
}

bool send_ctrl_frame(int fd, carwith::CarLifeMsgType::Value msg_type, const std::vector<uint8_t>& payload) {
    std::vector<uint8_t> frame;
    if (carwith::encode_ctrl(msg_type, payload, frame) != carwith::WireError::None) {
        return false;
    }
    return send_all(fd, frame);
}

int connect_tcp_timed(const std::string& host, uint16_t port, uint32_t timeout_ms) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        return -1;
    }
    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1) {
        close_quiet(fd);
        return -1;
    }

    int flags = fcntl(fd, F_GETFL, 0);
    if (flags >= 0) {
        fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    }

    int rc = connect(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr));
    if (rc < 0 && errno != EINPROGRESS) {
        close_quiet(fd);
        return -1;
    }
    if (rc < 0) {
        fd_set wfds;
        FD_ZERO(&wfds);
        FD_SET(fd, &wfds);
        struct timeval tv;
        tv.tv_sec = static_cast<time_t>(timeout_ms / 1000);
        tv.tv_usec = static_cast<suseconds_t>((timeout_ms % 1000) * 1000);
        rc = select(fd + 1, NULL, &wfds, NULL, &tv);
        if (rc <= 0) {
            close_quiet(fd);
            return -1;
        }
        int so_err = 0;
        socklen_t len = sizeof(so_err);
        if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &so_err, &len) < 0 || so_err != 0) {
            close_quiet(fd);
            return -1;
        }
    }
    if (flags >= 0) {
        fcntl(fd, F_SETFL, flags);
    }
    return fd;
}

} // namespace

bool run_carlife_probe(const CarLifeProbeConfig& cfg, CarLifeProbeReport& out_report, std::string& out_error) {
    out_report = CarLifeProbeReport();

    int cmd_fd = connect_tcp_timed(cfg.host, cfg.cmd_port, cfg.timeout_ms);
    if (cmd_fd < 0) {
        out_error = "failed to connect CarLife command port";
        return false;
    }
    int vid_fd = connect_tcp_timed(cfg.host, cfg.video_port, cfg.timeout_ms);
    if (vid_fd < 0) {
        close_quiet(cmd_fd);
        out_error = "failed to connect CarLife video port";
        return false;
    }
    out_report.connected = true;

    std::vector<uint8_t> ver_pb;
    carlife_pb::pb_encode_protocol_version(carlife_pb::ProtocolVersion(4, 1), ver_pb);
    if (!send_ctrl_frame(cmd_fd, carwith::CarLifeMsgType::ProtocolVersion, ver_pb)) {
        close_quiet(cmd_fd);
        close_quiet(vid_fd);
        out_error = "failed to send HU_PROTOCOL_VERSION";
        return false;
    }

    carwith::ChannelDecoder cmd_dec(carwith::CarLifeChannel::Cmd);
    carwith::ChannelDecoder vid_dec(carwith::CarLifeChannel::Video);
    uint64_t deadline = monotonic_ms() + static_cast<uint64_t>(cfg.timeout_ms);
    bool feature_sent = false;
    bool video_init_sent = false;
    uint8_t rx_buf[8192];

    while (monotonic_ms() < deadline && out_report.video_frames_received == 0) {
        uint64_t now = monotonic_ms();
        uint64_t rem = (deadline > now) ? (deadline - now) : 0;
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(cmd_fd, &rfds);
        FD_SET(vid_fd, &rfds);
        int max_fd = (cmd_fd > vid_fd) ? cmd_fd : vid_fd;
        struct timeval tv;
        tv.tv_sec = static_cast<time_t>(rem / 1000);
        tv.tv_usec = static_cast<suseconds_t>((rem % 1000) * 1000);
        int ready = select(max_fd + 1, &rfds, NULL, NULL, &tv);
        if (ready < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (ready == 0) {
            break;
        }

        bool peer_closed = false;

        if (FD_ISSET(cmd_fd, &rfds)) {
            ssize_t n = recv(cmd_fd, rx_buf, sizeof(rx_buf), 0);
            if (n <= 0) {
                peer_closed = true;
            } else {
                if (cmd_dec.push(rx_buf, static_cast<size_t>(n)) != carwith::WireError::None) {
                    out_error = "command channel buffer limit exceeded";
                    close_quiet(cmd_fd);
                    close_quiet(vid_fd);
                    return false;
                }
                while (true) {
                    bool has = false;
                    carwith::WireFrame fr;
                    if (cmd_dec.next_frame(has, fr) != carwith::WireError::None) {
                        out_error = "malformed CarLife command frame";
                        close_quiet(cmd_fd);
                        close_quiet(vid_fd);
                        return false;
                    }
                    if (!has) break;
                    if (fr.msg_type == carwith::CarLifeMsgType::ProtocolVersionMatch) {
                        out_report.version_matched = true;
                    } else if (fr.msg_type == carwith::CarLifeMsgType::MdInfo) {
                        carlife_pb::DeviceInfo info;
                        if (carlife_pb::pb_decode_device_info(fr.payload, info) == carwith::WireError::None) {
                            out_report.device_info = info;
                            out_report.md_info_received = true;
                        }
                        std::vector<uint8_t> hu_pb;
                        carlife_pb::pb_encode_device_info(carlife_pb::DeviceInfo("HU_NBT", "AlpinaB3", "CarWith"), hu_pb);
                        send_ctrl_frame(cmd_fd, carwith::CarLifeMsgType::HuInfo, hu_pb);
                    } else if (fr.msg_type == carwith::CarLifeMsgType::FeatureConfigRequest && !feature_sent) {
                        feature_sent = true;
                        std::vector<carlife_pb::FeatureInt> features;
                        if (cfg.prefer_exact_resolution) {
                            features.push_back(carlife_pb::FeatureInt("DISABLE_RESOLUTION_OPTION", 1));
                        }
                        std::vector<uint8_t> feat_pb;
                        if (carlife_pb::pb_encode_feature_map(features, feat_pb) == carwith::WireError::None) {
                            send_ctrl_frame(cmd_fd, carwith::CarLifeMsgType::FeatureConfigResponse, feat_pb);
                        }
                        if (!video_init_sent) {
                            video_init_sent = true;
                            std::vector<uint8_t> vid_pb;
                            carlife_pb::pb_encode_video_format(carlife_pb::VideoFormat(cfg.width, cfg.height, cfg.fps), vid_pb);
                            send_ctrl_frame(cmd_fd, carwith::CarLifeMsgType::VideoEncoderInit, vid_pb);
                        }
                    } else if (fr.msg_type == carwith::CarLifeMsgType::VideoEncoderInitDone) {
                        carlife_pb::VideoFormat vf;
                        if (carlife_pb::pb_decode_video_format(fr.payload, vf) == carwith::WireError::None) {
                            out_report.negotiated_video = vf;
                            out_report.video_init_done = true;
                            std::vector<uint8_t> empty;
                            send_ctrl_frame(cmd_fd, carwith::CarLifeMsgType::VideoEncoderStart, empty);
                        }
                    }
                }
            }
        }

        if (FD_ISSET(vid_fd, &rfds)) {
            ssize_t n = recv(vid_fd, rx_buf, sizeof(rx_buf), 0);
            if (n <= 0) {
                peer_closed = true;
            } else {
                if (vid_dec.push(rx_buf, static_cast<size_t>(n)) != carwith::WireError::None) {
                    out_error = "video channel buffer limit exceeded";
                    close_quiet(cmd_fd);
                    close_quiet(vid_fd);
                    return false;
                }
                while (true) {
                    bool has = false;
                    carwith::WireFrame fr;
                    if (vid_dec.next_frame(has, fr) != carwith::WireError::None) {
                        out_error = "malformed CarLife video frame";
                        close_quiet(cmd_fd);
                        close_quiet(vid_fd);
                        return false;
                    }
                    if (!has) break;
                    if (fr.msg_type == carwith::CarLifeMsgType::VideoData) {
                        ++out_report.video_frames_received;
                    } else if (fr.msg_type == carwith::CarLifeMsgType::VideoHeartbeat) {
                        std::vector<uint8_t> hb;
                        std::vector<uint8_t> empty;
                        if (carwith::encode_media(carwith::CarLifeMsgType::VideoHeartbeat, static_cast<uint32_t>(monotonic_ms() / 1000), empty, hb) == carwith::WireError::None) {
                            send_all(vid_fd, hb);
                        }
                    }
                }
            }
        }

        if (peer_closed) {
            break;
        }
    }

    close_quiet(cmd_fd);
    close_quiet(vid_fd);

    if (out_report.video_frames_received > 0) {
        out_report.status_note = "CarLife 4.0 handshake and video frame received";
        return true;
    }
    if (out_report.version_matched) {
        out_report.status_note = "CarLife 4.0 version matched; waiting for phone auth/encryption or video stream";
        return true;
    }
    out_error = "connected, but no CarLife 4.0 handshake reply received before timeout";
    return false;
}

} // namespace carlife_client
} // namespace alpina
