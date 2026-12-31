#include <rd/assets/tfx_patch.hpp>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <utility>

namespace rd::assets {
namespace {

struct TileCopy {
    i32 dst_tile;
    i32 src_tile;
};

constexpr TileCopy kCanadaCopies[] = {
    {0x55, 0}, {0x56, 1}, {0x57, 2}, {0x58, 3},
};

constexpr TileCopy kUsaCopies[] = {
    {0xAC, 0}, {0xAD, 1}, {0xAE, 2},  {0xAF, 3},  {0xB4, 4},  {0xB5, 5},  {0xB6, 6},
    {0xB7, 7}, {0x4A, 8}, {0x52, 9},  {0x5B, 10}, {0x61, 11}, {0x88, 12}, {0xAB, 13},
};

constexpr TileCopy kCaribCopies[] = {
    {0x00, 0},  {0x28, 1},  {0x16, 2},  {0x17, 3},  {0x18, 4},  {0x19, 5},  {0x1A, 6},
    {0x1B, 7},  {0x1C, 8},  {0x1D, 9},  {0x1E, 10}, {0x1F, 11}, {0x20, 12}, {0x21, 13},
    {0x22, 14}, {0x23, 15}, {0x2F, 16}, {0x25, 17}, {0x26, 18}, {0x27, 19},
};

constexpr TileCopy kBrazilCopies[] = {
    {0xA6, 0},  {0x55, 1},  {0x56, 2},  {0x57, 3},  {0x58, 4},  {0x59, 5},
    {0x5A, 6},  {0x5B, 7},  {0x5C, 8},  {0x5D, 9},  {0x5E, 10}, {0x5F, 11},
    {0x60, 12}, {0x61, 13}, {0x62, 14}, {0x63, 15}, {0x64, 16}, {0x65, 17},
    {0x66, 18}, {0x67, 19}, {0x9B, 20}, {0x9C, 21},
};

constexpr TileCopy kAustriaCopies[] = {
    {0x1D, 0}, {0x1E, 1}, {0x1F, 2}, {0x23, 3}, {0x20, 4}, {0x21, 5}, {0x22, 6},
};

constexpr TileCopy kIcelandCopies[] = {
    {0x4B, 0}, {0x98, 1}, {0x7F, 2}, {0x80, 3}, {0x47, 4}, {0x48, 5}, {0x49, 6}, {0x4A, 7},
};

constexpr TileCopy kJapanCopies[] = {
    {0x20, 0}, {0x21, 1}, {0x22, 2},
};

std::string to_lower_ascii(std::string_view s) {
    std::string out(s);
    for (char& ch : out) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return out;
}

bool is_real_directory(const std::filesystem::path& p) {
    std::error_code ec;
    const auto st = std::filesystem::symlink_status(p, ec);
    return !ec && std::filesystem::is_directory(st) && !std::filesystem::is_symlink(st);
}

bool is_real_regular_file(const std::filesystem::path& p) {
    std::error_code ec;
    const auto st = std::filesystem::symlink_status(p, ec);
    return !ec && std::filesystem::is_regular_file(st) && !std::filesystem::is_symlink(st);
}

enum class ChildMatch {
    not_found,
    ok,
    rejected_symlink_or_type,
};

ChildMatch find_child_ci_strict(const std::filesystem::path& dir, std::string_view name_lower,
                                bool want_dir, std::filesystem::path& out_path) {
    out_path.clear();
    if (dir.empty() || !is_real_directory(dir)) return ChildMatch::not_found;
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (ec) break;
        if (to_lower_ascii(entry.path().filename().string()) != name_lower) continue;
        const auto st = std::filesystem::symlink_status(entry.path(), ec);
        if (ec) {
            ec.clear();
            return ChildMatch::rejected_symlink_or_type;
        }
        if (std::filesystem::is_symlink(st)) return ChildMatch::rejected_symlink_or_type;
        if (want_dir) {
            if (!std::filesystem::is_directory(st)) return ChildMatch::rejected_symlink_or_type;
        } else {
            if (!std::filesystem::is_regular_file(st)) return ChildMatch::rejected_symlink_or_type;
        }
        out_path = entry.path();
        return ChildMatch::ok;
    }
    return ChildMatch::not_found;
}

std::filesystem::path resolve_tfx_base(const std::filesystem::path& dir) {
    if (dir.empty() || !is_real_directory(dir)) return {};
    std::filesystem::path probe;
    if (find_child_ci_strict(dir, "general", true, probe) == ChildMatch::ok ||
        find_child_ci_strict(dir, "levels", true, probe) == ChildMatch::ok) {
        return dir;
    }
    std::filesystem::path sub;
    if (find_child_ci_strict(dir, "3dfx", true, sub) == ChildMatch::ok) {
        if (find_child_ci_strict(sub, "general", true, probe) == ChildMatch::ok ||
            find_child_ci_strict(sub, "levels", true, probe) == ChildMatch::ok) {
            return sub;
        }
    }
    if (find_child_ci_strict(dir, "data", true, sub) == ChildMatch::ok) {
        if (find_child_ci_strict(sub, "general", true, probe) == ChildMatch::ok ||
            find_child_ci_strict(sub, "levels", true, probe) == ChildMatch::ok) {
            return sub;
        }
    }
    return dir;
}

bool read_regular_file_exact(const std::filesystem::path& path, std::size_t expected_size,
                             std::vector<u8>& out, std::string* error) {
    if (!is_real_regular_file(path)) {
        if (error) *error = "Not a regular file: " + path.string();
        return false;
    }
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        if (error) *error = "Cannot open file: " + path.string();
        return false;
    }
    out.resize(expected_size);
    if (expected_size > 0) {
        in.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(expected_size));
        if (in.gcount() != static_cast<std::streamsize>(expected_size)) {
            if (error) *error = "Short read on file: " + path.string();
            return false;
        }
    }
    if (in.peek() != std::char_traits<char>::eof()) {
        if (error) *error = "Unexpected trailing bytes in file: " + path.string();
        return false;
    }
    return true;
}

