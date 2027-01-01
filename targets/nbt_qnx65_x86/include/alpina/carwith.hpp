#ifndef ALPINA_CARWITH_HPP
#define ALPINA_CARWITH_HPP

#include <stddef.h>
#include <stdint.h>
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
const uint16_t CARLIFE_PORT_DATA = 9440;

const size_t CTRL_HEADER_LEN = 8;
const size_t MEDIA_HEADER_LEN = 12;
const size_t MAX_CTRL_PAYLOAD = 65535;
const size_t MAX_MEDIA_PAYLOAD = 2000000;

const uint16_t ICCOA_MAGIC = 0x4943;
const uint8_t ICCOA_VERSION = 1;
const size_t ICCOA_HEADER_LEN = 12;
const size_t ICCOA_MAX_CTRL_PAYLOAD = 65535;
const size_t ICCOA_MAX_MEDIA_PAYLOAD = 2000000;

struct WireError {
    enum Value {
        None = 0,
        FrameTooLarge = 1,
        TruncatedFrame = 2,
        InvalidHeader = 3,
        InvalidHandover = 4,
        WrongRoute = 5
    };
};

// Shared iDrive 4 input pipeline (M3a + M3b).
struct InputMode {
    enum Value {
        HardKey = 0,
        VirtualCursor = 1
    };
};

// Native CarLife 4.0 hard-key codes from `wangxso/mcarplay` (`CarLifeProtocol.kt`).
const uint32_t KEY_FOCUS_NEXT = 6;   // HARD_KEY_KNOB_CLOCKWISE
const uint32_t KEY_FOCUS_PREV = 7;   // HARD_KEY_KNOB_COUNTERCLOCKWISE
const uint32_t KEY_BACK = 14;        // HARD_KEY_BACK
const uint32_t KEY_PREV_TRACK = 15;  // HARD_KEY_SEEK_SUB
const uint32_t KEY_NEXT_TRACK = 16;  // HARD_KEY_SEEK_ADD
const uint32_t KEY_SELECT = 20;      // HARD_KEY_SELECTOR_OK
const uint32_t KEY_LEFT = 21;        // HARD_KEY_SELECTOR_LEFT
const uint32_t KEY_RIGHT = 22;       // HARD_KEY_SELECTOR_RIGHT
const uint32_t KEY_UP = 23;          // HARD_KEY_SELECTOR_UP
const uint32_t KEY_DOWN = 24;        // HARD_KEY_SELECTOR_DOWN
const uint32_t KEY_MEDIA = 31;       // HARD_KEY_MEDIA_START
const uint32_t KEY_VOICE = 33;       // HARD_KEY_VR_START
const uint32_t KEY_TELEPHONE = 29;   // Baidu KEYCODE_TEL
const uint32_t KEY_NAVIGATION = 11;  // Baidu KEYCODE_NAVI

struct TouchPoint {
    uint16_t x;
    uint16_t y;

    TouchPoint() : x(0), y(0) {}
    TouchPoint(uint16_t px, uint16_t py) : x(px), y(py) {}
};

struct Cursor {
    uint16_t x;
    uint16_t y;
    uint16_t step;

    explicit Cursor(uint16_t step_px = 40);
    void move_by(int32_t dx, int32_t dy);
};

struct CarLifeInputKind {
    enum Value {
        HardKey = 0,
        TouchClick = 1,
        CursorMoved = 2
    };
};

struct CarLifeInput {
    CarLifeInputKind::Value kind;
    uint32_t key_code;
    TouchPoint point;

    CarLifeInput() : kind(CarLifeInputKind::HardKey), key_code(0) {}
};

CarLifeInput map_key(hmi::Key::Value key, InputMode::Value mode, Cursor& cursor);
WireError::Value decode_pcm_i16(const uint8_t* data, size_t len, std::vector<int16_t>& out_samples);

// Baidu CarLife 4.0 framing (M3a).
struct CarLifeChannel {
    enum Value {
        Cmd = 1,
        Video = 2,
        MediaAudio = 3,
        TtsAudio = 4,
        Mic = 5,
        Touch = 6
    };
};

bool is_media_channel(CarLifeChannel::Value ch);

