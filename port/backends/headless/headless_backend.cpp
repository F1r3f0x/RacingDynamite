#include "headless_backend.hpp"

#include <rd/core/foundation/vfs_file.hpp>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <poll.h>
#include <cstring>
#include <fstream>
#include <sstream>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

namespace rd::headless {

namespace {

std::string to_lower_ascii(std::string_view s) {
    std::string out(s);
    for (char& ch : out) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return out;
}

std::vector<std::string> split_dos_path(std::string_view rel_path) {
    std::vector<std::string> parts;
    std::string cur;
    for (char ch : rel_path) {
        if (ch == '\\' || ch == '/') {
            if (!cur.empty()) {
                parts.push_back(std::move(cur));
                cur.clear();
            }
        } else {
            cur.push_back(ch);
        }
    }
    if (!cur.empty()) {
        parts.push_back(std::move(cur));
    }
    return parts;
}

std::string to_hex(std::span<const u8> bytes) {
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.resize(bytes.size() * 2);
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        out[i * 2] = kHex[(bytes[i] >> 4) & 0x0Fu];
        out[i * 2 + 1] = kHex[bytes[i] & 0x0Fu];
    }
    return out;
}

bool send_all(int fd, std::string_view text) {
    std::size_t sent = 0;
    while (sent < text.size()) {
        const ssize_t n = ::send(fd, text.data() + sent, text.size() - sent, MSG_NOSIGNAL);
        if (n <= 0) return false;
        sent += static_cast<std::size_t>(n);
    }
    return true;
}

} // namespace

PosixCaseInsensitiveVfs::PosixCaseInsensitiveVfs(std::filesystem::path data_root,
                                                 std::filesystem::path user_root)
    : data_root_(std::move(data_root)),
      user_root_(user_root.empty() ? data_root_ : std::move(user_root)) {}

std::filesystem::path PosixCaseInsensitiveVfs::resolve_case_insensitive(std::string_view rel_path) const {
    if (data_root_.empty()) return {};
    std::filesystem::path cur = data_root_;
    for (const auto& part : split_dos_path(rel_path)) {
        if (part == "." || part == "..") return {};
        const std::filesystem::path direct = cur / part;
        std::error_code ec;
        if (std::filesystem::exists(direct, ec) && !ec) {
            cur = direct;
            continue;
        }
        const std::string needle = to_lower_ascii(part);
        bool matched = false;
        for (const auto& entry : std::filesystem::directory_iterator(cur, ec)) {
            if (ec) break;
            if (to_lower_ascii(entry.path().filename().string()) == needle) {
                cur = entry.path();
                matched = true;
                break;
            }
        }
        if (!matched) {
            return {};
        }
    }
    return cur;
}

bool PosixCaseInsensitiveVfs::exists(std::string_view rel_path) const {
    const auto resolved = resolve_case_insensitive(rel_path);
    std::error_code ec;
    return !resolved.empty() && std::filesystem::exists(resolved, ec) && !ec;
}

bool PosixCaseInsensitiveVfs::file_size(std::string_view path, std::size_t& size) const {
    const auto resolved = resolve_case_insensitive(path);
    std::error_code ec;
    if (resolved.empty() || !std::filesystem::is_regular_file(resolved, ec) || ec) return false;
    const auto sz = std::filesystem::file_size(resolved, ec);
    if (ec || sz > SIZE_MAX) return false;
    size = static_cast<std::size_t>(sz);
    return true;
}

bool PosixCaseInsensitiveVfs::read_file(std::string_view rel_path, std::vector<u8>& out) const {
    const auto resolved = resolve_case_insensitive(rel_path);
    std::error_code ec;
    if (resolved.empty() || !std::filesystem::is_regular_file(resolved, ec) || ec) return false;
    std::ifstream ifs(resolved, std::ios::binary | std::ios::ate);
    if (!ifs) return false;
    const std::streamsize sz = ifs.tellg();
    if (sz < 0) return false;
    out.resize(static_cast<std::size_t>(sz));
    ifs.seekg(0, std::ios::beg);
    if (sz > 0) {
        ifs.read(reinterpret_cast<char*>(out.data()), sz);
        if (!ifs) return false;
    }
    return true;
}

