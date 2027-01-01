// Exercise the nonblocking transport independently of the CarLife parser.
#include "probe_socket.hpp"
#include "alpina/carlife_client.hpp"
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/resource.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cstdlib>
#include <cstring>
#include <iostream>

#define REQUIRE(expr) do { if (!(expr)) { \
    std::cerr << "socket assertion failed at " << __LINE__ << ": " #expr "\n"; \
    std::exit(1); \
} } while (0)

namespace {
using namespace alpina::carlife_client;

class Listener {
public:
    Listener() : fd(socket(AF_INET, SOCK_STREAM, 0)) {
        REQUIRE(fd >= 0);
        struct sockaddr_in addr;
        std::memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        REQUIRE(bind(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) == 0);
        REQUIRE(listen(fd, 8) == 0);
        socklen_t size = sizeof(addr);
        REQUIRE(getsockname(fd, reinterpret_cast<struct sockaddr*>(&addr), &size) == 0);
        port = ntohs(addr.sin_port);
    }
    ~Listener() { if (fd >= 0) close(fd); }
    int fd;
    uint16_t port;
};

volatile sig_atomic_t interrupted = 0;
void interrupt_wait(int) { interrupted = 1; }

void test_deadline_and_signals() {
    Listener server;
    io::Deadline limit;
    std::string error;
    REQUIRE(limit.start(3000, error));
    io::Socket client, unused;
    REQUIRE(client.connect_to("127.0.0.1", server.port, limit, error));
    const int peer = accept(server.fd, NULL, NULL);
    REQUIRE(peer >= 0);
    const int fd = client.descriptor();
    REQUIRE((fcntl(fd, F_GETFL) & O_NONBLOCK) != 0);
    REQUIRE((fcntl(fd, F_GETFD) & FD_CLOEXEC) != 0);
    uint8_t bytes[64];
    size_t n = 0;
    bool retry = false;
    REQUIRE(client.receive(bytes, sizeof(bytes), n, retry, error) && retry);

    struct sigaction action, saved;
    std::memset(&action, 0, sizeof(action));
    action.sa_handler = interrupt_wait;
    sigemptyset(&action.sa_mask);
    REQUIRE(sigaction(SIGALRM, &action, &saved) == 0);
    struct itimerval timer;
    std::memset(&timer, 0, sizeof(timer));
    timer.it_value.tv_usec = 10000;
    REQUIRE(setitimer(ITIMER_REAL, &timer, NULL) == 0);
    REQUIRE(limit.start(100, error));
    bool ready = false, ignored = false;
    REQUIRE(!io::wait_readable(client, unused, limit, limit.expires, ready, ignored, error));
    REQUIRE(interrupted && error.find("timed out") != std::string::npos);
    REQUIRE(sigaction(SIGALRM, &saved, NULL) == 0);

    // Small kernel buffers force a partial send, then EAGAIN with a stalled peer.
    const int small = 4096;
    REQUIRE(setsockopt(fd, SOL_SOCKET, SO_SNDBUF, &small, sizeof(small)) == 0);
    REQUIRE(setsockopt(peer, SOL_SOCKET, SO_RCVBUF, &small, sizeof(small)) == 0);
    const std::vector<uint8_t> large(2 * 1024 * 1024, 42);
    error.clear();
    REQUIRE(limit.start(120, error));
    REQUIRE(!client.send_all(large, limit, error));
    REQUIRE(error.find("timed out") != std::string::npos);
    REQUIRE(recv(peer, bytes, sizeof(bytes), 0) > 0 && bytes[0] == 42);
    close(peer);
    // The process must survive both RST and EPIPE with default signal disposition.
    REQUIRE(limit.start(1000, error));
    REQUIRE(!client.send_all(large, limit, error));
    REQUIRE(!client.send_all(large, limit, error));
    client.close_now();
    client.close_now();
    REQUIRE(fcntl(fd, F_GETFD) < 0);
}

void test_short_writes() {
    Listener server;
    io::Socket client;
    io::Deadline limit;
    std::string error;
    REQUIRE(limit.start(6000, error));
    REQUIRE(client.connect_to("127.0.0.1", server.port, limit, error));
    const int peer = accept(server.fd, NULL, NULL);
    REQUIRE(peer >= 0);
    const int small = 4096;
    REQUIRE(setsockopt(client.descriptor(), SOL_SOCKET, SO_SNDBUF, &small, sizeof(small)) == 0);
    std::vector<uint8_t> data(512 * 1024);
    for (size_t i = 0; i < data.size(); ++i) data[i] = static_cast<uint8_t>(i % 251);
    const pid_t child = fork();
    REQUIRE(child >= 0);
    if (!child) {
        alarm(7);
        client.close_now();
        uint8_t bytes[997];
        size_t pos = 0;
        while (pos < data.size()) {
            const ssize_t got = recv(peer, bytes, sizeof(bytes), 0);
            if (got <= 0 || static_cast<size_t>(got) > data.size() - pos) _exit(2);
            if (std::memcmp(bytes, &data[pos], static_cast<size_t>(got)) != 0) _exit(3);
            pos += static_cast<size_t>(got);
        }
        _exit(0);
    }
    close(peer);
    REQUIRE(client.send_all(data, limit, error));
    int status = 0;
    REQUIRE(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0);
}

void test_cleanup_and_fd_limit() {
    Listener server;
    Listener other;
    close(other.fd); // no listener on the second port
    other.fd = -1;
    CarLifeProbeConfig cfg;
    cfg.cmd_port = server.port;
    cfg.video_port = other.port;
    CarLifeProbeReport report;
    std::string error;
    const int first = dup(server.fd);
    REQUIRE(first >= 0);
    close(first);
    for (int i = 0; i < 32; ++i) {
        REQUIRE(!run_carlife_probe(cfg, report, error));
        REQUIRE(error.find("video channel") != std::string::npos);
        const int accepted = accept(server.fd, NULL, NULL);
        REQUIRE(accepted == first); // reuses command socket descriptor
        char c = 0;
        REQUIRE(recv(accepted, &c, 1, 0) == 0);
        close(accepted);
    }
    struct rlimit resources;
    REQUIRE(getrlimit(RLIMIT_NOFILE, &resources) == 0);
    if (resources.rlim_cur > FD_SETSIZE + 2) {
        std::vector<int> held;
        int fd;
        do {
            fd = dup(server.fd);
            REQUIRE(fd >= 0);
            held.push_back(fd);
        } while (fd < FD_SETSIZE - 1);
        REQUIRE(!run_carlife_probe(cfg, report, error));
        REQUIRE(error.find("FD_SETSIZE") != std::string::npos);
        for (size_t i = 0; i < held.size(); ++i) close(held[i]);
    }
}
} // namespace

int main() {
    REQUIRE(signal(SIGPIPE, SIG_DFL) != SIG_ERR);
    test_deadline_and_signals();
    test_short_writes();
    test_cleanup_and_fd_limit();
    std::cout << "Socket deadline, transfer, FD limit and cleanup checks passed\n";
    return 0;
}
