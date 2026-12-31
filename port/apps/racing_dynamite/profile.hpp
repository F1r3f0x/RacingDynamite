#pragma once
#include <rd/core/engine.hpp>
#include <rd/core/input/menu_reset.h>
#include <cerrno>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <optional>
#include <system_error>
#include <unistd.h>

namespace rd::sdl {
class Profile {
    using Path = std::filesystem::path;
    Path root_;
    struct DisplayPreferences {
        i32 resolution;
        i32 viewport;
    };
    std::optional<DisplayPreferences> original_display_;

    MenuState::SettingsImage settings_image(const MenuState& menu) const {
        if (!original_display_) return menu.export_settings();
        // Export derives screen_size from the inverted viewport selector. Keep
        // both fields consistent without changing the live race/menu state.
        auto shared = menu;
        shared.values[10][0] = original_display_->resolution;
        shared.values[10][1] = original_display_->viewport;
        return shared.export_settings();
    }

    Path ghost(std::size_t i) const { return root_ / "GHOSTS" / rd_ghost_filename(i); }

    static std::vector<u8> read(const Path& path, std::size_t size) {
        std::ifstream input(path, std::ios::binary);
        std::vector<u8> bytes(size);
        if (!input.read(reinterpret_cast<char*>(bytes.data()), size) ||
            input.peek() != std::char_traits<char>::eof())
            throw std::runtime_error("Cannot read profile file " + path.string());
        return bytes;
    }

    static void save(const Path& path, std::span<const u8> bytes) {
        std::filesystem::create_directories(path.parent_path());
        auto temp = path.string() + ".tmp.XXXXXX";
        int fd = mkstemp(temp.data());
        if (fd < 0) throw std::runtime_error("Cannot create temporary save for " + path.string());
        std::size_t offset = 0;
        while (offset < bytes.size()) {
            auto n = write(fd, bytes.data() + offset, bytes.size() - offset);
            if (n < 0) {
                if (errno == EINTR) continue;
                break;
            }
            if (n == 0) break;
            offset += n;
        }
        const bool synced = (offset == bytes.size()) && (fsync(fd) == 0);
        if (close(fd) || !synced || rename(temp.c_str(), path.c_str())) {
            unlink(temp.c_str());
            throw std::runtime_error("Cannot save " + path.string());
        }
    }

public:
    explicit Profile(Path root) : root_(std::move(root)) {}
    void load(Engine& engine) const {
        if (root_.empty()) return;
        const auto settings = root_ / "IGN_WIN.BTZ";
        if (std::filesystem::exists(settings) &&
            !engine.context().menu.load_settings(read(settings, formats::kBtzFileSize)))
            throw std::runtime_error("Invalid settings " + settings.string());
        for (std::size_t i = 0; i < engine.best_trials().size(); ++i)
            if (std::filesystem::exists(ghost(i)) &&
                !engine.import_best(i, read(ghost(i), formats::kGstFileSize)))
                throw std::runtime_error("Invalid ghost " + ghost(i).string());
    }

    // Enhanced has a separate display configuration. Pin only the Original
    // display choices after load, so all later saves still share new progress.
    void preserve_original_display(const MenuState& menu) {
        original_display_ = DisplayPreferences{menu.values[10][0], menu.values[10][1]};
    }

    void store(Engine& engine, bool reset = false) const {
        if (root_.empty()) return;
        save(root_ / "IGN_WIN.BTZ", settings_image(engine.context().menu));
        if (reset) {
            // Pin the selected directory for all seven calls. Never follow a
            // redirected GHOSTS directory or remove a directory as a save.
            int dir = open((root_ / "GHOSTS").c_str(), O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC | O_PATH);
            if (dir < 0) {
                if (errno == ENOENT) return;
                throw std::runtime_error("Cannot open profile ghost directory");
            }
            int failure = 0;
            for (auto i : engine.context().menu.ghost_reset_order)
                if (unlinkat(dir, rd_ghost_filename(i), 0) && errno != ENOENT && !failure)
                    failure = errno;
            close(dir);
            if (failure) throw std::system_error(failure, std::generic_category(), "Cannot reset ghosts");
        }
    }

    void save_trial(const formats::GstGhost& best) const {
        if (root_.empty()) return;
        if (best.track < 0 || best.track >= 7 || best.records.size() != formats::kGstRecordCount)
            throw std::runtime_error("Invalid time trial recording");
        save(ghost(best.track), formats::save_gst_ghost(best));
    }
};
} // namespace rd::sdl
