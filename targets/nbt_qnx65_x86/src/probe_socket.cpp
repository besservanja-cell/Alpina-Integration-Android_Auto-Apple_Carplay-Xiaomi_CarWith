#include "probe_socket.hpp"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

namespace alpina {
namespace carlife_client {
namespace io {
namespace {

bool failure(std::string& error, const char* message) {
    error = message;
    return false;
}

bool monotonic_ms(uint64_t& now, std::string& error) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return failure(error, "monotonic clock failed");
    const uint64_t sec = static_cast<uint64_t>(ts.tv_sec);
    if (sec > (~static_cast<uint64_t>(0) - 999) / 1000 || static_cast<uint64_t>(ts.tv_nsec) >= 1000000000)
        return failure(error, "invalid monotonic clock");
    now = sec * 1000 + static_cast<uint64_t>(ts.tv_nsec) / 1000000;
    return true;
}

// Rebuild fd_set and timeval on every iteration, including EINTR. select may
// modify both. Never pass an unrepresentable descriptor to FD_SET or FD_ISSET.
bool wait_for(int a, int b, bool writing, const Deadline& limit, uint64_t wake_at,
              bool& a_ready, bool& b_ready, std::string& error) {
    a_ready = false;
    b_ready = false;
    const int maximum = a > b ? a : b;
    if (maximum < 0 || maximum >= FD_SETSIZE) return failure(error, "socket outside FD_SETSIZE");
    for (;;) {
        uint64_t now = 0;
        if (!limit.remaining(now, error)) return false;
        if (now >= wake_at) return true;
        const uint64_t duration = (wake_at < limit.expires ? wake_at : limit.expires) - now;
        struct timeval tv;
        tv.tv_sec = static_cast<long>(duration / 1000);
        tv.tv_usec = static_cast<long>((duration % 1000) * 1000);
        fd_set set;
        FD_ZERO(&set);
        if (a >= 0) FD_SET(a, &set);
        if (b >= 0) FD_SET(b, &set);
        const int rc = select(maximum + 1, writing ? NULL : &set, writing ? &set : NULL, NULL, &tv);
        if (rc < 0 && errno != EINTR) return failure(error, "socket select failed");
        if (rc <= 0) continue;
        if (!limit.remaining(now, error)) return false;
        a_ready = a >= 0 && FD_ISSET(a, &set);
        b_ready = b >= 0 && FD_ISSET(b, &set);
        return true;
    }
}

bool wait_writable(int fd, const Deadline& limit, std::string& error) {
    bool ready = false, ignored = false;
    return wait_for(fd, -1, true, limit, limit.expires, ready, ignored, error) && ready;
}

bool would_block() {
    return errno == EAGAIN || errno == EWOULDBLOCK;
}

ssize_t safe_send(int fd, const uint8_t* data, size_t len) {
#if defined(MSG_NOSIGNAL) && !defined(ALPINA_PORTABLE_SIGPIPE)
    return send(fd, data, len, MSG_NOSIGNAL);
#elif defined(SO_NOSIGPIPE) && !defined(ALPINA_PORTABLE_SIGPIPE)
    return send(fd, data, len, 0); // socket option set before connect
#else
    // No process-wide signal handler changes. Consume only a SIGPIPE generated
    // by this write, never one already pending for the calling thread.
    sigset_t blocked, saved, pending;
    sigemptyset(&blocked);
    sigaddset(&blocked, SIGPIPE);
    if (pthread_sigmask(SIG_BLOCK, &blocked, &saved) != 0) {
        errno = EIO;
        return -1;
    }
    if (sigpending(&pending) != 0) {
        pthread_sigmask(SIG_SETMASK, &saved, NULL);
        errno = EIO;
        return -1;
    }
    const bool had_pending = sigismember(&pending, SIGPIPE) != 0;
    const ssize_t n = send(fd, data, len, 0);
    const int saved_errno = errno;
    if (n < 0 && saved_errno == EPIPE && !had_pending) {
        struct timespec zero = { 0, 0 };
        while (sigtimedwait(&blocked, NULL, &zero) < 0 && errno == EINTR) {}
    }
    if (pthread_sigmask(SIG_SETMASK, &saved, NULL) != 0) {
        errno = EIO;
        return -1;
    }
    errno = saved_errno;
    return n;
#endif
}

bool configure(int fd, const Deadline& limit, std::string& error) {
    if (fd >= FD_SETSIZE) return failure(error, "socket outside FD_SETSIZE");
    for (;;) {
        uint64_t now = 0;
        if (!limit.remaining(now, error)) return false;
        const int flags = fcntl(fd, F_GETFL, 0);
        if (flags >= 0 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0 &&
            fcntl(fd, F_SETFD, FD_CLOEXEC) == 0) break;
        if (errno != EINTR) return failure(error, "failed to configure nonblocking socket");
    }
#if defined(SO_NOSIGPIPE) && !defined(MSG_NOSIGNAL) && !defined(ALPINA_PORTABLE_SIGPIPE)
    const int enabled = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof(enabled)) != 0)
        return failure(error, "cannot suppress SIGPIPE");
#endif
    return true;
}

} // namespace

