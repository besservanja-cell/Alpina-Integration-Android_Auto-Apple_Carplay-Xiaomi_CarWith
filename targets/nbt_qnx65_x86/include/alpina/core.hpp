#ifndef ALPINA_CORE_HPP
#define ALPINA_CORE_HPP

#include <stdint.h>
#include <stddef.h>
#include <vector>

namespace alpina {
namespace core {

struct ProtocolId {
    enum Value {
        XiaomiCarWith = 0,
        AndroidAuto = 1,
        AppleCarPlay = 2
    };
};

struct TransportKind {
    enum Value {
        Usb = 0,
        BluetoothWifi = 1
    };
};

struct ConnectionError {
    enum Value {
        Timeout = 0,
        LinkLost = 1,
        HandshakeRejected = 2,
        InvalidFrame = 3,
        DeviceFault = 4
    };
};

struct Source {
    enum Value {
        Oem = 0,
        Projection = 1
    };
};

struct SessionState {
    enum Value {
        Idle = 0,
        Discovering = 1,
        Handshaking = 2,
        Streaming = 3,
        Backgrounded = 4,
        Disconnected = 5
    };
};

const char* state_name(SessionState::Value state);

struct VideoFrame {
    uint64_t timestamp_us;
    uint16_t width;
    uint16_t height;
    std::vector<uint8_t> data;

    VideoFrame() : timestamp_us(0), width(0), height(0) {}
    VideoFrame(uint64_t ts, uint16_t w, uint16_t h) : timestamp_us(ts), width(w), height(h) {}
};

struct AudioPcm {
    uint64_t timestamp_us;
    uint32_t sample_rate_hz;
    uint8_t channels;
    std::vector<int16_t> samples;

    AudioPcm() : timestamp_us(0), sample_rate_hz(0), channels(0) {}
    AudioPcm(uint64_t ts, uint32_t rate, uint8_t ch)
        : timestamp_us(ts), sample_rate_hz(rate), channels(ch) {}
};

struct SessionEventKind {
    enum Value {
        Project = 0,
        Discovered = 1,
        HandshakeComplete = 2,
        Disconnect = 3,
        Failed = 4,
        Reset = 5,
        Menu = 6,
        Pdc = 7,
        Reverse = 8,
        Warning = 9
    };
};

struct SessionEvent {
    SessionEventKind::Value kind;
    bool active;
    ConnectionError::Value error;

    SessionEvent()
        : kind(SessionEventKind::Menu), active(false), error(ConnectionError::Timeout) {}
    SessionEvent(SessionEventKind::Value k, bool act, ConnectionError::Value err)
        : kind(k), active(act), error(err) {}

    static SessionEvent project() { return SessionEvent(SessionEventKind::Project, false, ConnectionError::Timeout); }
    static SessionEvent discovered() { return SessionEvent(SessionEventKind::Discovered, false, ConnectionError::Timeout); }
    static SessionEvent handshake_complete() { return SessionEvent(SessionEventKind::HandshakeComplete, false, ConnectionError::Timeout); }
    static SessionEvent disconnect() { return SessionEvent(SessionEventKind::Disconnect, false, ConnectionError::Timeout); }
    static SessionEvent failed(ConnectionError::Value err) { return SessionEvent(SessionEventKind::Failed, false, err); }
    static SessionEvent reset() { return SessionEvent(SessionEventKind::Reset, false, ConnectionError::Timeout); }
    static SessionEvent menu() { return SessionEvent(SessionEventKind::Menu, false, ConnectionError::Timeout); }
    static SessionEvent pdc(bool on) { return SessionEvent(SessionEventKind::Pdc, on, ConnectionError::Timeout); }
    static SessionEvent reverse(bool on) { return SessionEvent(SessionEventKind::Reverse, on, ConnectionError::Timeout); }
    static SessionEvent warning(bool on) { return SessionEvent(SessionEventKind::Warning, on, ConnectionError::Timeout); }
};

struct InputEventKind {
    enum Value {
        TurnLeft = 0,
        TurnRight = 1,
        Press = 2,
        TiltLeft = 3,
        TiltRight = 4,
        TiltUp = 5,
        TiltDown = 6,
        BackShort = 7,
        BackLong = 8,
        Menu = 9,
        Media = 10,
        Tel = 11,
        Nav = 12,
        WheelPrevious = 13,
        WheelNext = 14,
        WheelVoice = 15,
        Pdc = 16,
        Reverse = 17,
        Warning = 18,
        FavoriteShort = 19,
        FavoriteLong = 20
    };
};

struct InputEvent {
    InputEventKind::Value kind;
    bool active;
    uint8_t button;

