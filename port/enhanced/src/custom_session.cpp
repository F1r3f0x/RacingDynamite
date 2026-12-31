#include <rd/enhanced/custom_session.hpp>

#include <rd/core/formats/track_formats.hpp>
#include <rd/core/foundation/chunk_reader.hpp>
#include <rd/core/gfx/menu_records.h>

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <sys/stat.h>
#include <unistd.h>

namespace rd::enhanced {
namespace {

constexpr int kCarTexPages = 7;
constexpr int kMenuCarTexPages = 7;
constexpr std::size_t kMaxWheelDwords = 520;
constexpr std::size_t kBtzRecordsOffset = 0x1bf;
constexpr std::size_t kBtzRecordsSize = 840;

u64 fnv1a_64(std::string_view s) noexcept {
    u64 h = 14695981039346656037ull;
    for (char c : s) {
        h ^= static_cast<u8>(c);
        h *= 1099511628211ull;
    }
    return h;
}

std::string hex_u64(u64 v) {
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(v));
    return std::string(buf);
}

std::string encode_hex(std::span<const u8> bytes) {
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.reserve(bytes.size() * 2u);
    for (u8 b : bytes) {
        out.push_back(kHex[(b >> 4) & 0xFu]);
        out.push_back(kHex[b & 0xFu]);
    }
    return out;
}

bool decode_hex(std::string_view hex, std::vector<u8>& out) {
    if ((hex.size() & 1u) != 0u) return false;
    out.clear();
    out.reserve(hex.size() / 2u);
    auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
        if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
        return -1;
    };
    for (std::size_t i = 0; i < hex.size(); i += 2u) {
        const int hi = nibble(hex[i]);
        const int lo = nibble(hex[i + 1]);
        if (hi < 0 || lo < 0) return false;
        out.push_back(static_cast<u8>((hi << 4) | lo));
    }
    return true;
}

bool atomic_write_binary(const std::filesystem::path& path, std::span<const u8> bytes,
                         std::string* error) {
    std::error_code ec;
    const auto parent = path.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            if (error) *error = "Cannot create directory " + parent.string() + ": " + ec.message();
            return false;
        }
        const auto pst = std::filesystem::symlink_status(parent, ec);
        if (ec || std::filesystem::is_symlink(pst) || !std::filesystem::is_directory(pst)) {
            if (error) *error = "Refusing symlinked directory: " + parent.string();
            return false;
        }
    }
    auto temp = path.string() + ".tmp.XXXXXX";
    const int fd = ::mkstemp(temp.data());
    if (fd < 0) {
        if (error) *error = "Cannot create temp file for " + path.string();
        return false;
    }
    std::size_t off = 0;
    while (off < bytes.size()) {
        const ssize_t n = ::write(fd, bytes.data() + off, bytes.size() - off);
        if (n < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (n == 0) break;
        off += static_cast<std::size_t>(n);
    }
    const bool synced = (off == bytes.size()) && (::fsync(fd) == 0);
    if (::close(fd) != 0 || !synced || ::rename(temp.c_str(), path.c_str()) != 0) {
        ::unlink(temp.c_str());
        if (error) *error = "Cannot atomically write " + path.string();
        return false;
    }
    return true;
}

bool read_regular_exact(const std::filesystem::path& path, std::size_t expected_size,
                        std::vector<u8>& out) {
    const int fd = ::open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) return false;
    struct stat st{};
    if (::fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) ||
        static_cast<std::size_t>(st.st_size) != expected_size) {
        ::close(fd);
        return false;
    }
    std::vector<u8> buf(expected_size);
    std::size_t off = 0;
    while (off < expected_size) {
        const ssize_t n = ::read(fd, buf.data() + off, expected_size - off);
        if (n < 0) {
            if (errno == EINTR) continue;
            ::close(fd);
            return false;
        }
        if (n == 0) break;
        off += static_cast<std::size_t>(n);
    }
    ::close(fd);
    if (off != expected_size) return false;
    out = std::move(buf);
    return true;
}

