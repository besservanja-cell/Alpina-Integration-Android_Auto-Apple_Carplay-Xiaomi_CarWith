#include "alpina/carwith.hpp"
#include "alpina/carlife_pb.hpp"
#include "json.hpp"

namespace alpina {
namespace carwith {

namespace {

void push_u16_be(std::vector<uint8_t>& out, uint16_t v) {
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>(v & 0xFF));
}

void push_u32_be(std::vector<uint8_t>& out, uint32_t v) {
    out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>(v & 0xFF));
}

uint16_t read_u16_be(const std::vector<uint8_t>& buf, size_t at) {
    return static_cast<uint16_t>((static_cast<uint16_t>(buf[at]) << 8) |
                                 static_cast<uint16_t>(buf[at + 1]));
}

uint32_t read_u32_be(const std::vector<uint8_t>& buf, size_t at) {
    return (static_cast<uint32_t>(buf[at]) << 24) |
           (static_cast<uint32_t>(buf[at + 1]) << 16) |
           (static_cast<uint32_t>(buf[at + 2]) << 8) |
           static_cast<uint32_t>(buf[at + 3]);
}

uint16_t read_u16_le(const uint8_t* data, size_t at) {
    return static_cast<uint16_t>(static_cast<uint16_t>(data[at]) |
                                 (static_cast<uint16_t>(data[at + 1]) << 8));
}

WireError::Value append_bounded(std::vector<uint8_t>& buf, size_t& offset,
                                const uint8_t* data, size_t len, size_t max_frame) {
    // The last read may complete a maximum frame and begin the next one.
    const size_t limit = max_frame + 65536;
    if (len > limit || buf.size() - offset > limit - len) return WireError::FrameTooLarge;
    if (!len) return WireError::None;
    if (!data) return WireError::InvalidHeader;
    if (offset && (offset >= buf.size() - offset || buf.size() > limit - len)) {
        buf.erase(buf.begin(), buf.begin() + static_cast<ptrdiff_t>(offset));
        offset = 0;
    }
    buf.insert(buf.end(), data, data + len);
    return WireError::None;
}

uint32_t hard_key_code(hmi::Key::Value key) {
    switch (key) {
        case hmi::Key::PreviousFocus: return KEY_FOCUS_PREV;
        case hmi::Key::NextFocus: return KEY_FOCUS_NEXT;
        case hmi::Key::Select: return KEY_SELECT;
        case hmi::Key::Left: return KEY_LEFT;
        case hmi::Key::Right: return KEY_RIGHT;
        case hmi::Key::Up: return KEY_UP;
        case hmi::Key::Down: return KEY_DOWN;
        case hmi::Key::Back: return KEY_BACK;
        case hmi::Key::Media: return KEY_MEDIA;
        case hmi::Key::Telephone: return KEY_TELEPHONE;
        case hmi::Key::Navigation: return KEY_NAVIGATION;
        case hmi::Key::PreviousTrack: return KEY_PREV_TRACK;
        case hmi::Key::NextTrack: return KEY_NEXT_TRACK;
        case hmi::Key::Voice: return KEY_VOICE;
    }
    return KEY_BACK;
}

} // namespace

Cursor::Cursor(uint16_t step_px)
    : x(NBT_WIDTH / 2),
      y(NBT_HEIGHT / 2),
      step(step_px == 0 ? 1 : step_px) {}

void Cursor::move_by(int32_t dx, int32_t dy) {
    int32_t max_x = static_cast<int32_t>(NBT_WIDTH - 1);
    int32_t max_y = static_cast<int32_t>(NBT_HEIGHT - 1);
    int64_t nx = static_cast<int64_t>(x) + dx;
    int64_t ny = static_cast<int64_t>(y) + dy;
    if (nx < 0) nx = 0;
    if (nx > max_x) nx = max_x;
    if (ny < 0) ny = 0;
    if (ny > max_y) ny = max_y;
    x = static_cast<uint16_t>(nx);
    y = static_cast<uint16_t>(ny);
}

