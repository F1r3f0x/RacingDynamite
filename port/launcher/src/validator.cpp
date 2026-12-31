#include <rd/launcher/validator.hpp>

#include <rd/assets/tfx_patch.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <fstream>
#include <nlohmann/json.hpp>

namespace rd::launcher {
namespace {

u32 rotl32(u32 x, unsigned n) noexcept {
    return (x << n) | (x >> (32u - n));
}

class Sha1State {
  public:
    void update(const u8* data, std::size_t len) noexcept {
        total_bits_ += static_cast<u64>(len) * 8ull;
        while (len > 0) {
            const std::size_t take = std::min(len, 64u - buf_len_);
            std::memcpy(buf_.data() + buf_len_, data, take);
            buf_len_ += take;
            data += take;
            len -= take;
            if (buf_len_ == 64u) {
                compress(buf_.data());
                buf_len_ = 0;
            }
        }
    }

    std::string finalize() noexcept {
        buf_[buf_len_++] = 0x80u;
        if (buf_len_ > 56u) {
            std::memset(buf_.data() + buf_len_, 0, 64u - buf_len_);
            compress(buf_.data());
            buf_len_ = 0;
        }
        std::memset(buf_.data() + buf_len_, 0, 56u - buf_len_);
        for (int i = 0; i < 8; ++i) {
            buf_[56u + i] = static_cast<u8>((total_bits_ >> (56u - 8u * i)) & 0xFFu);
        }
        compress(buf_.data());

        static constexpr char kHex[] = "0123456789abcdef";
        std::string out(40, '0');
        for (std::size_t i = 0; i < 5; ++i) {
            const u32 v = h_[i];
            for (std::size_t j = 0; j < 8; ++j) {
                out[i * 8 + j] = kHex[(v >> (28u - 4u * j)) & 0xFu];
            }
        }
        return out;
    }

  private:
    void compress(const u8* block) noexcept {
        std::array<u32, 80> w{};
        for (std::size_t i = 0; i < 16; ++i) {
            w[i] = (u32(block[i * 4]) << 24) | (u32(block[i * 4 + 1]) << 16) |
                   (u32(block[i * 4 + 2]) << 8) | u32(block[i * 4 + 3]);
        }
        for (std::size_t i = 16; i < 80; ++i) {
            w[i] = rotl32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        }
        u32 a = h_[0], b = h_[1], c = h_[2], d = h_[3], e = h_[4];
        for (std::size_t i = 0; i < 80; ++i) {
            u32 f = 0, k = 0;
            if (i < 20) {
                f = (b & c) | ((~b) & d);
                k = 0x5A827999u;
            } else if (i < 40) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1u;
            } else if (i < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDCu;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6u;
            }
            const u32 tmp = rotl32(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = rotl32(b, 30);
            b = a;
            a = tmp;
        }
        h_[0] += a;
        h_[1] += b;
        h_[2] += c;
        h_[3] += d;
        h_[4] += e;
    }

    std::array<u32, 5> h_{0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};
    std::array<u8, 64> buf_{};
    std::size_t buf_len_ = 0;
    u64 total_bits_ = 0;
};

std::string to_lower_ascii(std::string_view s) {
    std::string out(s);
    for (char& ch : out) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return out;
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

bool is_supported_audio_ext(std::string_view ext_lower) noexcept {
    return ext_lower == ".flac" || ext_lower == ".ogg" || ext_lower == ".wav" ||
           ext_lower == ".mp3";
}

bool has_data_file(const std::filesystem::path& dir, std::string_view name_lower) {
    const auto file = find_child_ci(dir, name_lower, false);
    std::error_code ec;
    return !file.empty() && std::filesystem::is_regular_file(file, ec) &&
           std::filesystem::file_size(file, ec) > 0 && !ec;
}

bool validate_toc_json(const std::filesystem::path& toc_path, int& out_music_count) {
    std::ifstream input(toc_path);
    if (!input) return false;
    try {
        const auto doc = nlohmann::json::parse(input);
        if (!doc.is_object()) return false;
        const bool has_kernel = doc.contains("kernel_toc") && doc["kernel_toc"].is_object();
        const bool has_cue = doc.contains("cue_tracks") && doc["cue_tracks"].is_array() &&
                             !doc["cue_tracks"].empty();
        if (!has_kernel && !has_cue) return false;
        if (has_kernel) {
            const auto& kt = doc["kernel_toc"];
            if (!kt.contains("leadout_frame") || !kt.contains("tracks") || !kt["tracks"].is_array()) {
                return false;
            }
        }
        if (doc.contains("music_tracks") && doc["music_tracks"].is_array()) {
            out_music_count = static_cast<int>(doc["music_tracks"].size());
        }
        return true;
    } catch (const nlohmann::json::exception&) {
        return false;
    }
}

} // namespace

std::string sha1_bytes(std::span<const u8> data) {
    Sha1State state;
    state.update(data.data(), data.size());
    return state.finalize();
}

bool sha1_file(const std::filesystem::path& path, std::string& hex_out, std::string* error) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        if (error) *error = "Cannot open file for SHA-1: " + path.string();
        return false;
    }
    Sha1State state;
    std::array<u8, 65536> buf{};
    while (input) {
        input.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(buf.size()));
        const auto count = input.gcount();
        if (count > 0) {
            state.update(buf.data(), static_cast<std::size_t>(count));
        }
    }
    if (!input.eof()) {
        if (error) *error = "Read error while hashing: " + path.string();
        return false;
    }
    hex_out = state.finalize();
    return true;
}

