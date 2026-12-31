#ifndef RD_LAUNCHER_EXTRACTOR_HPP
#define RD_LAUNCHER_EXTRACTOR_HPP

#include <atomic>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace rd::launcher {

enum class MediaSourceKind {
    unknown,
    optical_drive,
    retail_cue,
    retail_iso,
    gog_dir,
    gog_image,
    gog_installer,
    mounted_dir,
};

const char* media_source_kind_id(MediaSourceKind kind) noexcept;

struct SourceProbe {
    MediaSourceKind kind = MediaSourceKind::unknown;
    std::string description;
    std::string sha1;
    std::string known_match;
    bool has_audio = false;
    std::string error;
};

struct ExtractProgress {
    float fraction = 0.0f;
    std::string stage;
    std::string detail;
};

using ProgressCallback = std::function<void(const ExtractProgress&)>;

struct ExtractResult {
    bool ok = false;
    MediaSourceKind kind = MediaSourceKind::unknown;
    int extracted_files = 0;
    int music_tracks = 0;
    std::filesystem::path data_dir;
    std::filesystem::path music_dir;
    std::filesystem::path toc_path;
    std::vector<std::string> warnings;
    std::string error;
};

std::vector<std::filesystem::path> detect_optical_drives();

SourceProbe probe_source(const std::filesystem::path& source);

// The destination must be new or empty. Never merge two installations.
ExtractResult extract_media(const std::filesystem::path& source,
                            const std::filesystem::path& out_dir,
                            ProgressCallback progress = {},
                            const std::atomic<bool>* cancel = nullptr);

// Own only a unique directory created by this import. Keep it on disk once
// launcher.json has been successfully replaced. Cancel and failure clean it up.
class PendingImport {
    std::filesystem::path root_;

public:
    PendingImport() = default;
    PendingImport(const PendingImport&) = delete;
    PendingImport& operator=(const PendingImport&) = delete;
    ~PendingImport();

    ExtractResult extract(const std::filesystem::path& source,
                          const std::filesystem::path& pref_dir,
                          ProgressCallback progress = {},
                          const std::atomic<bool>* cancel = nullptr);
    const std::filesystem::path& root() const noexcept { return root_; }
    void keep() noexcept { root_.clear(); }
};

struct TfxImportResult {
    bool ok = false;
    int copied_files = 0;
    std::filesystem::path tfx_dir;
    std::string error;
};

// Validate source_dir and copy ONLY the 13 .TFX files into dest_dir via a staged
// directory swap. Skips Ign_3dfx.exe, DLLs, and docs; leaves source_dir read-only.
TfxImportResult import_tfx_patch(const std::filesystem::path& source_dir,
                                 const std::filesystem::path& dest_dir);

} // namespace rd::launcher

#endif // RD_LAUNCHER_EXTRACTOR_HPP