// Source-verified Baidu CarLife 4.0 hex message IDs (`wangxso/mcarplay`, `CarLifeProtocol.kt`).
struct CarLifeMsgType {
    enum Value {
        HuStatistics = 0x00018027,
        MdForeground = 0x0001001B,
        MdBackground = 0x0001001C,
        ReturnToCar = 0x00010021,
        AuthResponse = 0x00010049,
        AuthResult = 0x0001004B,
        KeyRequest = 0x0001006A,
        EncryptionSetup = 0x0001006C,
        EncryptionReady = 0x0001006E,
        MediaStop = 0x00030002,
        MediaPause = 0x00030003,
        MediaResume = 0x00030004,
        TtsStop = 0x00040002,
        VoiceInit = 0x00050002,
        VoiceStop = 0x00050004,
        VoiceInterrupt = 0x00050006,
        MicUplink = 0x00058001,
        TouchMove = 0x00068004,
        ProtocolVersion = 0x00018001,
        ProtocolVersionMatch = 0x00010002,
        HuInfo = 0x00018003,
        MdInfo = 0x00010004,
        FeatureConfigRequest = 0x00010051,
        FeatureConfigResponse = 0x00018052,
        VideoEncoderInit = 0x00018007,
        VideoEncoderInitDone = 0x00010008,
        VideoEncoderStart = 0x00018009,
        VideoEncoderPause = 0x0001800A,
        GoToForeground = 0x00018025,
        GoToBackground = 0x00018026,
        VideoData = 0x00020001,
        VideoHeartbeat = 0x00020002,
        MediaInit = 0x00030001,
        MediaNormalData = 0x00030006,
        TtsInit = 0x00040001,
        TtsNormalData = 0x00040003,
        VoiceData = 0x00050003,
        TouchDown = 0x00068002,
        TouchUp = 0x00068003,
        CarHardKey = 0x00068008
    };
};

bool carlife_msg_from_code(uint32_t code, CarLifeMsgType::Value& out_type);

struct WireFrame {
    CarLifeChannel::Value channel;
    CarLifeMsgType::Value msg_type;
    uint32_t timestamp_ms;
    std::vector<uint8_t> payload;

    WireFrame()
        : channel(CarLifeChannel::Cmd),
          msg_type(CarLifeMsgType::ProtocolVersion),
          timestamp_ms(0) {}
};

WireError::Value encode_ctrl(CarLifeMsgType::Value msg_type, const std::vector<uint8_t>& payload, std::vector<uint8_t>& out);
// Exact CarLife 4.0 12-byte BE media header (`>III`): [0..4] len, [4..8] timestamp_ms, [8..12] msg_type.
WireError::Value encode_media(CarLifeMsgType::Value msg_type, uint32_t timestamp_ms, const std::vector<uint8_t>& payload, std::vector<uint8_t>& out);

WireError::Value encode_input(const CarLifeInput& input, std::vector<uint8_t>& out);

class ChannelDecoder {
public:
    explicit ChannelDecoder(CarLifeChannel::Value channel);
    size_t buffered_len() const { return buf_.size() - offset_; }
    WireError::Value push(const uint8_t* data, size_t len);
    WireError::Value next_frame(bool& has_frame, WireFrame& out_frame);

private:
    CarLifeChannel::Value channel_;
    std::vector<uint8_t> buf_;
    size_t offset_;
};

// ICCOA CarLink wireless handover & framing (M3b).
struct WifiBand {
    enum Value {
        Ghz2_4 = 0,
        Ghz5 = 1
    };
};

struct Ipv4Addr {
    uint8_t a;
    uint8_t b;
    uint8_t c;
    uint8_t d;

    Ipv4Addr() : a(0), b(0), c(0), d(0) {}
    Ipv4Addr(uint8_t pa, uint8_t pb, uint8_t pc, uint8_t pd) : a(pa), b(pb), c(pc), d(pd) {}

    static Ipv4Addr localhost() { return Ipv4Addr(127, 0, 0, 1); }
    bool is_valid_unicast() const;
};

struct WifiHandover {
    uint32_t session_id;
    std::string ssid;
    std::string passphrase;
    Ipv4Addr ip;
    uint16_t control_port;
    std::vector<uint16_t> media_ports;
    WifiBand::Value band;

    WifiHandover() : session_id(0), control_port(0), band(WifiBand::Ghz5) {}
    WireError::Value validate() const;
};

struct IccoaMsgType {
    enum Value {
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
};

bool iccoa_msg_from_code(uint16_t code, IccoaMsgType::Value& out_type);
bool is_iccoa_media(IccoaMsgType::Value type);

struct IccoaFrame {
    IccoaMsgType::Value msg_type;
    uint8_t flags;
    std::vector<uint8_t> payload;

    IccoaFrame() : msg_type(IccoaMsgType::AuthHello), flags(0) {}
};

WireError::Value encode_iccoa_frame(IccoaMsgType::Value msg_type, uint8_t flags, const std::vector<uint8_t>& payload, std::vector<uint8_t>& out);
WireError::Value encode_iccoa_input(const CarLifeInput& input, bool& has_frame, std::vector<uint8_t>& out);

class IccoaDecoder {
public:
    IccoaDecoder() : offset_(0) {}
    size_t buffered_len() const { return buf_.size() - offset_; }
    WireError::Value push(const uint8_t* data, size_t len);
    WireError::Value next_frame(bool& has_frame, IccoaFrame& out_frame);

private:
    std::vector<uint8_t> buf_;
    size_t offset_;
};

} // namespace carwith
} // namespace alpina

#endif // ALPINA_CARWITH_HPP
