#include <rd/assets/asset_exporter.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include "menu_images.hpp"

#include <nlohmann/json.hpp>
#include <png.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <fstream>
#include <stdexcept>
#include <system_error>

namespace rd::assets {
namespace {
namespace fs = std::filesystem;

void write_sprite(const fs::path& output, const ImageSpec& spec, const formats::PicImage& sheet,
                  std::size_t offset, const hal::Palette256& palette, bool opaque) {
    if (spec.width <= 0 || spec.height <= 0 || offset % sheet.width + spec.width > sheet.width ||
        offset + (spec.height - 1) * sheet.width + spec.width > sheet.pixels.size())
        throw std::runtime_error("invalid source rectangle for " + spec.id);
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    image.width = spec.width;
    image.height = spec.height;
    image.format = PNG_FORMAT_RGBA;
    std::vector<u8> pixels(PNG_IMAGE_SIZE(image));
    auto* dst = pixels.data();
    for (int y = 0; y < spec.height; ++y) {
        for (int x = 0; x < spec.width; ++x) {
            const auto index = sheet.pixels[offset + y * sheet.width + x];
            const auto color = palette[index];
            *dst++ = color.r;
            *dst++ = color.g;
            *dst++ = color.b;
            *dst++ = (opaque || index) ? 255 : 0;
        }
    }
    const bool ok = png_image_write_to_file(&image, output.c_str(), 0, pixels.data(), 0, nullptr);
    png_image_free(&image);
    if (!ok) throw std::runtime_error("cannot write " + output.string());
}

void write_pack(hal::IFileSystem& files, const fs::path& dir) {
    std::vector<u8> bytes;
    hal::Palette256 palette{};
    std::string_view loaded_palette;

    fs::create_directory(dir / "ui");
    fs::create_directory(dir / "hud");
    fs::create_directory(dir / "loading");
    nlohmann::ordered_json manifest = {{"schema_version", 1}, {"id", "retail_menu"}};
    auto& overrides = manifest["overrides"];
    formats::PicImage sheet;
    std::string_view loaded_sheet;
    detail::each_menu_image([&](const ImageSpec& spec, const detail::Sheet& source, std::size_t offset) {
        if (loaded_palette != source.palette) {
            if (!files.read_file(source.palette, bytes) ||
                !formats::load_col_palette(bytes, palette))
                throw std::runtime_error(std::string("missing or invalid ") + source.palette);
            loaded_palette = source.palette;
        }
        if (loaded_sheet != source.path) {
            if (!files.read_file(source.path, bytes) || !formats::load_pic_image(bytes, sheet) ||
                sheet.width != source.width || sheet.height != source.height)
                throw std::runtime_error(std::string("missing or invalid ") + source.path);
            loaded_sheet = source.path;
        }
        const auto dot = spec.id.find('.');
        if (dot == std::string::npos || dot == 0 || dot + 1 >= spec.id.size())
            throw std::runtime_error("invalid asset id " + spec.id);
        const auto path = spec.id.substr(0, dot) + "/" + spec.id.substr(dot + 1) + ".png";
        write_sprite(dir / path, spec, sheet, offset, palette, source.opaque);
        overrides[spec.id] = {{"path", path}, {"logical_size", {spec.width, spec.height}}};
    });

    std::ofstream file(dir / "pack.json", std::ios::binary);
    file << manifest.dump(2) << '\n';
    file.close();
    if (!file) throw std::runtime_error("cannot write pack.json");
}
} // namespace

bool export_menu_assets(hal::IFileSystem& files, const fs::path& out, std::string& error) {
    error.clear();
    std::string staging;
    try {
        auto dest = out;
        if (dest.has_relative_path() && !dest.has_filename()) dest = dest.parent_path();
        if (dest.empty() || fs::exists(fs::symlink_status(dest)))
            throw std::runtime_error("export requires a new directory: " + out.string());
        const auto parent = dest.parent_path();
        if (!parent.empty()) fs::create_directories(parent);
        auto name = (parent / ".rd-menu-XXXXXX").string();
        if (!mkdtemp(name.data()))
            throw std::system_error(errno, std::generic_category(), "cannot create export directory");
        staging = std::move(name);
        write_pack(files, staging);
        // Publish the complete pack only if the destination is still unused.
        if (renameat2(AT_FDCWD, staging.c_str(), AT_FDCWD, dest.c_str(), RENAME_NOREPLACE) != 0)
            throw std::system_error(errno, std::generic_category(), "cannot publish " + dest.string());
        return true;
    } catch (const std::exception& e) {
        error = e.what();
        std::error_code ignored;
        if (!staging.empty()) fs::remove_all(staging, ignored);
        return false;
    }
}

} // namespace rd::assets