bool slice_submesh_checked(std::span<const u8> msh, i32 dword_off, u32 max_page_bytes,
                           std::span<const u8>& out_slice, std::size_t* out_verts,
                           std::size_t* out_polys, std::string* error) {
    if (dword_off < 0) {
        if (error) *error = "negative submesh offset";
        return false;
    }
    formats::MshSubmesh sub{};
    if (!formats::parse_msh_submesh(msh, static_cast<u32>(dword_off), sub) ||
        sub.vertices.empty()) {
        if (error) *error = "invalid or empty .MSH submesh";
        return false;
    }
    for (const auto& p : sub.polygons) {
        if (p.vi0 >= sub.vertices.size() || p.vi1 >= sub.vertices.size() ||
            p.vi2 >= sub.vertices.size()) {
            if (error) *error = "out-of-range polygon vertex index";
            return false;
        }
        if (p.page_offset >= max_page_bytes) {
            if (error) *error = "polygon page_offset exceeds car texture bank";
            return false;
        }
    }
    const std::size_t boff = static_cast<std::size_t>(dword_off) * 4u;
    const std::size_t sz = 8u + sub.vertices.size() * 12u + sub.polygons.size() * 44u;
    if (boff + sz > msh.size()) {
        if (error) *error = "submesh extends past end of .MSH buffer";
        return false;
    }
    out_slice = msh.subspan(boff, sz);
    if (out_verts) *out_verts = sub.vertices.size();
    if (out_polys) *out_polys = sub.polygons.size();
    return true;
}

std::string build_track_key(i32 slot, const MountedTrackInput* t) {
    if (!t) return "retail:track." + std::to_string(slot);
    const std::string ver = t->version.empty() ? std::string("1") : t->version;
    return t->pack_id + ":" + t->content_id + "@" + ver;
}

std::string build_car_key(i32 slot, const MountedCarInput* c) {
    if (!c) return "retail:car." + std::to_string(slot);
    const std::string ver = c->version.empty() ? std::string("1") : c->version;
    return c->pack_id + ":" + c->content_id + "@" + ver;
}

} // namespace

