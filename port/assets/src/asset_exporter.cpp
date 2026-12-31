#include <rd/assets/asset_exporter.hpp>
#include <rd/assets/asset_registry.hpp>
#include <rd/core/formats/audio_formats.hpp>
#include <rd/core/formats/cdp_video.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include <rd/core/formats/track_formats.hpp>
#include <rd/core/foundation/chunk_reader.hpp>
#include "menu_images.hpp"
#include "wav_writer.hpp"

#include <nlohmann/json.hpp>
#include <png.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <fstream>
#include <stdexcept>
#include <string_view>
#include <system_error>

namespace rd::assets {
namespace {
namespace fs = std::filesystem;

void write_rgba_png(const fs::path& output, int width, int height, const std::vector<u8>& pixels) {
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    image.width = static_cast<png_uint_32>(width);
    image.height = static_cast<png_uint_32>(height);
    image.format = PNG_FORMAT_RGBA;
    const bool ok = png_image_write_to_file(&image, output.c_str(), 0, pixels.data(), 0, nullptr);
    png_image_free(&image);
    if (!ok) throw std::runtime_error("cannot write " + output.string());
}

void write_sprite(const fs::path& output, const ImageSpec& spec, const formats::PicImage& sheet,
                  std::size_t offset, const hal::Palette256& palette, bool opaque) {
    if (spec.width <= 0 || spec.height <= 0 || offset % sheet.width + spec.width > sheet.width ||
        offset + (spec.height - 1) * sheet.width + spec.width > sheet.pixels.size())
        throw std::runtime_error("invalid source rectangle for " + spec.id);
    std::vector<u8> pixels(static_cast<std::size_t>(spec.width) * spec.height * 4u);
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
    write_rgba_png(output, spec.width, spec.height, pixels);
}

void write_menu_pack(hal::IFileSystem& files, const fs::path& dir) {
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

std::string upper_ascii(std::string_view s) {
    std::string out(s);
    for (char& ch : out) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    return out;
}

std::string sfx_rel_path(std::string_view id) {
    constexpr std::string_view kPrefix = "audio.sfx.";
    if (!id.starts_with(kPrefix) || id.size() <= kPrefix.size()) {
        throw std::runtime_error("invalid SFX asset id " + std::string(id));
    }
    std::string rest(id.substr(kPrefix.size()));
    std::replace(rest.begin(), rest.end(), '.', '/');
    return "audio/sfx/" + rest + ".wav";
}

std::string intro_rel_dir(std::string_view id) {
    constexpr std::string_view kPrefix = "video.intro.";
    if (!id.starts_with(kPrefix) || id.size() <= kPrefix.size()) {
        throw std::runtime_error("invalid intro asset id " + std::string(id));
    }
    return "video/" + std::string(id.substr(kPrefix.size()));
}

void write_media_pack(hal::IFileSystem& files, const fs::path& dir,
                      const MediaExportOptions& options, MediaExportSummary& counts) {
    nlohmann::ordered_json manifest = {
        {"schema_version", 1},
        {"id", "retail_media"},
        {"name", "Retail Media Template"},
    };
    counts = {};

    if (options.include_sfx) {
        auto& audio = manifest["audio"];
        std::vector<u8> raw;
        std::vector<u8> unsigned_pcm;
        for (const auto& spec : sfx_samples()) {
            const std::string vpath =
                std::string(spec.retail_dir) + "/" + std::string(spec.retail_file);
            if (!files.read_file(vpath, raw)) {
                throw std::runtime_error("missing retail SFX " + vpath);
            }
            const auto dot = spec.retail_file.rfind('.');
            if (dot == std::string_view::npos) {
                throw std::runtime_error("retail SFX missing extension: " + vpath);
            }
            const std::string ext = upper_ascii(spec.retail_file.substr(dot));
            formats::SoundSampleData sample{};
            bool decoded = false;
            if (ext == ".WAV") decoded = formats::decode_wav_sample(raw, sample);
            else if (ext == ".PAT") decoded = formats::decode_pat_sample(raw, sample);
            else if (ext == ".XI") decoded = formats::decode_xi_sample(raw, sample);
            else if (ext == ".RW8") decoded = formats::decode_rw8_sample(raw, sample);
            if (!decoded || sample.bits_per_sample != 8 || sample.length <= 0 ||
                static_cast<std::size_t>(sample.length) > sample.pcm.size() ||
                sample.sample_rate <= 0) {
                throw std::runtime_error("invalid or unsupported retail SFX " + vpath);
            }

            unsigned_pcm.resize(static_cast<std::size_t>(sample.length));
            for (int i = 0; i < sample.length; ++i) {
                unsigned_pcm[static_cast<std::size_t>(i)] =
                    static_cast<u8>(sample.pcm[static_cast<std::size_t>(i)] ^ 0x80u);
            }
            const int ls = std::clamp<int>(sample.loop_start, 0, sample.length);
            const int le = std::clamp<int>(sample.loop_start + sample.loop_length, 0, sample.length);
            const bool has_subrange_loop = (le > ls) && (ls > 0 || le < sample.length);
            const bool emit_smpl = has_subrange_loop || spec.default_looped;
            const auto wav = detail::build_mono_u8_wav(
                unsigned_pcm, sample.sample_rate, emit_smpl, has_subrange_loop ? ls : 0,
                has_subrange_loop ? le : sample.length, /*inclusive_smpl_end=*/true);

            const std::string rel = sfx_rel_path(spec.id);
            const fs::path dst = dir / rel;
            fs::create_directories(dst.parent_path());
            std::ofstream out(dst, std::ios::binary);
            out.write(reinterpret_cast<const char*>(wav.data()),
                      static_cast<std::streamsize>(wav.size()));
            out.close();
            if (!out) throw std::runtime_error("cannot write " + dst.string());

            if (has_subrange_loop) {
                audio[std::string(spec.id)] = {
                    {"path", rel},
                    {"loop_start", ls},
                    {"loop_end", le},
                };
            } else {
                audio[std::string(spec.id)] = rel;
            }
            ++counts.sfx_count;
        }
    }

    if (options.include_intro_videos) {
        constexpr std::size_t kWidth = 320;
        constexpr std::size_t kHeight = 200;
        constexpr std::string_view kPattern = "frame_{index:04d}.png";
        auto& video = manifest["video"];
        std::vector<u8> raw;
        // Persistent frame buffer across all 6 clips, matching Engine::update_intro().
        std::vector<u8> indexed(kWidth * kHeight, 0u);
        std::vector<u8> rgba(kWidth * kHeight * 4u, 255u);
        std::string fname;
        for (const auto& spec : intro_clips()) {
            const std::string retail_path =
                "BALTAZAR/DATA/" + std::string(spec.name) + ".CDP";
            if (!files.read_file(retail_path, raw)) {
                throw std::runtime_error("missing retail intro clip " + retail_path);
            }
            formats::CdpDecoder decoder;
            if (!decoder.open(raw) || decoder.width() != kWidth || decoder.height() != kHeight ||
                decoder.loop_flag() != 0 || decoder.frame_count() != spec.frame_count) {
                throw std::runtime_error("invalid retail intro clip " + retail_path);
            }
            const std::string rel_dir = intro_rel_dir(spec.id);
            fs::create_directories(dir / rel_dir);
            const auto& palette = decoder.palette();
            for (int f = 0; f < spec.frame_count; ++f) {
                const i32 more = decoder.decode_next_frame(indexed);
                if (more < 0 || ((f + 1 < spec.frame_count) ? (more <= 0) : (more != 0))) {
                    throw std::runtime_error("CDP decode mismatch in " + retail_path +
                                             " at frame " + std::to_string(f));
                }
                auto* dst = rgba.data();
                for (std::size_t p = 0; p < indexed.size(); ++p) {
                    const auto color = palette[indexed[p]];
                    *dst++ = color.r;
                    *dst++ = color.g;
                    *dst++ = color.b;
                    *dst++ = 255u;
                }
                if (!format_intro_frame_name(kPattern, f, fname)) {
                    throw std::runtime_error("cannot format intro frame name");
                }
                write_rgba_png(dir / rel_dir / fname, static_cast<int>(kWidth),
                               static_cast<int>(kHeight), rgba);
                ++counts.video_frame_count;
            }
            video[std::string(spec.id)] = {
                {"kind", "png_sequence"},
                {"dir", rel_dir},
                {"pattern", kPattern},
                {"frame_count", spec.frame_count},
                {"fps", 18.0},
            };
            ++counts.video_clip_count;
        }
    }

    std::ofstream file(dir / "pack.json", std::ios::binary);
    file << manifest.dump(2) << '\n';
    file.close();
    if (!file) throw std::runtime_error("cannot write pack.json");
}

std::string tex_rel_path(std::string_view id) {
    constexpr std::string_view kPrefix = "tex.";
    if (!id.starts_with(kPrefix) || id.size() <= kPrefix.size()) {
        throw std::runtime_error("invalid texture asset id " + std::string(id));
    }
    std::string rest(id.substr(kPrefix.size()));
    std::replace(rest.begin(), rest.end(), '.', '/');
    return "textures/" + rest + ".png";
}

void write_texture_pack(hal::IFileSystem& files, const fs::path& dir, std::size_t& page_count) {
    constexpr std::size_t kPageBytes = 65536u;
    nlohmann::ordered_json manifest = {
        {"schema_version", 1},
        {"id", "retail_textures"},
        {"name", "Retail 3D Texture Template"},
    };
    auto& textures = manifest["textures"];
    page_count = 0;

    std::vector<u8> tex_bytes;
    std::string_view loaded_tex;
    hal::Palette256 palette{};
    std::string_view loaded_palette;
    std::vector<u8> pal_bytes;
    std::vector<u8> rgba(kPageBytes * 4u, 255u);

    for (const auto& spec : texture_pages()) {
        if (loaded_palette != spec.retail_palette) {
            if (!files.read_file(spec.retail_palette, pal_bytes) ||
                !formats::load_col_palette(pal_bytes, palette)) {
                throw std::runtime_error("missing or invalid " + std::string(spec.retail_palette));
            }
            loaded_palette = spec.retail_palette;
        }
        if (loaded_tex != spec.retail_tex) {
            if (!files.read_file(spec.retail_tex, tex_bytes) || tex_bytes.empty()) {
                throw std::runtime_error("missing or invalid " + std::string(spec.retail_tex));
            }
            loaded_tex = spec.retail_tex;
        }
        const std::size_t base_off = static_cast<std::size_t>(spec.page_index) * kPageBytes;
        if (base_off >= tex_bytes.size()) {
            throw std::runtime_error("page out of range for " + std::string(spec.id));
        }
        const std::size_t avail = std::min<std::size_t>(kPageBytes, tex_bytes.size() - base_off);
        auto* dst = rgba.data();
        for (std::size_t i = 0; i < kPageBytes; ++i) {
            const u8 idx = (i < avail) ? tex_bytes[base_off + i] : 0u;
            const auto col = palette[idx];
            *dst++ = col.r;
            *dst++ = col.g;
            *dst++ = col.b;
            *dst++ = 255u; // Keep index 0 opaque for shared opaque/cutout .TEX pages.
        }
        const std::string rel = tex_rel_path(spec.id);
        const fs::path dst_path = dir / rel;
        fs::create_directories(dst_path.parent_path());
        write_rgba_png(dst_path, 256, 256, rgba);
        textures[std::string(spec.id)] = {
            {"path", rel},
            {"mipmaps", true},
            {"anisotropy", 8},
        };
        ++page_count;
    }

    std::ofstream file(dir / "pack.json", std::ios::binary);
    file << manifest.dump(2) << '\n';
    file.close();
    if (!file) throw std::runtime_error("cannot write pack.json");
}

void write_car_pack(hal::IFileSystem& files, const fs::path& dir, std::size_t& car_count) {
    static constexpr std::array<const char*, 11> kCarSlugs = {
        "cooper", "monster", "pickup", "police", "porsche", "redneck",
        "schoolbus", "truck", "bug", "ambulance", "banana",
    };
    static constexpr std::array<const char*, 11> kCarNames = {
        "Cooper", "Monster", "Pickup", "Police", "Porsche", "Redneck",
        "School Bus", "Truck", "Bug", "Ambulance", "Banana",
    };

    std::vector<u8> cars_plc_bytes, cars_msh_bytes, menu_plc_bytes, menu_msh_bytes;
    if (!files.read_file("CARS/CARS.PLC", cars_plc_bytes) ||
        !files.read_file("CARS/CARS.MSH", cars_msh_bytes)) {
        throw std::runtime_error("missing CARS/CARS.PLC or CARS/CARS.MSH");
    }
    formats::PlcFile cars_plc{};
    if (!formats::load_plc_file(cars_plc_bytes, cars_plc)) {
        throw std::runtime_error("invalid CARS/CARS.PLC");
    }
    formats::PlcFile menu_plc{};
    const bool has_menu_cars = files.read_file("BALTAZAR/DATA/MENUCAR.PLC", menu_plc_bytes) &&
                               files.read_file("BALTAZAR/DATA/MENUCAR.MSH", menu_msh_bytes) &&
                               formats::load_plc_file(menu_plc_bytes, menu_plc);

    auto write_bin = [](const fs::path& p, std::span<const u8> data) {
        fs::create_directories(p.parent_path());
        std::ofstream out(p, std::ios::binary);
        out.write(reinterpret_cast<const char*>(data.data()),
                  static_cast<std::streamsize>(data.size()));
        out.close();
        if (!out) throw std::runtime_error("cannot write " + p.string());
    };

    auto slice_submesh = [](std::span<const u8> msh, i32 dword_off) -> std::span<const u8> {
        if (dword_off < 0) throw std::runtime_error("negative submesh offset");
        const std::size_t boff = static_cast<std::size_t>(dword_off) * 4u;
        formats::MshSubmesh sub{};
        if (!formats::parse_msh_submesh(msh, static_cast<u32>(dword_off), sub)) {
            throw std::runtime_error("invalid car submesh");
        }
        const std::size_t sz = 8u + sub.vertices.size() * 12u + sub.polygons.size() * 44u;
        return msh.subspan(boff, sz);
    };

    nlohmann::json manifest = {
        {"schema_version", 1},
        {"id", "retail_cars"},
        {"name", "Retail Car Templates"},
        {"version", "1.0.0"},
        {"cars", nlohmann::json::array()},
    };
    auto& cars_arr = manifest["cars"];
    car_count = 0;

    for (int slot = 0; slot < 11; ++slot) {
        std::array<const formats::PlcObject*, 5> parts{};
        for (const auto& obj : cars_plc.objects) {
            if (obj.model_type >= slot * 10 && obj.model_type <= slot * 10 + 4) {
                parts[static_cast<std::size_t>(obj.model_type - slot * 10)] = &obj;
            }
        }
        for (int p = 0; p < 5; ++p) {
            if (!parts[static_cast<std::size_t>(p)]) {
                throw std::runtime_error("missing car part for slot " + std::to_string(slot));
            }
        }

        std::vector<u8> out_msh;
        std::vector<u8> out_plc(4u + 5u * 20u, 0u);
        BinaryWriter pw(out_plc);
        pw.write_u32_le(5u);
        for (int p = 0; p < 5; ++p) {
            const auto* src = parts[static_cast<std::size_t>(p)];
            const auto sub_span = slice_submesh(cars_msh_bytes, src->submesh_offset);
            const i32 new_off = static_cast<i32>(out_msh.size() / 4u);
            out_msh.insert(out_msh.end(), sub_span.begin(), sub_span.end());
            pw.write_i32_le(new_off);
            pw.write_i32_le(p);
            pw.write_i32_le(src->pos_x);
            pw.write_i32_le(src->pos_y);
            pw.write_i32_le(src->pos_z);
        }

        char folder_buf[64];
        std::snprintf(folder_buf, sizeof(folder_buf), "cars/car_%02d_%s", slot,
                      kCarSlugs[static_cast<std::size_t>(slot)]);
        const std::string rel_dir(folder_buf);
        const fs::path car_dir = dir / rel_dir;
        write_bin(car_dir / "car.plc", out_plc);
        write_bin(car_dir / "car.msh", out_msh);

        if (has_menu_cars) {
            for (const auto& mobj : menu_plc.objects) {
                if (mobj.model_type != slot) continue;
                const auto msub = slice_submesh(menu_msh_bytes, mobj.submesh_offset);
                std::vector<u8> mplc_out(4u + 20u, 0u);
                BinaryWriter mpw(mplc_out);
                mpw.write_u32_le(1u);
                mpw.write_i32_le(0);
                mpw.write_i32_le(slot);
                mpw.write_i32_le(mobj.pos_x);
                mpw.write_i32_le(mobj.pos_y);
                mpw.write_i32_le(mobj.pos_z);
                write_bin(car_dir / "menucar.plc", mplc_out);
                write_bin(car_dir / "menucar.msh", msub);
                break;
            }
        }

        const std::string cid = std::string("retail_") + kCarSlugs[static_cast<std::size_t>(slot)];
        const nlohmann::json sidecar = {
            {"schema_version", 1},
            {"id", cid},
            {"display_name", kCarNames[static_cast<std::size_t>(slot)]},
            {"version", "1.0.0"},
            {"base_slot", slot},
        };
        {
            std::ofstream sc(car_dir / "car.json", std::ios::binary);
            sc << sidecar.dump(2) << '\n';
            sc.close();
            if (!sc) throw std::runtime_error("cannot write car.json");
        }
        cars_arr.push_back({
            {"id", cid},
            {"name", kCarNames[static_cast<std::size_t>(slot)]},
            {"version", "1.0.0"},
            {"dir", rel_dir},
            {"manifest", rel_dir + "/car.json"},
            {"base_slot", slot},
            {"mount_slot", nullptr},
        });
        ++car_count;
    }

    std::ofstream file(dir / "pack.json", std::ios::binary);
    file << manifest.dump(2) << '\n';
    file.close();
    if (!file) throw std::runtime_error("cannot write pack.json");
}

template <typename WriteFn>
bool publish_staged_dir(const fs::path& out, std::string_view prefix, WriteFn&& write_fn,
                        std::string& error) {
    error.clear();
    std::string staging;
    try {
        auto dest = out;
        if (dest.has_relative_path() && !dest.has_filename()) dest = dest.parent_path();
        if (dest.empty() || fs::exists(fs::symlink_status(dest)))
            throw std::runtime_error("export requires a new directory: " + out.string());
        const auto parent = dest.parent_path();
        if (!parent.empty()) fs::create_directories(parent);
        auto name = (parent / (std::string(prefix) + "XXXXXX")).string();
        if (!mkdtemp(name.data()))
            throw std::system_error(errno, std::generic_category(), "cannot create export directory");
        staging = std::move(name);
        write_fn(staging);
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

} // namespace

bool export_menu_assets(hal::IFileSystem& files, const fs::path& out, std::string& error) {
    return publish_staged_dir(
        out, ".rd-menu-", [&](const fs::path& dir) { write_menu_pack(files, dir); }, error);
}

bool export_media_assets(hal::IFileSystem& files, const fs::path& out, std::string& error,
                         const MediaExportOptions& options, MediaExportSummary* summary) {
    if (!options.include_sfx && !options.include_intro_videos) {
        error = "media export requires at least one enabled category";
        return false;
    }
    MediaExportSummary counts{};
    const bool ok = publish_staged_dir(
        out, ".rd-media-",
        [&](const fs::path& dir) { write_media_pack(files, dir, options, counts); }, error);
    if (ok && summary) *summary = counts;
    return ok;
}

bool export_texture_assets(hal::IFileSystem& files, const fs::path& out, std::string& error,
                           std::size_t* exported_pages) {
    std::size_t count = 0;
    const bool ok = publish_staged_dir(
        out, ".rd-tex-", [&](const fs::path& dir) { write_texture_pack(files, dir, count); },
        error);
    if (ok && exported_pages) *exported_pages = count;
    return ok;
}

bool export_car_assets(hal::IFileSystem& files, const fs::path& out, std::string& error,
                       std::size_t* exported_cars) {
    std::size_t count = 0;
    const bool ok = publish_staged_dir(
        out, ".rd-cars-", [&](const fs::path& dir) { write_car_pack(files, dir, count); }, error);
    if (ok && exported_cars) *exported_cars = count;
    return ok;
}

} // namespace rd::assets
