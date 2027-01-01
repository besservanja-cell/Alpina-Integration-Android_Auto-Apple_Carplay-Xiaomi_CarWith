#ifndef ALPINA_PROBE_SOCKET_HPP
#define ALPINA_PROBE_SOCKET_HPP

#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>

namespace alpina {
namespace carlife_client {
namespace io {

// One monotonic time budget for both connections, all reads and all writes.
struct Deadline {
    uint64_t expires;
    Deadline() : expires(0) {}
    bool start(uint32_t timeout_ms, std::string& error);
    bool remaining(uint64_t& now, std::string& error) const;
};

class Socket {
public:
    Socket() : fd_(-1) {}
    ~Socket() { close_now(); }
    int descriptor() const { return fd_; }
    void close_now();
    bool connect_to(const std::string& host, uint16_t port, const Deadline& limit, std::string& error);
    bool send_all(const std::vector<uint8_t>& bytes, const Deadline& limit, std::string& error) const;
    // A zero count means EOF, retry means no data was consumed.
    bool receive(uint8_t* data, size_t capacity, size_t& count, bool& retry, std::string& error) const;
private:
    int fd_;
    Socket(const Socket&);
    Socket& operator=(const Socket&);
};

// A closed command socket is excluded while draining the last video record.
// If wake_at is reached before the deadline both readiness flags are false.
bool wait_readable(const Socket& cmd, const Socket& video, const Deadline& limit, uint64_t wake_at,
                   bool& cmd_ready, bool& video_ready, std::string& error);

} // namespace io
} // namespace carlife_client
} // namespace alpina

#endif