bool assemble_custom_car_banks(hal::IFileSystem& retail_vfs,
                               const std::array<const MountedCarInput*, 11>& slot_overrides,
                               std::vector<u8>& out_cars_plc, std::vector<u8>& out_cars_msh,
                               std::vector<u8>& out_menucar_plc, std::vector<u8>& out_menucar_msh,
                               std::string* error) {
    out_cars_plc.clear();
    out_cars_msh.clear();
    out_menucar_plc.clear();
    out_menucar_msh.clear();

    std::vector<u8> retail_cars_plc_bytes, retail_cars_msh_bytes;
    if (!retail_vfs.read_file("CARS/CARS.PLC", retail_cars_plc_bytes) ||
        !retail_vfs.read_file("CARS/CARS.MSH", retail_cars_msh_bytes)) {
        if (error) *error = "Cannot read retail CARS/CARS.PLC or CARS/CARS.MSH";
        return false;
    }
    formats::PlcFile retail_cars_plc{};
    if (!formats::load_plc_file(retail_cars_plc_bytes, retail_cars_plc) ||
        retail_cars_plc.objects.size() != 55u) {
        if (error) *error = "Retail CARS/CARS.PLC must contain 55 objects";
        return false;
    }

    struct ParsedCustomCar {
        bool active = false;
        std::array<formats::PlcObject, 5> parts{};
        std::array<std::span<const u8>, 5> submeshes{};
        bool has_menu = false;
        formats::PlcObject menu_obj{};
        bool has_menu_pos = false;
        std::span<const u8> menu_submesh;
    };
    std::array<ParsedCustomCar, 11> parsed{};
    bool any_menu_override = false;

    for (int slot = 0; slot < 11; ++slot) {
        const MountedCarInput* in = slot_overrides[static_cast<std::size_t>(slot)];
        if (!in) continue;
        formats::PlcFile cplc{};
        if (!formats::load_plc_file(in->plc_bytes, cplc) || cplc.objects.size() != 5u) {
            if (error) *error = "Custom car slot " + std::to_string(slot) + " requires 5 PLC parts";
            return false;
        }
        std::array<bool, 5> seen{};
        auto& dst = parsed[static_cast<std::size_t>(slot)];
        for (const auto& obj : cplc.objects) {
            int p = -1;
            if (obj.model_type >= 0 && obj.model_type <= 4) {
                p = obj.model_type;
            } else if (obj.model_type >= slot * 10 && obj.model_type <= slot * 10 + 4) {
                p = obj.model_type - slot * 10;
            } else {
                if (error) *error = "Custom car slot " + std::to_string(slot) + " invalid part tag";
                return false;
            }
            if (seen[static_cast<std::size_t>(p)]) {
                if (error) *error = "Custom car slot " + std::to_string(slot) + " duplicate part";
                return false;
            }
            std::span<const u8> slice;
            std::size_t vc = 0, pc = 0;
            if (!slice_submesh_checked(in->msh_bytes, obj.submesh_offset,
                                       static_cast<u32>(kCarTexPages) * 65536u, slice, &vc, &pc,
                                       error)) {
                return false;
            }
            if (p > 0 && (2u + 3u * vc + 11u * pc > kMaxWheelDwords)) {
                if (error) *error = "Custom car wheel exceeds 520-DWORD limit";
                return false;
            }
            seen[static_cast<std::size_t>(p)] = true;
            dst.parts[static_cast<std::size_t>(p)] = obj;
            dst.parts[static_cast<std::size_t>(p)].model_type = slot * 10 + p;
            dst.submeshes[static_cast<std::size_t>(p)] = slice;
        }
        for (bool ok : seen) {
            if (!ok) {
                if (error) *error = "Custom car slot " + std::to_string(slot) + " missing part";
                return false;
            }
        }
        if (!in->menucar_msh_bytes.empty()) {
            i32 moff = 0;
            if (!in->menucar_plc_bytes.empty()) {
                formats::PlcFile mplc{};
                if (!formats::load_plc_file(in->menucar_plc_bytes, mplc) ||
                    mplc.objects.size() != 1u) {
                    if (error) *error = "Custom menucar .PLC must contain 1 object";
                    return false;
                }
                dst.menu_obj = mplc.objects[0];
                dst.menu_obj.model_type = slot;
                dst.has_menu_pos = true;
                moff = dst.menu_obj.submesh_offset;
            }
            if (!slice_submesh_checked(in->menucar_msh_bytes, moff,
                                       static_cast<u32>(kMenuCarTexPages) * 65536u,
                                       dst.menu_submesh, nullptr, nullptr, error)) {
                return false;
            }
            dst.has_menu = true;
            any_menu_override = true;
        }
        dst.active = true;
    }

    // Rebuild 55-object CARS.PLC + CARS.MSH in exact retail object order.
    out_cars_plc.resize(4u + 55u * 20u, 0u);
    BinaryWriter cw(out_cars_plc);
    cw.write_u32_le(55u);
    out_cars_msh.reserve(retail_cars_msh_bytes.size());
    for (const auto& robj : retail_cars_plc.objects) {
        const int slot = robj.model_type / 10;
        const int part = robj.model_type % 10;
        if (slot < 0 || slot >= 11 || part < 0 || part >= 5) {
            if (error) *error = "Unexpected tag in retail CARS.PLC";
            return false;
        }
        const i32 new_off = static_cast<i32>(out_cars_msh.size() / 4u);
        const auto& pc = parsed[static_cast<std::size_t>(slot)];
        if (pc.active) {
            const auto& cp = pc.parts[static_cast<std::size_t>(part)];
            const auto slice = pc.submeshes[static_cast<std::size_t>(part)];
            out_cars_msh.insert(out_cars_msh.end(), slice.begin(), slice.end());
            cw.write_i32_le(new_off);
            cw.write_i32_le(slot * 10 + part);
            cw.write_i32_le(cp.pos_x);
            cw.write_i32_le(cp.pos_y);
            cw.write_i32_le(cp.pos_z);
        } else {
            std::span<const u8> slice;
            if (!slice_submesh_checked(retail_cars_msh_bytes, robj.submesh_offset,
                                       static_cast<u32>(kCarTexPages) * 65536u, slice, nullptr,
                                       nullptr, error)) {
                return false;
            }
            out_cars_msh.insert(out_cars_msh.end(), slice.begin(), slice.end());
            cw.write_i32_le(new_off);
            cw.write_i32_le(robj.model_type);
            cw.write_i32_le(robj.pos_x);
            cw.write_i32_le(robj.pos_y);
            cw.write_i32_le(robj.pos_z);
        }
    }

    // Rebuild 11-object MENUCAR.PLC + MENUCAR.MSH when any car supplies a custom menu mesh.
    if (any_menu_override) {
        std::vector<u8> retail_menu_plc_bytes, retail_menu_msh_bytes;
        formats::PlcFile retail_menu_plc{};
        if (!retail_vfs.read_file("BALTAZAR/DATA/MENUCAR.PLC", retail_menu_plc_bytes) ||
            !retail_vfs.read_file("BALTAZAR/DATA/MENUCAR.MSH", retail_menu_msh_bytes) ||
            !formats::load_plc_file(retail_menu_plc_bytes, retail_menu_plc) ||
            retail_menu_plc.objects.size() != 11u) {
            if (error) *error = "Cannot read retail BALTAZAR/DATA/MENUCAR.PLC or MENUCAR.MSH";
            return false;
        }
        out_menucar_plc.resize(4u + 11u * 20u, 0u);
        BinaryWriter mw(out_menucar_plc);
        mw.write_u32_le(11u);
        out_menucar_msh.reserve(retail_menu_msh_bytes.size());
        for (const auto& mobj : retail_menu_plc.objects) {
            const int slot = mobj.model_type;
            if (slot < 0 || slot >= 11) {
                if (error) *error = "Unexpected tag in retail MENUCAR.PLC";
                return false;
            }
            const i32 new_off = static_cast<i32>(out_menucar_msh.size() / 4u);
            const auto& pc = parsed[static_cast<std::size_t>(slot)];
            if (pc.active && pc.has_menu) {
                out_menucar_msh.insert(out_menucar_msh.end(), pc.menu_submesh.begin(),
                                       pc.menu_submesh.end());
                mw.write_i32_le(new_off);
                mw.write_i32_le(slot);
                mw.write_i32_le(pc.has_menu_pos ? pc.menu_obj.pos_x : mobj.pos_x);
                mw.write_i32_le(pc.has_menu_pos ? pc.menu_obj.pos_y : mobj.pos_y);
                mw.write_i32_le(pc.has_menu_pos ? pc.menu_obj.pos_z : mobj.pos_z);
            } else {
                std::span<const u8> slice;
                if (!slice_submesh_checked(retail_menu_msh_bytes, mobj.submesh_offset,
                                           static_cast<u32>(kMenuCarTexPages) * 65536u, slice,
                                           nullptr, nullptr, error)) {
                    return false;
                }
                out_menucar_msh.insert(out_menucar_msh.end(), slice.begin(), slice.end());
                mw.write_i32_le(new_off);
                mw.write_i32_le(mobj.model_type);
                mw.write_i32_le(mobj.pos_x);
                mw.write_i32_le(mobj.pos_y);
                mw.write_i32_le(mobj.pos_z);
            }
        }
    }

    return true;
}