bool Deadline::start(uint32_t timeout_ms, std::string& error) {
    uint64_t now = 0;
    if (!monotonic_ms(now, error)) return false;
    if (!timeout_ms || now > ~static_cast<uint64_t>(0) - timeout_ms)
        return failure(error, "invalid probe timeout");
    expires = now + timeout_ms;
    return true;
}

bool Deadline::remaining(uint64_t& now, std::string& error) const {
    if (!monotonic_ms(now, error)) return false;
    return now < expires || failure(error, "CarLife probe timed out");
}

bool wait_readable(const Socket& cmd, const Socket& video, const Deadline& limit, uint64_t wake_at,
                   bool& cmd_ready, bool& video_ready, std::string& error) {
    return wait_for(cmd.descriptor(), video.descriptor(), false, limit, wake_at,
                    cmd_ready, video_ready, error);
}

void Socket::close_now() {
    if (fd_ >= 0) {
        // Do not retry close on EINTR: the descriptor may already have been reused.
        close(fd_);
        fd_ = -1;
    }
}

bool Socket::connect_to(const std::string& host, uint16_t port, const Deadline& limit, std::string& error) {
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (host.find('\0') != std::string::npos || inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1 ||
        (ntohl(addr.sin_addr.s_addr) >> 24) == 0 || (ntohl(addr.sin_addr.s_addr) >> 24) >= 224)
        return failure(error, "expected a unicast IPv4 address");
    if (fd_ >= 0 || !port) return failure(error, "invalid socket configuration");
    uint64_t now = 0;
    do {
        if (!limit.remaining(now, error)) return false;
        fd_ = socket(AF_INET, SOCK_STREAM, 0);
    } while (fd_ < 0 && errno == EINTR);
    if (fd_ < 0) return failure(error, "socket creation failed");
    if (!configure(fd_, limit, error)) return false;
    if (connect(fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) == 0) return true;
    if (errno != EINPROGRESS && errno != EINTR && errno != EALREADY && !would_block())
        return failure(error, "TCP connect failed");
    for (;;) {
        if (!wait_writable(fd_, limit, error)) return false;
        int status = 0;
        socklen_t length = sizeof(status);
        if (getsockopt(fd_, SOL_SOCKET, SO_ERROR, &status, &length) != 0) {
            if (errno == EINTR) continue;
            return failure(error, "TCP connection status unavailable");
        }
        if (length != sizeof(status) || status != 0) return failure(error, "TCP connect failed");
        return true;
    }
}

bool Socket::send_all(const std::vector<uint8_t>& bytes, const Deadline& limit, std::string& error) const {
    size_t sent = 0;
    while (sent < bytes.size()) {
        uint64_t now = 0;
        if (!limit.remaining(now, error)) return false;
        const ssize_t n = safe_send(fd_, &bytes[sent], bytes.size() - sent);
        if (n > 0) {
            sent += static_cast<size_t>(n);
        } else if (n < 0 && errno == EINTR) {
            continue;
        } else if (n < 0 && would_block()) {
            if (!wait_writable(fd_, limit, error)) return false;
        } else {
            return failure(error, "TCP write failed");
        }
    }
    return true;
}

bool Socket::receive(uint8_t* data, size_t capacity, size_t& count, bool& retry, std::string& error) const {
    const ssize_t n = recv(fd_, data, capacity, 0);
    retry = n < 0 && (errno == EINTR || would_block());
    if (n < 0 && !retry) return failure(error, "TCP read failed");
    count = n > 0 ? static_cast<size_t>(n) : 0;
    return true;
}

} // namespace io
} // namespace carlife_client
} // namespace alpina
