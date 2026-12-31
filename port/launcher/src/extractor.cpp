#include <rd/launcher/extractor.hpp>

#include <rd/assets/tfx_patch.hpp>
#include <rd/core/types.hpp>
#include <rd/launcher/validator.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <map>
#include <nlohmann/json.hpp>
#include <sndfile.h>
#include <sstream>
#include <string_view>
#include <unordered_set>

#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#ifdef __linux__
#include <linux/cdrom.h>
#include <sys/ioctl.h>
#endif

namespace rd::launcher {
namespace {

constexpr int kSectorRaw = 2352;
constexpr int kSectorData = 2048;
constexpr int kFramesPerSec = 75;
constexpr int kSamplesPerSector = 588; // 44100 / 75
constexpr int kCdSampleRate = 44100;

void emit_progress(const ProgressCallback& cb, float fraction, const std::string& stage,
                   const std::string& detail = {}) {
    if (cb) cb({std::clamp(fraction, 0.0f, 1.0f), stage, detail});
}

std::string to_lower_ascii(std::string_view s) {
    std::string out(s);
    for (char& ch : out) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return out;
}

std::string to_upper_ascii(std::string_view s) {
    std::string out(s);
    for (char& ch : out) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    return out;
}

std::string trim_ascii(std::string_view s) {
    std::size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return std::string(s.substr(b, e - b));
}

u32 read_le32(const u8* p) noexcept {
    return u32(p[0]) | (u32(p[1]) << 8) | (u32(p[2]) << 16) | (u32(p[3]) << 24);
}

int msf_to_frames(int mm, int ss, int ff) noexcept {
    return (mm * 60 + ss) * kFramesPerSec + ff;
}

std::string frames_to_msf(int total_frames) {
    if (total_frames < 0) total_frames = 0;
    const int minutes = total_frames / (60 * kFramesPerSec);
    const int rem = total_frames % (60 * kFramesPerSec);
    const int seconds = rem / kFramesPerSec;
    const int frames = rem % kFramesPerSec;
    char buf[32]{};
    std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d", minutes, seconds, frames);
    return buf;
}

std::string format_track_filename(int track, std::string_view ext) {
    char buf[32]{};
    std::snprintf(buf, sizeof(buf), "track%02d", track);
    return std::string(buf) + std::string(ext);
}

void atomic_write_json(const std::filesystem::path& path, const nlohmann::ordered_json& doc) {
    const std::string text = doc.dump(2) + "\n";
    const auto parent = path.parent_path();
    if (!parent.empty()) std::filesystem::create_directories(parent);
    std::string temp = path.string() + ".tmp.XXXXXX";
    const int fd = mkstemp(temp.data());
    if (fd < 0) throw std::runtime_error("Cannot create temporary file: " + path.string());
    std::size_t off = 0;
    while (off < text.size()) {
        const ssize_t n = write(fd, text.data() + off, text.size() - off);
        if (n < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (n == 0) break;
        off += static_cast<std::size_t>(n);
    }
    if (close(fd) != 0 || off != text.size() || rename(temp.c_str(), path.c_str()) != 0) {
        unlink(temp.c_str());
        throw std::runtime_error("Cannot write file: " + path.string());
    }
}

std::filesystem::path find_child_ci(const std::filesystem::path& dir, std::string_view name_lower,
                                    bool want_dir) {
    std::error_code ec;
    if (dir.empty() || !std::filesystem::is_directory(dir, ec)) return {};
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (ec) break;
        const bool is_dir = entry.is_directory(ec);
        if (ec) {
            ec.clear();
            continue;
        }
        if (is_dir != want_dir) continue;
        if (to_lower_ascii(entry.path().filename().string()) == name_lower) {
            return entry.path();
        }
    }
    return {};
}

std::filesystem::path resolve_relative_ci(const std::filesystem::path& base,
                                          std::string_view rel_win) {
    std::filesystem::path cur = base;
    std::size_t pos = 0;
    while (pos < rel_win.size()) {
        while (pos < rel_win.size() && (rel_win[pos] == '/' || rel_win[pos] == '\\')) ++pos;
        if (pos >= rel_win.size()) break;
        std::size_t end = pos;
        while (end < rel_win.size() && rel_win[end] != '/' && rel_win[end] != '\\') ++end;
        const std::string part(rel_win.substr(pos, end - pos));
        pos = end;
        if (part == "." || part.empty()) continue;
        if (part == "..") return {};
        const auto part_lower = to_lower_ascii(part);
        std::error_code ec;
        const auto direct = cur / part;
        if (std::filesystem::exists(direct, ec)) {
            cur = direct;
            continue;
        }
        bool matched = false;
        if (std::filesystem::is_directory(cur, ec)) {
            for (const auto& entry : std::filesystem::directory_iterator(cur, ec)) {
                if (ec) break;
                if (to_lower_ascii(entry.path().filename().string()) == part_lower) {
                    cur = entry.path();
                    matched = true;
                    break;
                }
            }
        }
        if (!matched) return {};
    }
    return cur;
}

bool should_skip_game_file(std::string_view filename) {
    const std::string upper = to_upper_ascii(filename);
    auto ends_with = [&](std::string_view suffix) {
        return upper.size() >= suffix.size() &&
               upper.compare(upper.size() - suffix.size(), suffix.size(), suffix) == 0;
    };
    if (ends_with(".EXE") || ends_with(".DLL") || ends_with(".BAT")) return true;
    if (ends_with(".INF") && upper != "ENGINE.INF") return true;
    return false;
}

bool is_supported_audio_ext(std::string_view ext_lower) noexcept {
    return ext_lower == ".flac" || ext_lower == ".ogg" || ext_lower == ".wav" ||
           ext_lower == ".mp3";
}

int audio_ext_priority(std::string_view ext_lower) noexcept {
    if (ext_lower == ".flac") return 0;
    if (ext_lower == ".ogg") return 1;
    if (ext_lower == ".wav") return 2;
    if (ext_lower == ".mp3") return 3;
    return 999;
}

int match_track_number(std::string_view stem) {
    const std::string lower = to_lower_ascii(stem);
    auto parse_digits = [](std::string_view sv) -> int {
        if (sv.empty() || sv.size() > 2) return -1;
        int val = 0;
        for (char c : sv) {
            if (!std::isdigit(static_cast<unsigned char>(c))) return -1;
            val = val * 10 + (c - '0');
        }
        return val;
    };
    if (int n = parse_digits(lower); n >= 0) return n;
    for (std::string_view prefix : {"track", "ignition"}) {
        if (lower.size() > prefix.size() && lower.compare(0, prefix.size(), prefix) == 0) {
            std::string_view rest = std::string_view(lower).substr(prefix.size());
            if (!rest.empty() && (rest[0] == '_' || rest[0] == '-')) rest.remove_prefix(1);
            if (int n = parse_digits(rest); n >= 0) return n;
        }
    }
    return -1;
}

// ---------------------------------------------------------------------------
// ISO-9660 + raw 2352-byte Mode1/Mode2 reader
// ---------------------------------------------------------------------------

struct IsoGeometry {
    int sector_size = kSectorData;
    int header_offset = 0;
};

bool pread_exact(int fd, u8* dst, std::size_t len, off_t offset) {
    std::size_t done = 0;
    while (done < len) {
        const ssize_t n = pread(fd, dst + done, len - done, offset + static_cast<off_t>(done));
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        if (n == 0) return false;
        done += static_cast<std::size_t>(n);
    }
    return true;
}

bool has_cd001(const u8* sector) noexcept {
    static constexpr u8 kMagic[6] = {0x01, 'C', 'D', '0', '0', '1'};
    return std::memcmp(sector, kMagic, 6) == 0;
}

bool detect_iso_geometry_fd(int fd, IsoGeometry& out) {
    std::array<u8, 6> magic{};
    // Standard 2048-byte ISO-9660 (also works directly on Linux /dev/sr* block devices).
    if (pread_exact(fd, magic.data(), magic.size(), off_t(16) * kSectorData) &&
        has_cd001(magic.data())) {
        out = {kSectorData, 0};
        return true;
    }
    // Raw 2352-byte MODE1/2352 (12-byte sync + 4-byte header = 16-byte offset).
    if (pread_exact(fd, magic.data(), magic.size(), off_t(16) * kSectorRaw + 16) &&
        has_cd001(magic.data())) {
        out = {kSectorRaw, 16};
        return true;
    }
    // Raw 2352-byte MODE2/2352 XA (12-byte sync + 4-byte header + 8-byte subheader = 24-byte offset).
    if (pread_exact(fd, magic.data(), magic.size(), off_t(16) * kSectorRaw + 24) &&
        has_cd001(magic.data())) {
        out = {kSectorRaw, 24};
        return true;
    }
    return false;
}

bool read_iso_sector(int fd, const IsoGeometry& geom, u64 lba, u8* out2048) {
    if (lba > static_cast<u64>(std::numeric_limits<off_t>::max() / geom.sector_size)) {
        return false;
    }
    const off_t offset = static_cast<off_t>(lba) * geom.sector_size + geom.header_offset;
    return pread_exact(fd, out2048, kSectorData, offset);
}

bool clean_iso_name(std::string_view raw, std::string& out) {
    if (raw.empty() || (raw.size() == 1 && (raw[0] == '\0' || raw[0] == '\x01'))) {
        return false;
    }
    const std::size_t semi = raw.find(';');
    std::string_view name = semi == std::string_view::npos ? raw : raw.substr(0, semi);
    if (!name.empty() && name.back() == '.') name.remove_suffix(1);
    if (name.empty() || name == "." || name == "..") return false;
    for (char ch : name) {
        const unsigned char u = static_cast<unsigned char>(ch);
        if (u < 0x20u || u == 0x7Fu || ch == '/' || ch == '\\') {
            return false;
        }
    }
    out.assign(name);
    return true;
}

bool extract_iso_fd(int fd, const std::filesystem::path& data_out, int& extracted_files,
                    std::string& error, const ProgressCallback& progress, float p_start,
                    float p_end, const std::atomic<bool>* cancel = nullptr) {
    constexpr int kMaxDepth = 32;
    constexpr int kMaxFiles = 8192;
    constexpr u64 kMaxTotalBytes = 1536ull * 1024ull * 1024ull;

    IsoGeometry geom{};
    if (!detect_iso_geometry_fd(fd, geom)) {
        error = "Primary Volume Descriptor (CD001) not found. Invalid ISO/BIN/GOG image.";
        return false;
    }
    std::array<u8, kSectorData> pvd{};
    if (!read_iso_sector(fd, geom, 16, pvd.data())) {
        error = "Failed to read ISO Primary Volume Descriptor.";
        return false;
    }
    const u32 root_lba = read_le32(pvd.data() + 156 + 2);
    const u32 root_len = read_le32(pvd.data() + 156 + 10);
    if (root_len == 0 || root_len > 16u * 1024u * 1024u) {
        error = "Invalid ISO root directory extent length.";
        return false;
    }

    std::error_code ec;
    std::filesystem::create_directories(data_out, ec);
    if (ec) {
        error = "Cannot create output data directory: " + ec.message();
        return false;
    }

    struct DirTask {
        u32 lba = 0;
        u32 len = 0;
        int depth = 0;
        std::filesystem::path dest;
    };
    std::vector<DirTask> stack;
    std::unordered_set<u64> visited_dirs;
    stack.push_back({root_lba, root_len, 0, data_out});
    visited_dirs.insert((static_cast<u64>(root_lba) << 32) | static_cast<u64>(root_len));
    int dirs_done = 0;
    u64 total_bytes = 0;

    std::vector<u8> dir_buf;
    std::array<u8, kSectorData> file_sector{};

    while (!stack.empty()) {
        if (cancel && cancel->load(std::memory_order_relaxed)) {
            error = "Extraction cancelled.";
            return false;
        }
        const DirTask task = std::move(stack.back());
        stack.pop_back();
        const u32 sectors = (task.len + kSectorData - 1u) / kSectorData;
        dir_buf.resize(std::size_t(sectors) * kSectorData);
        for (u32 s = 0; s < sectors; ++s) {
            if (!read_iso_sector(fd, geom, static_cast<u64>(task.lba) + s,
                                 dir_buf.data() + std::size_t(s) * kSectorData)) {
                error = "Short read reading ISO directory at LBA " +
                        std::to_string(static_cast<u64>(task.lba) + s);
                return false;
            }
        }
        dir_buf.resize(task.len);

        std::size_t offset = 0;
        while (offset < dir_buf.size()) {
            const u8 rec_len = dir_buf[offset];
            if (rec_len == 0) {
                const std::size_t next_sec = ((offset / kSectorData) + 1u) * kSectorData;
                if (next_sec >= dir_buf.size()) break;
                offset = next_sec;
                continue;
            }
            if (rec_len < 34 || offset + rec_len > dir_buf.size()) {
                error = "Corrupt ISO directory record.";
                return false;
            }
            const u8* rec = dir_buf.data() + offset;
            const u32 ext_lba = read_le32(rec + 2);
            const u32 data_len = read_le32(rec + 10);
            const u8 flags = rec[25];
            const u8 name_len = rec[32];
            if (33u + name_len > rec_len) {
                error = "Truncated ISO directory record name.";
                return false;
            }
            const std::string_view raw_name(reinterpret_cast<const char*>(rec + 33), name_len);
            std::string name;
            if (clean_iso_name(raw_name, name)) {
                const bool is_dir = (flags & 0x02u) != 0;
                if (is_dir) {
                    if (to_upper_ascii(name) != "DIRECTX") {
                        if (task.depth + 1 > kMaxDepth) {
                            error = "ISO directory nesting exceeds safety limit.";
                            return false;
                        }
                        const u64 dkey =
                            (static_cast<u64>(ext_lba) << 32) | static_cast<u64>(data_len);
                        if (data_len > 0 && data_len <= 16u * 1024u * 1024u &&
                            visited_dirs.insert(dkey).second) {
                            const auto child_dir = task.dest / name;
                            std::filesystem::create_directories(child_dir, ec);
                            if (ec) {
                                error = "Cannot create directory " + child_dir.string() + ": " +
                                        ec.message();
                                return false;
                            }
                            stack.push_back({ext_lba, data_len, task.depth + 1, child_dir});
                        }
                    }
                } else if (!should_skip_game_file(name)) {
                    if (extracted_files >= kMaxFiles ||
                        total_bytes > kMaxTotalBytes ||
                        static_cast<u64>(data_len) > kMaxTotalBytes - total_bytes) {
                        error = "ISO extraction exceeds safety limits.";
                        return false;
                    }
                    const auto dest_file = task.dest / name;
                    std::filesystem::create_directories(dest_file.parent_path(), ec);
                    std::ofstream out(dest_file, std::ios::binary | std::ios::trunc);
                    if (!out) {
                        error = "Cannot create extracted file: " + dest_file.string();
                        return false;
                    }
                    u32 remaining = data_len;
                    u32 s = 0;
                    while (remaining > 0) {
                        if (cancel && cancel->load(std::memory_order_relaxed)) {
                            error = "Extraction cancelled.";
                            return false;
                        }
                        if (!read_iso_sector(fd, geom, static_cast<u64>(ext_lba) + s,
                                             file_sector.data())) {
                            error = "Short read extracting " + dest_file.string();
                            return false;
                        }
                        const u32 take = std::min<u32>(remaining, kSectorData);
                        out.write(reinterpret_cast<const char*>(file_sector.data()),
                                  static_cast<std::streamsize>(take));
                        if (!out) {
                            error = "Write error extracting " + dest_file.string();
                            return false;
                        }
                        remaining -= take;
                        ++s;
                    }
                    out.close();
                    if (!out) {
                        error = "Failed closing extracted file: " + dest_file.string();
                        return false;
                    }
                    total_bytes += data_len;
                    ++extracted_files;
                }
            }
            offset += rec_len;
        }
        ++dirs_done;
        const float denom = static_cast<float>(dirs_done + stack.size() + 1);
        emit_progress(progress, p_start + (p_end - p_start) * (static_cast<float>(dirs_done) / denom),
                      "Extracting game data", std::to_string(extracted_files) + " files extracted");
    }
    return true;
}

bool extract_iso_file(const std::filesystem::path& image_path, const std::filesystem::path& data_out,
                      int& extracted_files, std::string& error, const ProgressCallback& progress,
                      float p_start, float p_end, const std::atomic<bool>* cancel = nullptr) {
    const int fd = open(image_path.c_str(), O_RDONLY);
    if (fd < 0) {
        error = "Cannot open disc image: " + image_path.string() + " (" + std::strerror(errno) + ")";
        return false;
    }
    const bool ok =
        extract_iso_fd(fd, data_out, extracted_files, error, progress, p_start, p_end, cancel);
    close(fd);
    return ok;
}

// ---------------------------------------------------------------------------
// CUE / INS parser
// ---------------------------------------------------------------------------

struct CueTrack {
    int track = 0;
    std::string mode;
    int pregap_frames = 0;
    std::filesystem::path file_path;
    int file_index = -1;
    std::map<std::string, int> index_sectors;
    std::map<std::string, std::string> index_msf;
    int file_start_sector = 0;
    int file_end_sector = 0;
    int sector_count = 0;
    std::string duration_msf;
};

struct CueSheet {
    std::vector<std::filesystem::path> files;
    std::vector<CueTrack> tracks;
};

bool parse_msf(std::string_view token, int& out_frames, std::string& out_msf) {
    int mm = 0, ss = 0, ff = 0, consumed = 0;
    std::string copy(token);
    if (std::sscanf(copy.c_str(), "%d:%d:%d%n", &mm, &ss, &ff, &consumed) != 3 ||
        static_cast<std::size_t>(consumed) != copy.size()) {
        return false;
    }
    if (mm < 0 || mm > 999 || ss < 0 || ss >= 60 || ff < 0 || ff >= kFramesPerSec) return false;
    out_frames = msf_to_frames(mm, ss, ff);
    char buf[32]{};
    std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d", mm, ss, ff);
    out_msf = buf;
    return true;
}

bool parse_cue_sheet(const std::filesystem::path& cue_path, CueSheet& out, std::string& error) {
    std::ifstream input(cue_path);
    if (!input) {
        error = "Cannot open CUE/INS file: " + cue_path.string();
        return false;
    }
    const auto base = cue_path.parent_path();
    out = CueSheet{};
    int cur_file_idx = -1;
    std::filesystem::path cur_file_path;
    CueTrack current{};
    bool has_current = false;

    std::string line;
    while (std::getline(input, line)) {
        const std::string t = trim_ascii(line);
        if (t.empty()) continue;
        std::istringstream iss(t);
        std::string cmd;
        iss >> cmd;
        const std::string cmd_u = to_upper_ascii(cmd);
        if (cmd_u == "FILE") {
            std::string filename;
            if (iss >> std::ws && iss.peek() == '"') {
                iss.get();
                std::getline(iss, filename, '"');
            } else {
                iss >> filename;
            }
            if (filename.empty()) {
                error = "Malformed FILE entry in " + cue_path.string();
                return false;
            }
            const auto resolved = resolve_relative_ci(base, filename);
            if (resolved.empty()) {
                error = "CUE/INS referenced file not found: " + filename;
                return false;
            }
            cur_file_idx = static_cast<int>(out.files.size());
            out.files.push_back(resolved);
            cur_file_path = resolved;
        } else if (cmd_u == "TRACK") {
            if (cur_file_idx < 0) {
                error = "TRACK appears before FILE in " + cue_path.string();
                return false;
            }
            if (has_current) out.tracks.push_back(current);
            int num = 0;
            std::string mode;
            if (!(iss >> num >> mode) || num < 1 || num > 99) {
                error = "Malformed TRACK entry in " + cue_path.string();
                return false;
            }
            current = CueTrack{};
            current.track = num;
            current.mode = to_upper_ascii(mode);
            current.file_path = cur_file_path;
            current.file_index = cur_file_idx;
            has_current = true;
        } else if (cmd_u == "PREGAP" && has_current) {
            std::string tok, norm;
            if (iss >> tok) parse_msf(tok, current.pregap_frames, norm);
        } else if (cmd_u == "INDEX" && has_current) {
            int idx_num = 0;
            std::string tok, norm;
            int frames = 0;
            if ((iss >> idx_num >> tok) && parse_msf(tok, frames, norm)) {
                char key[8]{};
                std::snprintf(key, sizeof(key), "%02d", idx_num);
                current.index_sectors[key] = frames;
                current.index_msf[key] = norm;
            }
        }
    }
    if (has_current) out.tracks.push_back(current);
    if (out.files.empty() || out.tracks.empty()) {
        error = "CUE/INS sheet contains no valid FILE/TRACK entries.";
        return false;
    }

    // For single-FILE mixed-mode CUE sheets, compute exact sector ranges.
    if (out.files.size() == 1) {
        std::error_code ec;
        const auto bin_size = std::filesystem::file_size(out.files[0], ec);
        if (ec || bin_size == 0 || (bin_size % kSectorRaw) != 0) {
            error = "BIN file size is not a multiple of 2352 bytes: " + out.files[0].string();
            return false;
        }
        const int total_sectors = static_cast<int>(bin_size / kSectorRaw);
        for (std::size_t i = 0; i < out.tracks.size(); ++i) {
            auto& tr = out.tracks[i];
            const auto it01 = tr.index_sectors.find("01");
            if (it01 == tr.index_sectors.end()) {
                error = "Track " + std::to_string(tr.track) + " missing INDEX 01.";
                return false;
            }
            const int start = it01->second;
            int end = total_sectors;
            if (i + 1 < out.tracks.size()) {
                const auto& nxt = out.tracks[i + 1];
                const auto nxt00 = nxt.index_sectors.find("00");
                if (nxt00 != nxt.index_sectors.end()) {
                    end = nxt00->second;
                } else {
                    const auto nxt01 = nxt.index_sectors.find("01");
                    if (nxt01 != nxt.index_sectors.end()) end = nxt01->second;
                }
            }
            if (start < 0 || end <= start || end > total_sectors) {
                error = "Track " + std::to_string(tr.track) + " has invalid sector range.";
                return false;
            }
            tr.file_start_sector = start;
            tr.file_end_sector = end;
            tr.sector_count = end - start;
            tr.duration_msf = frames_to_msf(tr.sector_count);
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// Music folder importer (TocCdAudio-compatible)
// ---------------------------------------------------------------------------

bool import_audio_file_list(const std::vector<std::pair<int, std::filesystem::path>>& track_map,
                            const std::filesystem::path& out_dir, int& music_tracks_out,
                            std::filesystem::path& music_dir_out,
                            std::filesystem::path& toc_path_out,
                            std::vector<std::string>& warnings, std::string& error,
                            const ProgressCallback& progress, float p_start, float p_end) {
    music_tracks_out = 0;
    if (track_map.empty()) return true;

    const auto music_dir = out_dir / "music";
    std::error_code ec;
    std::filesystem::create_directories(music_dir, ec);
    if (ec) {
        error = "Cannot create music directory: " + ec.message();
        return false;
    }

    bool all_toc_safe = true;
    nlohmann::ordered_json kt_tracks = nlohmann::ordered_json::array();
    nlohmann::ordered_json m_tracks = nlohmann::ordered_json::array();

    constexpr int kDataStart = 150;
    constexpr int kDataLen = 150;
    kt_tracks.push_back({{"track", 1}, {"type", "data"}, {"msf", frames_to_msf(kDataStart)},
                         {"frame", kDataStart}});
    int cursor = kDataStart + kDataLen;
    int expected_track = 2;

    for (std::size_t idx = 0; idx < track_map.size(); ++idx) {
        const auto& [tnum, src_path] = track_map[idx];
        const std::string ext_lower = to_lower_ascii(src_path.extension().string());
        const auto dest = music_dir / format_track_filename(tnum, ext_lower);
        emit_progress(progress,
                      p_start + (p_end - p_start) *
                                    (static_cast<float>(idx) / static_cast<float>(track_map.size())),
                      "Importing soundtrack", src_path.filename().string());

        std::filesystem::copy_file(src_path, dest, std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) {
            error = "Cannot copy audio track " + src_path.string() + ": " + ec.message();
            return false;
        }

        SF_INFO info{};
        SNDFILE* sf = sf_open(dest.c_str(), SFM_READ, &info);
        if (!sf || (info.channels != 1 && info.channels != 2) || info.samplerate <= 0 ||
            info.frames <= 0) {
            if (sf) sf_close(sf);
            warnings.push_back("Skipped unreadable audio file: " + src_path.filename().string());
            std::filesystem::remove(dest, ec);
            continue;
        }
        sf_close(sf);

        if (tnum != expected_track) all_toc_safe = false;
        ++expected_track;

        const i64 frames_44k = (i64(info.frames) * kCdSampleRate + info.samplerate - 1) / info.samplerate;
        const int len_frames = std::max(1, static_cast<int>((frames_44k + kSamplesPerSector - 1) / kSamplesPerSector));

        // Match TocCdAudio::select_track strict FLAC alignment rule (cd_audio.cpp:284-288).
        if (info.format == (SF_FORMAT_FLAC | SF_FORMAT_PCM_16) &&
            info.samplerate == kCdSampleRate && info.channels == 2) {
            if ((info.frames % kSamplesPerSector) != 0) {
                all_toc_safe = false;
            }
        }

        kt_tracks.push_back({{"track", tnum}, {"type", "audio"}, {"msf", frames_to_msf(cursor)},
                             {"frame", cursor}});
        m_tracks.push_back({{"track", tnum},
                            {"file", "music/" + dest.filename().string()},
                            {"sample_rate", info.samplerate},
                            {"sample_frames", info.frames},
                            {"duration_seconds",
                             static_cast<double>(info.frames) / static_cast<double>(info.samplerate)}});
        cursor += len_frames;
        ++music_tracks_out;
    }

    if (music_tracks_out > 0) {
        music_dir_out = music_dir;
        if (all_toc_safe) {
            nlohmann::ordered_json toc;
            toc["schema_version"] = 1;
            toc["kernel_toc"] = {
                {"leadout_frame", cursor},
                {"tracks", kt_tracks},
            };
            toc["music_tracks"] = m_tracks;
            const auto toc_path = out_dir / "toc.json";
            atomic_write_json(toc_path, toc);
            toc_path_out = toc_path;
        } else {
            warnings.push_back("Soundtrack imported for direct music_dir streaming (toc.json skipped for non-sector-aligned FLAC or gapped track numbers).");
        }
    }
    return true;
}

bool import_music_dir(const std::filesystem::path& src_music, const std::filesystem::path& out_dir,
                      int& music_tracks_out, std::filesystem::path& music_dir_out,
                      std::filesystem::path& toc_path_out, std::vector<std::string>& warnings,
                      std::string& error, const ProgressCallback& progress, float p_start,
                      float p_end) {
    std::error_code ec;
    if (src_music.empty() || !std::filesystem::is_directory(src_music, ec)) return true;

    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::directory_iterator(src_music, ec)) {
        if (ec || !entry.is_regular_file(ec)) continue;
        if (is_supported_audio_ext(to_lower_ascii(entry.path().extension().string()))) {
            files.push_back(entry.path());
        }
    }
    if (files.empty()) return true;
    std::sort(files.begin(), files.end());

    std::map<int, std::filesystem::path> mapped;
    for (const auto& p : files) {
        const int tnum = match_track_number(p.stem().string());
        if (tnum >= 2 && tnum <= 99) {
            auto it = mapped.find(tnum);
            if (it == mapped.end() ||
                audio_ext_priority(to_lower_ascii(p.extension().string())) <
                    audio_ext_priority(to_lower_ascii(it->second.extension().string()))) {
                mapped[tnum] = p;
            }
        }
    }

    std::vector<std::pair<int, std::filesystem::path>> ordered;
    if (!mapped.empty()) {
        for (const auto& kv : mapped) ordered.push_back(kv);
    } else {
        int next = 2;
        for (const auto& p : files) {
            if (next > 99) break;
            ordered.emplace_back(next++, p);
        }
    }
    return import_audio_file_list(ordered, out_dir, music_tracks_out, music_dir_out, toc_path_out,
                                  warnings, error, progress, p_start, p_end);
}

// ---------------------------------------------------------------------------
// Directory copy helper (mounted CD / extracted folder)
// ---------------------------------------------------------------------------

bool copy_game_directory(const std::filesystem::path& src_dir, const std::filesystem::path& data_out,
                         int& extracted_files, std::string& error,
                         const ProgressCallback& progress, float p_start, float p_end) {
    static constexpr const char* kTargetDirs[] = {
        "levels", "cars", "fonts", "baltazar", "general", "sound", "ghosts"
    };
    std::error_code ec;
    std::filesystem::create_directories(data_out, ec);
    if (ec) {
        error = "Cannot create output data directory: " + ec.message();
        return false;
    }

    auto has_target_ext = [](std::string_view fname_upper) {
        auto ew = [&](std::string_view s) {
            return fname_upper.size() >= s.size() &&
                   fname_upper.compare(fname_upper.size() - s.size(), s.size(), s) == 0;
        };
        return ew(".PIC") || ew(".DAT") || ew(".COL") || ew(".LFT") || ew(".TAB") ||
               ew(".TGA") || ew(".ICO") || fname_upper == "README.TXT";
    };

    std::vector<std::pair<std::filesystem::path, std::filesystem::path>> copy_list;
    for (const auto& entry : std::filesystem::directory_iterator(src_dir, ec)) {
        if (ec) break;
        const auto name = entry.path().filename().string();
        const auto lower = to_lower_ascii(name);
        if (entry.is_directory(ec)) {
            bool wanted = false;
            for (const char* td : kTargetDirs) {
                if (lower == td) {
                    wanted = true;
                    break;
                }
            }
            if (!wanted) continue;
            for (const auto& sub : std::filesystem::recursive_directory_iterator(entry.path(), ec)) {
                if (ec || !sub.is_regular_file(ec)) continue;
                const auto sub_name = sub.path().filename().string();
                if (should_skip_game_file(sub_name)) continue;
                // Preserve the directory entry name even for a symlink to
                // another tree. relative() would resolve it to a path with '..'.
                const auto rel = sub.path().lexically_relative(src_dir);
                copy_list.emplace_back(sub.path(), data_out / rel);
            }
        } else if (entry.is_regular_file(ec)) {
            if (has_target_ext(to_upper_ascii(name))) {
                copy_list.emplace_back(entry.path(), data_out / name);
            }
        }
    }

    for (std::size_t i = 0; i < copy_list.size(); ++i) {
        const auto& [src, dst] = copy_list[i];
        std::filesystem::create_directories(dst.parent_path(), ec);
        std::filesystem::copy_file(src, dst, std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) {
            error = "Failed copying " + src.string() + ": " + ec.message();
            return false;
        }
        ++extracted_files;
        emit_progress(progress,
                      p_start + (p_end - p_start) *
                                    (static_cast<float>(i + 1) / static_cast<float>(copy_list.size())),
                      "Copying game data", std::to_string(extracted_files) + " files copied");
    }
    return true;
}

// ---------------------------------------------------------------------------
// Single-FILE CUE/BIN extraction (data + FLAC audio + toc.json)
// ---------------------------------------------------------------------------

bool extract_single_bin_cue(const std::filesystem::path& cue_path, const CueSheet& cue,
                            const std::filesystem::path& out_dir, ExtractResult& res,
                            const ProgressCallback& progress) {
    const auto& bin_path = cue.files[0];
    const auto data_dir = out_dir / "data";
    const auto music_dir = out_dir / "music";
    emit_progress(progress, 0.05f, "Extracting Track 01 data", bin_path.filename().string());
    if (!extract_iso_file(bin_path, data_dir, res.extracted_files, res.error, progress, 0.05f, 0.35f)) {
        return false;
    }
    res.data_dir = data_dir;

    std::vector<const CueTrack*> audio_tracks;
    for (const auto& tr : cue.tracks) {
        if (tr.mode == "AUDIO") audio_tracks.push_back(&tr);
    }

    std::ifstream bin(bin_path, std::ios::binary);
    if (!bin) {
        res.error = "Cannot open BIN file for audio extraction: " + bin_path.string();
        return false;
    }

    nlohmann::ordered_json cue_tracks_json = nlohmann::ordered_json::array();
    for (const auto& tr : cue.tracks) {
        nlohmann::ordered_json idxs;
        for (const auto& [k, sec] : tr.index_sectors) {
            idxs[k] = {{"msf", tr.index_msf.at(k)}, {"sector", sec}};
        }
        cue_tracks_json.push_back({
            {"track", tr.track},
            {"mode", tr.mode},
            {"pregap_frames", tr.pregap_frames},
            {"indexes", idxs},
            {"file_start_sector", tr.file_start_sector},
            {"file_end_sector", tr.file_end_sector},
            {"sector_count", tr.sector_count},
            {"duration_msf", tr.duration_msf},
        });
    }

    nlohmann::ordered_json music_tracks_json = nlohmann::ordered_json::array();
    if (!audio_tracks.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(music_dir, ec);
        if (ec) {
            res.error = "Cannot create music directory: " + ec.message();
            return false;
        }
        std::vector<u8> raw_buf(std::size_t(kSectorRaw) * 32);
        std::array<u8, kSectorRaw> db_sector{};
        db_sector.fill(0xDBu);
        std::vector<i16> pcm_buf(std::size_t(kSamplesPerSector) * 2 * 32);

        for (std::size_t i = 0; i < audio_tracks.size(); ++i) {
            const CueTrack& tr = *audio_tracks[i];
            const auto flac_path = music_dir / format_track_filename(tr.track, ".flac");
            const float t0 = 0.35f + 0.60f * (static_cast<float>(i) / static_cast<float>(audio_tracks.size()));
            emit_progress(progress, t0, "Encoding audio track", flac_path.filename().string());

            SF_INFO info{};
            info.samplerate = kCdSampleRate;
            info.channels = 2;
            info.format = SF_FORMAT_FLAC | SF_FORMAT_PCM_16;
            SNDFILE* sf = sf_open(flac_path.c_str(), SFM_WRITE, &info);
            if (!sf) {
                res.error = "Cannot create FLAC file: " + flac_path.string();
                return false;
            }

            const std::streamoff start_off = static_cast<std::streamoff>(tr.file_start_sector) * kSectorRaw;
            bin.seekg(start_off);
            int remaining = tr.sector_count;
            int bad_db = 0;
            while (remaining > 0) {
                const int batch = std::min(remaining, 32);
                const std::size_t bytes = std::size_t(batch) * kSectorRaw;
                if (!bin.read(reinterpret_cast<char*>(raw_buf.data()), static_cast<std::streamsize>(bytes))) {
                    sf_close(sf);
                    res.error = "Short read extracting audio track " + std::to_string(tr.track);
                    return false;
                }
                for (int s = 0; s < batch; ++s) {
                    if (std::memcmp(raw_buf.data() + std::size_t(s) * kSectorRaw,
                                    db_sector.data(), kSectorRaw) == 0) {
                        ++bad_db;
                    }
                }
                const std::size_t sample_count = bytes / 2;
                std::memcpy(pcm_buf.data(), raw_buf.data(), bytes);
                const sf_count_t frames = static_cast<sf_count_t>(sample_count / 2);
                if (sf_writef_short(sf, pcm_buf.data(), frames) != frames) {
                    sf_close(sf);
                    res.error = "FLAC write error on track " + std::to_string(tr.track);
                    return false;
                }
                remaining -= batch;
            }
            sf_close(sf);

            if (bad_db > 0) {
                res.warnings.push_back("Track " + std::to_string(tr.track) + " contains " +
                                       std::to_string(bad_db) + " 0xDB dump-error sectors.");
            }
            const i64 sample_frames = i64(tr.sector_count) * kSamplesPerSector;
            music_tracks_json.push_back({
                {"track", tr.track},
                {"file", "music/" + flac_path.filename().string()},
                {"file_start_sector", tr.file_start_sector},
                {"file_end_sector", tr.file_end_sector},
                {"sector_count", tr.sector_count},
                {"cue_index01_msf", tr.index_msf.at("01")},
                {"duration_msf", tr.duration_msf},
                {"pcm_bytes", i64(tr.sector_count) * kSectorRaw},
                {"sample_frames", sample_frames},
                {"duration_seconds", static_cast<double>(sample_frames) / double(kCdSampleRate)},
            });
            ++res.music_tracks;
        }
        res.music_dir = music_dir;
    }

    nlohmann::ordered_json toc;
    toc["schema_version"] = 1;
    toc["source"] = "cue:" + cue_path.filename().string();
    toc["cue_tracks"] = cue_tracks_json;
    toc["music_tracks"] = music_tracks_json;
    const auto toc_path = out_dir / "toc.json";
    atomic_write_json(toc_path, toc);
    res.toc_path = toc_path;
    res.ok = true;
    return true;
}

// ---------------------------------------------------------------------------
// Optical drive helpers (Linux)
// ---------------------------------------------------------------------------

std::filesystem::path find_mountpoint_for_device(const std::filesystem::path& dev_path) {
#ifdef __linux__
    std::ifstream mounts("/proc/mounts");
    std::string dev, mp, rest;
    while (mounts >> dev >> mp) {
        std::getline(mounts, rest);
        if (dev == dev_path.string()) {
            std::error_code ec;
            if (std::filesystem::is_directory(mp, ec)) return mp;
        }
    }
#else
    (void)dev_path;
#endif
    return {};
}

bool extract_optical_drive(const std::filesystem::path& dev_path,
                           const std::filesystem::path& out_dir, ExtractResult& res,
                           const ProgressCallback& progress) {
#ifdef __linux__
    const int fd = open(dev_path.c_str(), O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        res.error = "Cannot open optical drive " + dev_path.string() + ": " + std::strerror(errno);
        return false;
    }

    struct cdrom_tochdr hdr{};
    if (ioctl(fd, CDROMREADTOCHDR, &hdr) != 0) {
        res.error = "CDROMREADTOCHDR failed on " + dev_path.string() + ": " + std::strerror(errno);
        close(fd);
        return false;
    }

    struct KernelTrack {
        int track = 0;
        bool is_data = false;
        int frame = 0;
        std::string msf;
    };
    std::vector<KernelTrack> tracks;
    for (int t = hdr.cdth_trk0; t <= hdr.cdth_trk1; ++t) {
        struct cdrom_tocentry ent{};
        ent.cdte_track = static_cast<__u8>(t);
        ent.cdte_format = CDROM_MSF;
        if (ioctl(fd, CDROMREADTOCENTRY, &ent) != 0) {
            res.error = "CDROMREADTOCENTRY failed for track " + std::to_string(t);
            close(fd);
            return false;
        }
        const auto& m = ent.cdte_addr.msf;
        const int frame = msf_to_frames(m.minute, m.second, m.frame);
        const bool is_data = (ent.cdte_ctrl & CDROM_DATA_TRACK) != 0;
        tracks.push_back({t, is_data, frame, frames_to_msf(frame)});
    }
    struct cdrom_tocentry lead{};
    lead.cdte_track = CDROM_LEADOUT;
    lead.cdte_format = CDROM_MSF;
    if (ioctl(fd, CDROMREADTOCENTRY, &lead) != 0) {
        res.error = "CDROMREADTOCENTRY failed for leadout.";
        close(fd);
        return false;
    }
    const int leadout_frame =
        msf_to_frames(lead.cdte_addr.msf.minute, lead.cdte_addr.msf.second, lead.cdte_addr.msf.frame);

    const auto data_dir = out_dir / "data";
    const auto mp = find_mountpoint_for_device(dev_path);
    if (!mp.empty()) {
        emit_progress(progress, 0.05f, "Copying mounted CD data", mp.string());
        if (!copy_game_directory(mp, data_dir, res.extracted_files, res.error, progress, 0.05f, 0.35f)) {
            close(fd);
            return false;
        }
    } else {
        emit_progress(progress, 0.05f, "Reading ISO-9660 from optical drive", dev_path.string());
        if (!extract_iso_fd(fd, data_dir, res.extracted_files, res.error, progress, 0.05f, 0.35f)) {
            close(fd);
            return false;
        }
    }
    res.data_dir = data_dir;

    nlohmann::ordered_json kt_tracks = nlohmann::ordered_json::array();
    for (const auto& t : tracks) {
        kt_tracks.push_back({{"track", t.track},
                             {"type", t.is_data ? "data" : "audio"},
                             {"msf", t.msf},
                             {"frame", t.frame}});
    }

    const auto music_dir = out_dir / "music";
    nlohmann::ordered_json music_tracks_json = nlohmann::ordered_json::array();
    std::vector<std::size_t> audio_indices;
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        if (!tracks[i].is_data) audio_indices.push_back(i);
    }

    if (!audio_indices.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(music_dir, ec);
        constexpr int kBatch = 16;
        std::vector<u8> raw_buf(std::size_t(kBatch) * CD_FRAMESIZE_RAW);
        std::vector<i16> pcm_buf(std::size_t(kBatch) * kSamplesPerSector * 2);

        for (std::size_t idx = 0; idx < audio_indices.size(); ++idx) {
            const std::size_t ti = audio_indices[idx];
            const auto& t = tracks[ti];
            const int end_frame = (ti + 1 < tracks.size()) ? tracks[ti + 1].frame : leadout_frame;
            const int start_lba = t.frame - 150;
            const int count = end_frame - t.frame;
            if (start_lba < 0 || count <= 0) continue;

            const auto flac_path = music_dir / format_track_filename(t.track, ".flac");
            emit_progress(progress,
                          0.35f + 0.60f * (static_cast<float>(idx) / static_cast<float>(audio_indices.size())),
                          "Ripping CD audio", flac_path.filename().string());

            SF_INFO info{};
            info.samplerate = kCdSampleRate;
            info.channels = 2;
            info.format = SF_FORMAT_FLAC | SF_FORMAT_PCM_16;
            SNDFILE* sf = sf_open(flac_path.c_str(), SFM_WRITE, &info);
            if (!sf) {
                close(fd);
                res.error = "Cannot create FLAC file: " + flac_path.string();
                return false;
            }

            int pos = 0;
            while (pos < count) {
                const int nframes = std::min(kBatch, count - pos);
                struct cdrom_read_audio ra{};
                ra.addr_format = CDROM_LBA;
                ra.addr.lba = start_lba + pos;
                ra.nframes = nframes;
                ra.buf = raw_buf.data();
                bool read_ok = false;
                for (int attempt = 0; attempt < 3; ++attempt) {
                    if (ioctl(fd, CDROMREADAUDIO, &ra) == 0) {
                        read_ok = true;
                        break;
                    }
                }
                if (!read_ok) {
                    sf_close(sf);
                    close(fd);
                    res.error = "CDROMREADAUDIO failed on track " + std::to_string(t.track) +
                                " LBA " + std::to_string(start_lba + pos) + ": " + std::strerror(errno);
                    return false;
                }
                const std::size_t bytes = std::size_t(nframes) * CD_FRAMESIZE_RAW;
                std::memcpy(pcm_buf.data(), raw_buf.data(), bytes);
                const sf_count_t frames = static_cast<sf_count_t>(bytes / 4);
                if (sf_writef_short(sf, pcm_buf.data(), frames) != frames) {
                    sf_close(sf);
                    close(fd);
                    res.error = "FLAC write error on track " + std::to_string(t.track);
                    return false;
                }
                pos += nframes;
            }
            sf_close(sf);

            const i64 sample_frames = i64(count) * kSamplesPerSector;
            music_tracks_json.push_back({
                {"track", t.track},
                {"file", "music/" + flac_path.filename().string()},
                {"sample_frames", sample_frames},
                {"duration_seconds", static_cast<double>(sample_frames) / double(kCdSampleRate)},
            });
            ++res.music_tracks;
        }
        res.music_dir = music_dir;
    }

    close(fd);

    nlohmann::ordered_json toc;
    toc["schema_version"] = 1;
    toc["source"] = "cdrom:" + dev_path.string();
    toc["kernel_toc"] = {{"leadout_frame", leadout_frame}, {"tracks", kt_tracks}};
    toc["music_tracks"] = music_tracks_json;
    const auto toc_path = out_dir / "toc.json";
    atomic_write_json(toc_path, toc);
    res.toc_path = toc_path;
    res.ok = true;
    return true;
#else
    (void)dev_path;
    (void)out_dir;
    (void)progress;
    res.error = "Direct optical drive ripping is only supported on Linux.";
    return false;
#endif
}

// ---------------------------------------------------------------------------
// innoextract helper
// ---------------------------------------------------------------------------

std::filesystem::path find_in_path(std::string_view name) {
    const char* path_env = std::getenv("PATH");
    if (!path_env) return {};
    std::istringstream iss(path_env);
    std::string dir;
    while (std::getline(iss, dir, ':')) {
        if (dir.empty()) continue;
        const auto cand = std::filesystem::path(dir) / name;
        if (access(cand.c_str(), X_OK) == 0) return cand;
    }
    return {};
}

struct ScopedTempDir {
    std::filesystem::path path;
    ~ScopedTempDir() {
        if (!path.empty()) {
            std::error_code ec;
            std::filesystem::remove_all(path, ec);
        }
    }
};

std::filesystem::path find_gog_image_in_dir(const std::filesystem::path& dir) {
    if (auto p = find_child_ci(dir, "game.gog", false); !p.empty()) return p;
    if (auto sub = find_child_ci(dir, "ignition", true); !sub.empty()) {
        if (auto p = find_child_ci(sub, "game.gog", false); !p.empty()) return p;
    }
    if (auto sub = find_child_ci(dir, "data", true); !sub.empty()) {
        if (auto p = find_child_ci(sub, "game.gog", false); !p.empty()) return p;
    }
    return {};
}

bool extract_gog_installer(const std::filesystem::path& exe_path,
                           const std::filesystem::path& out_dir, ExtractResult& res,
                           const ProgressCallback& progress,
                           const std::atomic<bool>* cancel = nullptr) {
    const auto inno = find_in_path("innoextract");
    if (inno.empty()) {
        res.error =
            "innoextract is not installed on this system. Install 'innoextract' to extract GOG "
            ".exe installers directly, or select an already-extracted GOG folder or game.gog file.";
        return false;
    }
    std::error_code ec;
    const auto tmp_dir = out_dir / ".innoextract_tmp";
    if (!std::filesystem::create_directory(tmp_dir, ec)) {
        res.error = "Cannot create temporary directory for innoextract: " + ec.message();
        return false;
    }
    ScopedTempDir guard{tmp_dir};

    emit_progress(progress, 0.05f, "Unpacking GOG installer", exe_path.filename().string());
    std::string arg_exe = exe_path.string();
    std::string arg_dir = tmp_dir.string();
    std::string arg_bin = inno.string();
    char* const argv[] = {
        arg_bin.data(),
        const_cast<char*>("--silent"),
        const_cast<char*>("-d"),
        arg_dir.data(),
        arg_exe.data(),
        nullptr,
    };
    const pid_t pid = fork();
    if (pid < 0) {
        res.error = std::string("fork() failed running innoextract: ") + std::strerror(errno);
        return false;
    }
    if (pid == 0) {
        execvp(arg_bin.c_str(), argv);
        _exit(127);
    }
    int status = 0;
    bool cancelled = false;
    for (;;) {
        const pid_t w = waitpid(pid, &status, cancel ? WNOHANG : 0);
        if (w < 0) {
            if (errno == EINTR) continue;
            res.error = std::string("waitpid() failed for innoextract: ") + std::strerror(errno);
            return false;
        }
        if (w == pid) break;
        if (cancel && cancel->load(std::memory_order_relaxed)) {
            cancelled = true;
            ::kill(pid, SIGTERM);
            while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
            break;
        }
        usleep(20000);
    }
    if (cancelled) {
        res.error = "Extraction cancelled.";
        return false;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        res.error = "innoextract failed to unpack " + exe_path.filename().string();
        return false;
    }

    auto gog_img = find_gog_image_in_dir(tmp_dir);
    if (gog_img.empty()) {
        for (const auto& sub : std::filesystem::recursive_directory_iterator(tmp_dir, ec)) {
            if (ec || !sub.is_regular_file(ec)) continue;
            if (to_lower_ascii(sub.path().filename().string()) == "game.gog") {
                gog_img = sub.path();
                break;
            }
        }
    }
    if (gog_img.empty()) {
        res.error = "No game.gog image found inside unpacked GOG installer.";
        return false;
    }

    const auto data_dir = out_dir / "data";
    if (!extract_iso_file(gog_img, data_dir, res.extracted_files, res.error, progress, 0.35f, 0.70f,
                          cancel)) {
        return false;
    }
    res.data_dir = data_dir;
    auto music_src = find_child_ci(gog_img.parent_path(), "music", true);
    if (music_src.empty()) {
        music_src = find_child_ci(gog_img.parent_path().parent_path(), "music", true);
    }
    if (!music_src.empty()) {
        if (!import_music_dir(music_src, out_dir, res.music_tracks, res.music_dir, res.toc_path,
                              res.warnings, res.error, progress, 0.70f, 0.98f)) {
            return false;
        }
    }
    res.ok = true;
    return true;
}

} // namespace

const char* media_source_kind_id(MediaSourceKind kind) noexcept {
    switch (kind) {
    case MediaSourceKind::unknown: return "unknown";
    case MediaSourceKind::optical_drive: return "retail_cd";
    case MediaSourceKind::retail_cue: return "retail_cue";
    case MediaSourceKind::retail_iso: return "retail_iso";
    case MediaSourceKind::gog_dir: return "gog_dir";
    case MediaSourceKind::gog_image: return "gog_image";
    case MediaSourceKind::gog_installer: return "gog_installer";
    case MediaSourceKind::mounted_dir: return "mounted_dir";
    }
    return "unknown";
}

std::vector<std::filesystem::path> detect_optical_drives() {
    std::vector<std::filesystem::path> drives;
#ifdef __linux__
    for (int i = 0; i < 10; ++i) {
        std::filesystem::path p("/dev/sr" + std::to_string(i));
        struct stat st{};
        if (stat(p.c_str(), &st) == 0 && S_ISBLK(st.st_mode)) {
            drives.push_back(std::move(p));
        }
    }
#endif
    return drives;
}

SourceProbe probe_source(const std::filesystem::path& source) {
    SourceProbe probe{};
    if (source.empty()) {
        probe.error = "No source path specified.";
        return probe;
    }
    struct stat st{};
    if (stat(source.c_str(), &st) != 0) {
        probe.error = "Path does not exist: " + source.string();
        return probe;
    }
    if (S_ISBLK(st.st_mode)) {
        probe.kind = MediaSourceKind::optical_drive;
        probe.description = "Optical CD/DVD Drive (" + source.string() + ")";
        probe.has_audio = true;
        return probe;
    }
    if (S_ISREG(st.st_mode)) {
        const std::string ext = to_lower_ascii(source.extension().string());
        if (ext == ".cue" || ext == ".ins") {
            CueSheet sheet;
            std::string err;
            if (!parse_cue_sheet(source, sheet, err)) {
                probe.error = err;
                return probe;
            }
            bool has_audio = false;
            for (const auto& t : sheet.tracks) {
                if (t.mode == "AUDIO") has_audio = true;
            }
            probe.has_audio = has_audio;
            if (sheet.files.size() > 1 &&
                to_lower_ascii(sheet.files[0].filename().string()) == "game.gog") {
                probe.kind = MediaSourceKind::gog_dir;
                probe.description = "GOG cue/ins sheet (" + source.filename().string() + ")";
            } else {
                probe.kind = MediaSourceKind::retail_cue;
                probe.description = "Retail CUE/BIN disc image (" + source.filename().string() + ")";
            }
            return probe;
        }
        if (ext == ".gog") {
            probe.kind = MediaSourceKind::gog_image;
            probe.description = "GOG disc image (game.gog)";
            probe.has_audio = !find_child_ci(source.parent_path(), "music", true).empty() ||
                              !find_child_ci(source.parent_path().parent_path(), "music", true).empty();
            return probe;
        }
        if (ext == ".iso" || ext == ".bin") {
            probe.kind = MediaSourceKind::retail_iso;
            probe.description = "ISO / raw disc image (" + source.filename().string() + ")";
            return probe;
        }
        if (ext == ".exe") {
            probe.kind = MediaSourceKind::gog_installer;
            probe.description = "GOG Windows installer (" + source.filename().string() + ")";
            if (find_in_path("innoextract").empty()) {
                probe.error =
                    "innoextract is not installed on this system. Install 'innoextract' to extract "
                    "GOG .exe installers, or select an extracted GOG folder or game.gog.";
            }
            return probe;
        }
        probe.error = "Unsupported file type: " + source.filename().string();
        return probe;
    }
    if (S_ISDIR(st.st_mode)) {
        if (const auto gog = find_gog_image_in_dir(source); !gog.empty()) {
            probe.kind = MediaSourceKind::gog_dir;
            probe.description = "GOG installation folder (" + gog.filename().string() + ")";
            probe.has_audio = !find_child_ci(gog.parent_path(), "music", true).empty() ||
                              !find_child_ci(source, "music", true).empty();
            return probe;
        }
        if (!find_child_ci(source, "levels", true).empty() ||
            !find_child_ci(source, "data", true).empty()) {
            probe.kind = MediaSourceKind::mounted_dir;
            probe.description = "Game / CD directory";
            probe.has_audio = !find_child_ci(source, "music", true).empty();
            return probe;
        }
        probe.error = "Directory does not contain Ignition game data or game.gog.";
        return probe;
    }
    probe.error = "Unsupported source path: " + source.string();
    return probe;
}

ExtractResult extract_media(const std::filesystem::path& source,
                            const std::filesystem::path& out_dir,
                            ProgressCallback progress,
                            const std::atomic<bool>* cancel) {
    ExtractResult res{};
    const auto probe = probe_source(source);
    res.kind = probe.kind;
    if (probe.kind == MediaSourceKind::unknown) {
        res.error = probe.error;
        return res;
    }

    std::error_code ec;
    std::filesystem::create_directories(out_dir, ec);
    if (ec) {
        res.error = "Cannot create output directory " + out_dir.string() + ": " + ec.message();
        return res;
    }
    if (!std::filesystem::is_empty(out_dir, ec)) {
        res.error = "Extraction requires an empty directory: " + out_dir.string();
        return res;
    }

    try {
        switch (probe.kind) {
        case MediaSourceKind::optical_drive:
            extract_optical_drive(source, out_dir, res, progress);
            break;

        case MediaSourceKind::retail_cue: {
            CueSheet sheet;
            if (!parse_cue_sheet(source, sheet, res.error)) break;
            if (sheet.files.size() == 1) {
                extract_single_bin_cue(source, sheet, out_dir, res, progress);
            } else {
                const auto data_dir = out_dir / "data";
                if (!extract_iso_file(sheet.files[0], data_dir, res.extracted_files, res.error,
                                      progress, 0.05f, 0.55f, cancel)) {
                    break;
                }
                res.data_dir = data_dir;
                std::vector<std::pair<int, std::filesystem::path>> audio;
                for (const auto& t : sheet.tracks) {
                    if (t.mode == "AUDIO" && !t.file_path.empty()) {
                        audio.emplace_back(t.track, t.file_path);
                    }
                }
                if (!import_audio_file_list(audio, out_dir, res.music_tracks, res.music_dir,
                                            res.toc_path, res.warnings, res.error, progress,
                                            0.55f, 0.98f)) {
                    break;
                }
                res.ok = true;
            }
            break;
        }

        case MediaSourceKind::retail_iso:
        case MediaSourceKind::gog_image: {
            const auto data_dir = out_dir / "data";
            if (!extract_iso_file(source, data_dir, res.extracted_files, res.error, progress,
                                  0.05f, 0.60f, cancel)) {
                break;
            }
            res.data_dir = data_dir;
            auto music_src = find_child_ci(source.parent_path(), "music", true);
            if (music_src.empty()) {
                music_src = find_child_ci(source.parent_path().parent_path(), "music", true);
            }
            if (!music_src.empty()) {
                if (!import_music_dir(music_src, out_dir, res.music_tracks, res.music_dir,
                                      res.toc_path, res.warnings, res.error, progress,
                                      0.60f, 0.98f)) {
                    break;
                }
            }
            res.ok = true;
            break;
        }

        case MediaSourceKind::gog_dir: {
            const std::string ext = to_lower_ascii(source.extension().string());
            if (std::filesystem::is_regular_file(source, ec) && (ext == ".ins" || ext == ".cue")) {
                CueSheet sheet;
                if (!parse_cue_sheet(source, sheet, res.error)) break;
                const auto data_dir = out_dir / "data";
                if (!extract_iso_file(sheet.files[0], data_dir, res.extracted_files, res.error,
                                      progress, 0.05f, 0.55f, cancel)) {
                    break;
                }
                res.data_dir = data_dir;
                std::vector<std::pair<int, std::filesystem::path>> audio;
                for (const auto& t : sheet.tracks) {
                    if (t.mode == "AUDIO" && !t.file_path.empty()) {
                        audio.emplace_back(t.track, t.file_path);
                    }
                }
                if (!import_audio_file_list(audio, out_dir, res.music_tracks, res.music_dir,
                                            res.toc_path, res.warnings, res.error, progress,
                                            0.55f, 0.98f)) {
                    break;
                }
                res.ok = true;
                break;
            }
            const auto gog = find_gog_image_in_dir(source);
            if (gog.empty()) {
                res.error = "Could not locate game.gog inside " + source.string();
                break;
            }
            const auto data_dir = out_dir / "data";
            if (!extract_iso_file(gog, data_dir, res.extracted_files, res.error, progress,
                                  0.05f, 0.55f, cancel)) {
                break;
            }
            res.data_dir = data_dir;
            auto music_src = find_child_ci(gog.parent_path(), "music", true);
            if (music_src.empty()) music_src = find_child_ci(source, "music", true);
            if (music_src.empty()) {
                if (auto sub = find_child_ci(source, "ignition", true); !sub.empty()) {
                    music_src = find_child_ci(sub, "music", true);
                }
            }
            if (!music_src.empty()) {
                if (!import_music_dir(music_src, out_dir, res.music_tracks, res.music_dir,
                                      res.toc_path, res.warnings, res.error, progress,
                                      0.55f, 0.98f)) {
                    break;
                }
            }
            res.ok = true;
            break;
        }

        case MediaSourceKind::mounted_dir: {
            const auto data_dir = out_dir / "data";
            auto src_data = source;
            if (find_child_ci(source, "levels", true).empty()) {
                if (auto sub = find_child_ci(source, "data", true); !sub.empty()) {
                    src_data = sub;
                }
            }
            if (!copy_game_directory(src_data, data_dir, res.extracted_files, res.error, progress,
                                     0.05f, 0.60f)) {
                break;
            }
            res.data_dir = data_dir;
            auto music_src = find_child_ci(source, "music", true);
            if (!music_src.empty()) {
                if (!import_music_dir(music_src, out_dir, res.music_tracks, res.music_dir,
                                      res.toc_path, res.warnings, res.error, progress,
                                      0.60f, 0.98f)) {
                    break;
                }
            }
            res.ok = true;
            break;
        }

        case MediaSourceKind::gog_installer:
            extract_gog_installer(source, out_dir, res, progress, cancel);
            break;

        case MediaSourceKind::unknown:
            res.error = "Unsupported source.";
            break;
        }
        if (res.ok) {
            const auto report = validate_assets(out_dir);
            if (!report.valid) {
                res.ok = false;
                res.error = "Incomplete installation. Missing or empty " + report.missing_items.front();
            } else {
                emit_progress(progress, 1.0f, "Extraction complete",
                              std::to_string(res.extracted_files) + " data files, " +
                                  std::to_string(res.music_tracks) + " audio tracks");
            }
        }
    } catch (const std::exception& e) {
        res.ok = false;
        res.error = e.what();
    }
    if (!res.ok) {
        std::error_code rm_ec;
        for (const auto& entry : std::filesystem::directory_iterator(out_dir, rm_ec)) {
            std::filesystem::remove_all(entry.path(), rm_ec);
        }
    }
    return res;
}

PendingImport::~PendingImport() {
    std::error_code ec;
    if (!root_.empty()) std::filesystem::remove_all(root_, ec);
}

ExtractResult PendingImport::extract(const std::filesystem::path& source,
                                     const std::filesystem::path& pref_dir,
                                     ProgressCallback progress,
                                     const std::atomic<bool>* cancel) {
    ExtractResult result;
    try {
        if (pref_dir.empty() || !root_.empty()) {
            result.error = "Cannot start a new installation in this directory.";
            return result;
        }
        std::filesystem::create_directories(pref_dir);
        auto dest = (pref_dir / "assets-XXXXXX").string();
        if (!mkdtemp(dest.data())) {
            result.error = "Cannot create an installation directory in " + pref_dir.string();
            return result;
        }
        root_ = dest;
        return extract_media(source, root_, std::move(progress), cancel);
    } catch (const std::exception& e) {
        result.error = e.what();
        return result;
    }
}

TfxImportResult import_tfx_patch(const std::filesystem::path& source_dir,
                                 const std::filesystem::path& dest_dir) {
    TfxImportResult res{};
    if (dest_dir.empty()) {
        res.error = "Destination directory for 3Dfx patch is empty.";
        return res;
    }

    const auto src_rep = rd::assets::validate_tfx_patch(source_dir);
    if (!src_rep.valid) {
        if (!src_rep.invalid_items.empty()) {
            res.error = "Invalid 3Dfx patch file: " + src_rep.invalid_items.front();
        } else if (!src_rep.missing_items.empty()) {
            res.error = "Incomplete 3Dfx patch folder. Missing " + src_rep.missing_items.front();
        } else {
            res.error = "Selected folder is not a valid Ignition 3Dfx patch.";
        }
        return res;
    }

    std::error_code ec;
    const auto parent = dest_dir.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            res.error = "Cannot create parent directory " + parent.string() + ": " + ec.message();
            return res;
        }
    }