const std::string& CustomSessionManager::track_key(i32 slot) const noexcept {
    static const std::string kEmpty;
    if (slot < 0 || slot >= 7) return kEmpty;
    return track_keys_[static_cast<std::size_t>(slot)];
}

const std::string& CustomSessionManager::car_key(i32 slot) const noexcept {
    static const std::string kEmpty;
    if (slot < 0 || slot >= 11) return kEmpty;
    return car_keys_[static_cast<std::size_t>(slot)];
}

bool CustomSessionManager::has_track_override(i32 slot) const noexcept {
    return slot >= 0 && slot < 7 && track_overridden_[static_cast<std::size_t>(slot)];
}

bool CustomSessionManager::has_car_override(i32 slot) const noexcept {
    return slot >= 0 && slot < 11 && car_overridden_[static_cast<std::size_t>(slot)];
}

void CustomSessionManager::set_retail_baseline(const MenuState::SettingsImage& btz_image) noexcept {
    retail_baseline_ = btz_image;
    has_retail_baseline_ = true;
}

std::string CustomSessionManager::make_ghost_key(std::string_view track_key, i32 track_slot,
                                                 std::string_view car_key, i32 car_slot) {
    return std::string(track_key) + "|t=" + std::to_string(track_slot) + "|" +
           std::string(car_key) + "|c=" + std::to_string(car_slot);
}

std::string CustomSessionManager::make_ghost_filename(std::string_view ghost_key, i32 track_slot,
                                                      i32 car_slot) {
    return "cc_" + hex_u64(fnv1a_64(ghost_key)) + "_t" + std::to_string(track_slot) + "_c" +
           std::to_string(car_slot) + ".gst";
}

