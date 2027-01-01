#ifndef ALPINA_CARLIFE_PB_HPP
#define ALPINA_CARLIFE_PB_HPP

#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>
#include "alpina/carwith.hpp"

namespace alpina {
namespace carlife_pb {

const size_t MAX_FEATURE_ENTRIES = 64;

struct ProtocolVersion {
    uint16_t major;
    uint16_t minor;

    ProtocolVersion() : major(0), minor(0) {}
    ProtocolVersion(uint16_t maj, uint16_t min) : major(maj), minor(min) {}
};

struct VideoFormat {
    uint16_t width;
    uint16_t height;
    uint8_t fps;

    VideoFormat() : width(0), height(0), fps(0) {}
    VideoFormat(uint16_t w, uint16_t h, uint8_t f) : width(w), height(h), fps(f) {}
};

struct DeviceInfo {
    std::string brand;
    std::string model;
    std::string sdk;

    DeviceInfo() {}
    DeviceInfo(const std::string& b, const std::string& m, const std::string& s)
        : brand(b), model(m), sdk(s) {}
};

struct FeatureInt {
    std::string key;
    uint32_t value;

    FeatureInt() : value(0) {}
    FeatureInt(const std::string& k, uint32_t v) : key(k), value(v) {}
};

void pb_encode_varint(std::vector<uint8_t>& out, uint64_t value);
carwith::WireError::Value pb_decode_varint(const uint8_t* data, size_t len, size_t pos, uint64_t& out_val, size_t& out_next);

void pb_encode_protocol_version(const ProtocolVersion& v, std::vector<uint8_t>& out);
carwith::WireError::Value pb_decode_protocol_version(const std::vector<uint8_t>& data, ProtocolVersion& out);

carwith::WireError::Value pb_version_matched(const std::vector<uint8_t>& data, bool& matched);
void pb_host_statistics(std::vector<uint8_t>& out);
carwith::WireError::Value pb_decode_audio_format(const std::vector<uint8_t>& data, uint32_t& rate, uint8_t& channels);

void pb_encode_video_format(const VideoFormat& cfg, std::vector<uint8_t>& out);
carwith::WireError::Value pb_decode_video_format(const std::vector<uint8_t>& data, VideoFormat& out);

void pb_encode_touch_point(const carwith::TouchPoint& pt, std::vector<uint8_t>& out);
carwith::WireError::Value pb_decode_touch_point(const std::vector<uint8_t>& data, carwith::TouchPoint& out);

void pb_encode_hard_key(uint32_t code, std::vector<uint8_t>& out);
carwith::WireError::Value pb_decode_hard_key(const std::vector<uint8_t>& data, uint32_t& out_code);

void pb_encode_device_info(const DeviceInfo& info, std::vector<uint8_t>& out);
carwith::WireError::Value pb_decode_device_info(const std::vector<uint8_t>& data, DeviceInfo& out);

carwith::WireError::Value pb_encode_feature_map(const std::vector<FeatureInt>& pairs, std::vector<uint8_t>& out);
carwith::WireError::Value pb_decode_feature_map(const std::vector<uint8_t>& data, std::vector<FeatureInt>& out);

} // namespace carlife_pb
} // namespace alpina

#endif // ALPINA_CARLIFE_PB_HPP