CarLifeInput map_key(hmi::Key::Value key, InputMode::Value mode, Cursor& cursor) {
    CarLifeInput out;
    if (mode == InputMode::HardKey) {
        out.kind = CarLifeInputKind::HardKey;
        out.key_code = hard_key_code(key);
        return out;
    }
    int32_t s = static_cast<int32_t>(cursor.step);
    switch (key) {
        case hmi::Key::PreviousFocus:
        case hmi::Key::Left:
            cursor.move_by(-s, 0);
            out.kind = CarLifeInputKind::CursorMoved;
            out.point = TouchPoint(cursor.x, cursor.y);
            return out;
        case hmi::Key::NextFocus:
        case hmi::Key::Right:
            cursor.move_by(s, 0);
            out.kind = CarLifeInputKind::CursorMoved;
            out.point = TouchPoint(cursor.x, cursor.y);
            return out;
        case hmi::Key::Up:
            cursor.move_by(0, -s);
            out.kind = CarLifeInputKind::CursorMoved;
            out.point = TouchPoint(cursor.x, cursor.y);
            return out;
        case hmi::Key::Down:
            cursor.move_by(0, s);
            out.kind = CarLifeInputKind::CursorMoved;
            out.point = TouchPoint(cursor.x, cursor.y);
            return out;
        case hmi::Key::Select:
            out.kind = CarLifeInputKind::TouchClick;
            out.point = TouchPoint(cursor.x, cursor.y);
            return out;
        default:
            out.kind = CarLifeInputKind::HardKey;
            out.key_code = hard_key_code(key);
            return out;
    }
}

WireError::Value decode_pcm_i16(const uint8_t* data, size_t len, std::vector<int16_t>& out_samples) {
    if (len > MAX_MEDIA_PAYLOAD) return WireError::FrameTooLarge;
    if (!data && len) return WireError::InvalidHeader;
    if ((len % 2) != 0) {
        return WireError::TruncatedFrame;
    }
    size_t count = len / 2;
    out_samples.clear();
    out_samples.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        uint16_t raw = read_u16_le(data, i * 2);
        const int32_t signed_sample = raw >= 32768 ? static_cast<int32_t>(raw) - 65536 : raw;
        out_samples.push_back(static_cast<int16_t>(signed_sample));
    }
    return WireError::None;
}

bool is_media_channel(CarLifeChannel::Value ch) {
    return ch == CarLifeChannel::Video ||
           ch == CarLifeChannel::MediaAudio ||
           ch == CarLifeChannel::TtsAudio ||
           ch == CarLifeChannel::Mic;
}

bool carlife_msg_from_code(uint32_t code, CarLifeMsgType::Value& out_type) {
    switch (code) {
        case 0x00018027: out_type = CarLifeMsgType::HuStatistics; return true;
        case 0x0001001B: out_type = CarLifeMsgType::MdForeground; return true;
        case 0x0001001C: out_type = CarLifeMsgType::MdBackground; return true;
        case 0x00010021: out_type = CarLifeMsgType::ReturnToCar; return true;
        case 0x00010049: out_type = CarLifeMsgType::AuthResponse; return true;
        case 0x0001004B: out_type = CarLifeMsgType::AuthResult; return true;
        case 0x0001006A: out_type = CarLifeMsgType::KeyRequest; return true;
        case 0x0001006C: out_type = CarLifeMsgType::EncryptionSetup; return true;
        case 0x0001006E: out_type = CarLifeMsgType::EncryptionReady; return true;
        case 0x00030002: out_type = CarLifeMsgType::MediaStop; return true;
        case 0x00030003: out_type = CarLifeMsgType::MediaPause; return true;
        case 0x00030004: out_type = CarLifeMsgType::MediaResume; return true;
        case 0x00040002: out_type = CarLifeMsgType::TtsStop; return true;
        case 0x00050002: out_type = CarLifeMsgType::VoiceInit; return true;
        case 0x00050004: out_type = CarLifeMsgType::VoiceStop; return true;
        case 0x00050006: out_type = CarLifeMsgType::VoiceInterrupt; return true;
        case 0x00058001: out_type = CarLifeMsgType::MicUplink; return true;
        case 0x00068004: out_type = CarLifeMsgType::TouchMove; return true;
        case 0x00018001: out_type = CarLifeMsgType::ProtocolVersion; return true;
        case 0x00010002: out_type = CarLifeMsgType::ProtocolVersionMatch; return true;
        case 0x00018003: out_type = CarLifeMsgType::HuInfo; return true;
        case 0x00010004: out_type = CarLifeMsgType::MdInfo; return true;
        case 0x00010051: out_type = CarLifeMsgType::FeatureConfigRequest; return true;
        case 0x00018052: out_type = CarLifeMsgType::FeatureConfigResponse; return true;
        case 0x00018007: out_type = CarLifeMsgType::VideoEncoderInit; return true;
        case 0x00010008: out_type = CarLifeMsgType::VideoEncoderInitDone; return true;
        case 0x00018009: out_type = CarLifeMsgType::VideoEncoderStart; return true;
        case 0x0001800A: out_type = CarLifeMsgType::VideoEncoderPause; return true;
        case 0x00018025: out_type = CarLifeMsgType::GoToForeground; return true;
        case 0x00018026: out_type = CarLifeMsgType::GoToBackground; return true;
        case 0x00020001: out_type = CarLifeMsgType::VideoData; return true;
        case 0x00020002: out_type = CarLifeMsgType::VideoHeartbeat; return true;
        case 0x00030001: out_type = CarLifeMsgType::MediaInit; return true;
        case 0x00030006: out_type = CarLifeMsgType::MediaNormalData; return true;
        case 0x00040001: out_type = CarLifeMsgType::TtsInit; return true;
        case 0x00040003: out_type = CarLifeMsgType::TtsNormalData; return true;
        case 0x00050003: out_type = CarLifeMsgType::VoiceData; return true;
        case 0x00068002: out_type = CarLifeMsgType::TouchDown; return true;
        case 0x00068003: out_type = CarLifeMsgType::TouchUp; return true;
        case 0x00068008: out_type = CarLifeMsgType::CarHardKey; return true;
        default: return false;
    }
}

