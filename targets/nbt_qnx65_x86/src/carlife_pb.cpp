#include "alpina/carlife_pb.hpp"

namespace alpina {
namespace carlife_pb {

namespace {

void pb_write_int(std::vector<uint8_t>& out, uint32_t field_num, uint64_t value) {
    pb_encode_varint(out, static_cast<uint64_t>(field_num) << 3);
    pb_encode_varint(out, value);
}

void pb_write_bytes(std::vector<uint8_t>& out, uint32_t field_num, const uint8_t* data, size_t len) {
    pb_encode_varint(out, (static_cast<uint64_t>(field_num) << 3) | 2);
    pb_encode_varint(out, static_cast<uint64_t>(len));
    if (len > 0) {
        out.insert(out.end(), data, data + len);
    }
}

void pb_write_str(std::vector<uint8_t>& out, uint32_t field_num, const std::string& s) {
    const uint8_t* ptr = s.empty() ? NULL : reinterpret_cast<const uint8_t*>(s.data());
    pb_write_bytes(out, field_num, ptr, s.size());
}

carwith::WireError::Value pb_skip_field(const uint8_t* data, size_t len, size_t pos, uint64_t wire_type, size_t& out_next) {
    if (wire_type == 0) {
        uint64_t ignored = 0;
        return pb_decode_varint(data, len, pos, ignored, out_next);
    }
    if (wire_type == 1) {
        if (pos > len || len - pos < 8) {
            return carwith::WireError::TruncatedFrame;
        }
        out_next = pos + 8;
        return carwith::WireError::None;
    }
    if (wire_type == 2) {
        uint64_t flen = 0;
        size_t after_len = 0;
        carwith::WireError::Value err = pb_decode_varint(data, len, pos, flen, after_len);
        if (err != carwith::WireError::None) {
            return err;
        }
        if (after_len > len || flen > static_cast<uint64_t>(len - after_len)) {
            return carwith::WireError::TruncatedFrame;
        }
        out_next = after_len + static_cast<size_t>(flen);
        return carwith::WireError::None;
    }
    if (wire_type == 5) {
        if (pos > len || len - pos < 4) {
            return carwith::WireError::TruncatedFrame;
        }
        out_next = pos + 4;
        return carwith::WireError::None;
    }
    return carwith::WireError::InvalidHeader;
}

carwith::WireError::Value pb_read_bytes(const uint8_t* data, size_t len, size_t pos, const uint8_t*& out_ptr, size_t& out_len, size_t& out_next) {
    uint64_t flen = 0;
    size_t after_len = 0;
    carwith::WireError::Value err = pb_decode_varint(data, len, pos, flen, after_len);
    if (err != carwith::WireError::None) {
        return err;
    }
    if (after_len > len || flen > static_cast<uint64_t>(len - after_len)) {
        return carwith::WireError::TruncatedFrame;
    }
    out_ptr = data + after_len;
    out_len = static_cast<size_t>(flen);
    out_next = after_len + out_len;
    return carwith::WireError::None;
}

carwith::WireError::Value pb_decode_feature_entry(const uint8_t* entry, size_t len, FeatureInt& out_entry) {
    size_t pos = 0;
    bool has_key = false;
    bool has_val = false;
    while (pos < len) {
        uint64_t tag = 0;
        size_t after_tag = 0;
        carwith::WireError::Value err = pb_decode_varint(entry, len, pos, tag, after_tag);
        if (err != carwith::WireError::None) return err;
        uint64_t field = tag >> 3;
        uint64_t wire = tag & 7;
        if (field == 1 && wire == 2) {
            const uint8_t* ptr = NULL;
            size_t slen = 0;
            err = pb_read_bytes(entry, len, after_tag, ptr, slen, pos);
            if (err != carwith::WireError::None) return err;
            out_entry.key.assign(reinterpret_cast<const char*>(ptr), slen);
            has_key = true;
        } else if (field == 2 && wire == 0) {
            uint64_t val = 0;
            err = pb_decode_varint(entry, len, after_tag, val, pos);
            if (err != carwith::WireError::None) return err;
            if (val > static_cast<uint64_t>(0xFFFFFFFFUL)) return carwith::WireError::InvalidHeader;
            out_entry.value = static_cast<uint32_t>(val);
            has_val = true;
        } else {
            err = pb_skip_field(entry, len, after_tag, wire, pos);
            if (err != carwith::WireError::None) return err;
        }
    }
    if (!has_key || !has_val) return carwith::WireError::TruncatedFrame;
    return carwith::WireError::None;
}

} // namespace

void pb_encode_varint(std::vector<uint8_t>& out, uint64_t value) {
    while (value > 0x7F) {
        out.push_back(static_cast<uint8_t>((value & 0x7F) | 0x80));
        value >>= 7;
    }
    out.push_back(static_cast<uint8_t>(value));
}

carwith::WireError::Value pb_decode_varint(const uint8_t* data, size_t len, size_t pos, uint64_t& out_val, size_t& out_next) {
    uint64_t result = 0;
    unsigned int shift = 0;
    size_t idx = pos;
    for (unsigned int step = 0; step < 10; ++step) {
        if (idx >= len) {
            return carwith::WireError::TruncatedFrame;
        }
        uint64_t b = static_cast<uint64_t>(data[idx]);
        ++idx;
        if (step == 9 && (b & 0x7E) != 0) {
            return carwith::WireError::InvalidHeader;
        }
        result |= (b & 0x7F) << shift;
        if ((b & 0x80) == 0) {
            out_val = result;
            out_next = idx;
            return carwith::WireError::None;
        }
        shift += 7;
    }
    return carwith::WireError::InvalidHeader;
}

void pb_encode_protocol_version(const ProtocolVersion& v, std::vector<uint8_t>& out) {
    out.clear();
    pb_write_int(out, 1, static_cast<uint64_t>(v.major));
    pb_write_int(out, 2, static_cast<uint64_t>(v.minor));
}

carwith::WireError::Value pb_decode_protocol_version(const std::vector<uint8_t>& data, ProtocolVersion& out) {
    const uint8_t* base = data.empty() ? NULL : &data[0];
    size_t pos = 0;
    bool has_major = false;
    bool has_minor = false;
    while (pos < data.size()) {
        uint64_t tag = 0;
        size_t after_tag = 0;
        carwith::WireError::Value err = pb_decode_varint(base, data.size(), pos, tag, after_tag);
        if (err != carwith::WireError::None) return err;
        uint64_t field = tag >> 3;
        uint64_t wire = tag & 7;
        if (wire == 0 && (field == 1 || field == 2)) {
            uint64_t val = 0;
            err = pb_decode_varint(base, data.size(), after_tag, val, pos);
            if (err != carwith::WireError::None) return err;
            if (val > 65535) return carwith::WireError::InvalidHeader;
            if (field == 1) {
                out.major = static_cast<uint16_t>(val);
                has_major = true;
            } else {
                out.minor = static_cast<uint16_t>(val);
                has_minor = true;
            }
        } else {
            err = pb_skip_field(base, data.size(), after_tag, wire, pos);
            if (err != carwith::WireError::None) return err;
        }
    }
    if (!has_major || !has_minor) return carwith::WireError::TruncatedFrame;
    return carwith::WireError::None;
}

void pb_encode_video_format(const VideoFormat& cfg, std::vector<uint8_t>& out) {
    out.clear();
    pb_write_int(out, 1, static_cast<uint64_t>(cfg.width));
    pb_write_int(out, 2, static_cast<uint64_t>(cfg.height));
    pb_write_int(out, 3, static_cast<uint64_t>(cfg.fps));
}

carwith::WireError::Value pb_decode_video_format(const std::vector<uint8_t>& data, VideoFormat& out) {
    const uint8_t* base = data.empty() ? NULL : &data[0];
    size_t pos = 0;
    bool has_w = false;
    bool has_h = false;
    bool has_f = false;
    uint64_t width = 0;
    uint64_t height = 0;
    uint64_t fps = 0;
    while (pos < data.size()) {
        uint64_t tag = 0;
        size_t after_tag = 0;
        carwith::WireError::Value err = pb_decode_varint(base, data.size(), pos, tag, after_tag);
        if (err != carwith::WireError::None) return err;
        uint64_t field = tag >> 3;
        uint64_t wire = tag & 7;
        if (wire == 0 && (field == 1 || field == 2 || field == 3)) {
            uint64_t val = 0;
            err = pb_decode_varint(base, data.size(), after_tag, val, pos);
            if (err != carwith::WireError::None) return err;
            if (field == 1) { width = val; has_w = true; }
            else if (field == 2) { height = val; has_h = true; }
            else { fps = val; has_f = true; }
        } else {
            err = pb_skip_field(base, data.size(), after_tag, wire, pos);
            if (err != carwith::WireError::None) return err;
        }
    }
    if (!has_w || !has_h || !has_f) return carwith::WireError::TruncatedFrame;
    if (width == 0 || width > 8192 || height == 0 || height > 8192 || fps == 0 || fps > 240) {
        return carwith::WireError::InvalidHeader;
    }
    out.width = static_cast<uint16_t>(width);
    out.height = static_cast<uint16_t>(height);
    out.fps = static_cast<uint8_t>(fps);
    return carwith::WireError::None;
}

void pb_encode_touch_point(const carwith::TouchPoint& pt, std::vector<uint8_t>& out) {
    out.clear();
    pb_write_int(out, 1, static_cast<uint64_t>(pt.x));
    pb_write_int(out, 2, static_cast<uint64_t>(pt.y));
}

carwith::WireError::Value pb_decode_touch_point(const std::vector<uint8_t>& data, carwith::TouchPoint& out) {
    const uint8_t* base = data.empty() ? NULL : &data[0];
    size_t pos = 0;
    bool has_x = false;
    bool has_y = false;
    while (pos < data.size()) {
        uint64_t tag = 0;
        size_t after_tag = 0;
        carwith::WireError::Value err = pb_decode_varint(base, data.size(), pos, tag, after_tag);
        if (err != carwith::WireError::None) return err;
        uint64_t field = tag >> 3;
        uint64_t wire = tag & 7;
        if (wire == 0 && (field == 1 || field == 2)) {
            uint64_t val = 0;
            err = pb_decode_varint(base, data.size(), after_tag, val, pos);
            if (err != carwith::WireError::None) return err;
            if (val > 65535) return carwith::WireError::InvalidHeader;
            if (field == 1) { out.x = static_cast<uint16_t>(val); has_x = true; }
            else { out.y = static_cast<uint16_t>(val); has_y = true; }
        } else {
            err = pb_skip_field(base, data.size(), after_tag, wire, pos);
            if (err != carwith::WireError::None) return err;
        }
    }
    if (!has_x || !has_y) return carwith::WireError::TruncatedFrame;
    return carwith::WireError::None;
}

void pb_encode_hard_key(uint32_t code, std::vector<uint8_t>& out) {
    out.clear();
    pb_write_int(out, 1, static_cast<uint64_t>(code));
}

carwith::WireError::Value pb_decode_hard_key(const std::vector<uint8_t>& data, uint32_t& out_code) {
    const uint8_t* base = data.empty() ? NULL : &data[0];
    size_t pos = 0;
    while (pos < data.size()) {
        uint64_t tag = 0;
        size_t after_tag = 0;
        carwith::WireError::Value err = pb_decode_varint(base, data.size(), pos, tag, after_tag);
        if (err != carwith::WireError::None) return err;
        uint64_t field = tag >> 3;
        uint64_t wire = tag & 7;
        if (wire == 0 && field == 1) {
            uint64_t val = 0;
            err = pb_decode_varint(base, data.size(), after_tag, val, pos);
            if (err != carwith::WireError::None) return err;
            if (val > static_cast<uint64_t>(0xFFFFFFFFUL)) return carwith::WireError::InvalidHeader;
            out_code = static_cast<uint32_t>(val);
            return carwith::WireError::None;
        }
        err = pb_skip_field(base, data.size(), after_tag, wire, pos);
        if (err != carwith::WireError::None) return err;
    }
    return carwith::WireError::TruncatedFrame;
}

void pb_encode_device_info(const DeviceInfo& info, std::vector<uint8_t>& out) {
    out.clear();
    pb_write_str(out, 4, info.brand);
    pb_write_str(out, 14, info.model);
    pb_write_str(out, 20, info.sdk);
}

carwith::WireError::Value pb_decode_device_info(const std::vector<uint8_t>& data, DeviceInfo& out) {
    const uint8_t* base = data.empty() ? NULL : &data[0];
    size_t pos = 0;
    bool has_b = false;
    bool has_m = false;
    bool has_s = false;
    while (pos < data.size()) {
        uint64_t tag = 0;
        size_t after_tag = 0;
        carwith::WireError::Value err = pb_decode_varint(base, data.size(), pos, tag, after_tag);
        if (err != carwith::WireError::None) return err;
        uint64_t field = tag >> 3;
        uint64_t wire = tag & 7;
        if (wire == 2 && (field == 4 || field == 14 || field == 20)) {
            const uint8_t* ptr = NULL;
            size_t slen = 0;
            err = pb_read_bytes(base, data.size(), after_tag, ptr, slen, pos);
            if (err != carwith::WireError::None) return err;
            std::string s(reinterpret_cast<const char*>(ptr), slen);
            if (field == 4) { out.brand = s; has_b = true; }
            else if (field == 14) { out.model = s; has_m = true; }
            else { out.sdk = s; has_s = true; }
        } else {
            err = pb_skip_field(base, data.size(), after_tag, wire, pos);
            if (err != carwith::WireError::None) return err;
        }
    }
    if (!has_b || !has_m || !has_s) return carwith::WireError::TruncatedFrame;
    return carwith::WireError::None;
}

carwith::WireError::Value pb_encode_feature_map(const std::vector<FeatureInt>& pairs, std::vector<uint8_t>& out) {
    if (pairs.size() > MAX_FEATURE_ENTRIES) {
        return carwith::WireError::FrameTooLarge;
    }
    out.clear();
    pb_write_int(out, 1, static_cast<uint64_t>(pairs.size()));
    for (size_t i = 0; i < pairs.size(); ++i) {
        std::vector<uint8_t> entry;
        pb_write_str(entry, 1, pairs[i].key);
        pb_write_int(entry, 2, static_cast<uint64_t>(pairs[i].value));
        pb_write_bytes(out, 2, entry.empty() ? NULL : &entry[0], entry.size());
    }
    return carwith::WireError::None;
}

carwith::WireError::Value pb_decode_feature_map(const std::vector<uint8_t>& data, std::vector<FeatureInt>& out) {
    const uint8_t* base = data.empty() ? NULL : &data[0];
    size_t pos = 0;
    out.clear();
    while (pos < data.size()) {
        uint64_t tag = 0;
        size_t after_tag = 0;
        carwith::WireError::Value err = pb_decode_varint(base, data.size(), pos, tag, after_tag);
        if (err != carwith::WireError::None) return err;
        uint64_t field = tag >> 3;
        uint64_t wire = tag & 7;
        if (field == 2 && wire == 2) {
            if (out.size() >= MAX_FEATURE_ENTRIES) return carwith::WireError::FrameTooLarge;
            const uint8_t* ptr = NULL;
            size_t elen = 0;
            err = pb_read_bytes(base, data.size(), after_tag, ptr, elen, pos);
            if (err != carwith::WireError::None) return err;
            FeatureInt fi;
            err = pb_decode_feature_entry(ptr, elen, fi);
            if (err != carwith::WireError::None) return err;
            out.push_back(fi);
        } else {
            err = pb_skip_field(base, data.size(), after_tag, wire, pos);
            if (err != carwith::WireError::None) return err;
        }
    }
    return carwith::WireError::None;
}

} // namespace carlife_pb
} // namespace alpina
