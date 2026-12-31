#include <rd/assets/asset_registry.hpp>
#include <rd/core/formats/audio_formats.hpp>
#include "menu_images.hpp"
#include "sfx_catalog.hpp"

#include <nlohmann/json.hpp>
#include <png.h>
#include <sndfile.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>

namespace rd::assets {
namespace {
namespace fs = std::filesystem;
using Json = nlohmann::json;
using Bytes = std::vector<std::uint8_t>;

constexpr std::size_t kManifestLimit = 256 * 1024;
constexpr std::size_t kPngLimit = 32 * 1024 * 1024;
constexpr std::size_t kFontLimit = 16 * 1024 * 1024;
constexpr std::size_t kMusicLimit = 128 * 1024 * 1024;
constexpr std::size_t kSfxFileLimit = 16 * 1024 * 1024;
constexpr std::int64_t kSfxMaxFrames = 2'000'000;
constexpr std::size_t kMaxPixels = 16 * 1024 * 1024;
constexpr std::size_t kDecodedLimit = 128 * 1024 * 1024;

constexpr int kDirectoryFlags = O_RDONLY | O_NOFOLLOW | O_DIRECTORY | O_CLOEXEC;

struct File {
    int fd;
    explicit File(int value) : fd(value) {}
    File(const File&) = delete;
    File& operator=(const File&) = delete;
    File(File&& other) noexcept : fd(std::exchange(other.fd, -1)) {}
    File& operator=(File&& other) noexcept {
        if (this != &other) {
            if (fd >= 0) close(fd);
            fd = std::exchange(other.fd, -1);
        }
        return *this;
    }
    ~File() { if (fd >= 0) close(fd); }
};

// Pin each parent while opening its child. A check on the final path alone
// would still allow a symlink in an intermediate directory.
File open_regular_file(int pack, const std::string& path, std::size_t limit,
                       std::uintmax_t* out_size = nullptr) {
    if (path.empty() || path.size() >= 4096 || path.find_first_of("\\:") != std::string::npos ||
        path.find('\0') != std::string::npos)
        throw std::runtime_error("unsafe path");

    File file(-1);
    std::size_t start = 0;
    for (;;) {
        const auto end = path.find('/', start);
        const auto part = path.substr(start, end - start);
        if (part.empty() || part == "." || part == "..")
            throw std::runtime_error("unsafe path " + path);
        const bool last = end == std::string::npos;
        const int flags = last ? O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK | O_NOCTTY
                               : kDirectoryFlags;
        File next(openat(file.fd < 0 ? pack : file.fd, part.c_str(), flags));
        if (next.fd < 0) throw std::runtime_error("cannot open " + path + " without symlinks");
        std::swap(file.fd, next.fd);
        if (last) break;
        start = end + 1;
    }

    struct stat st{};
    if (fstat(file.fd, &st) < 0 || !S_ISREG(st.st_mode))
        throw std::runtime_error("expected a regular file for " + path);
    if (st.st_size <= 0 || static_cast<std::uintmax_t>(st.st_size) > limit)
        throw std::runtime_error("empty or oversized file " + path);
    if (out_size) *out_size = static_cast<std::uintmax_t>(st.st_size);
    return file;
}

File open_directory(int pack, const std::string& path) {
    if (path.empty() || path.size() >= 4096 || path.find_first_of("\\:") != std::string::npos ||
        path.find('\0') != std::string::npos)
        throw std::runtime_error("unsafe directory path");

    File dir(-1);
    std::size_t start = 0;
    for (;;) {
        const auto end = path.find('/', start);
        const auto part = path.substr(start, end - start);
        if (part.empty() || part == "." || part == "..")
            throw std::runtime_error("unsafe directory path " + path);
        File next(openat(dir.fd < 0 ? pack : dir.fd, part.c_str(), kDirectoryFlags));
        if (next.fd < 0) throw std::runtime_error("cannot open directory " + path + " without symlinks");
        std::swap(dir.fd, next.fd);
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return dir;
}

Bytes read_fd_bytes(int fd, std::size_t size, const std::string& label) {
    Bytes data(size);
    std::size_t pos = 0;
    while (pos < data.size()) {
        const auto count = read(fd, data.data() + pos, data.size() - pos);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) throw std::runtime_error("cannot read " + label);
        pos += static_cast<std::size_t>(count);
    }
    return data;
}

Bytes read_file(int pack, const std::string& path, std::size_t limit) {
    std::uintmax_t sz = 0;
    File file = open_regular_file(pack, path, limit, &sz);
    return read_fd_bytes(file.fd, static_cast<std::size_t>(sz), path);
}

bool valid_id(std::string_view id) {
    return !id.empty() && id.size() <= 64 && id != "." && id != ".." &&
           std::all_of(id.begin(), id.end(), [](char c) {
               return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
           });
}

Json read_manifest(int pack) {
    const auto bytes = read_file(pack, "pack.json", kManifestLimit);
    if (std::find(bytes.begin(), bytes.end(), 0) != bytes.end())
        throw std::runtime_error("unexpected NUL in pack.json");
    auto check_depth = [](int depth, Json::parse_event_t, Json&) {
        if (depth > 32) throw std::runtime_error("pack.json is nested too deeply");
        return true;
    };
    const auto doc = Json::parse(bytes, check_depth, false);
    if (!doc.is_object()) throw std::runtime_error("invalid pack.json");
    if (!doc.contains("schema_version") || !doc["schema_version"].is_number_integer() ||
        doc["schema_version"] != 1)
        throw std::runtime_error("expected schema_version 1");
    if (!doc.contains("id") || !doc["id"].is_string() ||
        !valid_id(doc["id"].get_ref<const std::string&>()))
        throw std::runtime_error("invalid or missing pack id");
    return doc;
}

RgbaImage read_image(int pack, const ImageSpec& spec, const Json& entry, std::size_t available) {
    if (!entry.contains("path") || !entry["path"].is_string())
        throw std::runtime_error("missing image path");
    if (entry.contains("logical_size")) {
        const auto& size = entry["logical_size"];
        if (!size.is_array() || size.size() != 2 || !size[0].is_number_integer() ||
            !size[1].is_number_integer() || size[0] != spec.width || size[1] != spec.height)
            throw std::runtime_error("incorrect logical_size");
    }

    const auto& path = entry["path"].get_ref<const std::string&>();
    const auto bytes = read_file(pack, path, kPngLimit);
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    const std::unique_ptr<png_image, decltype(&png_image_free)> cleanup(&image, png_image_free);
    if (!png_image_begin_read_from_memory(&image, bytes.data(), bytes.size()))
        throw std::runtime_error("invalid PNG " + path);
    if (!image.width || !image.height || image.width > 8192 || image.height > 8192 ||
        image.width > kMaxPixels / image.height)
        throw std::runtime_error("invalid PNG dimensions for " + path);
    image.format = PNG_FORMAT_RGBA;
    if (PNG_IMAGE_SIZE(image) > available)
        throw std::runtime_error("decoded images would exceed the 128 MiB budget");
    RgbaImage result{static_cast<int>(image.width), static_cast<int>(image.height),
                     Bytes(PNG_IMAGE_SIZE(image))};
    if (!png_image_finish_read(&image, nullptr, result.pixels.data(), 0, nullptr))
        throw std::runtime_error("cannot decode PNG " + path);
    return result;
}

std::uint16_t read_be16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}

std::uint32_t read_be32(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 24) | (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | p[3];
}

void validate_sfnt(std::span<const std::uint8_t> bytes, const std::string& path) {
    if (bytes.size() < 12) throw std::runtime_error("truncated font " + path);
    const std::uint32_t sfnt = read_be32(bytes.data());
    if (sfnt != 0x00010000u && sfnt != 0x74727565u && sfnt != 0x4F54544Fu)
        throw std::runtime_error("unsupported font magic in " + path);
    const std::uint16_t num_tables = read_be16(bytes.data() + 4);
    if (num_tables == 0 ||
        static_cast<std::uint64_t>(12) + static_cast<std::uint64_t>(num_tables) * 16u >
            bytes.size()) {
        throw std::runtime_error("invalid SFNT table directory in " + path);
    }
    bool has_head = false, has_cmap = false, has_hhea = false, has_maxp = false;
    bool has_hmtx = false, has_outlines = false;
    for (std::uint16_t i = 0; i < num_tables; ++i) {
        const std::uint8_t* rec = bytes.data() + 12 + static_cast<std::size_t>(i) * 16;
        const std::uint32_t tag = read_be32(rec);
        const std::uint64_t offset = read_be32(rec + 8);
        const std::uint64_t length = read_be32(rec + 12);
        if (offset + length > bytes.size())
            throw std::runtime_error("SFNT table out of bounds in " + path);
        if (tag == 0x68656164u) { // head
            if (length == 0) throw std::runtime_error("empty required SFNT table in " + path);
            has_head = true;
        } else if (tag == 0x636D6170u) { // cmap
            if (length == 0) throw std::runtime_error("empty required SFNT table in " + path);
            has_cmap = true;
        } else if (tag == 0x68686561u) { // hhea
            if (length == 0) throw std::runtime_error("empty required SFNT table in " + path);
            has_hhea = true;
        } else if (tag == 0x6D617870u) { // maxp
            if (length == 0) throw std::runtime_error("empty required SFNT table in " + path);
            has_maxp = true;
        } else if (tag == 0x686D7478u) { // hmtx
            if (length == 0) throw std::runtime_error("empty required SFNT table in " + path);
            has_hmtx = true;
        } else if (tag == 0x676C7966u || tag == 0x43464620u || tag == 0x43464632u) {
            if (length == 0) throw std::runtime_error("empty required SFNT table in " + path);
            has_outlines = true; // glyf / CFF / CFF2
        }
    }
    if (!has_head || !has_cmap || !has_hhea || !has_maxp || !has_hmtx || !has_outlines)
        throw std::runtime_error("missing required SFNT tables in " + path);
}

std::array<std::uint8_t, 3> parse_rgb(const Json& obj, const char* key) {
    if (!obj.contains(key) || !obj[key].is_array() || obj[key].size() != 3)
        throw std::runtime_error(std::string("invalid bevel.") + key + " RGB array");
    std::array<std::uint8_t, 3> out{};
    for (std::size_t i = 0; i < 3; ++i) {
        if (!obj[key][i].is_number_integer())
            throw std::runtime_error(std::string("invalid bevel.") + key + " component");
        const auto v = obj[key][i].get<std::int64_t>();
        if (v < 0 || v > 255)
            throw std::runtime_error(std::string("out-of-range bevel.") + key + " component");
        out[i] = static_cast<std::uint8_t>(v);
    }
    return out;
}

std::optional<FontBevelColors> parse_bevel_colors(const Json& entry) {
    if (!entry.contains("bevel")) return std::nullopt;
    const auto& bevel = entry["bevel"];
    if (!bevel.is_object()) throw std::runtime_error("expected bevel object");
    FontBevelColors colors{};
    colors.face = parse_rgb(bevel, "face");
    colors.shine = parse_rgb(bevel, "shine");
    colors.shade = parse_rgb(bevel, "shade");
    return colors;
}

FontOverride read_font(int pack, const Json& entry, std::size_t available) {
    if (!entry.is_object() || !entry.contains("path") || !entry["path"].is_string())
        throw std::runtime_error("missing font path");
    auto bevel = parse_bevel_colors(entry);
    const auto& path = entry["path"].get_ref<const std::string&>();
    if (available == 0) throw std::runtime_error("pack assets would exceed the 128 MiB budget");
    auto bytes = read_file(pack, path, std::min(kFontLimit, available));
    validate_sfnt(bytes, path);
    return FontOverride{std::move(bytes), bevel};
}

bool supported_audio_format(int format) noexcept {
    switch (format & SF_FORMAT_TYPEMASK) {
    case SF_FORMAT_FLAC:
    case SF_FORMAT_OGG:
    case SF_FORMAT_WAV:
    case SF_FORMAT_WAVEX:
    case SF_FORMAT_MPEG:
        return true;
    default:
        return false;
    }
}

std::string extract_entry_path(const Json& entry) {
    if (entry.is_string()) return entry.get<std::string>();
    if (entry.is_object() && entry.contains("path") && entry["path"].is_string()) {
        return entry["path"].get<std::string>();
    }
    throw std::runtime_error("expected path string or object with path");
}

void write_le16(Bytes& out, std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFFu));
}