bool CustomSessionManager::load_session_records_and_unlocks(
    MenuState& menu, const EnhancedProfileExtension& enh_profile) const {
    if (!active()) return true;
    const auto& cc = enh_profile.save_data().custom_content();
    if (!cc.is_object() || !cc.contains("sessions") || !cc["sessions"].is_object()) {
        return false;
    }
    const auto& sessions = cc["sessions"];
    const auto it = sessions.find(session_key_);
    if (it == sessions.end() || !it->is_object()) return false;
    const auto& entry = *it;

    formats::BtzSettings s = menu.saved_settings();
    if (entry.contains("track_records_hex") && entry["track_records_hex"].is_string()) {
        std::vector<u8> raw;
        if (decode_hex(entry["track_records_hex"].get_ref<const std::string&>(), raw) &&
            raw.size() == kBtzRecordsSize) {
            auto btz = formats::save_btz_settings(s);
            if (btz.size() >= kBtzRecordsOffset + kBtzRecordsSize) {
                std::memcpy(btz.data() + kBtzRecordsOffset, raw.data(), kBtzRecordsSize);
                if (formats::load_btz_settings(btz, s)) {
                    menu.sync_records(s);
                }
            }
        }
    }
    if (entry.contains("unlocks") && entry["unlocks"].is_object()) {
        const auto& u = entry["unlocks"];
        if (u.contains("player_count") && u["player_count"].is_number_integer()) {
            s.menu_setting_player_count =
                static_cast<u32>(std::clamp<i32>(u["player_count"].get<i32>(), 0, 4));
        }
        if (u.contains("player_mode") && u["player_mode"].is_number_integer()) {
            s.menu_setting_player_mode =
                static_cast<u32>(std::max<i32>(0, u["player_mode"].get<i32>()));
        }
        if (u.contains("difficulty_tier") && u["difficulty_tier"].is_number_integer()) {
            s.difficulty_tier = std::clamp<i32>(u["difficulty_tier"].get<i32>(), 0, 3);
        }
        menu.sync_unlocks(s);
    }
    return true;
}

void CustomSessionManager::import_session_ghosts(Engine& engine,
                                                 const EnhancedProfileExtension& enh_profile,
                                                 i32 preferred_car) const {
    if (!active() || enh_profile.root().empty()) return;
    const auto& cc = enh_profile.save_data().custom_content();
    if (!cc.is_object() || !cc.contains("ghosts") || !cc["ghosts"].is_object()) return;

    struct BestCand {
        i32 centiseconds = 0x7fffffff;
        std::string file;
    };
    std::array<BestCand, 7> best_any{};
    std::array<BestCand, 7> best_pref{};

    for (const auto& [_, meta] : cc["ghosts"].items()) {
        if (!meta.is_object()) continue;
        const i32 t = meta.value("track_slot", -1);
        const i32 c = meta.value("car_slot", -1);
        if (t < 0 || t >= 7 || c < 0 || c >= 11) continue;
        const std::string tk = meta.value("track_key", "");
        const std::string ck = meta.value("car_key", "");
        const std::string file = meta.value("file", "");
        const i32 cs = meta.value("centiseconds", 0x7fffffff);
        if (file.empty() || file.find('/') != std::string::npos ||
            file.find("..") != std::string::npos) {
            continue;
        }
        if (tk != track_keys_[static_cast<std::size_t>(t)] ||
            ck != car_keys_[static_cast<std::size_t>(c)]) {
            continue;
        }
        if (cs < best_any[static_cast<std::size_t>(t)].centiseconds) {
            best_any[static_cast<std::size_t>(t)] = {cs, file};
        }
        if (preferred_car == c && cs < best_pref[static_cast<std::size_t>(t)].centiseconds) {
            best_pref[static_cast<std::size_t>(t)] = {cs, file};
        }
    }

    const auto ghosts_dir = enh_profile.ghosts_dir();
    for (int t = 0; t < 7; ++t) {
        const auto& pick = !best_pref[static_cast<std::size_t>(t)].file.empty()
                               ? best_pref[static_cast<std::size_t>(t)]
                               : best_any[static_cast<std::size_t>(t)];
        if (pick.file.empty()) continue;
        std::vector<u8> bytes;
        if (read_regular_exact(ghosts_dir / pick.file, formats::kGstFileSize, bytes)) {
            (void)engine.import_best(static_cast<std::size_t>(t), bytes);
        }
    }
}