bool PosixCaseInsensitiveVfs::write_user_file(std::string_view rel_path, std::span<const u8> data) {
    if (user_root_.empty()) return false;
    std::string norm;
    if (!normalize_vfs_path(rel_path, norm)) return false;
    const auto parts = split_dos_path(norm);
    if (parts.empty()) return false;

    std::filesystem::path cur = user_root_;
    std::error_code ec;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const auto& part = parts[i];
        if (part == "." || part == "..") return false;
        const std::filesystem::path direct = cur / part;
        if (std::filesystem::exists(direct, ec) && !ec) {
            cur = direct;
            continue;
        }
        ec.clear();
        const std::string needle = to_lower_ascii(part);
        bool matched = false;
        if (std::filesystem::is_directory(cur, ec) && !ec) {
            for (const auto& entry : std::filesystem::directory_iterator(cur, ec)) {
                if (ec) break;
                if (to_lower_ascii(entry.path().filename().string()) == needle) {
                    cur = entry.path();
                    matched = true;
                    break;
                }
            }
        }
        ec.clear();
        if (!matched) {
            cur = direct;
        }
    }

    std::filesystem::create_directories(cur.parent_path(), ec);
    if (ec) return false;
    std::string tmpl = cur.string() + ".tmp.XXXXXX";
    const int fd = ::mkstemp(tmpl.data());
    if (fd < 0) return false;
    std::size_t off = 0;
    while (off < data.size()) {
        const ssize_t n = ::write(fd, data.data() + off, data.size() - off);
        if (n < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (n == 0) break;
        off += static_cast<std::size_t>(n);
    }
    const bool sync_ok = (off == data.size()) && (::fsync(fd) == 0);
    const bool close_ok = (::close(fd) == 0);
    if (!sync_ok || !close_ok || ::rename(tmpl.c_str(), cur.c_str()) != 0) {
        ::unlink(tmpl.c_str());
        return false;
    }
    return true;
}

std::vector<std::string> PosixCaseInsensitiveVfs::list_dir(std::string_view rel_dir) const {
    std::vector<std::string> names;
    for (auto& entry : list_dir_entries(rel_dir)) {
        names.push_back(std::move(entry.name));
    }
    return names;
}

std::vector<hal::DirEntry> PosixCaseInsensitiveVfs::list_dir_entries(std::string_view rel_dir) const {
    std::vector<hal::DirEntry> out;
    const auto resolved = rel_dir.empty() ? data_root_ : resolve_case_insensitive(rel_dir);
    std::error_code ec;
    if (resolved.empty() || !std::filesystem::is_directory(resolved, ec) || ec) {
        return out;
    }
    for (const auto& entry : std::filesystem::directory_iterator(resolved, ec)) {
        if (ec) break;
        std::error_code dec;
        const bool is_dir = entry.is_directory(dec) && !dec;
        out.push_back(hal::DirEntry{entry.path().filename().string(), is_dir});
    }
    std::sort(out.begin(), out.end(), [](const hal::DirEntry& a, const hal::DirEntry& b) {
        return a.name < b.name;
    });
    return out;
}

DebugSocketServer::DebugSocketServer(std::filesystem::path socket_path)
    : socket_path_(std::move(socket_path)), shadow_(kShadowSize, 0) {}

DebugSocketServer::~DebugSocketServer() {
    close();
}

void DebugSocketServer::allow_ptrace_attach() {
#ifdef PR_SET_PTRACER
    (void)::prctl(PR_SET_PTRACER, PR_SET_PTRACER_ANY, 0, 0, 0);
#endif
}

