#include "tcp_transport.hpp"
#include <algorithm>
#include <arpa/inet.h>
#include <cerrno>
#include <charconv>
#include <cstdio>
#include <netinet/tcp.h>
#include <poll.h>
#include <string>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

namespace rd::headless {
namespace {
constexpr std::size_t queue_limit = 65536;
constexpr std::size_t max_packet = 1024;
constexpr u8 signature[] = {'R', 'D', 1};
constexpr std::size_t header = sizeof(signature) + 2;

void release(int& fd) {
    if (fd >= 0) ::close(fd);
    fd = -1;
}
}

bool TcpTransport::configure(Setup role, std::string_view endpoint) {
    if (running_ || role == Setup::cancelled || role_ != Setup::cancelled) return false;
    const auto colon = endpoint.find(':');
    if (!colon || colon == endpoint.npos || endpoint.find('\0') != endpoint.npos) return false;
    auto ip = std::string(endpoint.substr(0, colon));
    endpoint.remove_prefix(colon + 1);
    u16 port;
    const auto end = endpoint.data() + endpoint.size();
    auto result = std::from_chars(endpoint.data(), end, port);
    if (result.ec != std::errc{} || result.ptr != end || (!port && role == Setup::join) ||
        inet_pton(AF_INET, ip.c_str(), &address_) != 1) return false;
    port_ = port;
    role_ = role;
    return true;
}

void TcpTransport::close_session() {
    seal();
    for (auto& p : peers_) {
        release(p.fd);
        p = {};
    }
    roster_ = {};
    limit_ = 7;
    running_ = lost_ = false;
    cursor_ = bound_port_ = 0;
}

void TcpTransport::seal() { release(listener_); }

void TcpTransport::attach(int fd) {
    if (peer_count() >= peers_.size()) {
        release(fd);
        return;
    }
    int one = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
    peers_[peer_count()].fd = fd;
    refresh();
}

void TcpTransport::refresh() {
    u32 ids[7];
    int n = 0;
    for (u32 i = 0; i < peers_.size(); ++i)
        if (peers_[i].fd >= 0) ids[n++] = i + 1;
    rd_poll_roster(&roster_, ids, n);
}

TcpTransport::Setup TcpTransport::setup_session() {
    close_session();
    if (role_ != Setup::cancelled) return open_session();
    if (!prompt) return Setup::cancelled;
    std::string endpoint = "127.0.0.1:31990";
    for (bool retry = false;; retry = true) {
        auto choice = prompt(endpoint, retry);
        if (choice == Setup::cancelled) return choice;
        if (!configure(choice, endpoint)) continue;
        auto result = open_session();
        role_ = Setup::cancelled;
        if (result != Setup::cancelled) return result;
    }
}

TcpTransport::Setup TcpTransport::open_session() {
    int fd = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    auto fail = [&] {
        std::perror("Network Game");
        release(fd);
        return Setup::cancelled;
    };
    if (fd < 0) return fail();
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_);
    addr.sin_addr.s_addr = address_;
    auto* sa = reinterpret_cast<sockaddr*>(&addr);
    if (role_ == Setup::host) {
        int one = 1;
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
        socklen_t size = sizeof(addr);
        if (::bind(fd, sa, size) || ::listen(fd, 7) || getsockname(fd, sa, &size)) return fail();
        listener_ = fd;
        bound_port_ = ntohs(addr.sin_port);
        std::fprintf(stderr, "Network Game listening on TCP port %u\n", unsigned(bound_port_));
    } else {
        if (::connect(fd, sa, sizeof(addr))) {
            if (errno != EINPROGRESS) return fail();
            pollfd poller{fd, POLLOUT, 0};
            auto mono_ms = []() -> i64 {
                timespec ts{};
                clock_gettime(CLOCK_MONOTONIC, &ts);
                return static_cast<i64>(ts.tv_sec) * 1000 + ts.tv_nsec / 1'000'000;
            };
            const i64 deadline = mono_ms() + 1500;
            int ready = 0;
            for (;;) {
                const i64 rem = deadline - mono_ms();
                if (rem <= 0) {
                    ready = 0;
                    break;
                }
                ready = ::poll(&poller, 1, static_cast<int>(rem));
                if (ready < 0 && errno == EINTR) continue;
                break;
            }
            if (!ready) errno = ETIMEDOUT;
            if (ready <= 0) return fail();
            int error = 0;
            socklen_t length = sizeof(error);
            if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &length)) return fail();
            if (error) {
                errno = error;
                return fail();
            }
        }
        attach(fd);
    }
    running_ = true;
    return role_;
}