void write_le32(Bytes& out, std::uint32_t v) {
    out.push_back(static_cast<std::uint8_t>(v & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 16) & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 24) & 0xFFu));
}

Bytes build_mono_u8_wav(const std::vector<std::uint8_t>& samples, int sample_rate,
                        bool looped, int loop_start, int loop_end) {
    const std::uint32_t data_size = static_cast<std::uint32_t>(samples.size());
    const std::uint32_t data_pad = (data_size & 1u);
    const std::uint32_t smpl_chunk_total = looped ? (8u + 36u + 24u) : 0u;
    const std::uint32_t riff_size = 4u + (8u + 16u) + (8u + data_size + data_pad) + smpl_chunk_total;

    Bytes wav;
    wav.reserve(8u + riff_size);
    wav.insert(wav.end(), {'R', 'I', 'F', 'F'});
    write_le32(wav, riff_size);
    wav.insert(wav.end(), {'W', 'A', 'V', 'E'});

    // fmt chunk: PCM mono 8-bit unsigned
    wav.insert(wav.end(), {'f', 'm', 't', ' '});
    write_le32(wav, 16u);
    write_le16(wav, 1u); // PCM
    write_le16(wav, 1u); // mono
    write_le32(wav, static_cast<std::uint32_t>(sample_rate));
    write_le32(wav, static_cast<std::uint32_t>(sample_rate)); // byte rate
    write_le16(wav, 1u); // block align
    write_le16(wav, 8u); // bits per sample

    // data chunk
    wav.insert(wav.end(), {'d', 'a', 't', 'a'});
    write_le32(wav, data_size);
    wav.insert(wav.end(), samples.begin(), samples.end());
    if (data_pad) wav.push_back(0x80u);

    if (looped) {
        // smpl chunk: 36-byte header + one 24-byte loop entry
        wav.insert(wav.end(), {'s', 'm', 'p', 'l'});
        write_le32(wav, 60u);
        write_le32(wav, 0u); // manufacturer
        write_le32(wav, 0u); // product
        write_le32(wav, static_cast<std::uint32_t>(1'000'000'000.0 / sample_rate));
        write_le32(wav, 60u); // MIDI unity note
        write_le32(wav, 0u);  // MIDI pitch fraction
        write_le32(wav, 0u);  // SMPTE format
        write_le32(wav, 0u);  // SMPTE offset
        write_le32(wav, 1u);  // num sample loops
        write_le32(wav, 0u);  // sampler data bytes
        // Loop record (24 bytes)
        write_le32(wav, 0u); // cue point ID
        write_le32(wav, 0u); // type = forward
        write_le32(wav, static_cast<std::uint32_t>(loop_start));
        write_le32(wav, static_cast<std::uint32_t>(loop_end));
        write_le32(wav, 0u); // fraction
        write_le32(wav, 0u); // play count (infinite)
    }
    return wav;
}

MusicOverride read_music(int pack, const fs::path& pack_path, const Json& entry,
                         std::string& out_rel_path) {
    const std::string rel = extract_entry_path(entry);
    File file = open_regular_file(pack, rel, kMusicLimit);
    SF_INFO info{};
    SNDFILE* sf = sf_open_fd(file.fd, SFM_READ, &info, SF_FALSE);
    if (!sf) throw std::runtime_error("cannot decode music " + rel);
    struct SfClose {
        SNDFILE* p;
        ~SfClose() {
            if (p) sf_close(p);
        }
    } closer{sf};
    if ((info.channels != 1 && info.channels != 2) || info.samplerate < 8000 ||
        info.samplerate > 192000 || !supported_audio_format(info.format) || info.frames <= 0) {
        throw std::runtime_error("unsupported music format in " + rel);
    }
    if (info.frames > static_cast<sf_count_t>(info.samplerate) * 3600) {
        throw std::runtime_error("music track exceeds 1-hour limit: " + rel);
    }
    out_rel_path = rel;
    return MusicOverride{pack_path / rel, info.samplerate, info.channels,
                         static_cast<std::int64_t>(info.frames)};
}

SfxOverride read_sfx(int pack, const SfxSpec& spec, const Json& entry, std::size_t available,
                     std::string& out_rel_path) {
    const std::string rel = extract_entry_path(entry);
    File file = open_regular_file(pack, rel, kSfxFileLimit);
    SF_INFO info{};
    SNDFILE* sf = sf_open_fd(file.fd, SFM_READ, &info, SF_FALSE);
    if (!sf) throw std::runtime_error("cannot decode SFX " + rel);
    struct SfClose {
        SNDFILE* p;
        ~SfClose() {
            if (p) sf_close(p);
        }
    } closer{sf};
    if ((info.channels != 1 && info.channels != 2) || info.samplerate < 4000 ||
        info.samplerate > 96000 || !supported_audio_format(info.format) || info.frames <= 0 ||
        info.frames > kSfxMaxFrames) {
        throw std::runtime_error("unsupported SFX format or length in " + rel);
    }

    // Check explicit loop metadata if present.
    bool looped = false;
    int loop_start = 0;
    int loop_end = static_cast<int>(info.frames);
    if (entry.is_object() && (entry.contains("loop_start") || entry.contains("loop_end"))) {
        if (!entry.contains("loop_start") || !entry.contains("loop_end") ||
            !entry["loop_start"].is_number_integer() || !entry["loop_end"].is_number_integer()) {
            throw std::runtime_error("loop_start and loop_end must both be integers");
        }
        const auto ls = entry["loop_start"].get<std::int64_t>();
        const auto le = entry["loop_end"].get<std::int64_t>();
        if (ls < 0 || le <= ls || le > info.frames) {
            throw std::runtime_error("out-of-range loop_start/loop_end in " + rel);
        }
        looped = true;
        loop_start = static_cast<int>(ls);
        loop_end = static_cast<int>(le);
    } else {
        SF_INSTRUMENT inst{};
        if (sf_command(sf, SFC_GET_INSTRUMENT, &inst, sizeof(inst)) == SF_TRUE &&
            inst.loop_count > 0 && inst.loops[0].mode != SF_LOOP_NONE) {
            const auto ls = static_cast<std::int64_t>(inst.loops[0].start);
            const auto le = static_cast<std::int64_t>(inst.loops[0].end);
            if (ls >= 0 && le > ls && le <= info.frames) {
                looped = true;
                loop_start = static_cast<int>(ls);
                loop_end = static_cast<int>(le);
            }
        }
        if (!looped && spec.default_looped) {
            looped = true;
            loop_start = 0;
            loop_end = static_cast<int>(info.frames);
        }
    }

    const std::size_t expected_wav_size = 44u + static_cast<std::size_t>(info.frames) +
                                          (static_cast<std::size_t>(info.frames) & 1u) +
                                          (looped ? 68u : 0u);
    if (expected_wav_size > available) {
        throw std::runtime_error("SFX override would exceed the 128 MiB budget");
    }

    std::vector<std::uint8_t> mono_u8;
    mono_u8.reserve(static_cast<std::size_t>(info.frames));
    constexpr std::size_t kChunkFrames = 4096;
    std::vector<short> buf(kChunkFrames * static_cast<std::size_t>(info.channels));
    std::int64_t total_read = 0;
    while (total_read < info.frames) {
        const sf_count_t want = static_cast<sf_count_t>(
            std::min<std::int64_t>(kChunkFrames, info.frames - total_read));
        const sf_count_t got = sf_readf_short(sf, buf.data(), want);
        if (got <= 0) break;
        if (info.channels == 1) {
            for (sf_count_t i = 0; i < got; ++i) {
                const int s8 = std::clamp((static_cast<int>(buf[static_cast<std::size_t>(i)]) + 128) >> 8,
                                          -128, 127);
                mono_u8.push_back(static_cast<std::uint8_t>(s8 + 128));
            }
        } else {
            for (sf_count_t i = 0; i < got; ++i) {
                const std::size_t idx = static_cast<std::size_t>(i) * 2u;
                const int mixed = (static_cast<int>(buf[idx]) + static_cast<int>(buf[idx + 1])) / 2;
                const int s8 = std::clamp((mixed + 128) >> 8, -128, 127);
                mono_u8.push_back(static_cast<std::uint8_t>(s8 + 128));
            }
        }
        total_read += static_cast<std::int64_t>(got);
    }
    if (mono_u8.empty()) throw std::runtime_error("SFX decoded zero frames: " + rel);
    if (looped && loop_end > static_cast<int>(mono_u8.size())) {
        loop_end = static_cast<int>(mono_u8.size());
        if (loop_end <= loop_start) {
            looped = false;
            loop_start = 0;
            loop_end = static_cast<int>(mono_u8.size());
        }
    }

    Bytes wav = build_mono_u8_wav(mono_u8, info.samplerate, looped, loop_start, loop_end);
    if (wav.size() > available) {
        throw std::runtime_error("SFX override would exceed the 128 MiB budget");
    }
    formats::SoundSampleData probe{};
    if (!formats::decode_wav_sample(wav, probe) || probe.bits_per_sample != 8 ||
        probe.length <= 0) {
        throw std::runtime_error("synthesized WAV failed validation for " + rel);
    }

    out_rel_path = rel;
    return SfxOverride{std::move(wav), info.samplerate, probe.length, probe.loop_start,
                       probe.loop_length, looped};
}

bool valid_intro_pattern(std::string_view pattern) {
    if (pattern.empty() || pattern.size() > 128 ||
        pattern.find_first_of("/\\\0", 0, 3) != std::string_view::npos ||
        pattern.find("..") != std::string_view::npos) {
        return false;
    }
    std::string test;
    if (!format_intro_frame_name(pattern, 0, test) || test.empty() || test == "." || test == "..") {
        return false;
    }
    return test.find_first_of("/\\:\0", 0, 4) == std::string::npos;
}

IntroVideoOverride read_intro_video(int pack, const fs::path& pack_path, const IntroClipSpec& spec,
                                    const Json& entry, std::string& out_rel_dir) {
    if (!entry.is_object()) throw std::runtime_error("expected intro video object");
    if (!entry.contains("kind") || !entry["kind"].is_string() ||
        entry["kind"].get_ref<const std::string&>() != "png_sequence") {
        throw std::runtime_error("unsupported intro video kind (expected png_sequence)");
    }
    if (!entry.contains("dir") || !entry["dir"].is_string()) {
        throw std::runtime_error("missing intro video dir");
    }
    const std::string& rel_dir = entry["dir"].get_ref<const std::string&>();
    std::string pattern = "frame_{index:04d}.png";
    if (entry.contains("pattern")) {
        if (!entry["pattern"].is_string()) throw std::runtime_error("invalid intro pattern");
        pattern = entry["pattern"].get<std::string>();
    }
    if (!valid_intro_pattern(pattern)) {
        throw std::runtime_error("unsafe or invalid intro frame pattern: " + pattern);
    }

    int frame_count = spec.frame_count;
    if (entry.contains("frame_count")) {
        if (!entry["frame_count"].is_number_integer())
            throw std::runtime_error("invalid intro frame_count");
        frame_count = entry["frame_count"].get<int>();
    }
    if (frame_count != spec.frame_count) {
        throw std::runtime_error("intro frame_count must equal " + std::to_string(spec.frame_count));
    }

    double fps = 18.0;
    if (entry.contains("fps")) {
        if (!entry["fps"].is_number()) throw std::runtime_error("invalid intro fps");
        fps = entry["fps"].get<double>();
        if (!std::isfinite(fps) || fps <= 0.0 || fps > 120.0) {
            throw std::runtime_error("intro fps must be finite and in (0, 120]");
        }
    }

    File dir = open_directory(pack, rel_dir);
    std::string fname;
    for (int i = 0; i < frame_count; ++i) {
        if (!format_intro_frame_name(pattern, i, fname)) {
            throw std::runtime_error("failed to format intro frame " + std::to_string(i));
        }
        struct stat st{};
        if (fstatat(dir.fd, fname.c_str(), &st, AT_SYMLINK_NOFOLLOW) < 0 ||
            !S_ISREG(st.st_mode) || st.st_size <= 0 ||
            static_cast<std::uintmax_t>(st.st_size) > kPngLimit) {
            throw std::runtime_error("missing, symlinked or invalid intro frame " + fname);
        }
    }

    // Read & PNG-header-validate frame 0 to reject bogus/corrupt sequences immediately.
    if (!format_intro_frame_name(pattern, 0, fname)) {
        throw std::runtime_error("failed to format intro frame 0");
    }
    File f0(openat(dir.fd, fname.c_str(),
                   O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK | O_NOCTTY));
    if (f0.fd < 0) throw std::runtime_error("cannot open intro frame 0 without symlinks");
    struct stat st0{};
    if (fstat(f0.fd, &st0) < 0 || !S_ISREG(st0.st_mode) || st0.st_size <= 0 ||
        static_cast<std::uintmax_t>(st0.st_size) > kPngLimit) {
        throw std::runtime_error("invalid intro frame 0");
    }
    const Bytes f0_bytes = read_fd_bytes(f0.fd, static_cast<std::size_t>(st0.st_size), fname);
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    const std::unique_ptr<png_image, decltype(&png_image_free)> cleanup(&image, png_image_free);
    if (!png_image_begin_read_from_memory(&image, f0_bytes.data(), f0_bytes.size())) {
        throw std::runtime_error("invalid PNG header in intro frame 0: " + fname);
    }
    if (!image.width || !image.height || image.width > 8192 || image.height > 8192 ||
        image.width > kMaxPixels / image.height) {
        throw std::runtime_error("invalid PNG dimensions in intro frame 0: " + fname);
    }

    out_rel_dir = rel_dir;
    return IntroVideoOverride{pack_path / rel_dir, std::move(pattern), frame_count, fps};
}

// A trailing slash would let open() follow a symlink at the pack root.
fs::path directory_path(const fs::path& path) {
    auto dir = path.lexically_normal();
    if (dir.has_relative_path() && !dir.has_filename()) dir = dir.parent_path();
    return dir;
}

struct CloseDir {
    void operator()(DIR* dir) const { closedir(dir); }
};

template<class Visit>
void scan_root(const fs::path& root, Visit visit, std::vector<std::string>& diagnostics) {
    if (root.empty()) return;
    File fd(open(directory_path(root).c_str(), kDirectoryFlags));
    if (fd.fd < 0 && errno == ENOENT) return;
    std::unique_ptr<DIR, CloseDir> dir(fd.fd < 0 ? nullptr : fdopendir(fd.fd));
    if (!dir) {
        diagnostics.push_back("cannot open packs directory " + root.string());
        return;
    }
    fd.fd = -1; // fdopendir took ownership.
    const int parent = dirfd(dir.get());
    std::vector<std::string> names;
    for (;;) {
        errno = 0;
        auto* entry = readdir(dir.get());
        if (!entry) {
            if (errno) diagnostics.push_back("cannot list packs directory " + root.string());
            break;
        }
        const std::string name = entry->d_name;
        if (name == "." || name == "..") continue;
        struct stat st{};
        if (fstatat(parent, name.c_str(), &st, AT_SYMLINK_NOFOLLOW) < 0 || S_ISLNK(st.st_mode)) {
            diagnostics.push_back("inaccessible or symlinked pack " + (root / name).string());
        } else if (S_ISDIR(st.st_mode)) {
            names.push_back(name);
        }
    }
    std::sort(names.begin(), names.end());
    for (const auto& name : names) visit(parent, name, root / name);
}
} // namespace

std::span<const ImageSpec> menu_images() {
    static const auto images = [] {
        std::vector<ImageSpec> specs;
        detail::each_menu_image([&](ImageSpec spec, const detail::Sheet&, std::size_t) {
            specs.push_back(std::move(spec));
        });
        return specs;
    }();
    return images;
}

std::span<const std::string_view> menu_fonts() {
    static constexpr std::array<std::string_view, 12> kFonts = {
        "font.menu.red_lite",  "font.menu.red_dark",  "font.menu.red_grey",
        "font.menu.blue_lite", "font.menu.blue_dark", "font.menu.blue_grey",
        "font.ui.small",       "font.ui.mini",        "font.ui.result",
        "font.hud.pos",        "font.hud.speed",      "font.hud.yellow",
    };
    return kFonts;
}

std::span<const std::string_view> music_tracks() {
    static constexpr std::array<std::string_view, 7> kMusic = {
        "audio.music.track.02", "audio.music.track.03", "audio.music.track.04",
        "audio.music.track.05", "audio.music.track.06", "audio.music.track.07",
        "audio.music.track.08",
    };
    return kMusic;
}

std::span<const SfxSpec> sfx_samples() {
    return detail::kSfxCatalog;
}

std::span<const IntroClipSpec> intro_clips() {
    static constexpr std::array<IntroClipSpec, 6> kClips = {{
        {"video.intro.ign1", "IGN1", 150},
        {"video.intro.ign2", "IGN2", 129},
        {"video.intro.ign3_0", "IGN3_0", 97},
        {"video.intro.ign3_1", "IGN3_1", 60},
        {"video.intro.ign3_2", "IGN3_2", 40},
        {"video.intro.ign3_3", "IGN3_3", 46},
    }};
    return kClips;
}

bool format_intro_frame_name(std::string_view pattern, int index, std::string& out) {
    out.clear();
    if (index < 0 || pattern.empty()) return false;
    const std::size_t open = pattern.find('{');
    if (open == std::string_view::npos) return false;
    const std::size_t close = pattern.find('}', open);
    if (close == std::string_view::npos) return false;
    if (pattern.find('{', open + 1) != std::string_view::npos ||
        pattern.find('}', close + 1) != std::string_view::npos) {
        return false;
    }
    const std::string_view token = pattern.substr(open + 1, close - open - 1);
    int pad = 0;
    if (token == "index") {
        pad = 0;
    } else if (token.starts_with("index:0") && token.ends_with("d") && token.size() == 9) {
        const char digit = token[7];
        if (digit < '1' || digit > '8') return false;
        pad = digit - '0';
    } else {
        return false;
    }
    char num[16];
    if (pad > 0) std::snprintf(num, sizeof(num), "%0*d", pad, index);
    else std::snprintf(num, sizeof(num), "%d", index);
    out.append(pattern.substr(0, open));
    out.append(num);
    out.append(pattern.substr(close + 1));
    return true;
}

void AssetRegistry::load(const PackOptions& options) {
    diagnostics_.clear();
    images_.clear();
    fonts_.clear();
    music_.clear();
    sfx_.clear();
    intro_videos_.clear();
    origins_.clear();
    failed_pack_count_ = 0;
    struct DiscoveredDirs {
        std::vector<fs::path> app;
        std::vector<fs::path> profile;
    };
    std::map<std::string, DiscoveredDirs> enabled;
    std::vector<std::string> dedup_enabled;
    dedup_enabled.reserve(options.enabled_packs.size());
    for (std::size_t i = 0; i < options.enabled_packs.size(); ++i) {
        const auto& id = options.enabled_packs[i];
        if (!valid_id(id)) {
            diagnostics_.push_back("invalid enabled pack id at index " + std::to_string(i));
            continue;
        }
        bool seen_later = false;
        for (std::size_t j = i + 1; j < options.enabled_packs.size(); ++j) {
            if (options.enabled_packs[j] == id) {
                seen_later = true;
                break;
            }
        }
        if (!seen_later) {
            enabled.try_emplace(id);
            dedup_enabled.push_back(id);
        }
    }

    // Keep discovery separate so the configured order also determines which
    // assets fit the budget. Avoid holding one open descriptor per directory.
    auto discover_in = [&](bool from_profile, int parent, const fs::path& name,
                           const fs::path& path) {
        try {
            File pack(openat(parent, name.c_str(), kDirectoryFlags));
            if (pack.fd < 0) throw std::runtime_error("cannot open pack directory without symlinks");
            const auto doc = read_manifest(pack.fd);
            const auto& id = doc["id"].get_ref<const std::string&>();
            auto it = enabled.find(id);
            if (it == enabled.end()) return;
            auto& dirs = from_profile ? it->second.profile : it->second.app;
            if (!dirs.empty() && dirs.back().parent_path() == path.parent_path())
                diagnostics_.push_back(path.string() + ": duplicate pack id " + id);
            dirs.push_back(path);
        } catch (const std::exception& e) {
            diagnostics_.push_back(path.string() + ": " + e.what());
        }
    };
    auto discover_app = [&](int parent, const fs::path& name, const fs::path& path) {
        discover_in(false, parent, name, path);
    };
    auto discover_profile = [&](int parent, const fs::path& name, const fs::path& path) {
        discover_in(true, parent, name, path);
    };

    std::size_t remaining = kDecodedLimit;
    auto apply = [&](const fs::path& path, std::string_view expected_id = {}) {
        try {
            File parent(expected_id.empty() ? -1 : open(path.parent_path().c_str(), kDirectoryFlags));
            File pack(expected_id.empty() ? open(directory_path(path).c_str(), kDirectoryFlags)
                                          : openat(parent.fd, path.filename().c_str(), kDirectoryFlags));
            if (pack.fd < 0) throw std::runtime_error("cannot open pack directory without symlinks");
            const auto doc = read_manifest(pack.fd);
            const auto& pack_id = doc["id"].get_ref<const std::string&>();
            if (!expected_id.empty() && pack_id != expected_id)
                throw std::runtime_error("pack id changed during discovery");
            const bool has_overrides = doc.contains("overrides");
            const bool has_audio = doc.contains("audio");
            const bool has_video = doc.contains("video");
            if (!has_overrides && !has_audio && !has_video)
                throw std::runtime_error("expected an overrides, audio or video object");
            if (has_overrides && !doc["overrides"].is_object())
                throw std::runtime_error("expected an overrides object");
            if (has_audio && !doc["audio"].is_object())
                throw std::runtime_error("expected an audio object");
            if (has_video && !doc["video"].is_object())
                throw std::runtime_error("expected a video object");

            if (has_overrides) {
                const auto& entries = doc["overrides"];
                for (const auto& spec : menu_images()) {
                    const auto entry = entries.find(spec.id);
                    if (entry == entries.end()) continue;
                    const auto* previous = find(spec.id);
                    const auto available = remaining + (previous ? previous->pixels.size() : 0);
                    try {
                        auto image = read_image(pack.fd, spec, *entry, available);
                        const auto used = image.pixels.size();
                        images_.insert_or_assign(spec.id, std::move(image));
                        origins_.insert_or_assign(
                            spec.id,
                            AssetOrigin{pack_id, path, (*entry)["path"].get<std::string>()});
                        remaining = available - used;
                    } catch (const std::exception& e) {
                        diagnostics_.push_back(path.string() + ": " + spec.id + ": " + e.what());
                    }
                }
                for (const auto id : menu_fonts()) {
                    const std::string key(id);
                    const auto entry = entries.find(key);
                    if (entry == entries.end()) continue;
                    const auto* previous = find_font(id);
                    const auto available = remaining + (previous ? previous->ttf_bytes.size() : 0);
                    try {
                        auto font = read_font(pack.fd, *entry, available);
                        const auto used = font.ttf_bytes.size();
                        fonts_.insert_or_assign(key, std::move(font));
                        origins_.insert_or_assign(
                            key, AssetOrigin{pack_id, path, (*entry)["path"].get<std::string>()});
                        remaining = available - used;
                    } catch (const std::exception& e) {
                        diagnostics_.push_back(path.string() + ": " + key + ": " + e.what());
                    }
                }
            }

            if (has_audio) {
                const auto& audio = doc["audio"];
                for (const auto id : music_tracks()) {
                    const std::string key(id);
                    const auto entry = audio.find(key);
                    if (entry == audio.end()) continue;
                    try {
                        std::string rel;
                        auto track = read_music(pack.fd, path, *entry, rel);
                        music_.insert_or_assign(key, std::move(track));
                        origins_.insert_or_assign(key, AssetOrigin{pack_id, path, std::move(rel)});
                    } catch (const std::exception& e) {
                        diagnostics_.push_back(path.string() + ": " + key + ": " + e.what());
                    }
                }
                for (const auto& spec : sfx_samples()) {
                    const std::string key(spec.id);
                    const auto entry = audio.find(key);
                    if (entry == audio.end()) continue;
                    const auto* previous = find_sfx(spec.id);
                    const auto available = remaining + (previous ? previous->wav_bytes.size() : 0);
                    try {
                        std::string rel;
                        auto sample = read_sfx(pack.fd, spec, *entry, available, rel);
                        const auto used = sample.wav_bytes.size();
                        sfx_.insert_or_assign(key, std::move(sample));
                        origins_.insert_or_assign(key, AssetOrigin{pack_id, path, std::move(rel)});
                        remaining = available - used;
                    } catch (const std::exception& e) {
                        diagnostics_.push_back(path.string() + ": " + key + ": " + e.what());
                    }
                }
            }

            if (has_video) {
                const auto& video = doc["video"];
                for (const auto& spec : intro_clips()) {
                    const std::string key(spec.id);
                    const auto entry = video.find(key);
                    if (entry == video.end()) continue;
                    try {
                        std::string rel_dir;
                        auto clip = read_intro_video(pack.fd, path, spec, *entry, rel_dir);
                        intro_videos_.insert_or_assign(key, std::move(clip));
                        origins_.insert_or_assign(key,
                                                  AssetOrigin{pack_id, path, std::move(rel_dir)});
                    } catch (const std::exception& e) {
                        diagnostics_.push_back(path.string() + ": " + key + ": " + e.what());
                    }
                }
            }
        } catch (const std::exception& e) {
            ++failed_pack_count_;
            diagnostics_.push_back(path.string() + ": " + e.what());
        }
    };
    if (!enabled.empty()) {
        scan_root(options.app_packs, discover_app, diagnostics_);
        scan_root(options.profile_packs, discover_profile, diagnostics_);
        for (const auto& id : dedup_enabled) {
            const auto it = enabled.find(id);
            if (it == enabled.end()) continue;
            const auto& dirs = !it->second.profile.empty() ? it->second.profile : it->second.app;
            if (dirs.empty()) {
                ++failed_pack_count_;
                diagnostics_.push_back("enabled pack not found: " + id);
            }
            for (const auto& path : dirs) apply(path, id);
        }
    }
    for (const auto& dir : options.cli_packs) apply(dir);
}

std::vector<DiscoveredPack> discover_packs(const PackOptions& options,
                                           std::vector<std::string>* diagnostics) {
    std::vector<std::string> local_diag;
    auto& diag = diagnostics ? *diagnostics : local_diag;

    auto inspect_manifest = [&](int pack_fd, const fs::path& path, PackSource source) -> DiscoveredPack {
        const auto doc = read_manifest(pack_fd);
        const bool has_overrides = doc.contains("overrides");
        const bool has_audio = doc.contains("audio");
        const bool has_video = doc.contains("video");
        if (!has_overrides && !has_audio && !has_video)
            throw std::runtime_error("expected an overrides, audio or video object");
        if (has_overrides && !doc["overrides"].is_object())
            throw std::runtime_error("expected an overrides object");
        if (has_audio && !doc["audio"].is_object())
            throw std::runtime_error("expected an audio object");
        if (has_video && !doc["video"].is_object())
            throw std::runtime_error("expected a video object");
        std::size_t count = 0;
        if (has_overrides) {
            const auto& entries = doc["overrides"];
            for (const auto& spec : menu_images()) {
                if (entries.contains(spec.id)) ++count;
            }
            for (const auto id : menu_fonts()) {
                if (entries.contains(std::string(id))) ++count;
            }
        }
        if (has_audio) {
            const auto& audio = doc["audio"];
            for (const auto id : music_tracks()) {
                if (audio.contains(std::string(id))) ++count;
            }
            for (const auto& spec : sfx_samples()) {
                if (audio.contains(std::string(spec.id))) ++count;
            }
        }
        if (has_video) {
            const auto& video = doc["video"];
            for (const auto& spec : intro_clips()) {
                if (video.contains(std::string(spec.id))) ++count;
            }
        }
        const auto& id = doc["id"].get_ref<const std::string&>();
        std::string name = id;
        if (doc.contains("name") && doc["name"].is_string()) {
            const auto& raw = doc["name"].get_ref<const std::string&>();
            if (!raw.empty()) {
                name = raw.size() > 48 ? raw.substr(0, 48) : raw;
            }
        }
        return DiscoveredPack{id, std::move(name), source, path, count};
    };

    std::map<std::string, DiscoveredPack> installed;
    auto scan_source = [&](const fs::path& root, PackSource source) {
        scan_root(
            root,
            [&](int parent, const fs::path& name, const fs::path& path) {
                try {
                    File pack(openat(parent, name.c_str(), kDirectoryFlags));
                    if (pack.fd < 0)
                        throw std::runtime_error("cannot open pack directory without symlinks");
                    auto info = inspect_manifest(pack.fd, path, source);
                    installed.insert_or_assign(info.id, std::move(info));
                } catch (const std::exception& e) {
                    diag.push_back(path.string() + ": " + e.what());
                }
            },
            diag);
    };
    scan_source(options.app_packs, PackSource::app);
    scan_source(options.profile_packs, PackSource::profile);

    std::vector<DiscoveredPack> out;
    out.reserve(installed.size() + options.cli_packs.size());
    for (auto& [id, info] : installed) out.push_back(std::move(info));

    for (const auto& cli_dir : options.cli_packs) {
        try {
            File pack(open(directory_path(cli_dir).c_str(), kDirectoryFlags));
            if (pack.fd < 0)
                throw std::runtime_error("cannot open pack directory without symlinks");
            out.push_back(inspect_manifest(pack.fd, cli_dir, PackSource::cli));
        } catch (const std::exception& e) {
            diag.push_back(cli_dir.string() + ": " + e.what());
        }
    }
    return out;
}

const RgbaImage* AssetRegistry::find(std::string_view id) const {
    const auto it = images_.find(id);
    return it == images_.end() ? nullptr : &it->second;
}

const FontOverride* AssetRegistry::find_font(std::string_view id) const {
    const auto it = fonts_.find(id);
    return it == fonts_.end() ? nullptr : &it->second;
}

const MusicOverride* AssetRegistry::find_music(std::string_view id) const {
    const auto it = music_.find(id);
    return it == music_.end() ? nullptr : &it->second;
}

const SfxOverride* AssetRegistry::find_sfx(std::string_view id) const {
    const auto it = sfx_.find(id);
    return it == sfx_.end() ? nullptr : &it->second;
}

const IntroVideoOverride* AssetRegistry::find_intro_video(std::string_view id) const {
    const auto it = intro_videos_.find(id);
    return it == intro_videos_.end() ? nullptr : &it->second;
}

const AssetOrigin* AssetRegistry::find_origin(std::string_view id) const {
    const auto it = origins_.find(id);
    return it == origins_.end() ? nullptr : &it->second;
}

} // namespace rd::assets
