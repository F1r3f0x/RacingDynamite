#include "headless_backend.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <regex>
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

bool PosixCaseInsensitiveVfs::read_file(std::string_view rel_path, std::vector<u8>& out) const {
    const auto resolved = resolve_case_insensitive(rel_path);
    if (resolved.empty()) return false;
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
    std::filesystem::path target = user_root_;
    for (const auto& part : split_dos_path(rel_path)) {
        if (part == "." || part == "..") return false;
        target /= part;
    }
    std::error_code ec;
    std::filesystem::create_directories(target.parent_path(), ec);
    if (ec) return false;
    std::ofstream ofs(target, std::ios::binary | std::ios::trunc);
    if (!ofs) return false;
    if (!data.empty()) {
        ofs.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    }
    return static_cast<bool>(ofs);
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

void TocCdAudio::set_tracks(std::vector<hal::CdTrackInfo> tracks, i32 leadout_frame) {
    tracks_ = std::move(tracks);
    leadout_frame_ = leadout_frame;
    media_present_ = !tracks_.empty();
    current_frame_ = tracks_.empty() ? 0 : tracks_.front().start_frame;
    current_track_ = tracks_.empty() ? 0 : tracks_.front().track;
    playing_ = false;
}

bool TocCdAudio::load_toc_json(const std::filesystem::path& toc_json_path) {
    std::ifstream ifs(toc_json_path);
    if (!ifs) return false;
    std::stringstream ss;
    ss << ifs.rdbuf();
    const std::string text = ss.str();

    // Parse kernel_toc section generated by tools/port_cd.py.
    const std::size_t kpos = text.find("\"kernel_toc\"");
    if (kpos == std::string::npos) return false;
    const std::string sub = text.substr(kpos);

    i32 leadout = 0;
    std::smatch lm;
    if (std::regex_search(sub, lm, std::regex(R"RE("leadout_frame"\s*:\s*(\d+))RE"))) {
        leadout = std::stoi(lm[1].str());
    }

    const std::regex track_re(
        R"RE(\{\s*"track"\s*:\s*(\d+)\s*,\s*"ctrl"\s*:\s*(\d+)\s*,\s*"type"\s*:\s*"(data|audio)"\s*,\s*"msf"\s*:\s*"(\d+):(\d+):(\d+)"\s*,\s*"frame"\s*:\s*(\d+)\s*\})RE");
    std::vector<hal::CdTrackInfo> parsed;
    for (std::sregex_iterator it(sub.begin(), sub.end(), track_re), end; it != end; ++it) {
        hal::CdTrackInfo info{};
        info.track = std::stoi((*it)[1].str());
        info.is_data = ((*it)[3].str() == "data");
        info.start_msf.minutes = static_cast<u8>(std::stoi((*it)[4].str()));
        info.start_msf.seconds = static_cast<u8>(std::stoi((*it)[5].str()));
        info.start_msf.frames = static_cast<u8>(std::stoi((*it)[6].str()));
        info.start_frame = std::stoi((*it)[7].str());
        parsed.push_back(info);
    }
    if (parsed.empty()) return false;
    for (std::size_t i = 0; i < parsed.size(); ++i) {
        const i32 next_start = (i + 1 < parsed.size()) ? parsed[i + 1].start_frame : leadout;
        parsed[i].length_frames = next_start - parsed[i].start_frame;
    }
    set_tracks(std::move(parsed), leadout);
    return true;
}

bool TocCdAudio::query_track(i32 track_index_1based, hal::CdTrackInfo& out) const noexcept {
    if (track_index_1based < 1 || static_cast<std::size_t>(track_index_1based) > tracks_.size()) {
        return false;
    }
    out = tracks_[static_cast<std::size_t>(track_index_1based - 1)];
    return true;
}

bool TocCdAudio::play_from_frame(i32 start_frame) {
    if (!media_present_) return false;
    current_frame_ = start_frame;
    current_track_ = 1;
    for (const auto& t : tracks_) {
        if (start_frame >= t.start_frame) {
            current_track_ = t.track;
        }
    }
    playing_ = true;
    return true;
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
    ::unlink(socket_path_.c_str());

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

bool DebugSocketServer::serve_one(const EngineContext& ctx) {
    if (listen_fd_ < 0) return false;
    const int client = ::accept(listen_fd_, nullptr, nullptr);
    if (client < 0) return false;

    sync_shadow(ctx);
    std::string pending;
    char buf[1024];
    bool running = true;
    while (running) {
        const ssize_t n = ::recv(client, buf, sizeof(buf), 0);
        if (n <= 0) break;
        pending.append(buf, static_cast<std::size_t>(n));
        std::size_t nl = 0;
        while ((nl = pending.find('\n')) != std::string::npos) {
            std::string line = pending.substr(0, nl);
            pending.erase(0, nl + 1);
            if (!line.empty() && line.back() == '\r') line.pop_back();

            if (line == "QUIT") {
                send_all(client, "BYE\n");
                running = false;
                break;
            }
            if (line == "SCAN_REGIONS") {
                std::ostringstream os;
                os << "REG " << std::hex << kShadowBase << ' ' << kShadowSize << "\nEND\n";
                send_all(client, os.str());
                continue;
            }
            if (line.rfind("READ ", 0) == 0) {
                std::istringstream iss(line.substr(5));
                u32 va = 0;
                u32 len = 0;
                if (!(iss >> std::hex >> va >> std::dec >> len) || len == 0 ||
                    va < kShadowBase || va - kShadowBase + len > kShadowSize) {
                    send_all(client, "ERR out-of-range\n");
                    continue;
                }
                const auto span = std::span<const u8>(shadow_.data() + (va - kShadowBase), len);
                send_all(client, "OK " + to_hex(span) + "\n");
                continue;
            }
            send_all(client, "ERR unknown-cmd\n");
        }
    }
    ::close(client);
    return true;
}

void DebugSocketServer::close() {
    if (listen_fd_ >= 0) {
        ::close(listen_fd_);
        listen_fd_ = -1;
        ::unlink(socket_path_.c_str());
    }
}

} // namespace rd::headless