std::span<const TileCopy> track_tile_copies(i32 track_id) noexcept {
    switch (track_id) {
    case 0: return kCanadaCopies;
    case 1: return kUsaCopies;
    case 2: return kCaribCopies;
    case 3: return kBrazilCopies;
    case 4: return kAustriaCopies;
    case 5: return kIcelandCopies;
    case 6: return kJapanCopies;
    default: return {};
    }
}

} // namespace

TfxValidationReport validate_tfx_patch(const std::filesystem::path& dir) {
    TfxValidationReport report{};
    if (dir.empty()) {
        report.missing_items.push_back("3Dfx patch directory");
        return report;
    }
    if (!is_real_directory(dir)) {
        report.missing_items.push_back(dir.string());
        return report;
    }

    const auto base = resolve_tfx_base(dir);
    report.root_dir = base;

    std::filesystem::path general_dir;
    const auto gen_match = find_child_ci_strict(base, "general", true, general_dir);
    if (gen_match == ChildMatch::rejected_symlink_or_type) {
        report.invalid_items.push_back("GENERAL/ (must be a real directory, not a symlink)");
    } else if (gen_match != ChildMatch::ok) {
        report.missing_items.push_back("GENERAL/");
    }

    std::filesystem::path levels_dir;
    const auto lvl_match = find_child_ci_strict(base, "levels", true, levels_dir);
    if (lvl_match == ChildMatch::rejected_symlink_or_type) {
        report.invalid_items.push_back("LEVELS/ (must be a real directory, not a symlink)");
    } else if (lvl_match != ChildMatch::ok) {
        report.missing_items.push_back("LEVELS/");
    }

    std::error_code ec;
    if (!general_dir.empty()) {
        for (std::size_t i = 0; i < kTfxGeneralCount; ++i) {
            const std::string lower = to_lower_ascii(kTfxGeneralNames[i]);
            const std::string label = "GENERAL/" + std::string(kTfxGeneralNames[i]);
            std::filesystem::path file;
            const auto fm = find_child_ci_strict(general_dir, lower, false, file);
            if (fm == ChildMatch::not_found) {
                report.missing_items.push_back(label);
                continue;
            }
            if (fm == ChildMatch::rejected_symlink_or_type) {
                report.invalid_items.push_back(label + " (symlink or non-regular file)");
                continue;
            }
            const auto sz = std::filesystem::file_size(file, ec);
            if (ec || sz != kTfxGeneralSheetBytes) {
                ec.clear();
                report.invalid_items.push_back(label + " (expected exact 65536 bytes)");
                continue;
            }
            report.general_paths[i] = file;
            ++report.general_found;
        }
    }

    if (!levels_dir.empty()) {
        for (std::size_t i = 0; i < kTfxTrackCount; ++i) {
            const auto& spec = kTfxTrackSpecs[i];
            const std::string dir_lower = to_lower_ascii(spec.dir_name);
            const std::string file_lower = to_lower_ascii(spec.file_name);
            const std::string label =
                "LEVELS/" + std::string(spec.dir_name) + "/" + std::string(spec.file_name);

            std::filesystem::path track_dir;
            const auto dm = find_child_ci_strict(levels_dir, dir_lower, true, track_dir);
            if (dm == ChildMatch::not_found) {
                report.missing_items.push_back(label);
                continue;
            }
            if (dm == ChildMatch::rejected_symlink_or_type) {
                report.invalid_items.push_back("LEVELS/" + std::string(spec.dir_name) +
                                               "/ (symlink or non-directory)");
                continue;
            }

            std::filesystem::path file;
            const auto fm = find_child_ci_strict(track_dir, file_lower, false, file);
            if (fm == ChildMatch::not_found) {
                report.missing_items.push_back(label);
                continue;
            }
            if (fm == ChildMatch::rejected_symlink_or_type) {
                report.invalid_items.push_back(label + " (symlink or non-regular file)");
                continue;
            }
            const auto sz = std::filesystem::file_size(file, ec);
            const std::size_t min_bytes = spec.min_tiles * kTfxTileBytes;
            if (ec || sz < min_bytes || sz > kTfxMaxFileBytes || (sz % kTfxTileBytes) != 0) {
                ec.clear();
                report.invalid_items.push_back(label + " (invalid size; expected >= " +
                                               std::to_string(min_bytes) +
                                               " bytes, 4096-byte multiple)");
                continue;
            }
            report.track_paths[i] = file;
            ++report.tracks_found;
        }
    }

    report.valid = report.missing_items.empty() && report.invalid_items.empty() &&
                   report.general_found == static_cast<int>(kTfxGeneralCount) &&
                   report.tracks_found == static_cast<int>(kTfxTrackCount);
    return report;
}

