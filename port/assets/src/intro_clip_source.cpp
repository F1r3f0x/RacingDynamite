#include <rd/assets/intro_clip_source.hpp>
#include <rd/core/gfx/menu_widgets.h>

#include <png.h>

#include <algorithm>
#include <cerrno>
#include <fcntl.h>
#include <memory>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace rd::assets {
namespace {

constexpr std::size_t kPngLimit = 32 * 1024 * 1024;
constexpr std::size_t kMaxPixels = 16 * 1024 * 1024;
constexpr std::array<int, 7> kCumulativeFrames = {0, 150, 279, 376, 436, 476, 522};

struct FdGuard {
    int fd;
    explicit FdGuard(int f) : fd(f) {}
    FdGuard(const FdGuard&) = delete;
    FdGuard& operator=(const FdGuard&) = delete;
    ~FdGuard() {
        if (fd >= 0) close(fd);
    }
};

std::filesystem::path normalize_dir_path(const std::filesystem::path& path) {
    auto dir = path.lexically_normal();
    if (dir.has_relative_path() && !dir.has_filename()) dir = dir.parent_path();
    return dir;
}

bool decode_frame_png(const IntroVideoOverride& clip, const std::string& filename,
                      RgbaImage& out) {
    if (filename.empty() || filename.find_first_of("/\\:\0", 0, 4) != std::string::npos ||
        filename == "." || filename == "..") {
        return false;
    }
    int raw_fd = -1;
    if (!clip.pack_root.empty() && !clip.relative_dir.empty()) {
        raw_fd = open_pack_file_nofollow(clip.pack_root, clip.relative_dir + "/" + filename,
                                         kPngLimit);
    } else {
        FdGuard dir_fd(
            open(normalize_dir_path(clip.dir_path).c_str(), O_RDONLY | O_NOFOLLOW | O_DIRECTORY | O_CLOEXEC));
        if (dir_fd.fd < 0) return false;
        raw_fd = openat(dir_fd.fd, filename.c_str(),
                        O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK | O_NOCTTY);
    }
    FdGuard file_fd(raw_fd);
    if (file_fd.fd < 0) return false;
    struct stat st{};
    if (fstat(file_fd.fd, &st) < 0 || !S_ISREG(st.st_mode)) return false;
    if (st.st_size <= 0 || static_cast<std::uintmax_t>(st.st_size) > kPngLimit) return false;

    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(st.st_size));
    std::size_t pos = 0;
    while (pos < bytes.size()) {
        const auto n = read(file_fd.fd, bytes.data() + pos, bytes.size() - pos);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return false;
        pos += static_cast<std::size_t>(n);
    }

    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    const std::unique_ptr<png_image, decltype(&png_image_free)> cleanup(&image, png_image_free);
    if (!png_image_begin_read_from_memory(&image, bytes.data(), bytes.size())) return false;
    if (!image.width || !image.height || image.width > 8192 || image.height > 8192 ||
        image.width > kMaxPixels / image.height) {
        return false;
    }
    image.format = PNG_FORMAT_RGBA;
    out.width = static_cast<int>(image.width);
    out.height = static_cast<int>(image.height);
    out.pixels.resize(PNG_IMAGE_SIZE(image));
    if (!png_image_finish_read(&image, nullptr, out.pixels.data(), 0, nullptr)) {
        out = {};
        return false;
    }
    return true;
}

} // namespace

IntroFrameCoord map_intro_frame(int decoded_frame_count) noexcept {
    if (decoded_frame_count <= 0 || decoded_frame_count > kCumulativeFrames.back()) {
        return {};
    }
    const int idx = decoded_frame_count - 1;
    for (int clip = 0; clip < 6; ++clip) {
        if (idx >= kCumulativeFrames[clip] && idx < kCumulativeFrames[clip + 1]) {
            return {clip, idx - kCumulativeFrames[clip]};
        }
    }
    return {};
}

IntroFadeState evaluate_intro_fade(double elapsed, int decoded_frame_count) noexcept {
    IntroFadeState state{};
    if (decoded_frame_count <= 0 || elapsed <= 0.0 || elapsed >= 1278.0) {
        return state;
    }
    const RdMenuFade fade = rd_menu_fade(elapsed, 0);
    if (fade.from == RD_FADE_BLACK || fade.to == RD_FADE_MENU) {
        return state;
    }
    if (fade.from == RD_FADE_WHITE && fade.to == RD_FADE_MOVIE) {
        state.draw_movie = true;
        state.r = state.g = state.b = 1.0f;
        state.mix_t = 1.0f - std::clamp(static_cast<float>(fade.factor) / 256.0f, 0.0f, 1.0f);
        return state;
    }
    if (fade.from == RD_FADE_MOVIE && fade.to == RD_FADE_WHITE) {
        state.draw_movie = true;
        state.r = state.g = state.b = 1.0f;
        state.mix_t = std::clamp(static_cast<float>(fade.factor) / 256.0f, 0.0f, 1.0f);
        return state;
    }
    state.draw_movie = true;
    state.mix_t = 0.0f;
    return state;
}

void PngSequenceIntroSource::configure_from_registry(const AssetRegistry& registry) {
    clips_ = {};
    const auto specs = intro_clips();
    for (std::size_t i = 0; i < specs.size() && i < kClipCount; ++i) {
        if (const auto* ov = registry.find_intro_video(specs[i].id)) {
            clips_[i] = *ov;
        }
    }
    for (auto& slot : cache_) {
        slot.clip_index = -1;
        slot.clip_frame = -1;
        slot.generation = 0;
        slot.cache_key = 0;
        slot.image = {};
    }
    ++generation_;
}

void PngSequenceIntroSource::clear() {
    clips_ = {};
    for (auto& slot : cache_) {
        slot = {};
    }
    ++generation_;
}

bool PngSequenceIntroSource::has_clip(int clip_index) const noexcept {
    if (clip_index < 0 || static_cast<std::size_t>(clip_index) >= kClipCount) return false;
    return clips_[static_cast<std::size_t>(clip_index)].has_value();
}

const RgbaImage* PngSequenceIntroSource::get_frame(int clip_index, int clip_frame,
                                                   std::uint64_t* out_cache_key) {
    if (out_cache_key) *out_cache_key = 0;
    if (!has_clip(clip_index) || clip_frame < 0) return nullptr;
    const auto& clip = *clips_[static_cast<std::size_t>(clip_index)];
    if (clip_frame >= clip.frame_count) return nullptr;

    for (const auto& slot : cache_) {
        if (slot.generation == generation_ && slot.clip_index == clip_index &&
            slot.clip_frame == clip_frame && !slot.image.pixels.empty()) {
            if (out_cache_key) *out_cache_key = slot.cache_key;
            return &slot.image;
        }
    }

    std::string filename;
    if (!format_intro_frame_name(clip.pattern, clip_frame, filename)) return nullptr;
    RgbaImage decoded;
    if (!decode_frame_png(clip, filename, decoded)) return nullptr;

    auto& slot = cache_[next_slot_];
    next_slot_ = (next_slot_ + 1) % kRingSize;
    slot.clip_index = clip_index;
    slot.clip_frame = clip_frame;
    slot.generation = generation_;
    slot.cache_key = next_cache_key_++;
    slot.image = std::move(decoded);
    if (out_cache_key) *out_cache_key = slot.cache_key;
    return &slot.image;
}

} // namespace rd::assets