bool CustomSessionManager::transition_session(Engine& engine, hal::IFileSystem& retail_vfs,
                                              TrackOverlayVfs& overlay_vfs,
                                              EnhancedProfileExtension& enh_profile,
                                              const CustomSessionRequest& request,
                                              const std::function<void(Engine&)>& retail_load_fn,
                                              hal::IFileSystem* retail_texture_cache,
                                              std::string* error) {
    auto& ctx = engine.context();
    if (ctx.game.in_race != 0 || ctx.game.race_load_stage != 0) {
        if (error) *error = "Cannot switch custom session while a race is active";
        return false;
    }

    // Build target keys & session signature.
    std::array<std::string, 7> next_track_keys{};
    std::array<std::string, 11> next_car_keys{};
    std::array<bool, 7> next_track_ov{};
    std::array<bool, 11> next_car_ov{};
    bool any_track = false;
    bool any_car = false;
    std::string next_sig;

    for (int t = 0; t < 7; ++t) {
        const MountedTrackInput* in =
            request.allow_custom ? request.tracks[static_cast<std::size_t>(t)] : nullptr;
        next_track_keys[static_cast<std::size_t>(t)] = build_track_key(t, in);
        if (in) {
            next_track_ov[static_cast<std::size_t>(t)] = true;
            any_track = true;
            if (!next_sig.empty()) next_sig += ';';
            next_sig += "T" + std::to_string(t) + "=" + next_track_keys[static_cast<std::size_t>(t)];
        }
    }
    for (int c = 0; c < 11; ++c) {
        const MountedCarInput* in =
            request.allow_custom ? request.cars[static_cast<std::size_t>(c)] : nullptr;
        next_car_keys[static_cast<std::size_t>(c)] = build_car_key(c, in);
        if (in) {
            next_car_ov[static_cast<std::size_t>(c)] = true;
            any_car = true;
            if (!next_sig.empty()) next_sig += ';';
            next_sig += "C" + std::to_string(c) + "=" + next_car_keys[static_cast<std::size_t>(c)];
        }
    }

    // Assemble car banks BEFORE mutating any live state so assembly failures abort cleanly.
    std::vector<u8> cars_plc, cars_msh, menucar_plc, menucar_msh;
    if (any_car) {
        if (!assemble_custom_car_banks(retail_vfs, request.cars, cars_plc, cars_msh, menucar_plc,
                                       menucar_msh, error)) {
            return false;
        }
    }

    // Persist outgoing custom session progress before switching away.
    if (active() && next_sig != session_key_) {
        (void)save_session_state(ctx.menu, enh_profile);
    }

    // If transitioning out of Retail for the first time, capture clean retail baseline.
    if (!active() && !next_sig.empty() && !has_retail_baseline_) {
        set_retail_baseline(ctx.menu.export_settings());
    }

    // Apply VFS mounts atomically.
    overlay_vfs.clear_track_dir_overrides();
    overlay_vfs.clear_pack_track_overrides();
    overlay_vfs.clear_car_bank_overrides();
    if (request.allow_custom) {
        for (int t = 0; t < 7; ++t) {
            const MountedTrackInput* in = request.tracks[static_cast<std::size_t>(t)];
            if (!in) continue;
            if (!in->overlay_dir.empty()) {
                (void)overlay_vfs.set_track_dir_override(t, in->overlay_dir);
            } else {
                (void)overlay_vfs.set_pack_track_override(
                    t, std::vector<u8>(in->plc_bytes.begin(), in->plc_bytes.end()),
                    std::vector<u8>(in->msh_bytes.begin(), in->msh_bytes.end()),
                    std::vector<u8>(in->srf_bytes.begin(), in->srf_bytes.end()),
                    std::vector<u8>(in->tri_bytes.begin(), in->tri_bytes.end()),
                    std::vector<u8>(in->pos_bytes.begin(), in->pos_bytes.end()));
            }
        }
        if (any_car) {
            overlay_vfs.set_car_bank_overrides(std::move(cars_plc), std::move(cars_msh),
                                               std::move(menucar_plc), std::move(menucar_msh));
        }
    }
    overlay_vfs.set_enabled(request.allow_custom && (any_track || any_car));

    const bool sig_changed = (next_sig != session_key_);
    session_key_ = std::move(next_sig);
    track_keys_ = std::move(next_track_keys);
    car_keys_ = std::move(next_car_keys);
    track_overridden_ = next_track_ov;
    car_overridden_ = next_car_ov;

    if (!sig_changed) {
        return true;
    }

    // Perform a clean Engine session reload so Engine::best_trials_ and MENUCAR models are
    // completely isolated between Retail, Custom Session A, and Custom Session B.
    const i32 prev_page = ctx.menu.active_page;
    const bool was_in_menu = (ctx.game.menu_state == 1);
    const bool prev_intro_requested = ctx.intro.requested;
    const bool preserve_lan_lobby = (ctx.services.network && ctx.services.network->active());
    const auto prev_session = ctx.menu.session;
    const auto prev_sel = ctx.menu.selections;
    const auto prev_vals = ctx.menu.values;

    auto* saved_net = ctx.services.network;
    if (preserve_lan_lobby) {
        ctx.services.network = nullptr;
    }
    engine.shutdown();
    const bool init_ok = engine.init();
    if (preserve_lan_lobby) {
        ctx.services.network = saved_net;
    }
    if (!init_ok) {
        if (error) *error = "Engine re-initialization failed during session transition";
        return false;
    }
    ctx.intro.requested = was_in_menu ? false : prev_intro_requested;

    if (!active()) {
        // Returning to a clean Retail session.
        ctx.services.texture_cache = retail_texture_cache;
        if (retail_load_fn) retail_load_fn(engine);
        set_retail_baseline(ctx.menu.export_settings());
    } else {
        // Entering a Custom session: detach retail texture cache so custom tracks never write
        // .LMP cache files into the retail profile root.
        ctx.services.texture_cache = nullptr;
        MenuState::SettingsImage base =
            has_retail_baseline_ ? retail_baseline_ : ctx.menu.export_settings();
        // Reset retail unlocks and records to clean defaults before overlaying this custom
        // session's saved progress.
        formats::BtzSettings clean_s{};
        if (formats::load_btz_settings(base, clean_s)) {
            clean_s.difficulty_tier = 0;
            clean_s.menu_setting_player_count = 1;
            clean_s.menu_setting_player_mode = 0;
            const auto saved = formats::save_btz_settings(clean_s);
            if (saved.size() == base.size()) {
                std::copy(saved.begin(), saved.end(), base.begin());
            }
        }
        rd_record_defaults(base.data() + kBtzRecordsOffset);
        (void)ctx.menu.load_settings(base);
        (void)load_session_records_and_unlocks(ctx.menu, enh_profile);
        import_session_ghosts(engine, enh_profile);
    }

    if (was_in_menu) {
        if (ctx.services.video != nullptr) {
            auto* saved_input = ctx.services.input;
            auto* saved_net_tick = ctx.services.network;
            ctx.services.input = nullptr;
            ctx.services.network = nullptr;
            ctx.game.main_state = 1;
            ctx.game.menu_state = 0;
            (void)engine.tick();
            ctx.services.input = saved_input;
            ctx.services.network = saved_net_tick;
        } else {
            (void)ctx.memory_pools.create_pool(0, "menu");
            if (ctx.services.vfs) {
                (void)ctx.menu_samples.load_bank(*ctx.services.vfs, "BALTAZAR/DATA/SOUND", 0);
            }
            ctx.game.main_state = 0;
            ctx.game.menu_state = 1;
        }
        ctx.menu.opening_timer = 0.0;
        if (preserve_lan_lobby && prev_page == 14) {
            ctx.menu.active_page = 14;
            ctx.menu.selected_item = prev_sel[14];
            ctx.menu.session = prev_session;
        } else if (prev_page >= 0 && prev_page < 24) {
            ctx.menu.active_page = 23;
            ctx.menu.selected_item = prev_sel[23];
        }
        // Preserve player control/audio UI choices across session reloads.
        ctx.menu.values[11] = prev_vals[11];
        ctx.menu.values[12] = prev_vals[12];
        ctx.menu.values[13] = prev_vals[13];
    }
    return true;
}