std::optional<std::string_view> lookup_known_hash(std::string_view sha1_hex) {
    const std::string lower = to_lower_ascii(sha1_hex);
    if (lower == "f670bc866a4405f30ac5c93770ced36f859fbaed") {
        return "GOG Ignition CD image (game.gog)";
    }
    if (lower == "e1d9f3a7e348ea7b0e64d673ab0ee9cec4a19604") {
        return "MAINDOS.EXE (DOS/4GW 32-bit LE Executable)";
    }
    if (lower == "d5d6909ee8a51122d89d622ce493459d8991fd6d") {
        return "IGN_WIN.EXE (Windows 95 Executable)";
    }
    return std::nullopt;
}

ValidationReport validate_assets(const std::filesystem::path& assets_root) {
    ValidationReport report{};
    if (assets_root.empty()) {
        report.missing_items.push_back("assets directory");
        return report;
    }
    std::error_code ec;
    report.data_dir = assets_root / "data";
    report.data_dir_exists = std::filesystem::is_directory(report.data_dir, ec);
    if (!report.data_dir_exists) {
        report.missing_items.push_back("data/");
        if (std::filesystem::is_directory(assets_root, ec) &&
            !find_child_ci(assets_root, "levels", true).empty()) {
            report.notes.push_back("Found LEVELS/ directly under root; canonical layout uses data/LEVELS/.");
        }
        return report;
    }

    static constexpr const char* kRequiredDirs[] = {"levels", "cars", "baltazar", "fonts"};
    static constexpr const char* kRequiredDirLabels[] = {"LEVELS/", "CARS/", "BALTAZAR/", "FONTS/"};
    std::filesystem::path levels_dir;
    for (std::size_t i = 0; i < 4; ++i) {
        const auto found = find_child_ci(report.data_dir, kRequiredDirs[i], true);
        if (found.empty() || std::filesystem::is_empty(found, ec) || ec) {
            report.missing_items.push_back(std::string("data/") + kRequiredDirLabels[i]);
        } else if (i == 0) {
            levels_dir = found;
        }
    }

    static constexpr const char* kTracks[] = {
        "canada", "usa", "carib", "brazil", "austria", "iceland", "japan"
    };
    static constexpr const char* kTrackLabels[] = {
        "CANADA", "USA", "CARIB", "BRAZIL", "AUSTRIA", "ICELAND", "JAPAN"
    };
    if (!levels_dir.empty()) {
        for (std::size_t i = 0; i < 7; ++i) {
            const auto track = find_child_ci(levels_dir, kTracks[i], true);
            if (has_data_file(track, std::string(kTracks[i]) + ".plc")) {
                ++report.tracks_found;
            } else {
                report.missing_items.push_back(std::string("data/LEVELS/") + kTrackLabels[i] +
                                               "/" + kTrackLabels[i] + ".PLC");
            }
        }
    }

    static constexpr const char* kRequiredFiles[] = {"menubkg.dat", "n_sysgfx.pic"};
    static constexpr const char* kRequiredFileLabels[] = {"MENUBKG.DAT", "N_SYSGFX.PIC"};
    for (std::size_t i = 0; i < 2; ++i) {
        if (!has_data_file(report.data_dir, kRequiredFiles[i])) {
            report.missing_items.push_back(std::string("data/") + kRequiredFileLabels[i]);
        }
    }

    const auto music_dir = find_child_ci(assets_root, "music", true);
    int disk_music_count = 0;
    if (!music_dir.empty()) {
        report.music_dir = music_dir;
        for (const auto& entry : std::filesystem::directory_iterator(music_dir, ec)) {
            if (ec || !entry.is_regular_file(ec)) continue;
            if (is_supported_audio_ext(to_lower_ascii(entry.path().extension().string()))) {
                ++disk_music_count;
            }
        }
    }

    const auto toc_path = assets_root / "toc.json";
    int toc_music_count = 0;
    if (std::filesystem::is_regular_file(toc_path, ec)) {
        report.toc_valid = validate_toc_json(toc_path, toc_music_count);
        if (report.toc_valid) {
            report.toc_path = toc_path;
        } else {
            report.notes.push_back("toc.json exists but could not be validated.");
        }
    }
    report.music_tracks = std::max(disk_music_count, report.toc_valid ? toc_music_count : 0);
    if (report.music_tracks == 0) {
        report.notes.push_back("No soundtrack tracks found (optional; game launches without music).");
    }

    // Optional 3Dfx .TFX patch probe strictly within assets_root (no external dev fallbacks).
    const auto tfx_sub = find_child_ci(assets_root, "3dfx", true);
    rd::assets::TfxValidationReport tfx_rep{};
    if (!tfx_sub.empty()) {
        tfx_rep = rd::assets::validate_tfx_patch(tfx_sub);
    }
    if (!tfx_rep.valid) {
        const auto data_tfx_rep = rd::assets::validate_tfx_patch(report.data_dir);
        if (data_tfx_rep.valid ||
            (data_tfx_rep.general_found + data_tfx_rep.tracks_found >
             tfx_rep.general_found + tfx_rep.tracks_found)) {
            tfx_rep = data_tfx_rep;
        }
    }
    report.tfx_patch_valid = tfx_rep.valid;
    report.tfx_general_found = tfx_rep.general_found;
    report.tfx_tracks_found = tfx_rep.tracks_found;
    if (tfx_rep.valid) {
        report.tfx_dir = tfx_rep.root_dir;
    }

    report.valid = report.missing_items.empty();
    return report;
}

} // namespace rd::launcher