bool DebugSocketServer::listen() {
    close();
    std::error_code ec;
    if (!socket_path_.parent_path().empty()) {
        std::filesystem::create_directories(socket_path_.parent_path(), ec);
    }
    const int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return false;

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    const std::string sp = socket_path_.string();
    if (sp.size() >= sizeof(addr.sun_path)) {
        ::close(fd);
        return false;
    }
    std::memcpy(addr.sun_path, sp.c_str(), sp.size() + 1);

    if (::bind(fd, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) != 0 ||
        ::listen(fd, 1) != 0) {
        ::close(fd);
        return false;
    }
    listen_fd_ = fd;
    return true;
}

void DebugSocketServer::write_shadow_val(u32 va, const void* src, std::size_t len) {
    if (va < kShadowBase || va - kShadowBase + len > kShadowSize) return;
    std::memcpy(shadow_.data() + (va - kShadowBase), src, len);
}

void DebugSocketServer::sync_shadow(const EngineContext& ctx) {
    std::fill(shadow_.begin(), shadow_.end(), static_cast<u8>(0));
    auto put_i32 = [&](u32 va, i32 v) { write_shadow_val(va, &v, sizeof(v)); };
    auto put_u32 = [&](u32 va, u32 v) { write_shadow_val(va, &v, sizeof(v)); };
    auto put_f64 = [&](u32 va, f64 v) { write_shadow_val(va, &v, sizeof(v)); };

    // Canonical VAs verified in decomp/matching.json and tools/port_state_schema.py.
    put_i32(0x00493734u, ctx.platform.native_stage);
    put_u32(0x0049373Cu, ctx.platform.last_frame_time_ms);
    put_i32(0x00494984u, ctx.platform.timer_frame_rate_estimate);
    put_i32(0x00494990u, ctx.platform.race_paused);
    put_f64(0x00603AD0u, ctx.platform.timer_frame_delta_accumulator);
    put_i32(0x00639394u, ctx.game.main_state);
    put_i32(0x00563C3Cu, ctx.game.menu_state);
    put_i32(0x00563D9Cu, ctx.game.menu_selected);
    put_i32(0x00553290u, ctx.game.race_load_stage);
    put_i32(0x00525E5Cu, ctx.game.in_race);
    put_i32(0x004BE710u, ctx.menu.session.mode);
    put_i32(0x004BE718u, ctx.menu.session.stage);
    put_i32(0x004BE71Cu, ctx.menu.session.ready);
    if (ctx.game.in_race) {
        put_i32(0x00552F10u, ctx.world.settings.multiplayer_mode);
        put_i32(0x00552F18u, ctx.world.timing.active ? 4 : ctx.menu.session.stage);
    }
    put_i32(0x005DAFF0u, ctx.game.is_attract_demo_mode);
    put_i32(0x006192F0u, ctx.game.num_racers);
    put_i32(0x005530DCu, ctx.game.state_flag);
    put_i32(0x0050EF4Cu, ctx.cd.media_present);
    put_i32(0x0050EF50u, ctx.cd.disc_changed);
    put_i32(0x0050EF54u, ctx.cd.current_frame);
    put_i32(0x0050EF5Cu, ctx.cd.current_track);
    put_i32(0x0050EF60u, ctx.cd.is_playing);
    put_i32(0x0050F070u, ctx.cd.track_count);

    // GfxSurfaceRecord (48 bytes) @ 0x0050E778.
    constexpr u32 kSurfVa = 0x0050E778u;
    put_i32(kSurfVa + 0x00u, ctx.primary_surface.active);
    put_i32(kSurfVa + 0x08u, ctx.primary_surface.locked);
    put_i32(kSurfVa + 0x18u, ctx.primary_surface.pitch_bytes);
    put_i32(kSurfVa + 0x1Cu, ctx.primary_surface.width);
    put_i32(kSurfVa + 0x20u, ctx.primary_surface.height);
    put_i32(kSurfVa + 0x24u, ctx.primary_surface.bit_depth);
    put_i32(kSurfVa + 0x28u, ctx.primary_surface.storage_kind);
}