WireError::Value encode_ctrl(CarLifeMsgType::Value msg_type, const std::vector<uint8_t>& payload, std::vector<uint8_t>& out) {
    const unsigned lane = static_cast<unsigned>(msg_type) >> 16;
    if (lane != 1 && lane != 6) return WireError::WrongRoute;
    if (payload.size() > MAX_CTRL_PAYLOAD) {
        return WireError::FrameTooLarge;
    }
    std::vector<uint8_t> frame;
    frame.reserve(CTRL_HEADER_LEN + payload.size());
    push_u16_be(frame, static_cast<uint16_t>(payload.size()));
    push_u16_be(frame, 0);
    push_u32_be(frame, static_cast<uint32_t>(msg_type));
    frame.insert(frame.end(), payload.begin(), payload.end());
    out.swap(frame);
    return WireError::None;
}

WireError::Value encode_media(CarLifeMsgType::Value msg_type, uint32_t timestamp_ms, const std::vector<uint8_t>& payload, std::vector<uint8_t>& out) {
    const unsigned lane = static_cast<unsigned>(msg_type) >> 16;
    if (lane < 2 || lane > 5) return WireError::WrongRoute;
    if (payload.size() > MAX_MEDIA_PAYLOAD) {
        return WireError::FrameTooLarge;
    }
    std::vector<uint8_t> frame;
    frame.reserve(MEDIA_HEADER_LEN + payload.size());
    push_u32_be(frame, static_cast<uint32_t>(payload.size()));
    push_u32_be(frame, timestamp_ms);
    push_u32_be(frame, static_cast<uint32_t>(msg_type));
    frame.insert(frame.end(), payload.begin(), payload.end());
    out.swap(frame);
    return WireError::None;
}

WireError::Value encode_input(const CarLifeInput& input, std::vector<uint8_t>& out) {
    out.clear();
    if (input.kind == CarLifeInputKind::CursorMoved) return WireError::None;
    std::vector<uint8_t> body;
    if (input.kind == CarLifeInputKind::HardKey) {
        carlife_pb::pb_encode_hard_key(input.key_code, body);
        return encode_ctrl(CarLifeMsgType::CarHardKey, body, out);
    }
    if (input.point.x >= NBT_WIDTH || input.point.y >= NBT_HEIGHT) return WireError::InvalidHeader;
    carlife_pb::pb_encode_touch_point(input.point, body);
    std::vector<uint8_t> up;
    WireError::Value err = encode_ctrl(CarLifeMsgType::TouchUp, body, up);
    if (err != WireError::None) return err;
    err = encode_ctrl(CarLifeMsgType::TouchDown, body, out);
    if (err == WireError::None) out.insert(out.end(), up.begin(), up.end());
    return err;
}

ChannelDecoder::ChannelDecoder(CarLifeChannel::Value channel) : channel_(channel), offset_(0) {}

