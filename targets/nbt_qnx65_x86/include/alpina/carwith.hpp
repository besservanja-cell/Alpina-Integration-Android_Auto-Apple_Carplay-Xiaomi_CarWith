#ifndef ALPINA_CARWITH_HPP
#define ALPINA_CARWITH_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "alpina/idrive_hmi.hpp"

namespace alpina {
namespace carwith {

const uint16_t NBT_WIDTH = 1280;
const uint16_t NBT_HEIGHT = 480;
const uint8_t NBT_FPS = 60;

// Baidu CarLife TCP ports documented in `wangxso/mcarplay`.
const uint16_t CARLIFE_PORT_CMD = 7240;
const uint16_t CARLIFE_PORT_VIDEO = 8240;
const uint16_t CARLIFE_PORT_MEDIA_AUDIO = 9240;
const uint16_t CARLIFE_PORT_TTS_AUDIO = 9241;
const uint16_t CARLIFE_PORT_VOICE = 9242;
const uint16_t CARLIFE_PORT_INPUT = 9340;
const uint16_t CARLIFE_PORT_AUX_UNVERIFIED = 9440;

const size_t CTRL_HEADER_LEN = 8;
const size_t MEDIA_HEADER_LEN = 12;
const size_t MAX_CTRL_PAYLOAD = 65536;
const size_t MAX_MEDIA_PAYLOAD = 2097152;

const uint16_t ICCOA_MAGIC = 0x4943;
const uint8_t ICCOA_VERSION = 1;
const size_t ICCOA_HEADER_LEN = 12;
const size_t ICCOA_MAX_CTRL_PAYLOAD = 65536;
const size_t ICCOA_MAX_MEDIA_PAYLOAD = 2097152;

enum class WireError : uint8_t {
    None = 0,
    FrameTooLarge = 1,
    TruncatedFrame = 2,
    InvalidHeader = 3,
    InvalidHandover = 4
};

// Shared iDrive 4 input pipeline (M3a + M3b).
enum class InputMode : uint8_t {
    HardKey = 0,
    VirtualCursor = 1
};

const uint32_t KEY_FOCUS_PREV = 0x01;
const uint32_t KEY_FOCUS_NEXT = 0x02;
const uint32_t KEY_SELECT = 0x03;
const uint32_t KEY_LEFT = 0x04;
const uint32_t KEY_RIGHT = 0x05;
const uint32_t KEY_UP = 0x06;
const uint32_t KEY_DOWN = 0x07;
const uint32_t KEY_BACK = 0x08;
const uint32_t KEY_MEDIA = 0x09;
const uint32_t KEY_TELEPHONE = 0x0A;
const uint32_t KEY_NAVIGATION = 0x0B;
const uint32_t KEY_PREV_TRACK = 0x0C;
const uint32_t KEY_NEXT_TRACK = 0x0D;
const uint32_t KEY_VOICE = 0x0E;

struct TouchPoint {
    uint16_t x;
    uint16_t y;
};

struct Cursor {
    uint16_t x;
    uint16_t y;
    uint16_t step;