    std::string staging_tmpl =
        ((parent.empty() ? std::filesystem::path(".") : parent) / "3dfx-stage-XXXXXX").string();
    if (!mkdtemp(staging_tmpl.data())) {
        res.error = "Cannot create staging directory for 3Dfx patch import.";
        return res;
    }
    const std::filesystem::path staging(staging_tmpl);
    auto cleanup_staging = [&] {
        std::error_code rm_ec;
        std::filesystem::remove_all(staging, rm_ec);
    };

    try {
        const auto gen_dst = staging / "GENERAL";
        std::filesystem::create_directories(gen_dst, ec);
        if (ec) {
            res.error = "Cannot create staging GENERAL/: " + ec.message();
            cleanup_staging();
            return res;
        }
        for (std::size_t i = 0; i < rd::assets::kTfxGeneralCount; ++i) {
            const auto target = gen_dst / rd::assets::kTfxGeneralNames[i];
            std::filesystem::copy_file(src_rep.general_paths[i], target,
                                       std::filesystem::copy_options::overwrite_existing, ec);
            if (ec) {
                res.error = "Failed copying " + std::string(rd::assets::kTfxGeneralNames[i]) +
                            ": " + ec.message();
                cleanup_staging();
                return res;
            }
            ++res.copied_files;
        }

        for (std::size_t i = 0; i < rd::assets::kTfxTrackCount; ++i) {
            const auto& spec = rd::assets::kTfxTrackSpecs[i];
            const auto track_dst_dir = staging / "LEVELS" / spec.dir_name;
            std::filesystem::create_directories(track_dst_dir, ec);
            if (ec) {
                res.error = "Cannot create staging LEVELS/" + std::string(spec.dir_name) + ": " +
                            ec.message();
                cleanup_staging();
                return res;
            }
            const auto target = track_dst_dir / spec.file_name;
            std::filesystem::copy_file(src_rep.track_paths[i], target,
                                       std::filesystem::copy_options::overwrite_existing, ec);
            if (ec) {
                res.error = "Failed copying " + std::string(spec.file_name) + ": " + ec.message();
                cleanup_staging();
                return res;
            }
            ++res.copied_files;
        }

        const auto staged_rep = rd::assets::validate_tfx_patch(staging);
        if (!staged_rep.valid) {
            res.error = "Staged 3Dfx patch failed validation.";
            cleanup_staging();
            return res;
        }

        std::filesystem::path backup;
        const bool had_existing = std::filesystem::exists(dest_dir, ec);
        if (ec) {
            res.error = "Cannot inspect destination " + dest_dir.string() + ": " + ec.message();
            cleanup_staging();
            return res;
        }
        if (had_existing) {
            std::string bak_tmpl =
                ((parent.empty() ? std::filesystem::path(".") : parent) / "3dfx-bak-XXXXXX")
                    .string();
            if (!mkdtemp(bak_tmpl.data())) {
                res.error = "Cannot create backup slot for existing 3Dfx patch.";
                cleanup_staging();
                return res;
            }
            backup = bak_tmpl;
            std::filesystem::remove(backup, ec);
            ec.clear();
            std::filesystem::rename(dest_dir, backup, ec);
            if (ec) {
                res.error = "Cannot move previous 3Dfx patch aside: " + ec.message();
                cleanup_staging();
                return res;
            }
        }

        std::filesystem::rename(staging, dest_dir, ec);
        if (ec) {
            const std::string err = ec.message();
            ec.clear();
            if (!backup.empty()) {
                std::filesystem::rename(backup, dest_dir, ec);
            }
            cleanup_staging();
            res.error = "Cannot install 3Dfx patch into " + dest_dir.string() + ": " + err;
            return res;
        }

        if (!backup.empty()) {
            std::filesystem::remove_all(backup, ec);
        }

        res.ok = true;
        res.tfx_dir = dest_dir;
        return res;
    } catch (const std::exception& e) {
        cleanup_staging();
        res.ok = false;
        res.error = e.what();
        return res;
    }
}

} // namespace rd::launcher