WireError::Value ChannelDecoder::push(const uint8_t* data, size_t len) {
    const size_t limit = is_media_channel(channel_) ? MEDIA_HEADER_LEN + MAX_MEDIA_PAYLOAD :
                                                     CTRL_HEADER_LEN + MAX_CTRL_PAYLOAD;
    return append_bounded(buf_, offset_, data, len, limit);
}

WireError::Value ChannelDecoder::next_frame(bool& has_frame, WireFrame& out_frame) {
    has_frame = false;
    const bool media = is_media_channel(channel_);
    const size_t header = media ? MEDIA_HEADER_LEN : CTRL_HEADER_LEN;
    if (buffered_len() < header) return WireError::None;
    if (!media && read_u16_be(buf_, offset_ + 2) != 0) return WireError::InvalidHeader;
    const size_t length = media ? read_u32_be(buf_, offset_) : read_u16_be(buf_, offset_);
    if (media && length > MAX_MEDIA_PAYLOAD) return WireError::FrameTooLarge;
    const uint32_t type = read_u32_be(buf_, offset_ + header - 4);
    CarLifeMsgType::Value msg;
    if (!carlife_msg_from_code(type, msg)) return WireError::InvalidHeader;
    if ((type >> 16) != static_cast<uint32_t>(channel_)) return WireError::WrongRoute;
    if (length > buffered_len() - header) return WireError::None;
    out_frame.channel = channel_;
    out_frame.msg_type = msg;
    out_frame.timestamp_ms = media ? read_u32_be(buf_, offset_ + 4) : 0;
    out_frame.payload.assign(buf_.begin() + static_cast<ptrdiff_t>(offset_ + header),
                             buf_.begin() + static_cast<ptrdiff_t>(offset_ + header + length));
    offset_ += header + length;
    has_frame = true;
    return WireError::None;
}

bool Ipv4Addr::is_valid_unicast() const {
    return a != 0 && a < 224;
}

WireError::Value WifiHandover::validate() const {
    if (session_id == 0) {
        return WireError::InvalidHandover;
    }
    if (ssid.empty() || ssid.size() > 32) {
        return WireError::InvalidHandover;
    }
    if (passphrase.size() < 8 || passphrase.size() > 63) {
        return WireError::InvalidHandover;
    }
    if (!json::valid_utf8(ssid) || media_ports.size() >= 8) return WireError::InvalidHandover;
    for (size_t i = 0; i < ssid.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(ssid[i]);
        if (c < 32 || c == 127) return WireError::InvalidHandover;
    }
    for (size_t i = 0; i < passphrase.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(passphrase[i]);
        if (c < 32 || c > 126) return WireError::InvalidHandover;
    }
    if (!ip.is_valid_unicast()) {
        return WireError::InvalidHandover;
    }
    if (control_port == 0) {
        return WireError::InvalidHandover;
    }
    for (size_t i = 0; i < media_ports.size(); ++i) {
        uint16_t p = media_ports[i];
        if (p == 0 || p == control_port) {
            return WireError::InvalidHandover;
        }
        for (size_t j = i + 1; j < media_ports.size(); ++j) {
            if (media_ports[j] == p) {
                return WireError::InvalidHandover;
            }
        }
    }
    return WireError::None;
}

bool iccoa_msg_from_code(uint16_t code, IccoaMsgType::Value& out_type) {
    switch (code) {
        case 0x0001: out_type = IccoaMsgType::AuthHello; return true;
        case 0x0002: out_type = IccoaMsgType::AuthAck; return true;
        case 0x0003: out_type = IccoaMsgType::CapabilityExchange; return true;
        case 0x0004: out_type = IccoaMsgType::CapabilityAck; return true;
        case 0x0005: out_type = IccoaMsgType::SessionStart; return true;
        case 0x0006: out_type = IccoaMsgType::SessionPause; return true;
        case 0x0007: out_type = IccoaMsgType::SessionResume; return true;
        case 0x0008: out_type = IccoaMsgType::Heartbeat; return true;
        case 0x0009: out_type = IccoaMsgType::HeartbeatAck; return true;
        case 0x000A: out_type = IccoaMsgType::SessionStop; return true;
        case 0x0101: out_type = IccoaMsgType::VideoStream; return true;
        case 0x0102: out_type = IccoaMsgType::MediaAudioStream; return true;
        case 0x0103: out_type = IccoaMsgType::TtsAudioStream; return true;
        case 0x0201: out_type = IccoaMsgType::InputTouch; return true;
        case 0x0202: out_type = IccoaMsgType::InputKey; return true;
        default: return false;
    }
}