std::string DebugSocketServer::reply(const std::string& line, const EngineContext& ctx) {
    if (line == "SNAPSHOT")
        return "OK " + ctx.to_trace_json(0, "DebugSocket", ctx.platform.last_frame_time_ms) + "\n";
    if (line == "QUIT") return "BYE\n";
    if (line == "SCAN_REGIONS") {
        std::ostringstream os;
        os << "REG " << std::hex << kShadowBase << ' ' << kShadowSize << "\nEND\n";
        return os.str();
    }
    if (line.rfind("READ ", 0) != 0) return "ERR unknown-cmd\n";
    std::istringstream iss(line.substr(5));
    u32 va = 0, len = 0;
    if (!(iss >> std::hex >> va >> std::dec >> len) || !len || len > kShadowSize ||
        va < kShadowBase || va - kShadowBase > kShadowSize - len)
        return "ERR out-of-range\n";
    return "OK " + to_hex(std::span<const u8>(shadow_.data() + (va - kShadowBase), len)) + "\n";
}

bool DebugSocketServer::serve_one(const EngineContext& ctx) {
    if (listen_fd_ < 0) return false;
    const int client = ::accept(listen_fd_, nullptr, nullptr);
    if (client < 0) return false;
    sync_shadow(ctx);
    std::string line;
    char ch;
    while (::recv(client, &ch, 1, 0) == 1 && line.size() < 1024) {
        if (ch == '\r') continue;
        if (ch != '\n') {
            line += ch;
            continue;
        }
        if (!send_all(client, reply(line, ctx)) || line == "QUIT") break;
        line.clear();
    }
    ::close(client);
    return true;
}

// One snapshot per group of commands. A stalled reader cannot stop gameplay.
void DebugSocketServer::poll(const EngineContext& ctx) {
    if (client_ < 0) {
        pollfd listener{listen_fd_, POLLIN, 0};
        if (::poll(&listener, 1, 0) <= 0 || !(listener.revents & POLLIN)) return;
        client_ = ::accept(listen_fd_, nullptr, nullptr);
        if (client_ < 0) return;
        incoming_.clear();
        outgoing_.clear();
        sent_ = 0;
        quitting_ = false;
    }
    auto disconnect = [&] {
        ::close(client_);
        client_ = -1;
    };
    if (outgoing_.empty()) {
        char bytes[1024];
        if (incoming_.find('\n') == std::string::npos) {
            const auto n = ::recv(client_, bytes, sizeof(bytes), MSG_DONTWAIT);
            if (n < 0 && (errno == EAGAIN || errno == EINTR)) return;
            if (n <= 0) return disconnect();
            incoming_.append(bytes, n);
        }
        auto end = incoming_.find('\n');
        if (end == std::string::npos) {
            if (incoming_.size() >= sizeof(bytes)) disconnect();
            return;
        }
        sync_shadow(ctx);
        while (end != std::string::npos && outgoing_.size() < 65536) {
            auto line = incoming_.substr(0, end);
            incoming_.erase(0, end + 1);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            outgoing_ += reply(line, ctx);
            if (line == "QUIT") {
                quitting_ = true;
                break;
            }
            end = incoming_.find('\n');
        }
    }
    const auto n = ::send(client_, outgoing_.data()+sent_, outgoing_.size()-sent_, MSG_NOSIGNAL | MSG_DONTWAIT);
    if (n < 0 && (errno == EAGAIN || errno == EINTR)) return;
    if (n <= 0) return disconnect();
    sent_ += n;
    if (sent_ == outgoing_.size()) {
        outgoing_.clear();
        sent_ = 0;
        if (quitting_) disconnect();
    }
}

void DebugSocketServer::close() {
    if (client_ >= 0) {
        ::close(client_);
        client_ = -1;
    }
    if (listen_fd_ >= 0) {
        ::close(listen_fd_);
        listen_fd_ = -1;
        ::unlink(socket_path_.c_str());
    }
}

} // namespace rd::headless