    explicit Cursor(uint16_t step_px = 40);
    void move_by(int32_t dx, int32_t dy);
};

enum class CarLifeInputKind : uint8_t {
    HardKey = 0,
    TouchClick = 1,
    CursorMoved = 2
};

struct CarLifeInput {
    CarLifeInputKind kind;
    uint32_t key_code;
    TouchPoint point;
};

CarLifeInput map_key(hmi::Key key, InputMode mode, Cursor& cursor);
WireError decode_pcm_i16(const uint8_t* data, size_t len, std::vector<int16_t>& out_samples);

// Baidu CarLife framing (M3a).
enum class CarLifeChannel : uint8_t {
    Cmd = 1,
    Video = 2,
    MediaAudio = 3,
    TtsAudio = 4,
    Mic = 5,
    Touch = 6
};

bool is_media_channel(CarLifeChannel ch);

enum class CarLifeMsgType : uint32_t {
    ProtocolVersion = 0x00010001,
    ProtocolVersionMatch = 0x00010002,
    HuInfo = 0x00010003,
    MdInfo = 0x00010004,
    FeatureConfigRequest = 0x00010005,
    FeatureConfigResponse = 0x00010006,
    VideoEncoderInit = 0x00010007,
    VideoEncoderInitDone = 0x00010008,
    VideoEncoderStart = 0x00010009,
    VideoEncoderPause = 0x0001000A,
    GoToForeground = 0x00010010,
    GoToBackground = 0x00010011,
    VideoData = 0x00020001,
    MediaInit = 0x00030001,
    MediaNormalData = 0x00030002,
    TtsInit = 0x00040001,
    TtsNormalData = 0x00040002,
    MicRecordData = 0x00050001,
    TouchSingleClick = 0x00060001,
    CarHardKey = 0x00060002
};

bool carlife_msg_from_code(uint32_t code, CarLifeMsgType& out_type);

struct WireFrame {
    CarLifeChannel channel;
    CarLifeMsgType msg_type;
    uint32_t timestamp_ms;
    std::vector<uint8_t> payload;
};

WireError encode_ctrl(CarLifeMsgType msg_type, const std::vector<uint8_t>& payload, std::vector<uint8_t>& out);
WireError encode_media(CarLifeMsgType msg_type, uint32_t timestamp_ms, const std::vector<uint8_t>& payload, std::vector<uint8_t>& out);

class ChannelDecoder {
public:
    explicit ChannelDecoder(CarLifeChannel channel);
    size_t buffered_len() const { return buf_.size(); }
    WireError push(const uint8_t* data, size_t len);
    WireError next_frame(bool& has_frame, WireFrame& out_frame);

private:
    CarLifeChannel channel_;
    std::vector<uint8_t> buf_;
};

// ICCOA CarLink wireless handover & framing (M3b).
enum class WifiBand : uint8_t {
    Ghz2_4 = 0,
    Ghz5 = 1
};

struct Ipv4Addr {
    uint8_t a;
    uint8_t b;
    uint8_t c;
    uint8_t d;

    static Ipv4Addr localhost() { return Ipv4Addr{127, 0, 0, 1}; }
    bool is_valid_unicast() const;
};

struct WifiHandover {
    uint32_t session_id;
    std::string ssid;
    std::string passphrase;
    Ipv4Addr ip;
    uint16_t control_port;
    std::vector<uint16_t> media_ports;
    WifiBand band;

    WireError validate() const;
};

enum class IccoaMsgType : uint16_t {
    AuthHello = 0x0001,
    AuthAck = 0x0002,
    CapabilityExchange = 0x0003,
    CapabilityAck = 0x0004,
    SessionStart = 0x0005,
    SessionPause = 0x0006,
    SessionResume = 0x0007,
    Heartbeat = 0x0008,
    HeartbeatAck = 0x0009,
    SessionStop = 0x000A,
    VideoStream = 0x0101,
    MediaAudioStream = 0x0102,
    TtsAudioStream = 0x0103,
    InputTouch = 0x0201,
    InputKey = 0x0202
};

bool iccoa_msg_from_code(uint16_t code, IccoaMsgType& out_type);
bool is_iccoa_media(IccoaMsgType type);

struct IccoaFrame {
    IccoaMsgType msg_type;
    uint8_t flags;
    std::vector<uint8_t> payload;
};

WireError encode_iccoa_frame(IccoaMsgType msg_type, uint8_t flags, const std::vector<uint8_t>& payload, std::vector<uint8_t>& out);
WireError encode_iccoa_input(const CarLifeInput& input, bool& has_frame, std::vector<uint8_t>& out);

class IccoaDecoder {
public:
    IccoaDecoder() {}
    size_t buffered_len() const { return buf_.size(); }
    WireError push(const uint8_t* data, size_t len);
    WireError next_frame(bool& has_frame, IccoaFrame& out_frame);

private:
    std::vector<uint8_t> buf_;
};

} // namespace carwith
} // namespace alpina

#endif // ALPINA_CARWITH_HPP
