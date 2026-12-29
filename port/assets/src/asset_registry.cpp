#include <rd/assets/asset_registry.hpp>
#include "menu_images.hpp"

#include <nlohmann/json.hpp>
#include <png.h>

#include <algorithm>
#include <cerrno>
#include <dirent.h>
#include <fcntl.h>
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
constexpr std::size_t kMaxPixels = 16 * 1024 * 1024;
constexpr std::size_t kDecodedLimit = 128 * 1024 * 1024;

constexpr int kDirectoryFlags = O_RDONLY | O_NOFOLLOW | O_DIRECTORY | O_CLOEXEC;

struct File {
    int fd;
    explicit File(int value) : fd(value) {}
    File(const File&) = delete;
    File& operator=(const File&) = delete;
    ~File() { if (fd >= 0) close(fd); }
};

// Pin each parent while opening its child. A check on the final path alone
// would still allow a symlink in an intermediate directory.
Bytes read_file(int pack, const std::string& path, std::size_t limit) {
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
    Bytes data(static_cast<std::size_t>(st.st_size));
    std::size_t pos = 0;
    while (pos < data.size()) {
        const auto count = read(file.fd, data.data() + pos, data.size() - pos);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) throw std::runtime_error("cannot read " + path);
        pos += static_cast<std::size_t>(count);
    }
    return data;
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
        if (tag == 0x68656164u) has_head = true;      // head
        else if (tag == 0x636D6170u) has_cmap = true; // cmap
        else if (tag == 0x68686561u) has_hhea = true; // hhea
        else if (tag == 0x6D617870u) has_maxp = true; // maxp
        else if (tag == 0x686D7478u) has_hmtx = true; // hmtx
        else if (tag == 0x676C7966u || tag == 0x43464620u || tag == 0x43464632u)
            has_outlines = true; // glyf / CFF / CFF2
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

void AssetRegistry::load(const PackOptions& options) {
    diagnostics_.clear();
    images_.clear();
    fonts_.clear();
    origins_.clear();
    failed_pack_count_ = 0;
    std::map<std::string, std::vector<fs::path>> enabled;
    for (std::size_t i = 0; i < options.enabled_packs.size(); ++i) {
        const auto& id = options.enabled_packs[i];
        if (valid_id(id)) enabled.try_emplace(id);
        else diagnostics_.push_back("invalid enabled pack id at index " + std::to_string(i));
    }

    // Keep discovery separate so the configured order also determines which
    // assets fit the budget. Avoid holding one open descriptor per directory.
    auto discover = [&](int parent, const fs::path& name, const fs::path& path) {
        try {
            File pack(openat(parent, name.c_str(), kDirectoryFlags));
            if (pack.fd < 0) throw std::runtime_error("cannot open pack directory without symlinks");
            const auto doc = read_manifest(pack.fd);
            const auto& id = doc["id"].get_ref<const std::string&>();
            auto it = enabled.find(id);
            if (it == enabled.end()) return;
            auto& dirs = it->second;
            if (!dirs.empty() && dirs.back().parent_path() == path.parent_path())
                diagnostics_.push_back(path.string() + ": duplicate pack id " + id);
            dirs.push_back(path);
        } catch (const std::exception& e) {
            diagnostics_.push_back(path.string() + ": " + e.what());
        }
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
            if (!doc.contains("overrides") || !doc["overrides"].is_object())
                throw std::runtime_error("expected an overrides object");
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
        } catch (const std::exception& e) {
            ++failed_pack_count_;
            diagnostics_.push_back(path.string() + ": " + e.what());
        }
    };
    if (!enabled.empty()) {
        scan_root(options.app_packs, discover, diagnostics_);
        scan_root(options.profile_packs, discover, diagnostics_);
        for (const auto& id : options.enabled_packs) {
            const auto it = enabled.find(id);
            if (it == enabled.end()) continue;
            if (it->second.empty()) {
                ++failed_pack_count_;
                diagnostics_.push_back("enabled pack not found: " + id);
            }
            for (const auto& path : it->second) apply(path, id);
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
        if (!doc.contains("overrides") || !doc["overrides"].is_object())
            throw std::runtime_error("expected an overrides object");
        const auto& entries = doc["overrides"];
        std::size_t count = 0;
        for (const auto& spec : menu_images()) {
            if (entries.contains(spec.id)) ++count;
        }
        for (const auto id : menu_fonts()) {
            if (entries.contains(std::string(id))) ++count;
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

const AssetOrigin* AssetRegistry::find_origin(std::string_view id) const {
    const auto it = origins_.find(id);
    return it == origins_.end() ? nullptr : &it->second;
}

} // namespace rd::assets