std::filesystem::path discover_tfx_root(const std::filesystem::path& explicit_dir,
                                        const std::filesystem::path& assets_dir,
                                        const std::filesystem::path& saved_tfx_dir,
                                        bool include_dev_fallbacks) {
    auto try_dir = [](const std::filesystem::path& candidate) -> std::filesystem::path {
        if (candidate.empty()) return {};
        const auto rep = validate_tfx_patch(candidate);
        return rep.valid ? rep.root_dir : std::filesystem::path{};
    };

    // 1. Explicit override fails closed.
    if (!explicit_dir.empty()) {
        return try_dir(explicit_dir);
    }

    // 2. Saved launcher tfx_dir.
    if (auto found = try_dir(saved_tfx_dir); !found.empty()) {
        return found;
    }

    // 3. Inside assets_dir (3dfx/, then data/).
    if (!assets_dir.empty()) {
        if (auto found = try_dir(assets_dir / "3dfx"); !found.empty()) return found;
        if (auto found = try_dir(assets_dir / "3DFX"); !found.empty()) return found;
        if (auto found = try_dir(assets_dir / "data"); !found.empty()) return found;
    }

    // 4. Optional local development workspace fallbacks.
    if (include_dev_fallbacks) {
        std::vector<std::filesystem::path> candidates;
        if (!assets_dir.empty()) {
            candidates.push_back(assets_dir / ".." / "3DFX");
            candidates.push_back(assets_dir / ".." / "3dfx");
            candidates.push_back(assets_dir / ".." / ".." / "3DFX");
            candidates.push_back(assets_dir / ".." / ".." / "3dfx");
        }
        candidates.emplace_back("3DFX");
        candidates.emplace_back("3dfx");
        candidates.emplace_back("../3DFX");
        candidates.emplace_back("../3dfx");
        for (const auto& c : candidates) {
            if (auto found = try_dir(c); !found.empty()) return found;
        }
    }

    return {};
}

void TfxPatchBundle::clear() noexcept {
    loaded = false;
    source_root.clear();
    for (auto& g : general) g.clear();
    for (auto& t : tracks) t.clear();
    ++generation;
}

bool TfxPatchBundle::load_from_dir(const std::filesystem::path& dir, std::string* error) {
    const auto rep = validate_tfx_patch(dir);
    if (!rep.valid) {
        if (error) {
            if (!rep.invalid_items.empty()) {
                *error = "Invalid 3Dfx patch file: " + rep.invalid_items.front();
            } else if (!rep.missing_items.empty()) {
                *error = "Missing 3Dfx patch file: " + rep.missing_items.front();
            } else {
                *error = "Invalid 3Dfx patch directory: " + dir.string();
            }
        }
        return false;
    }

    std::array<std::vector<u8>, kTfxGeneralCount> staged_general{};
    std::array<std::vector<u8>, kTfxTrackCount> staged_tracks{};
    std::error_code ec;

    for (std::size_t i = 0; i < kTfxGeneralCount; ++i) {
        if (!read_regular_file_exact(rep.general_paths[i], kTfxGeneralSheetBytes,
                                     staged_general[i], error)) {
            return false;
        }
    }
    for (std::size_t i = 0; i < kTfxTrackCount; ++i) {
        const auto sz = std::filesystem::file_size(rep.track_paths[i], ec);
        if (ec || sz < kTfxTrackSpecs[i].min_tiles * kTfxTileBytes || sz > kTfxMaxFileBytes ||
            (sz % kTfxTileBytes) != 0) {
            if (error) *error = "Invalid track .TFX size: " + rep.track_paths[i].string();
            return false;
        }
        if (!read_regular_file_exact(rep.track_paths[i], static_cast<std::size_t>(sz),
                                     staged_tracks[i], error)) {
            return false;
        }
    }

    general = std::move(staged_general);
    tracks = std::move(staged_tracks);
    source_root = rep.root_dir;
    loaded = true;
    ++generation;
    return true;
}

