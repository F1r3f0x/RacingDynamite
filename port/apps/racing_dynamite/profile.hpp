#pragma once
#include <rd/core/engine.hpp>
#include <filesystem>
#include <fstream>
#include <unistd.h>

namespace rd::sdl {
class Profile {
    using Path = std::filesystem::path;
    Path root_;
    static constexpr const char* files[] = {"MOOSEJAW.GST", "GOLDRUSH.GST", "SNAKEISL.GST",
                                             "LOSTRUIN.GST", "YODELPEA.GST", "CAPETHOR.GST",
                                             "TOKYOBUL.GST"};
    Path ghost(std::size_t i) const { return root_ / "GHOSTS" / files[i]; }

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
            if (n <= 0) break;
            offset += n;
        }
        if (close(fd) || offset != bytes.size() || rename(temp.c_str(), path.c_str())) {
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
        for (std::size_t i = 0; i < std::size(files); ++i)
            if (std::filesystem::exists(ghost(i)) &&
                !engine.import_best(i, read(ghost(i), formats::kGstFileSize)))
                throw std::runtime_error("Invalid ghost " + ghost(i).string());
    }

    void store(Engine& engine, bool reset = false) const {
        if (root_.empty()) return;
        save(root_ / "IGN_WIN.BTZ", engine.context().menu.export_settings());
        for (std::size_t i = 0; i < std::size(files); ++i) {
            const auto& best = engine.best_trials()[i];
            if (reset) std::filesystem::remove(ghost(i));
            else if (!best.records.empty()) save(ghost(i), formats::save_gst_ghost(best));
        }
    }
};
} // namespace rd::sdl