void CustomSessionManager::prepare_for_race_start(
    Engine& engine, const formats::BtzSettings& pending_settings,
    const EnhancedProfileExtension& enh_profile) const {
    if (!active() || pending_settings.game_mode != 2) return;
    const i32 p1_car = std::clamp<i32>(pending_settings.player_car_ids[0], 0, 10);
    import_session_ghosts(engine, enh_profile, p1_car);
}

bool CustomSessionManager::save_session_state(const MenuState& menu,
                                              EnhancedProfileExtension& enh_profile,
                                              i32 last_track, i32 p1_car,
                                              std::string* error) const {
    if (!active()) return true;
    const auto btz = menu.export_settings();
    formats::BtzSettings s{};
    (void)formats::load_btz_settings(btz, s);
    const std::string records_hex =
        btz.size() >= kBtzRecordsOffset + kBtzRecordsSize
            ? encode_hex(std::span<const u8>(btz.data() + kBtzRecordsOffset, kBtzRecordsSize))
            : std::string{};
    auto& cc = enh_profile.save_data().custom_content();
    if (!cc.is_object()) cc = nlohmann::json::object();
    if (!cc.contains("sessions") || !cc["sessions"].is_object()) {
        cc["sessions"] = nlohmann::json::object();
    }
    auto& entry = cc["sessions"][session_key_];
    entry["track_records_hex"] = records_hex;
    entry["unlocks"] = {
        {"player_count", s.menu_setting_player_count},
        {"player_mode", s.menu_setting_player_mode},
        {"difficulty_tier", s.difficulty_tier},
    };
    (void)last_track;
    (void)p1_car;
    return enh_profile.save_progress(error);
}

