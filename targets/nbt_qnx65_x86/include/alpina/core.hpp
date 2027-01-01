#ifndef ALPINA_CORE_HPP
#define ALPINA_CORE_HPP

#include <cstdint>
#include <vector>

namespace alpina {
namespace core {

enum class ProtocolId : uint8_t {
    XiaomiCarWith = 0,
    AndroidAuto = 1,
    AppleCarPlay = 2
};

enum class TransportKind : uint8_t {
    Usb = 0,
    BluetoothWifi = 1
};

enum class ConnectionError : uint8_t {
    Timeout = 0,
    LinkLost = 1,
    HandshakeRejected = 2,
    InvalidFrame = 3,
    DeviceFault = 4
};

enum class Source : uint8_t {
    Oem = 0,
    Projection = 1
};

enum class SessionState : uint8_t {
    Idle = 0,
    Discovering = 1,
    Handshaking = 2,
    Streaming = 3,
    Backgrounded = 4,
    Disconnected = 5
};

const char* state_name(SessionState state);

struct VideoFrame {
    uint64_t timestamp_us;
    uint16_t width;
    uint16_t height;
    std::vector<uint8_t> data;
};

struct AudioPcm {
    uint64_t timestamp_us;
    uint32_t sample_rate_hz;
    uint8_t channels;
    std::vector<int16_t> samples;
};

enum class SessionEventKind : uint8_t {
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

struct SessionEvent {
    SessionEventKind kind;
    bool active;
    ConnectionError error;

    static SessionEvent project() { return SessionEvent{SessionEventKind::Project, false, ConnectionError::Timeout}; }
    static SessionEvent discovered() { return SessionEvent{SessionEventKind::Discovered, false, ConnectionError::Timeout}; }
    static SessionEvent handshake_complete() { return SessionEvent{SessionEventKind::HandshakeComplete, false, ConnectionError::Timeout}; }
    static SessionEvent disconnect() { return SessionEvent{SessionEventKind::Disconnect, false, ConnectionError::Timeout}; }
    static SessionEvent failed(ConnectionError err) { return SessionEvent{SessionEventKind::Failed, false, err}; }
    static SessionEvent reset() { return SessionEvent{SessionEventKind::Reset, false, ConnectionError::Timeout}; }
    static SessionEvent menu() { return SessionEvent{SessionEventKind::Menu, false, ConnectionError::Timeout}; }
    static SessionEvent pdc(bool on) { return SessionEvent{SessionEventKind::Pdc, on, ConnectionError::Timeout}; }
    static SessionEvent reverse(bool on) { return SessionEvent{SessionEventKind::Reverse, on, ConnectionError::Timeout}; }
    static SessionEvent warning(bool on) { return SessionEvent{SessionEventKind::Warning, on, ConnectionError::Timeout}; }
};

enum class InputEventKind : uint8_t {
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
    Warning = 18
};

struct InputEvent {
    InputEventKind kind;
    bool active;

    static InputEvent simple(InputEventKind k) { return InputEvent{k, false}; }
    static InputEvent pdc(bool on) { return InputEvent{InputEventKind::Pdc, on}; }
    static InputEvent reverse(bool on) { return InputEvent{InputEventKind::Reverse, on}; }
    static InputEvent warning(bool on) { return InputEvent{InputEventKind::Warning, on}; }
};

class IDisplay {
public:
    virtual ~IDisplay() {}
    virtual void select(Source source) = 0;
    virtual bool present(const VideoFrame& frame) = 0;
};

class IAudioOut {
public:
    virtual ~IAudioOut() {}
    virtual void route(Source source) = 0;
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
                            SessionState before,
                            SessionState after,
                            const SessionEvent& event) = 0;
};

struct Hal {
    IDisplay* display;
    IAudioOut* audio;
    IClock* clock;
    ILog* log;
};

/// 1-to-1 C++11 port of `packages/core/session.blood` and `hal.blood`.
class Session {
public:
    Session(ProtocolId protocol, TransportKind transport);

    ProtocolId protocol() const { return protocol_; }
    TransportKind transport() const { return transport_; }
    SessionState state() const { return phase_; }
    bool has_error() const { return has_failure_; }
    ConnectionError error() const { return failure_; }
    bool pdc_active() const { return pdc_; }
    bool reverse_active() const { return reverse_; }
    bool warning_active() const { return warning_; }
    bool blocked() const { return pdc_ || reverse_ || warning_; }

    /// Pure transition matching Blood `Session.next`.
    Session next(const SessionEvent& event) const;

    /// Apply one event synchronously; returns screen to OEM before audio or logging.
    void dispatch(const SessionEvent& event, const Hal& hal);

    /// Drop late media while OEM owns the screen.
    bool present(const VideoFrame& frame, const Hal& hal) const;
    bool play(const AudioPcm& pcm, const Hal& hal) const;

private:
    void finish(bool has_reason, ConnectionError reason);

    ProtocolId protocol_;
    TransportKind transport_;
    SessionState phase_;
    bool has_failure_;
    ConnectionError failure_;
    bool requested_;
    bool pdc_;
    bool reverse_;
    bool warning_;
};

} // namespace core
} // namespace alpina

#endif // ALPINA_CORE_HPP
