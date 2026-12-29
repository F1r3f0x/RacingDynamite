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

void AssetRegistry::load(const PackOptions& options) {
    diagnostics_.clear();
    images_.clear();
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
            if (!expected_id.empty() && doc["id"].get_ref<const std::string&>() != expected_id)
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
                    remaining = available - used;
                } catch (const std::exception& e) {
                    diagnostics_.push_back(path.string() + ": " + spec.id + ": " + e.what());
                }
            }
        } catch (const std::exception& e) {
            diagnostics_.push_back(path.string() + ": " + e.what());
        }
    };
    if (!enabled.empty()) {
        scan_root(options.app_packs, discover, diagnostics_);
        scan_root(options.profile_packs, discover, diagnostics_);
        for (const auto& id : options.enabled_packs) {
            const auto it = enabled.find(id);
            if (it == enabled.end()) continue;
            if (it->second.empty()) diagnostics_.push_back("enabled pack not found: " + id);
            for (const auto& path : it->second) apply(path, id);
        }
    }
    for (const auto& dir : options.cli_packs) apply(dir);
}

const RgbaImage* AssetRegistry::find(std::string_view id) const {
    const auto it = images_.find(id);
    return it == images_.end() ? nullptr : &it->second;
}

} // namespace rd::assets