bool TcpTransport::peer_active(u32 slot) const noexcept {
    return slot < peer_count() && roster_.active[slot] != 0;
}

bool TcpTransport::Peer::flush() {
    while (!output.empty()) {
        auto n = ::send(fd, output.data(), output.size(), MSG_NOSIGNAL);
        if (n < 0 && (errno == EAGAIN || errno == EINTR)) return true;
        if (n <= 0) return false;
        output.erase(output.begin(), output.begin() + n);
    }
    return true;
}

bool TcpTransport::Peer::pump() {
    if (!flush()) return false;
    std::array<u8, 4096> bytes;
    while (input.size() < queue_limit) {
        auto n = ::recv(fd, bytes.data(), std::min(bytes.size(), queue_limit - input.size()), 0);
        if (n < 0 && (errno == EAGAIN || errno == EINTR)) break;
        if (n <= 0) return false;
        input.insert(input.end(), bytes.begin(), bytes.begin() + n);
    }
    return true;
}

void TcpTransport::service() {
    if (!running_ || lost_) return;
    for (auto& p : peers_) {
        if (p.fd >= 0 && !p.pump()) {
            release(p.fd);
            p = {};
            lost_ = true;
        }
    }
    if (lost_) refresh();
}

void TcpTransport::poll_players() {
    service();
    if (listener_ < 0 || lost_) return;
    while (peer_count() < peers_.size() && peer_count() < limit_) {
        int fd = ::accept4(listener_, nullptr, nullptr, SOCK_NONBLOCK | SOCK_CLOEXEC);
        if (fd < 0) break;
        attach(fd);
    }
    if (peer_count() >= limit_) seal();
}

bool TcpTransport::send(u32 slot, std::span<const u8> payload) {
    if (!peer_active(slot) || lost_ || payload.empty() || payload.size() > max_packet) return false;
    auto& p = peers_[slot];
    if (p.output.size() + header + payload.size() > queue_limit) {
        lost_ = true;
        return false;
    }
    p.output.insert(p.output.end(), std::begin(signature), std::end(signature));
    p.output.push_back(u8(payload.size() >> 8));
    p.output.push_back(u8(payload.size()));
    p.output.insert(p.output.end(), payload.begin(), payload.end());
    if (!p.flush()) {
        lost_ = true;
        return false;
    }
    return true;
}

std::size_t TcpTransport::receive(u32& slot, std::span<u8> dst) {
    const bool any = slot == u32(-1);
    if (!any && !peer_active(slot)) return 0;
    for (u32 i = 0; i < (any ? peer_count() : 1); ++i) {
        const auto index = any ? (cursor_ + i) % peer_count() : slot;
        auto& data = peers_[index].input;
        if (data.size() < header) continue;
        const std::size_t bytes = data[3] * 256u + data[4];
        if (!std::ranges::equal(signature, std::span(data).first(3)) || !bytes || bytes > max_packet) {
            lost_ = true;
            return 0;
        }
        if (data.size() < header + bytes) continue;
        if (bytes <= dst.size()) std::copy_n(data.begin() + header, bytes, dst.begin());
        data.erase(data.begin(), data.begin() + header + bytes);
        slot = index;
        cursor_ = index + 1;
        return bytes <= dst.size() ? bytes : 0;
    }
    return 0;
}
}
