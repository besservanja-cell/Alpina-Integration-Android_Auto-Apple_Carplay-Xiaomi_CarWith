#include "alpina/carlife_pb.hpp"
#include "json.hpp"
#include <set>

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

} // namespace

void pb_encode_varint(std::vector<uint8_t>& out, uint64_t value) {
    while (value > 0x7F) {
        out.push_back(static_cast<uint8_t>((value & 0x7F) | 0x80));
        value >>= 7;
    }
    out.push_back(static_cast<uint8_t>(value));
}

carwith::WireError::Value pb_decode_varint(const uint8_t* data, size_t len, size_t pos, uint64_t& out_val, size_t& out_next) {
    if (data == NULL && len != 0) return carwith::WireError::InvalidHeader;
    uint64_t result = 0;
    unsigned int shift = 0;
    size_t idx = pos;
    for (unsigned int step = 0; step < 10; ++step) {
        if (idx >= len) {
            return carwith::WireError::TruncatedFrame;
        }
        uint64_t b = static_cast<uint64_t>(data[idx]);
        ++idx;
        if ((step == 9 && b > 1) || (step > 0 && b == 0)) {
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

namespace {
typedef carwith::WireError Error;
typedef std::vector<uint8_t> Bytes;

struct Field {
    uint32_t id, wire;
    uint64_t n;
    const uint8_t* bytes;
    size_t size;

    Field() : id(0), wire(0), n(0), bytes(NULL), size(0) {}
};

// A field is only exposed after *all* its bytes have been checked. Unknown
// fields of type varint, fixed64, bytes and fixed32 can then be ignored safely.
class Reader {
public:
    explicit Reader(const Bytes& bytes)
        : data_(bytes.empty() ? NULL : &bytes[0]), len_(bytes.size()), pos_(0), count_(0) {}
    explicit Reader(const Field& f) : data_(f.bytes), len_(f.size), pos_(0), count_(0) {}
    bool done() const { return pos_ == len_; }

    Error::Value next(Field& f) {
        if (len_ > carwith::MAX_CTRL_PAYLOAD || ++count_ > 128) return Error::FrameTooLarge;
        uint64_t tag = 0;
        Error::Value err = pb_decode_varint(data_, len_, pos_, tag, pos_);
        if (err != Error::None) return err;
        if (tag < 8 || tag > 0xffffffffUL) return Error::InvalidHeader;
        f.id = static_cast<uint32_t>(tag >> 3);
        f.wire = static_cast<uint32_t>(tag & 7);
        if (f.wire == 0) return pb_decode_varint(data_, len_, pos_, f.n, pos_);
        uint64_t width = 0;
        switch (f.wire) {
            case 1: width = 8; break;
            case 2:
                err = pb_decode_varint(data_, len_, pos_, width, pos_);
                if (err != Error::None) return err;
                break;
            case 5: width = 4; break;
            default: return Error::InvalidHeader;
        }
        if (width > len_ - pos_) return Error::TruncatedFrame;
        f.bytes = data_ + pos_;
        f.size = static_cast<size_t>(width);
        pos_ += f.size;
        return Error::None;
    }
private:
    const uint8_t* data_;
    size_t len_, pos_, count_;
};

bool valid_text(const std::string& s) {
    bool nonblank = false;
    for (size_t i = 0; i < s.size(); ++i) {
        const unsigned char b = static_cast<unsigned char>(s[i]);
        if (b < 32 || b == 127) return false;
        if (b > 32) nonblank = true;
    }
    return nonblank && json::valid_utf8(s);
}

Error::Value read_text(const Field& f, std::string& out) {
    if (f.wire != 2 || f.size == 0 || !out.empty()) return Error::InvalidHeader;
    if (f.size > 128) return Error::FrameTooLarge;
    out.assign(reinterpret_cast<const char*>(f.bytes), f.size);
    return valid_text(out) ? Error::None : Error::InvalidHeader;
}

Error::Value numbers(const Bytes& data, unsigned count, uint64_t (&values)[3]) {
    if (count == 0 || count > 3) return Error::InvalidHeader;
    bool seen[3] = {false, false, false};
    Reader r(data);
    while (!r.done()) {
        Field f;
        const Error::Value err = r.next(f);
        if (err != Error::None) return err;
        if (f.id > count) continue;
        if (f.wire != 0 || seen[f.id - 1]) return Error::InvalidHeader;
        values[f.id - 1] = f.n;
        seen[f.id - 1] = true;
    }
    for (unsigned i = 0; i < count; ++i) {
        if (!seen[i]) return Error::TruncatedFrame;
    }
    return Error::None;
}

Error::Value feature(const Field& outer, FeatureInt& out) {
    Reader r(outer);
    bool has_value = false;
    while (!r.done()) {
        Field f;
        Error::Value err = r.next(f);
        if (err != Error::None) return err;
        if (f.id == 1) {
            err = read_text(f, out.key);
            if (err != Error::None) return err;
        } else if (f.id == 2) {
            if (f.wire != 0 || has_value || f.n > 0x7fffffff) return Error::InvalidHeader;
            out.value = static_cast<uint32_t>(f.n);
            has_value = true;
        }
    }
    return has_value && !out.key.empty() ? Error::None : Error::TruncatedFrame;
}

} // namespace

void pb_encode_protocol_version(const ProtocolVersion& v, Bytes& out) {
    out.clear();
    pb_write_int(out, 1, v.major);
    pb_write_int(out, 2, v.minor);
}

Error::Value pb_decode_protocol_version(const Bytes& data, ProtocolVersion& out) {
    uint64_t v[3];
    const Error::Value err = numbers(data, 2, v);
    if (err != Error::None) return err;
    if (v[0] > 65535 || v[1] > 65535) return Error::InvalidHeader;
    out = ProtocolVersion(static_cast<uint16_t>(v[0]), static_cast<uint16_t>(v[1]));
    return Error::None;
}

Error::Value pb_version_matched(const Bytes& data, bool& matched) {
    Reader r(data);
    uint64_t status = 0;
    bool version_seen = false;
    while (!r.done()) {
        Field f;
        const Error::Value err = r.next(f);
        if (err != Error::None) return err;
        if (f.id == 1) {
            if (status || f.wire != 0 || (f.n != 1 && f.n != 2)) return Error::InvalidHeader;
            status = f.n;
        } else if (f.id == 2) {
            if (version_seen || f.wire != 0 || f.n > 0x7fffffff) return Error::InvalidHeader;
            version_seen = true;
        }
    }
    if (!status) return Error::TruncatedFrame;
    matched = status == 1;
    return Error::None;
}

void pb_host_statistics(Bytes& out) {
    out.clear();
    pb_write_str(out, 1, "");
    pb_write_str(out, 2, "0.2");
    pb_write_int(out, 3, 1);
    pb_write_str(out, 4, "host");
    pb_write_int(out, 5, 1);
    pb_write_int(out, 6, 0);
    pb_write_int(out, 7, 0);
}

void pb_encode_video_format(const VideoFormat& cfg, Bytes& out) {
    out.clear();
    pb_write_int(out, 1, cfg.width);
    pb_write_int(out, 2, cfg.height);
    pb_write_int(out, 3, cfg.fps);
}

Error::Value pb_decode_video_format(const Bytes& data, VideoFormat& out) {
    uint64_t v[3];
    const Error::Value err = numbers(data, 3, v);
    if (err != Error::None) return err;
    if (!v[0] || v[0] > 8192 || !v[1] || v[1] > 8192 || !v[2] || v[2] > 240) return Error::InvalidHeader;
    out = VideoFormat(static_cast<uint16_t>(v[0]), static_cast<uint16_t>(v[1]), static_cast<uint8_t>(v[2]));
    return Error::None;
}

Error::Value pb_decode_audio_format(const Bytes& data, uint32_t& rate, uint8_t& channels) {
    uint64_t v[3];
    const Error::Value err = numbers(data, 3, v);
    if (err != Error::None) return err;
    if (v[0] < 8000 || v[0] > 192000 || (v[2] != 16 && v[2] != 2)) return Error::InvalidHeader;
    if (v[1] == 1 || v[1] == 4 || v[1] == 8) channels = 1;
    else if (v[1] == 2 || v[1] == 12) channels = 2;
    else return Error::InvalidHeader;
    rate = static_cast<uint32_t>(v[0]);
    return Error::None;
}

void pb_encode_touch_point(const carwith::TouchPoint& pt, Bytes& out) {
    out.clear();
    pb_write_int(out, 1, pt.x);
    pb_write_int(out, 2, pt.y);
}

Error::Value pb_decode_touch_point(const Bytes& data, carwith::TouchPoint& out) {
    uint64_t v[3];
    const Error::Value err = numbers(data, 2, v);
    if (err != Error::None) return err;
    if (v[0] >= carwith::NBT_WIDTH || v[1] >= carwith::NBT_HEIGHT) return Error::InvalidHeader;
    out = carwith::TouchPoint(static_cast<uint16_t>(v[0]), static_cast<uint16_t>(v[1]));
    return Error::None;
}

void pb_encode_hard_key(uint32_t code, Bytes& out) {
    out.clear();
    pb_write_int(out, 1, code);
}

Error::Value pb_decode_hard_key(const Bytes& data, uint32_t& code) {
    uint64_t v[3];
    const Error::Value err = numbers(data, 1, v);
    if (err != Error::None) return err;
    if (v[0] > 0xffffffffUL) return Error::InvalidHeader;
    code = static_cast<uint32_t>(v[0]);
    return Error::None;
}

void pb_encode_device_info(const DeviceInfo& info, Bytes& out) {
    out.clear();
    pb_write_str(out, 4, info.brand);
    pb_write_str(out, 14, info.model);
    pb_write_str(out, 20, info.sdk);
}

Error::Value pb_decode_device_info(const Bytes& data, DeviceInfo& out) {
    Reader r(data);
    DeviceInfo info;
    while (!r.done()) {
        Field f;
        Error::Value err = r.next(f);
        if (err != Error::None) return err;
        if (f.id == 4) err = read_text(f, info.brand);
        else if (f.id == 14) err = read_text(f, info.model);
        else if (f.id == 20) err = read_text(f, info.sdk);
        if (err != Error::None) return err;
    }
    if (info.brand.empty() || info.model.empty() || info.sdk.empty()) return Error::TruncatedFrame;
    out = info;
    return Error::None;
}

Error::Value pb_encode_feature_map(const std::vector<FeatureInt>& pairs, Bytes& out) {
    if (pairs.size() > MAX_FEATURE_ENTRIES) return Error::FrameTooLarge;
    std::set<std::string> seen;
    Bytes encoded;
    pb_write_int(encoded, 1, pairs.size());
    for (size_t i = 0; i < pairs.size(); ++i) {
        const FeatureInt& pair = pairs[i];
        if (pair.key.size() > 128) return Error::FrameTooLarge;
        if (pair.value > 0x7fffffff || !valid_text(pair.key) || !seen.insert(pair.key).second)
            return Error::InvalidHeader;
        Bytes entry;
        pb_write_str(entry, 1, pair.key);
        pb_write_int(entry, 2, pair.value);
        pb_write_bytes(encoded, 2, &entry[0], entry.size());
    }
    out.swap(encoded);
    return Error::None;
}

Error::Value pb_decode_feature_map(const Bytes& data, std::vector<FeatureInt>& out) {
    Reader r(data);
    std::set<std::string> seen;
    std::vector<FeatureInt> entries;
    uint64_t count = MAX_FEATURE_ENTRIES + 1;
    while (!r.done()) {
        Field f;
        Error::Value err = r.next(f);
        if (err != Error::None) return err;
        if (f.id == 1) {
            if (f.wire != 0 || count <= MAX_FEATURE_ENTRIES) return Error::InvalidHeader;
            if (f.n > MAX_FEATURE_ENTRIES) return Error::FrameTooLarge;
            count = f.n;
        } else if (f.id == 2) {
            if (f.wire != 2) return Error::InvalidHeader;
            if (entries.size() >= MAX_FEATURE_ENTRIES) return Error::FrameTooLarge;
            FeatureInt item;
            err = feature(f, item);
            if (err != Error::None) return err;
            if (!seen.insert(item.key).second) return Error::InvalidHeader;
            entries.push_back(item);
        }
    }
    if (count != entries.size()) return Error::InvalidHeader;
    out.swap(entries);
    return Error::None;
}

} // namespace carlife_pb
} // namespace alpina