bool is_iccoa_media(IccoaMsgType::Value type) {
    return type == IccoaMsgType::VideoStream ||
           type == IccoaMsgType::MediaAudioStream ||
           type == IccoaMsgType::TtsAudioStream;
}

WireError::Value encode_iccoa_frame(IccoaMsgType::Value msg_type, uint8_t flags, const std::vector<uint8_t>& payload, std::vector<uint8_t>& out) {
    size_t limit = is_iccoa_media(msg_type) ? ICCOA_MAX_MEDIA_PAYLOAD : ICCOA_MAX_CTRL_PAYLOAD;
    if (payload.size() > limit) {
        return WireError::FrameTooLarge;
    }
    std::vector<uint8_t> frame;
    frame.reserve(ICCOA_HEADER_LEN + payload.size());
    push_u16_be(frame, ICCOA_MAGIC);
    frame.push_back(ICCOA_VERSION);
    frame.push_back(flags);
    push_u16_be(frame, static_cast<uint16_t>(msg_type));
    push_u16_be(frame, 0);
    push_u32_be(frame, static_cast<uint32_t>(payload.size()));
    frame.insert(frame.end(), payload.begin(), payload.end());
    out.swap(frame);
    return WireError::None;
}

WireError::Value encode_iccoa_input(const CarLifeInput& input, bool& has_frame, std::vector<uint8_t>& out) {
    has_frame = false;
    out.clear();
    std::vector<uint8_t> payload;
    if (input.kind == CarLifeInputKind::TouchClick) {
        if (input.point.x >= NBT_WIDTH || input.point.y >= NBT_HEIGHT) return WireError::InvalidHeader;
        push_u16_be(payload, input.point.x);
        push_u16_be(payload, input.point.y);
        has_frame = true;
        return encode_iccoa_frame(IccoaMsgType::InputTouch, 0, payload, out);
    }
    if (input.kind == CarLifeInputKind::HardKey) {
        push_u32_be(payload, input.key_code);
        has_frame = true;
        return encode_iccoa_frame(IccoaMsgType::InputKey, 0, payload, out);
    }
    return WireError::None;
}

WireError::Value IccoaDecoder::push(const uint8_t* data, size_t len) {
    return append_bounded(buf_, offset_, data, len, ICCOA_HEADER_LEN + ICCOA_MAX_MEDIA_PAYLOAD);
}

WireError::Value IccoaDecoder::next_frame(bool& has_frame, IccoaFrame& out_frame) {
    has_frame = false;
    if (buffered_len() < ICCOA_HEADER_LEN) {
        return WireError::None;
    }
    if (read_u16_be(buf_, offset_) != ICCOA_MAGIC) {
        return WireError::InvalidHeader;
    }
    if (buf_[offset_ + 2] != ICCOA_VERSION) {
        return WireError::InvalidHeader;
    }
    uint8_t flags = buf_[offset_ + 3];
    uint16_t raw_type = read_u16_be(buf_, offset_ + 4);
    uint16_t reserved = read_u16_be(buf_, offset_ + 6);
    if (reserved != 0) {
        return WireError::InvalidHeader;
    }
    IccoaMsgType::Value msg_type = IccoaMsgType::AuthHello;
    if (!iccoa_msg_from_code(raw_type, msg_type)) {
        return WireError::InvalidHeader;
    }
    size_t payload_len = static_cast<size_t>(read_u32_be(buf_, offset_ + 8));
    size_t limit = is_iccoa_media(msg_type) ? ICCOA_MAX_MEDIA_PAYLOAD : ICCOA_MAX_CTRL_PAYLOAD;
    if (payload_len > limit) {
        return WireError::FrameTooLarge;
    }
    size_t total = ICCOA_HEADER_LEN + payload_len;
    if (buffered_len() < total) {
        return WireError::None;
    }
    out_frame.msg_type = msg_type;
    out_frame.flags = flags;
    out_frame.payload.assign(buf_.begin() + static_cast<ptrdiff_t>(offset_ + ICCOA_HEADER_LEN),
                             buf_.begin() + static_cast<ptrdiff_t>(offset_ + total));
    offset_ += total;
    has_frame = true;
    return WireError::None;
}

} // namespace carwith
} // namespace alpina