bool CustomSessionManager::save_custom_trial(const formats::GstGhost& best,
                                             EnhancedProfileExtension& enh_profile,
                                             std::string* error) const {
    if (!active()) return false;
    if (best.track < 0 || best.track >= 7 || best.car < 0 || best.car >= 11 ||
        best.records.size() != formats::kGstRecordCount) {
        if (error) *error = "Invalid custom time trial ghost";
        return false;
    }
    if (enh_profile.root().empty()) return true;
    if (!enh_profile.ensure_ghosts_dir(error)) return false;

    const std::string& tk = track_keys_[static_cast<std::size_t>(best.track)];
    const std::string& ck = car_keys_[static_cast<std::size_t>(best.car)];
    const std::string gkey = make_ghost_key(tk, best.track, ck, best.car);
    const std::string fname = make_ghost_filename(gkey, best.track, best.car);
    const auto gst_bytes = formats::save_gst_ghost(best);
    if (!atomic_write_binary(enh_profile.ghosts_dir() / fname, gst_bytes, error)) {
        return false;
    }

    auto& cc = enh_profile.save_data().custom_content();
    if (!cc.is_object()) cc = nlohmann::json::object();
    if (!cc.contains("ghosts") || !cc["ghosts"].is_object()) {
        cc["ghosts"] = nlohmann::json::object();
    }
    cc["ghosts"][gkey] = {
        {"track_key", tk},
        {"car_key", ck},
        {"track_slot", best.track},
        {"car_slot", best.car},
        {"centiseconds", best.centiseconds},
        {"file", fname},
    };
    return enh_profile.save_progress(error);
}

bool CustomSessionManager::handle_menu_reset(bool reset_ghosts, const MenuState& menu,
                                             EnhancedProfileExtension& enh_profile,
                                             std::string* error) const {
    if (!active()) return true;
    auto& cc = enh_profile.save_data().custom_content();
    if (!cc.is_object()) cc = nlohmann::json::object();
    if (cc.contains("sessions") && cc["sessions"].is_object()) {
        cc["sessions"].erase(session_key_);
    }
    // Remove any legacy redundant cc["records"] entries matching this session.
    if (cc.contains("records") && cc["records"].is_object()) {
        for (auto it = cc["records"].begin(); it != cc["records"].end();) {
            if (!it.value().is_object()) {
                ++it;
                continue;
            }
            const i32 t = it.value().value("track_slot", -1);
            const i32 c = it.value().value("car_slot", -1);
            if (t >= 0 && t < 7 && c >= 0 && c < 11 &&
                it.value().value("track_key", "") == track_keys_[static_cast<std::size_t>(t)] &&
                it.value().value("car_key", "") == car_keys_[static_cast<std::size_t>(c)]) {
                it = cc["records"].erase(it);
            } else {
                ++it;
            }
        }
        if (cc["records"].empty()) cc.erase("records");
    }

    if (reset_ghosts && cc.contains("ghosts") && cc["ghosts"].is_object()) {
        std::vector<std::string> remove_keys;
        std::vector<std::string> remove_files;
        for (const auto& [k, meta] : cc["ghosts"].items()) {
            if (!meta.is_object()) continue;
            const i32 t = meta.value("track_slot", -1);
            const i32 c = meta.value("car_slot", -1);
            if (t < 0 || t >= 7 || c < 0 || c >= 11) continue;
            if (meta.value("track_key", "") == track_keys_[static_cast<std::size_t>(t)] &&
                meta.value("car_key", "") == car_keys_[static_cast<std::size_t>(c)]) {
                remove_keys.push_back(k);
                const std::string f = meta.value("file", "");
                if (!f.empty() && f.find('/') == std::string::npos &&
                    f.find("..") == std::string::npos) {
                    remove_files.push_back(f);
                }
            }
        }
        if (!remove_files.empty() && !enh_profile.root().empty()) {
            const int dir = ::open(enh_profile.ghosts_dir().c_str(),
                                   O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC | O_PATH);
            if (dir >= 0) {
                for (const auto& f : remove_files) {
                    (void)::unlinkat(dir, f.c_str(), 0);
                }
                ::close(dir);
            }
        }
        for (const auto& k : remove_keys) {
            cc["ghosts"].erase(k);
        }
    }
    return save_session_state(menu, enh_profile, -1, -1, error);
}

} // namespace rd::enhanced