bool copy_tfx_subtile_64x64(std::span<u8> dst_tex, i32 dst_tile, std::span<const u8> src_tfx,
                            i32 src_tile) noexcept {
    if (dst_tile < 0 || src_tile < 0) return false;
    const std::size_t d = static_cast<std::size_t>(dst_tile);
    const std::size_t s = static_cast<std::size_t>(src_tile);
    const std::size_t dst_off = (((d & 0xFFFCu) << 6) + (d & 3u)) << 6;
    const std::size_t src_off = (((s & 0xFFFCu) << 6) + (s & 3u)) << 6;
    constexpr std::size_t kTileSpanBytes = 63u * 256u + 64u;
    if (dst_off + kTileSpanBytes > dst_tex.size()) return false;
    if (src_off + kTileSpanBytes > src_tfx.size()) return false;

    for (std::size_t row = 0; row < 64u; ++row) {
        std::memcpy(dst_tex.data() + dst_off + row * 256u,
                    src_tfx.data() + src_off + row * 256u, 64u);
    }
    return true;
}

bool apply_track_tfx_overlays(i32 track_id, std::span<u8> track_tex,
                              std::span<const u8> track_tfx) noexcept {
    const auto copies = track_tile_copies(track_id);
    if (copies.empty()) return false;
    for (const auto& c : copies) {
        if (!copy_tfx_subtile_64x64(track_tex, c.dst_tile, track_tfx, c.src_tile)) {
            return false;
        }
    }
    return true;
}

bool compose_race_tfx_textures(const gfx::LisaTextures& base, i32 track_id,
                               const TfxPatchBundle& bundle, gfx::LisaTextures& out) {
    if (!bundle.loaded || track_id < 0 || track_id >= static_cast<i32>(kTfxTrackCount)) {
        return false;
    }
    if (base.sheets.size() < 2u + kTfxGeneralCount) return false;
    const auto track_span = base.sheets[0].mip_level(0);
    if (track_span.empty()) return false;

    std::vector<u8> patched_track(track_span.begin(), track_span.end());
    if (!apply_track_tfx_overlays(track_id, patched_track,
                                  bundle.tracks[static_cast<std::size_t>(track_id)])) {
        return false;
    }

    gfx::LisaTextures composed = base;
    if (!composed.generate_mipmaps(0, patched_track, 0)) return false;
    for (std::size_t i = 0; i < kTfxGeneralCount; ++i) {
        if (!composed.generate_mipmaps(static_cast<u32>(2u + i), bundle.general[i], 0)) {
            return false;
        }
    }

    out = std::move(composed);
    return true;
}

bool compose_menu_tfx_textures(const gfx::LisaTextures& base, const TfxPatchBundle& bundle,
                               gfx::LisaTextures& out) {
    constexpr std::size_t kCanadaPage5Slot = 5u;
    constexpr std::size_t kGeneralBaseSlot = 23u;
    if (!bundle.loaded || base.sheets.size() < kGeneralBaseSlot + kTfxGeneralCount) {
        return false;
    }
    const auto page5_span = base.sheets[kCanadaPage5Slot].mip_level(0);
    if (page5_span.size() < kTfxGeneralSheetBytes) return false;

    std::vector<u8> patched_page5(page5_span.begin(), page5_span.end());
    const auto& canada_tfx = bundle.tracks[0];
    if (!copy_tfx_subtile_64x64(patched_page5, 5, canada_tfx, 0) ||
        !copy_tfx_subtile_64x64(patched_page5, 6, canada_tfx, 1) ||
        !copy_tfx_subtile_64x64(patched_page5, 7, canada_tfx, 2) ||
        !copy_tfx_subtile_64x64(patched_page5, 8, canada_tfx, 3)) {
        return false;
    }

    gfx::LisaTextures composed = base;
    if (!composed.generate_mipmaps(static_cast<u32>(kCanadaPage5Slot), patched_page5, 0)) {
        return false;
    }
    for (std::size_t i = 0; i < kTfxGeneralCount; ++i) {
        if (!composed.generate_mipmaps(static_cast<u32>(kGeneralBaseSlot + i),
                                       bundle.general[i], 0)) {
            return false;
        }
    }

    out = std::move(composed);
    return true;
}

} // namespace rd::assets