    InputEvent() : kind(InputEventKind::Menu), active(false), button(0) {}
    InputEvent(InputEventKind::Value k, bool act) : kind(k), active(act), button(0) {}
    InputEvent(InputEventKind::Value k, bool act, uint8_t btn) : kind(k), active(act), button(btn) {}

    static InputEvent simple(InputEventKind::Value k) { return InputEvent(k, false, 0); }
    static InputEvent pdc(bool on) { return InputEvent(InputEventKind::Pdc, on, 0); }
    static InputEvent reverse(bool on) { return InputEvent(InputEventKind::Reverse, on, 0); }
    static InputEvent warning(bool on) { return InputEvent(InputEventKind::Warning, on, 0); }
    static InputEvent favorite_short(uint8_t btn) { return InputEvent(InputEventKind::FavoriteShort, false, btn); }
    static InputEvent favorite_long(uint8_t btn) { return InputEvent(InputEventKind::FavoriteLong, false, btn); }
};

class IDisplay {
public:
    virtual ~IDisplay() {}
    virtual void select(Source::Value source) = 0;
    virtual bool present(const VideoFrame& frame) = 0;
};

class IAudioOut {
public:
    virtual ~IAudioOut() {}
    virtual void route(Source::Value source) = 0;
    virtual bool play(const AudioPcm& pcm) = 0;
};

class IMicIn {
public:
    virtual ~IMicIn() {}
    virtual bool capture(AudioPcm& out_pcm) = 0;
};

class IInputSource {
public:
    virtual ~IInputSource() {}
    virtual bool poll(InputEvent& out_event) = 0;
};

class IClock {
public:
    virtual ~IClock() {}
    virtual uint64_t monotonic_ms() const = 0;
};

class ILog {
public:
    virtual ~ILog() {}
    virtual void transition(uint64_t at_ms,
                            SessionState::Value before,
                            SessionState::Value after,
                            const SessionEvent& event) = 0;
};

struct Hal {
    IDisplay* display;
    IAudioOut* audio;
    IClock* clock;
    ILog* log;

    Hal(IDisplay* d, IAudioOut* a, IClock* c, ILog* l)
        : display(d), audio(a), clock(c), log(l) {}
};

/// 1-to-1 C++98 port of `packages/core/session.blood` and `hal.blood` (QNX 6.5 GCC 4.4.2 safe).
class Session {
public:
    Session(ProtocolId::Value protocol, TransportKind::Value transport);

    ProtocolId::Value protocol() const { return protocol_; }
    TransportKind::Value transport() const { return transport_; }
    SessionState::Value state() const { return phase_; }
    bool has_error() const { return has_failure_; }
    ConnectionError::Value error() const { return failure_; }
    bool pdc_active() const { return pdc_; }
    bool reverse_active() const { return reverse_; }
    bool warning_active() const { return warning_; }
    bool blocked() const { return pdc_ || reverse_ || warning_; }

    Session next(const SessionEvent& event) const;
    void dispatch(const SessionEvent& event, const Hal& hal);
    bool present(const VideoFrame& frame, const Hal& hal) const;
    bool play(const AudioPcm& pcm, const Hal& hal) const;

private:
    void finish(bool has_reason, ConnectionError::Value reason);

    ProtocolId::Value protocol_;
    TransportKind::Value transport_;
    SessionState::Value phase_;
    bool has_failure_;
    ConnectionError::Value failure_;
    bool requested_;
    bool pdc_;
    bool reverse_;
    bool warning_;
};

} // namespace core
} // namespace alpina

#endif // ALPINA_CORE_HPP
