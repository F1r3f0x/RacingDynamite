#include "headless_backend.hpp"
#include <rd/assets/asset_exporter.hpp>
#include <rd/assets/asset_registry.hpp>
#include <rd/assets/custom_content.hpp>
#include <rd/assets/intro_clip_source.hpp>
#include <rd/assets/tfx_patch.hpp>
#include <rd/core/formats/audio_formats.hpp>
#include <rd/core/formats/cdp_video.hpp>
#include <rd/core/formats/images.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include <rd/core/formats/track_formats.hpp>

#include <nlohmann/json.hpp>
#include <png.h>
#include <sndfile.h>

#include <cctype>
#include <cmath>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <sys/stat.h>

namespace {
namespace fs = std::filesystem;
using rd::assets::AssetRegistry;
using rd::assets::PackOptions;
using Json = nlohmann::json;

void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

struct TestDirectory {
    fs::path root;
    TestDirectory() {
        const char* scratch = std::getenv("RACING_BUILD_SCRATCH");
        const auto base = scratch && *scratch ? fs::path(scratch) : fs::temp_directory_path();
        auto name = (base / "rd_assets_XXXXXX").string();
        require(mkdtemp(name.data()) != nullptr, "cannot create test directory");
        root = name;
    }
    ~TestDirectory() {
        std::error_code ec;
        fs::remove_all(root, ec);
    }
};

void write(const fs::path& file, const std::string& bytes) {
    std::ofstream out(file, std::ios::binary);
    require(bool(out << bytes), "cannot write " + file.string());
}

Json manifest(const std::string& id, const std::string& path = "ui/logo.png") {
    return {{"schema_version", 1}, {"id", id}, {"overrides", {{"ui.logo", {{"path", path}}}}}};
}

void image(const fs::path& file, std::uint8_t red, unsigned width = 2, unsigned height = 1) {
    png_image png{};
    png.version = PNG_IMAGE_VERSION;
    png.width = width;
    png.height = height;
    png.format = PNG_FORMAT_RGBA;
    std::vector<std::uint8_t> pixels(PNG_IMAGE_SIZE(png), 0);
    pixels[0] = red;
    pixels[1] = 23;
    pixels[2] = 45;
    pixels[3] = 127;
    require(png_image_write_to_file(&png, file.c_str(), 0, pixels.data(), 0, nullptr),
            "cannot create PNG");
    png_image_free(&png);
}

void pack(const fs::path& dir, const std::string& id, std::uint8_t red, int priority = 0) {
    fs::create_directories(dir / "ui");
    auto doc = manifest(id);
    doc["priority"] = priority;
    doc["overrides"]["ui.logo"]["logical_size"] = {173, 57};
    write(dir / "pack.json", doc.dump());
    image(dir / "ui/logo.png", red);
}

void expect_logo(const AssetRegistry& registry, std::uint8_t red) {
    const auto* logo = registry.find("ui.logo");
    require(logo && logo->width == 2 && logo->height == 1 &&
                logo->pixels == std::vector<std::uint8_t>{red, 23, 45, 127, 0, 0, 0, 0},
            "wrong logo pixels for expected red=" + std::to_string(red));
    require(!registry.find("ui.logo.extra"), "unregistered asset must fall back");
}

void test_order(const fs::path& root) {
    PackOptions options;
    options.app_packs = root / "app/packs";
    options.profile_packs = root / "profile/packs";
    pack(options.app_packs / "Z", "one", 1, -100);
    pack(options.profile_packs / "A", "two", 2, 100);
    AssetRegistry registry;
    registry.load(options);
    require(!registry.find("ui.logo") && registry.diagnostics().empty(), "packs must be opt-in");
    options.enabled_packs = {"two", "one"};
    registry.load(options);
    expect_logo(registry, 1);
    require(registry.diagnostics().empty(), "valid pack rejected");
    options.enabled_packs = {"one", "two"};
    registry.load(options);
    expect_logo(registry, 2);
    options.enabled_packs = {"one"};
    pack(options.profile_packs / "B", "one", 3);
    registry.load(options);
    expect_logo(registry, 3);
    pack(options.profile_packs / "C", "one", 4);
    registry.load(options);
    expect_logo(registry, 4);
    require(!registry.diagnostics().empty(), "duplicate ID should be reported");
    fs::remove(options.profile_packs / "C/ui/logo.png");
    registry.load(options);
    expect_logo(registry, 3);
    pack(root / "first", "one", 5);
    pack(root / "second", "two", 6);
    options.cli_packs = {root / "first", root / "second", root / "missing"};
    registry.load(options);
    expect_logo(registry, 6);
    options.cli_packs = {root / "second", root / "first"};
    registry.load(options);
    expect_logo(registry, 5);
    options = {};
    options.enabled_packs = {"missing"};
    registry.load(options);
    require(!registry.find("ui.logo") && !registry.diagnostics().empty(), "missing ID");
    registry.load({});
    require(!registry.find("ui.logo") && registry.diagnostics().empty(), "stale data on reload");
}

void test_validation(const fs::path& root) {
    const auto base = root / "base";
    const auto bad = root / "invalid";
    pack(base, "base", 7);
    pack(bad, "test", 8);
    PackOptions options;
    options.cli_packs = {base, bad};
    AssetRegistry registry;
    auto fallback = [&](const std::string& reason) {
        registry.load(options);
        require(!registry.diagnostics().empty(), "no diagnostic for " + reason);
        expect_logo(registry, 7);
    };
    auto check_manifest = [&](const Json& doc) {
        write(bad / "pack.json", doc.dump());
        fallback(doc.dump());
    };
    const auto valid_json = manifest("test").dump();
    write(bad / "pack.json", valid_json + '\0' + "trailing data");
    fallback("NUL in manifest");
    auto nested = manifest("test");
    for (int i = 0; i < 40; ++i) nested["future"] = Json::array({nested["future"]});
    check_manifest(nested);
    write(bad / "pack.json", "{");
    fallback("malformed JSON");
    write(bad / "pack.json", std::string(256 * 1024 + 1, ' '));
    fallback("manifest byte limit");
    auto doc = manifest("test");
    doc["schema_version"] = 2;
    check_manifest(doc);
    doc = manifest("test");
    doc["overrides"]["ui.logo"]["logical_size"] = {320, 200};
    check_manifest(doc);
    doc = manifest("test");
    doc["overrides"]["ui.logo"]["path"] = 2;
    check_manifest(doc);
    for (const auto* id : {"", "..", "bad id", "path/name"}) check_manifest(manifest(id));
    for (const auto* path : {"", "../base/ui/logo.png", "/ui/logo.png", "ui//logo.png",
                             "ui/./logo.png", "ui/../ui/logo.png", "ui\\logo.png", "ui"})
        check_manifest(manifest("test", path));
    check_manifest(manifest("test", (bad / "ui/logo.png").string()));
    check_manifest(manifest("test", std::string("ui/logo.png\0x", 13)));
    fs::create_directory_symlink(base / "ui", bad / "linked");
    fs::create_symlink(base / "ui/logo.png", bad / "link.png");
    check_manifest(manifest("test", "linked/logo.png"));
    check_manifest(manifest("test", "link.png"));
    require(mkfifo((bad / "pipe").c_str(), 0600) == 0, "mkfifo");
    check_manifest(manifest("test", "pipe"));
    write(bad / "pack.json", manifest("test").dump());
    registry.load(options);
    expect_logo(registry, 8);
    require(registry.diagnostics().empty(), "logical_size is optional");
    doc = manifest("test");
    doc["overrides"] = {{"future.image", {{"path", "../missing.png"}}}};
    write(bad / "pack.json", doc.dump());
    registry.load(options);
    expect_logo(registry, 7);
    require(registry.diagnostics().empty(), "unregistered asset must not trigger a read");
    write(bad / "pack.json", valid_json);
    const auto path = bad / "ui/logo.png";
    image(path, 8, 8193);
    fallback("dimension limit");
    image(path, 8);
    fs::resize_file(path, 32 * 1024 * 1024 + 1);
    fallback("PNG byte limit");
    image(path, 8);
    fs::resize_file(path, 44);
    fallback("truncated PNG");
    write(path, "not a PNG");
    fallback("invalid signature");
    options.cli_packs = {bad};
    registry.load(options);
    require(!registry.find("ui.logo"), "invalid override should select retail");
    fs::create_directory_symlink(base, root / "alias");
    options.cli_packs = {root / "alias" / ""};
    registry.load(options);
    require(!registry.find("ui.logo") && !registry.diagnostics().empty(), "symlinked root");
}

void test_partial_pack(const fs::path& root) {
    const auto lower = root / "lower";
    const auto higher = root / "higher";
    pack(lower, "base", 10);
    pack(higher, "partial", 20);
    auto base = manifest("base");
    auto partial = manifest("partial");
    for (const auto& spec : rd::assets::menu_images()) {
        base["overrides"][spec.id] = {{"path", "ui/logo.png"}, {"logical_size", {spec.width, spec.height}}};
    }
    auto& overrides = partial["overrides"];
    overrides["ui.car_banner.10"] = {{"path", "ui/logo.png"}, {"logical_size", {186, 61}}};
    overrides["ui.track_card.2"] = {{"path", "ui/logo.png"}, {"logical_size", {115, 693}}};
    overrides["ui.flag.0"] = {{"path", "missing.png"}};
    overrides["ui.credit_logo.1"] = {{"path", "ui/logo.png"}};
    overrides["ui.rank_badge.5"] = {{"path", "ui/logo.png"}, {"logical_size", {29, 24}}};
    overrides["ui.credit_icon"] = {{"path", "ui/logo.png"}, {"logical_size", {28, 25}}};
    overrides["ui.game_over"] = {{"path", "ui/logo.png"}, {"logical_size", {153, 50}}};
    overrides["ui.loading_emblem"] = {{"path", "ui/logo.png"}, {"logical_size", {61, 58}}};
    overrides["hud.trophy.2.0"] = {{"path", "ui/logo.png"}, {"logical_size", {69, 136}}};
    overrides["hud.trophy.0.1"] = {{"path", "ui/logo.png"}, {"logical_size", {69, 136}}};
    overrides["loading.track.6"] = {{"path", "ui/logo.png"}, {"logical_size", {320, 200}}};
    overrides["loading.track.0"] = {{"path", "ui/logo.png"}, {"logical_size", {640, 480}}};
    overrides["hud.dial"] = {{"path", "ui/logo.png"}, {"logical_size", {157, 130}}};
    overrides["hud.sign.15"] = {{"path", "ui/logo.png"}, {"logical_size", {56, 56}}};
    overrides["hud.podium_banner.2"] = {{"path", "ui/logo.png"}, {"logical_size", {89, 84}}};
    overrides["hud.dial_hub"] = {{"path", "ui/logo.png"}, {"logical_size", {99, 99}}};
    overrides["ui.lobby_car.*"] = {{"path", "ui/logo.png"}};
    overrides["ui.flag.12"] = {{"path", "ui/logo.png"}};
    write(lower / "pack.json", base.dump());
    write(higher / "pack.json", partial.dump());

    PackOptions options;
    options.cli_packs = {lower, higher};
    AssetRegistry registry;
    registry.load(options);
    require(registry.diagnostics().size() == 5, "only invalid registered IDs should produce warnings");
    require(!registry.find("ui.flag.12") && !registry.find("ui.lobby_car.*"), "unexpected extra ID");
    for (const auto& spec : rd::assets::menu_images()) {
        const auto* found = registry.find(spec.id);
        const bool replaced = spec.id == "ui.logo" || spec.id == "ui.car_banner.10" ||
                              spec.id == "ui.credit_logo.1" || spec.id == "ui.rank_badge.5" ||
                              spec.id == "ui.credit_icon" || spec.id == "ui.game_over" ||
                              spec.id == "ui.loading_emblem" || spec.id == "hud.trophy.2.0" ||
                              spec.id == "loading.track.6" || spec.id == "hud.dial" ||
                              spec.id == "hud.sign.15" || spec.id == "hud.podium_banner.2";
        require(found && found->pixels.front() == (replaced ? 20 : 10), "wrong winner for " + spec.id);
    }
}

void test_decoded_size(const fs::path& root) {
    PackOptions options;
    options.app_packs = root / "budget";
    options.enabled_packs = {"small", "large"};
    // Discovery visits A before Z. The configured order must apply Z first.
    auto large = options.app_packs / "A";
    auto small = options.app_packs / "Z";
    pack(small, "small", 30);
    auto base = manifest("small");
    base["overrides"]["ui.flag.0"] = {{"path", "ui/logo.png"}};
    base["overrides"]["ui.flag.1"] = {{"path", "ui/logo.png"}};
    write(small / "pack.json", base.dump());
    fs::create_directories(large / "ui");
    auto doc = manifest("large");
    doc["overrides"]["ui.flag.0"] = {{"path", "ui/logo.png"}};
    write(large / "pack.json", doc.dump());
    // Each image is 64 MiB decoded. The second one would leave no room for flag 1.
    image(large / "ui/logo.png", 40, 4096, 4096);
    AssetRegistry registry;
    registry.load(options);
    const auto* logo = registry.find("ui.logo");
    const auto* flag = registry.find("ui.flag.0");
    require(logo && logo->width == 4096 && logo->pixels.front() == 40, "first large image rejected");
    require(flag && flag->pixels.front() == 30 && registry.find("ui.flag.1"),
            "memory limit discarded a previous image");
    require(registry.diagnostics().size() == 1 &&
                registry.diagnostics().front().find("ui.flag.0") != std::string::npos,
            "memory limit must identify the affected image");
    base["overrides"].erase("ui.flag.1");
    write(small / "pack.json", base.dump());
    registry.load(options);
    flag = registry.find("ui.flag.0");
    require(flag && flag->width == 4096 && registry.diagnostics().empty(),
            "replaced images must release their share of the budget");
}

void test_export(const fs::path& root) {
    const auto data = root / "data";
    const auto dest = root / "export";
    rd::headless::PosixCaseInsensitiveVfs files(data);
    std::string error;
    require(!rd::assets::export_menu_assets(files, dest, error) && !error.empty() && !fs::exists(dest),
            "missing source files should not publish a pack");

    // Generate coordinate-coded sheets. Their embedded palettes are all black,
    // so the round trip also checks that each .COL file supplies the output colors.
    auto make_col = [&](const std::string& name, int blue_tag) {
        std::vector<rd::u8> col(rd::formats::kColFileSize);
        rd::BinaryWriter palette(col);
        palette.write_u32_le(col.size());
        palette.write_u32_le(rd::formats::kColSignature);
        for (int i = 0; i < 256; ++i) {
            palette.write_u8(i);
            palette.write_u8(255 - i);
            palette.write_u8(blue_tag);
        }
        require(files.write_user_file(name, col), "cannot create test palette " + name);
    };
    make_col("BALTAZAR/DATA/MENU.COL", 42);
    auto sheet = [&](const std::string& name, int width, int height) {
        std::vector<rd::u8> bytes(rd::formats::kPicHeaderSize + width * height);
        rd::BinaryWriter header(bytes);
        header.write_u32_le(bytes.size());
        header.write_u16_le(rd::formats::kPicMagic);
        header.write_u16_le(width);
        header.write_u16_le(height);
        bytes[18] = 8;
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < width; ++x)
                bytes[rd::formats::kPicHeaderSize + y * width + x] = (x + 13 * y) & 255;
        require(files.write_user_file(name, bytes), "cannot create " + name);
    };
    sheet("BALTAZAR/DATA/IGN_LOGO.PIC", 173, 57);
    sheet("BALTAZAR/DATA/FLAGGOR.PIC", 61, 636);
    sheet("BALTAZAR/DATA/BILAR.PIC", 186, 671);
    sheet("BALTAZAR/DATA/TRK_SPR.PIC", 115, 693);
    sheet("BALTAZAR/DATA/CAR_SEL.PIC", 255, 74);
    sheet("N_SYSGFX.PIC", 256, 412);
    sheet("POKAL.PIC", 207, 425);
    require(!rd::assets::export_menu_assets(files, dest, error) && !fs::exists(dest) &&
                error.find("POKAL.PIC") != std::string::npos,
            "bad trophy sheet must not leave a partial pack");
    sheet("POKAL.PIC", 207, 426);
    constexpr const char* kTracks[] = {"CANADA", "USA", "CARIB", "BRAZIL",
                                       "AUSTRIA", "ICELAND", "JAPAN"};
    for (int t = 0; t < 7; ++t) {
        const std::string base = std::string("LEVELS/") + kTracks[t] + "/" + kTracks[t];
        make_col(base + ".COL", 100 + t * 17);
        if (t < 6) sheet(base + ".PIC", 320, 200);
    }
    require(!rd::assets::export_menu_assets(files, dest, error) && !fs::exists(dest) &&
                error.find("JAPAN.PIC") != std::string::npos,
            "missing final loading screen must not leave a partial pack");
    sheet("LEVELS/JAPAN/JAPAN.PIC", 320, 200);
    sheet("H_PAN1.PIC", 256, 256);
    sheet("H_PAN2.PIC", 256, 320);
    sheet("N_PANGFX.PIC", 227, 271);
    sheet("H_SIGNS.PIC", 256, 256);
    require(!rd::assets::export_menu_assets(files, dest, error) && !fs::exists(dest) &&
                error.find("N_SYSG_2.PIC") != std::string::npos,
            "missing final HUD sheet must not leave a partial pack");
    sheet("N_SYSG_2.PIC", 242, 172);
    require(rd::assets::export_menu_assets(files, dest, error), error);
    require(error.empty(), "successful exporter left an error");
    require(!rd::assets::export_menu_assets(files, dest, error), "refuse existing destination");

    PackOptions options;
    options.cli_packs = {dest};
    AssetRegistry registry;
    registry.load(options);
    require(rd::assets::menu_images().size() == 128 && registry.diagnostics().empty(),
            "exported pack or artwork catalog is incomplete");
    auto check = [&](const std::string& id, int w, int h, int left, int top, int blue_tag = 42,
                     bool opaque = false) {
        const auto* img = registry.find(id);
        require(img && img->width == w && img->height == h, "wrong size for " + id);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const auto index = (x + left + 13 * (y + top)) & 255;
                const auto* p = img->pixels.data() + 4 * (x + y * w);
                const int expected_a = (opaque || index) ? 255 : 0;
                if (p[0] != index || p[1] != 255 - index || p[2] != blue_tag || p[3] != expected_a)
                    throw std::runtime_error("wrong crop, palette or alpha for " + id);
            }
        }
    };
    check("ui.logo", 173, 57, 0, 0);
    for (int i = 0; i < 12; ++i) {
        check("ui.flag." + std::to_string(i), 61, 53, 0, i * 53);
        check("ui.lobby_car." + std::to_string(i), 51, 44, (i % 4) * 51, (i / 4) * 44);
    }
    for (int i = 0; i < 11; ++i) check("ui.car_banner." + std::to_string(i), 186, 61, 0, 61 * i);
    constexpr int track_rows[] = {1, 2, 3, 6, 4, 0, 5};
    for (int i = 0; i < 7; ++i)
        check("ui.track_card." + std::to_string(i), 115, 99, 0, 99 * track_rows[i]);
    check("ui.car_select_frame", 255, 74, 0, 0);
    check("ui.credit_logo.0", 253, 58, 0, 248);
    check("ui.credit_logo.1", 126, 106, 0, 306);
    check("ui.loading_emblem", 61, 58, 153, 190);
    for (int i = 0; i < 6; ++i)
        check("ui.rank_badge." + std::to_string(i), 29, 24, 227, 80 + 24 * i);
    check("ui.credit_icon", 28, 25, 204, 0);
    check("ui.game_over", 153, 50, 0, 190);
    constexpr int trophy_top[] = {0, 103, 197, 333};
    constexpr int trophy_w[] = {61, 61, 69, 61};
    constexpr int trophy_h[] = {103, 94, 136, 93};
    for (int tier = 0; tier < 4; ++tier) {
        for (int place = 0; place < 3; ++place) {
            check("hud.trophy." + std::to_string(tier) + "." + std::to_string(place),
                  trophy_w[tier], trophy_h[tier], place * trophy_w[tier], trophy_top[tier]);
        }
    }
    for (int t = 0; t < 7; ++t) {
        check("loading.track." + std::to_string(t), 320, 200, 0, 0, 100 + t * 17, true);
    }
    check("hud.label.lap", 161, 24, 0, 0);
    check("hud.label.time", 129, 24, 0, 24);
    check("hud.label.pos", 64, 24, 0, 48);
    check("hud.dial", 157, 130, 0, 72);
    check("hud.dial_hub", 29, 29, 0, 202);
    check("hud.boost_bezel", 45, 111, 161, 88);
    check("hud.turbo_icon.0", 45, 44, 161, 0);
    check("hud.turbo_icon.1", 45, 44, 161, 44);
    for (int i = 0; i < 9; ++i) {
        check("hud.gear." + std::to_string(i), 45, 76, i < 5 ? 45 * i : 45 * (i - 5),
              i < 5 ? 56 : 132);
    }
    check("hud.pursue.bar", 7, 300, 225, 0);
    for (int i = 0; i < 4; ++i) {
        check("hud.start_light." + std::to_string(i), 104, 33, 123, 139 + 33 * i);
    }
    check("hud.pursue.leader", 17, 12, 9, 207);
    for (int i = 0; i < 12; ++i) {
        check("hud.pursue.car." + std::to_string(i), 12, 17, 9 + (i / 4) * 12, 139 + (i % 4) * 17);
    }
    for (int i = 0; i < 16; ++i) {
        check("hud.sign." + std::to_string(i), 56, 56, (i % 4) * 56, (i / 4) * 56);
    }
    check("hud.podium_banner.0", 89, 84, 153, 0);
    check("hud.podium_banner.1", 89, 84, 0, 88);
    check("hud.podium_banner.2", 89, 84, 89, 88);
}

std::vector<rd::u8> make_synthetic_sfnt(rd::u8 marker) {
    // Minimal structurally valid SFNT container (6 required tables: head, cmap, hhea, maxp, hmtx, glyf).
    constexpr const char* kTags[6] = {"head", "cmap", "hhea", "maxp", "hmtx", "glyf"};
    std::vector<rd::u8> out(12 + 6 * 16 + 6 * 4, 0);
    // Magic 0x00010000 + numTables=6
    out[0] = 0x00;
    out[1] = 0x01;
    out[2] = 0x00;
    out[3] = 0x00;
    out[4] = 0x00;
    out[5] = 0x06;
    const std::uint32_t data_base = 12 + 6 * 16;
    for (std::uint32_t i = 0; i < 6; ++i) {
        const std::size_t rec = 12 + i * 16;
        out[rec + 0] = static_cast<rd::u8>(kTags[i][0]);
        out[rec + 1] = static_cast<rd::u8>(kTags[i][1]);
        out[rec + 2] = static_cast<rd::u8>(kTags[i][2]);
        out[rec + 3] = static_cast<rd::u8>(kTags[i][3]);
        const std::uint32_t off = data_base + i * 4;
        out[rec + 8] = static_cast<rd::u8>((off >> 24) & 0xFF);
        out[rec + 9] = static_cast<rd::u8>((off >> 16) & 0xFF);
        out[rec + 10] = static_cast<rd::u8>((off >> 8) & 0xFF);
        out[rec + 11] = static_cast<rd::u8>(off & 0xFF);
        out[rec + 15] = 4; // length = 4
        out[off] = marker;
    }
    return out;
}

void write_bytes(const fs::path& path, const std::vector<rd::u8>& bytes) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
    require(out.good(), "failed to write " + path.string());
}

void test_menu_fonts(const fs::path& root) {
    require(rd::assets::menu_fonts().size() == 12, "expected 12 menu/UI/HUD font slots");
    const auto base = root / "fonts_test";
    const auto pack_a = base / "a";
    const auto pack_b = base / "b";
    write_bytes(pack_a / "fonts" / "a.ttf", make_synthetic_sfnt(0x11));
    write_bytes(pack_b / "fonts" / "b.ttf", make_synthetic_sfnt(0x22));
    write_bytes(pack_b / "fonts" / "bad_magic.ttf", {'N', 'O', 'P', 'E', 0, 0, 0, 0, 0, 0, 0, 0});
    {
        auto trunc = make_synthetic_sfnt(0x33);
        trunc.resize(20);
        write_bytes(pack_b / "fonts" / "truncated.ttf", trunc);
    }
    write(pack_a / "pack.json", R"({
      "schema_version": 1,
      "id": "font_a",
      "overrides": {
        "font.menu.red_lite": {
          "path": "fonts/a.ttf",
          "bevel": { "face": [10, 200, 255], "shine": [180, 255, 255], "shade": [0, 90, 150] }
        },
        "font.ui.small": { "path": "fonts/a.ttf" },
        "font.hud.pos": { "path": "fonts/a.ttf" },
        "font.hud.speed": {
          "path": "fonts/a.ttf",
          "bevel": { "face": [0, 240, 255], "shine": [255, 255, 255], "shade": [0, 120, 180] }
        }
      }
    })");
    write(pack_b / "pack.json", R"({
      "schema_version": 1,
      "id": "font_b",
      "overrides": {
        "font.menu.red_lite": { "path": "fonts/bad_magic.ttf" },
        "font.menu.blue_lite": { "path": "fonts/b.ttf" },
        "font.menu.red_dark": { "path": "fonts/truncated.ttf" },
        "font.menu.red_grey": {
          "path": "fonts/b.ttf",
          "bevel": { "face": [300, 0, 0], "shine": [0, 0, 0], "shade": [0, 0, 0] }
        },
        "font.ui.mini": { "path": "../a/fonts/a.ttf" },
        "font.hud.yellow": { "path": "fonts/b.ttf" }
      }
    })");

    PackOptions options;
    options.cli_packs = {pack_a, pack_b};
    AssetRegistry registry;
    registry.load(options);

    // pack_b's bad_magic must fall back to pack_a's valid font + bevel colors.
    const auto* red_lite = registry.find_font("font.menu.red_lite");
    require(red_lite && red_lite->ttf_bytes.size() == 132 && red_lite->ttf_bytes[12 + 6 * 16] == 0x11 &&
                red_lite->bevel_colors &&
                red_lite->bevel_colors->face == std::array<std::uint8_t, 3>{10, 200, 255} &&
                red_lite->bevel_colors->shine == std::array<std::uint8_t, 3>{180, 255, 255} &&
                red_lite->bevel_colors->shade == std::array<std::uint8_t, 3>{0, 90, 150},
            "valid font.menu.red_lite must survive invalid override in later pack");
    const auto* blue_lite = registry.find_font("font.menu.blue_lite");
    require(blue_lite && blue_lite->ttf_bytes[12 + 6 * 16] == 0x22 && !blue_lite->bevel_colors,
            "pack_b valid font.menu.blue_lite missing");
    const auto* ui_small = registry.find_font("font.ui.small");
    require(ui_small && !ui_small->bevel_colors, "pack_a valid font.ui.small missing");
    const auto* hud_pos = registry.find_font("font.hud.pos");
    const auto* hud_speed = registry.find_font("font.hud.speed");
    const auto* hud_yellow = registry.find_font("font.hud.yellow");
    require(hud_pos && !hud_pos->bevel_colors, "pack_a valid font.hud.pos missing");
    require(hud_speed && hud_speed->bevel_colors &&
                hud_speed->bevel_colors->face == std::array<std::uint8_t, 3>{0, 240, 255},
            "pack_a valid font.hud.speed bevel colors missing");
    require(hud_yellow && hud_yellow->ttf_bytes[12 + 6 * 16] == 0x22,
            "pack_b valid font.hud.yellow missing");
    require(!registry.find_font("font.menu.red_dark") && !registry.find_font("font.menu.red_grey") &&
                !registry.find_font("font.ui.mini"),
            "invalid, out-of-range bevel, and traversal fonts must be rejected");
    require(registry.diagnostics().size() >= 4, "expected diagnostics for rejected font entries");
}

void test_discover_packs(const fs::path& root) {
    const auto base = root / "discover_test";
    const auto app = base / "app";
    const auto prof = base / "profile";
    const auto cli = base / "cli_pack";
    pack(app / "p_shared", "shared_id", 10);
    pack(app / "p_app_only", "app_only", 20);
    pack(prof / "p_shared", "shared_id", 30);
    {
        auto doc = manifest("shared_id");
        doc["name"] = "Profile Shared Pack";
        write(prof / "p_shared" / "pack.json", doc.dump());
    }
    pack(cli, "cli_only", 40);
    fs::create_directories(prof / "broken");
    write(prof / "broken" / "pack.json", "{ not json");
    fs::create_directory_symlink(app / "p_app_only", prof / "sym_pack");

    PackOptions opts;
    opts.app_packs = app;
    opts.profile_packs = prof;
    opts.cli_packs = {cli};
    std::vector<std::string> diag;
    const auto found = rd::assets::discover_packs(opts, &diag);
    require(found.size() == 3, "expected 2 deduplicated installed packs + 1 cli pack");
    require(found[0].id == "app_only" && found[0].source == rd::assets::PackSource::app &&
                found[0].name == "app_only" && found[0].override_count == 1,
            "app_only discovery mismatch");
    require(found[1].id == "shared_id" && found[1].source == rd::assets::PackSource::profile &&
                found[1].name == "Profile Shared Pack" && found[1].override_count == 1,
            "profile pack must override app pack on duplicate id");
    require(found[2].id == "cli_only" && found[2].source == rd::assets::PackSource::cli,
            "cli pack discovery mismatch");
    require(diag.size() >= 2, "expected diagnostics for broken json and symlinked pack");

    // Verify AssetRegistry::failed_pack_count() and find_origin() provenance.
    opts.enabled_packs = {"shared_id"};
    AssetRegistry reg;
    reg.load(opts);
    require(reg.failed_pack_count() == 0, "clean load must have failed_pack_count == 0");
    const auto* orig = reg.find_origin("ui.logo");
    require(orig && orig->pack_id == "cli_only" && orig->relative_path == "ui/logo.png",
            "CLI pack must win ui.logo origin over installed pack");
    require(!reg.find_origin("ui.game_over"), "unoverridden asset must have null origin");
    opts.cli_packs.clear();
    reg.load(opts);
    orig = reg.find_origin("ui.logo");
    require(orig && orig->pack_id == "shared_id" && orig->pack_path == prof / "p_shared",
            "profile pack must win ui.logo origin over app pack");
    opts.enabled_packs = {"missing_pack_id"};
    reg.load(opts);
    require(reg.failed_pack_count() == 1, "missing enabled pack must increment failed_pack_count");

    // Profile pack with same ID must shadow app pack completely (app-only asset must not leak).
    const auto shadow_app = base / "shadow_app";
    const auto shadow_prof = base / "shadow_prof";
    const auto app_sp = shadow_app / "sp";
    const auto prof_sp = shadow_prof / "sp";
    fs::create_directories(app_sp / "ui");
    fs::create_directories(prof_sp / "ui");
    image(app_sp / "ui" / "logo.png", 10);
    image(app_sp / "ui" / "game_over.png", 20);
    write(app_sp / "pack.json", R"({
      "schema_version": 1, "id": "sp",
      "overrides": {
        "ui.logo": {"path": "ui/logo.png"},
        "ui.game_over": {"path": "ui/game_over.png"}
      }
    })");
    image(prof_sp / "ui" / "logo.png", 30);
    write(prof_sp / "pack.json", R"({
      "schema_version": 1, "id": "sp",
      "overrides": { "ui.logo": {"path": "ui/logo.png"} }
    })");
    PackOptions shadow_opts;
    shadow_opts.app_packs = shadow_app;
    shadow_opts.profile_packs = shadow_prof;
    shadow_opts.enabled_packs = {"sp"};
    reg.load(shadow_opts);
    require(reg.failed_pack_count() == 0, "shadow load failed");
    require(reg.find("ui.logo") && reg.find("ui.logo")->pixels[0] == 30,
            "profile pack must win ui.logo");
    require(!reg.find("ui.game_over"),
            "app pack asset must not leak when shadowed by profile pack of same id");

    // Duplicate IDs in enabled_packs keep the last occurrence (a, b, a -> a wins over b).
    pack(shadow_prof / "dup_a", "dup_a", 11);
    pack(shadow_prof / "dup_b", "dup_b", 22);
    PackOptions dup_opts;
    dup_opts.profile_packs = shadow_prof;
    dup_opts.enabled_packs = {"dup_a", "dup_b", "dup_a"};
    reg.load(dup_opts);
    require(reg.failed_pack_count() == 0 && reg.find_origin("ui.logo") &&
                reg.find_origin("ui.logo")->pack_id == "dup_a",
            "duplicate enabled_packs must keep last occurrence");

    // Broken DISABLED pack in profile_packs emits diagnostic without incrementing failed_pack_count.
    fs::create_directories(shadow_prof / "broken_disabled");
    write(shadow_prof / "broken_disabled" / "pack.json", "{ broken");
    PackOptions dis_opts;
    dis_opts.profile_packs = shadow_prof;
    dis_opts.enabled_packs = {"dup_a"};
    reg.load(dis_opts);
    require(reg.failed_pack_count() == 0 && !reg.diagnostics().empty(),
            "broken disabled pack must emit diagnostic without failing reload");

    // Zero-length required SFNT table ('head' length == 0) must be rejected.
    auto zero_head = make_synthetic_sfnt(0x55);
    zero_head[12 + 15] = 0; // head length = 0
    const auto sfnt_dir = base / "zero_sfnt";
    write_bytes(sfnt_dir / "fonts" / "zero.ttf", zero_head);
    write(sfnt_dir / "pack.json", R"({
      "schema_version": 1, "id": "zero_sfnt",
      "overrides": { "font.ui.small": {"path": "fonts/zero.ttf"} }
    })");
    PackOptions sfnt_opts;
    sfnt_opts.cli_packs = {sfnt_dir};
    reg.load(sfnt_opts);
    require(!reg.find_font("font.ui.small") && !reg.diagnostics().empty(),
            "zero-length required SFNT table must be rejected");

    // Duplicate pack ID within one root: discover_packs reports a diagnostic and selects the
    // lexicographically later folder (matching AssetRegistry::load).
    const auto dup_root = base / "dup_within_root";
    pack(dup_root / "B", "same_root_dup", 41);
    pack(dup_root / "C", "same_root_dup", 42);
    PackOptions dr_opts;
    dr_opts.profile_packs = dup_root;
    dr_opts.enabled_packs = {"same_root_dup"};
    std::vector<std::string> dr_diag;
    const auto discovered = rd::assets::discover_packs(dr_opts, &dr_diag);
    require(discovered.size() == 1 && discovered[0].path == dup_root / "C",
            "discover_packs must select later sibling directory on duplicate ID");
    require(!dr_diag.empty(), "discover_packs must emit diagnostic on duplicate ID within root");
    reg.load(dr_opts);
    require(reg.find_origin("ui.logo") && reg.find_origin("ui.logo")->pack_path == dup_root / "C",
            "discover_packs and AssetRegistry::load must agree on duplicate ID winner");
}

void write_stereo_wav(const fs::path& file, int sample_rate, int frames, double freq_hz) {
    fs::create_directories(file.parent_path());
    SF_INFO info{};
    info.samplerate = sample_rate;
    info.channels = 2;
    info.format = SF_FORMAT_WAV | SF_FORMAT_PCM_16;
    SNDFILE* sf = sf_open(file.c_str(), SFM_WRITE, &info);
    require(sf != nullptr, "cannot write test WAV " + file.string());
    std::vector<short> pcm(static_cast<std::size_t>(frames) * 2u);
    for (int i = 0; i < frames; ++i) {
        const double v = std::sin(2.0 * 3.14159265358979323846 * freq_hz * i / sample_rate);
        const short s = static_cast<short>(v * 20000.0);
        pcm[static_cast<std::size_t>(i) * 2u + 0u] = s;
        pcm[static_cast<std::size_t>(i) * 2u + 1u] = s;
    }
    const sf_count_t wrote = sf_writef_short(sf, pcm.data(), frames);
    sf_close(sf);
    require(wrote == frames, "short WAV write");
}

void test_phase5_media(const fs::path& root) {
    require(rd::assets::music_tracks().size() == 7, "expected 7 music track IDs");
    require(rd::assets::sfx_samples().size() == 131, "expected 131 SFX sample IDs");
    const auto clips = rd::assets::intro_clips();
    require(clips.size() == 6, "expected 6 intro clip IDs");
    int total_frames = 0;
    for (const auto& c : clips) total_frames += c.frame_count;
    require(total_frames == 522, "expected 522 total intro frames");

    // Check frame mapping across both sides of every clip boundary.
    require(rd::assets::map_intro_frame(0).clip_index == -1, "frame 0 must map to none");
    require(rd::assets::map_intro_frame(1).clip_index == 0 &&
                rd::assets::map_intro_frame(1).clip_frame == 0,
            "frame 1 mismatch");
    require(rd::assets::map_intro_frame(150).clip_index == 0 &&
                rd::assets::map_intro_frame(150).clip_frame == 149,
            "frame 150 mismatch");
    require(rd::assets::map_intro_frame(151).clip_index == 1 &&
                rd::assets::map_intro_frame(151).clip_frame == 0,
            "frame 151 mismatch");
    require(rd::assets::map_intro_frame(279).clip_index == 1 &&
                rd::assets::map_intro_frame(279).clip_frame == 128,
            "frame 279 mismatch");
    require(rd::assets::map_intro_frame(280).clip_index == 2 &&
                rd::assets::map_intro_frame(280).clip_frame == 0,
            "frame 280 mismatch");
    require(rd::assets::map_intro_frame(376).clip_index == 2 &&
                rd::assets::map_intro_frame(376).clip_frame == 96,
            "frame 376 mismatch");
    require(rd::assets::map_intro_frame(377).clip_index == 3 &&
                rd::assets::map_intro_frame(377).clip_frame == 0,
            "frame 377 mismatch");
    require(rd::assets::map_intro_frame(436).clip_index == 3 &&
                rd::assets::map_intro_frame(436).clip_frame == 59,
            "frame 436 mismatch");
    require(rd::assets::map_intro_frame(437).clip_index == 4 &&
                rd::assets::map_intro_frame(437).clip_frame == 0,
            "frame 437 mismatch");
    require(rd::assets::map_intro_frame(476).clip_index == 4 &&
                rd::assets::map_intro_frame(476).clip_frame == 39,
            "frame 476 mismatch");
    require(rd::assets::map_intro_frame(477).clip_index == 5 &&
                rd::assets::map_intro_frame(477).clip_frame == 0,
            "frame 477 mismatch");
    require(rd::assets::map_intro_frame(522).clip_index == 5 &&
                rd::assets::map_intro_frame(522).clip_frame == 45,
            "frame 522 mismatch");
    require(rd::assets::map_intro_frame(523).clip_index == -1, "frame 523 must map to none");

    // Check fade evaluation windows.
    require(!rd::assets::evaluate_intro_fade(10.0, 1).draw_movie, "black->white must not draw movie");
    const auto f_in = rd::assets::evaluate_intro_fade(43.2, 5);
    require(f_in.draw_movie && f_in.mix_t > 0.3f && f_in.mix_t < 0.7f,
            "white->movie fade must blend toward white");
    const auto f_mid = rd::assets::evaluate_intro_fade(300.0, 50);
    require(f_mid.draw_movie && f_mid.mix_t == 0.0f, "middle of intro must draw unblended movie");
    const auto f_out = rd::assets::evaluate_intro_fade(1263.6, 150);
    require(f_out.draw_movie && f_out.mix_t > 0.3f && f_out.mix_t < 0.7f,
            "movie->white fade must blend toward white");
    require(!rd::assets::evaluate_intro_fade(1278.0, 150).draw_movie,
            "skip/handoff must stop drawing movie");

    // Build synthetic Phase 5 pack A (valid) + pack B (mixed valid + corrupt/bad loop/missing frame).
    const auto p1 = root / "phase5_a";
    const auto p2 = root / "phase5_b";
    write_stereo_wav(p1 / "audio/t2.wav", 22050, 2205, 440.0);
    write_stereo_wav(p1 / "audio/t3.wav", 44100, 4410, 330.0);
    write_stereo_wav(p1 / "audio/sel.wav", 22050, 1000, 880.0);
    write_stereo_wav(p1 / "audio/cop.wav", 16000, 2000, 220.0);
    write_stereo_wav(p1 / "audio/roll.wav", 22050, 1500, 110.0);
    fs::create_directories(p1 / "video/ign1");
    for (int i = 0; i < 150; ++i) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "frame_%04d.png", i);
        image(p1 / "video/ign1" / buf, static_cast<std::uint8_t>(i), 1, 1);
    }
    write(p1 / "pack.json", R"({
      "schema_version": 1,
      "id": "p5_a",
      "audio": {
        "audio.music.track.02": "audio/t2.wav",
        "audio.music.track.03": { "path": "audio/t3.wav" },
        "audio.sfx.menu.0_sel": "audio/sel.wav",
        "audio.sfx.cars.cop.00_a": { "path": "audio/cop.wav", "loop_start": 100, "loop_end": 1800 },
        "audio.sfx.general.roll.00_r_asf": "audio/roll.wav"
      },
      "video": {
        "video.intro.ign1": { "kind": "png_sequence", "dir": "video/ign1", "pattern": "frame_{index:04d}.png", "frame_count": 150, "fps": 18.0 }
      }
    })");

    write_stereo_wav(p2 / "audio/t2_b.wav", 44100, 3000, 660.0);
    write(p2 / "audio/bad.wav", "not audio");
    write_stereo_wav(p2 / "audio/cop_bad_loop.wav", 16000, 500, 220.0);
    fs::create_directories(p2 / "video/ign1_bad");
    image(p2 / "video/ign1_bad/frame_0000.png", 99, 1, 1);
    fs::create_directories(p2 / "video/ign2_bad");
    write(p2 / "pack.json", R"({
      "schema_version": 1,
      "id": "p5_b",
      "audio": {
        "audio.music.track.02": "audio/t2_b.wav",
        "audio.music.track.03": "audio/bad.wav",
        "audio.sfx.cars.cop.00_a": { "path": "audio/cop_bad_loop.wav", "loop_start": 100, "loop_end": 9999 }
      },
      "video": {
        "video.intro.ign1": { "kind": "png_sequence", "dir": "video/ign1_bad", "frame_count": 150 },
        "video.intro.ign2": { "kind": "png_sequence", "dir": "video/ign2_bad", "pattern": "../ign1_bad/frame_{index:04d}.png", "frame_count": 129 }
      }
    })");

    PackOptions opts;
    opts.cli_packs = {p1, p2};
    AssetRegistry reg;
    reg.load(opts);
    require(reg.diagnostics().size() >= 4, "expected diagnostics for corrupt Phase 5 entries");

    const auto* t2 = reg.find_music("audio.music.track.02");
    require(t2 && t2->sample_rate == 44100 && t2->frames == 3000, "pack B track 2 must win");
    const auto* t2_orig = reg.find_origin("audio.music.track.02");
    require(t2_orig && t2_orig->pack_id == "p5_b", "track 2 provenance mismatch");

    const auto* t3 = reg.find_music("audio.music.track.03");
    require(t3 && t3->sample_rate == 44100 && t3->frames == 4410,
            "corrupt pack B track 3 must fall back to pack A");

    const auto* sel = reg.find_sfx("audio.sfx.menu.0_sel");
    const auto* cop = reg.find_sfx("audio.sfx.cars.cop.00_a");
    const auto* roll = reg.find_sfx("audio.sfx.general.roll.00_r_asf");
    require(sel && cop && roll, "valid SFX overrides missing");
    rd::formats::SoundSampleData d_sel{}, d_cop{}, d_roll{};
    require(rd::formats::decode_wav_sample(sel->wav_bytes, d_sel) &&
                d_sel.bits_per_sample == 8 && d_sel.sample_rate == 22050 && d_sel.length == 1000,
            "decoded menu SFX WAV mismatch");
    require(rd::formats::decode_wav_sample(cop->wav_bytes, d_cop) &&
                d_cop.bits_per_sample == 8 && d_cop.sample_rate == 16000 &&
                d_cop.loop_start == 100 && d_cop.loop_length == 1700,
            "decoded cop PAT-override WAV loop mismatch");
    require(rd::formats::decode_wav_sample(roll->wav_bytes, d_roll) &&
                d_roll.bits_per_sample == 8 && d_roll.length == 1500 &&
                d_roll.loop_start == 0 && d_roll.loop_length == 1500,
            "decoded roll XI-override WAV default loop mismatch");

    const auto* ign1 = reg.find_intro_video("video.intro.ign1");
    require(ign1 && ign1->frame_count == 150 &&
                reg.find_origin("video.intro.ign1")->pack_id == "p5_a",
            "incomplete pack B ign1 must fall back to pack A");
    require(!reg.find_intro_video("video.intro.ign2"), "traversal pattern ign2 must be rejected");

    // Verify PngSequenceIntroSource frame decode & ring cache.
    rd::assets::PngSequenceIntroSource src;
    src.configure_from_registry(reg);
    require(src.has_clip(0) && !src.has_clip(1), "intro source clip flags mismatch");
    std::uint64_t k0 = 0, k0_again = 0, k149 = 0;
    const auto* f0 = src.get_frame(0, 0, &k0);
    const auto* f0b = src.get_frame(0, 0, &k0_again);
    const auto* f149 = src.get_frame(0, 149, &k149);
    require(f0 && f0b && k0 != 0 && k0 == k0_again && f0->pixels[0] == 0,
            "intro ring cache hit mismatch");
    require(f149 && k149 != k0 && f149->pixels[0] == 149, "intro frame 149 decode mismatch");
    require(!src.get_frame(0, 150) && !src.get_frame(1, 0), "out-of-range intro frames must return null");

    // Swapping an intermediate directory inside the pack to a symlink after load must be rejected.
    const auto p5a_ign1 = ign1->dir_path;
    const auto p5a_moved = root / "p5_a_ign1_real";
    fs::rename(p5a_ign1, p5a_moved);
    fs::create_directory_symlink(p5a_moved, p5a_ign1);
    require(src.get_frame(0, 1) == nullptr,
            "PngSequenceIntroSource must reject symlinked intermediate directory swapped after load");
    fs::remove(p5a_ign1);
    fs::rename(p5a_moved, p5a_ign1);

    // Standard RIFF smpl inclusive dwEnd (frames - 1) must preserve exact full-length loop on load.
    {
        const auto sfx_pack = root / "p5_smpl_inclusive";
        std::vector<std::uint8_t> pcm(1000, 0x80u);
        std::vector<std::uint8_t> wav;
        auto push32 = [&](std::uint32_t v) {
            for (int k = 0; k < 4; ++k) wav.push_back(static_cast<std::uint8_t>((v >> (8 * k)) & 0xFF));
        };
        auto push16 = [&](std::uint16_t v) {
            wav.push_back(static_cast<std::uint8_t>(v & 0xFF));
            wav.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
        };
        wav.insert(wav.end(), {'R', 'I', 'F', 'F'});
        push32(4u + 24u + (8u + 1000u) + 68u);
        wav.insert(wav.end(), {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '});
        push32(16u);
        push16(1u);
        push16(1u);
        push32(22050u);
        push32(22050u);
        push16(1u);
        push16(8u);
        wav.insert(wav.end(), {'d', 'a', 't', 'a'});
        push32(1000u);
        wav.insert(wav.end(), pcm.begin(), pcm.end());
        wav.insert(wav.end(), {'s', 'm', 'p', 'l'});
        push32(60u);
        push32(0u);
        push32(0u);
        push32(45351u);
        push32(60u);
        push32(0u);
        push32(0u);
        push32(0u);
        push32(1u);
        push32(0u);
        push32(0u);
        push32(0u);
        push32(0u);
        push32(999u); // inclusive dwEnd == frames - 1
        push32(0u);
        push32(0u);
        write_bytes(sfx_pack / "audio" / "loop.wav", wav);
        write(sfx_pack / "pack.json", R"({
            "schema_version": 1,
            "id": "p5_smpl_inc",
            "audio": { "audio.sfx.menu.0_sel": "audio/loop.wav" }
        })");
        PackOptions sopts;
        sopts.cli_packs = {sfx_pack};
        AssetRegistry sreg;
        sreg.load(sopts);
        const auto* ov = sreg.find_sfx("audio.sfx.menu.0_sel");
        rd::formats::SoundSampleData rt{};
        require(ov && sreg.diagnostics().empty() &&
                    rd::formats::decode_wav_sample(ov->wav_bytes, rt) &&
                    rt.loop_start == 0 && rt.loop_length == 1000,
                "inclusive RIFF smpl dwEnd must preserve full loop length");
    }
}

void test_export_media_assets(const fs::path& root) {
    if (!fs::is_directory("build/port-assets/data")) {
        std::cout << "Skipping media export round-trip check (build/port-assets/data not found)\n";
        return;
    }
    rd::headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
    std::string error;

    // Empty options must fail cleanly.
    require(!rd::assets::export_media_assets(files, root / "media-empty", error,
                                             {false, false}, nullptr),
            "export_media_assets must reject empty categories");

    // Full media export (131 SFX WAVs + 6 intro clips / 522 PNG frames).
    const fs::path out_dir = root / "exported-media";
    rd::assets::MediaExportSummary summary{};
    require(rd::assets::export_media_assets(files, out_dir, error, {}, &summary),
            "export_media_assets failed: " + error);
    require(summary.sfx_count == 131, "expected 131 exported SFX WAVs");
    require(summary.video_clip_count == 6, "expected 6 exported intro clips");
    require(summary.video_frame_count == 522, "expected 522 exported intro frames");

    // Refuse overwriting an existing directory.
    require(!rd::assets::export_media_assets(files, out_dir, error),
            "export_media_assets must refuse existing directory");

    // Load back through AssetRegistry with zero diagnostics.
    rd::assets::PackOptions popts;
    popts.cli_packs = {out_dir};
    AssetRegistry reg;
    reg.load(popts);
    require(reg.diagnostics().empty(),
            "exported media pack produced diagnostics: " +
                (reg.diagnostics().empty() ? "" : reg.diagnostics().front()));

    // Verify all 131 SFX round-trip bit-for-bit (rate, length, loop range, PCM bytes).
    auto upper_ext = [](std::string_view name) {
        const auto dot = name.rfind('.');
        std::string ext = (dot == std::string_view::npos) ? "" : std::string(name.substr(dot));
        for (char& ch : ext) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        return ext;
    };
    std::vector<rd::u8> raw;
    for (const auto& spec : rd::assets::sfx_samples()) {
        const auto* ov = reg.find_sfx(spec.id);
        require(ov != nullptr, "missing exported SFX override: " + std::string(spec.id));
        const std::string vpath =
            std::string(spec.retail_dir) + "/" + std::string(spec.retail_file);
        require(files.read_file(vpath, raw), "cannot read retail SFX " + vpath);
        rd::formats::SoundSampleData retail{};
        const std::string ext = upper_ext(spec.retail_file);
        bool ok = false;
        if (ext == ".WAV") ok = rd::formats::decode_wav_sample(raw, retail);
        else if (ext == ".PAT") ok = rd::formats::decode_pat_sample(raw, retail);
        else if (ext == ".XI") ok = rd::formats::decode_xi_sample(raw, retail);
        require(ok, "failed decoding retail SFX " + vpath);

        rd::formats::SoundSampleData roundtrip{};
        require(rd::formats::decode_wav_sample(ov->wav_bytes, roundtrip),
                "failed decoding exported WAV for " + std::string(spec.id));
        require(roundtrip.sample_rate == retail.sample_rate && roundtrip.bits_per_sample == 8 &&
                    roundtrip.length == retail.length &&
                    roundtrip.loop_start == retail.loop_start &&
                    roundtrip.loop_length == retail.loop_length &&
                    roundtrip.pcm == retail.pcm,
                "SFX round-trip mismatch for " + std::string(spec.id));
    }

    // Verify all 6 intro clips round-trip pixel-for-pixel at frame 0 and last frame.
    rd::assets::PngSequenceIntroSource intro_src;
    intro_src.configure_from_registry(reg);
    std::vector<rd::u8> indexed(320u * 200u, 0u);
    const auto clips = rd::assets::intro_clips();
    for (std::size_t c = 0; c < clips.size(); ++c) {
        const auto& spec = clips[c];
        require(reg.find_intro_video(spec.id) != nullptr,
                "missing exported intro clip " + std::string(spec.id));
        require(intro_src.has_clip(static_cast<int>(c)),
                "intro source missing exported clip " + std::string(spec.id));
        const std::string retail_path =
            "BALTAZAR/DATA/" + std::string(spec.name) + ".CDP";
        require(files.read_file(retail_path, raw),
                "cannot read retail CDP " + retail_path);
        rd::formats::CdpDecoder decoder;
        require(decoder.open(raw) && decoder.frame_count() == spec.frame_count,
                "failed opening retail CDP " + retail_path);
        const auto& pal = decoder.palette();
        for (int f = 0; f < spec.frame_count; ++f) {
            const rd::i32 more = decoder.decode_next_frame(indexed);
            require(more >= 0, "CDP decode failed for " + retail_path);
            if (f == 0 || f == spec.frame_count - 1) {
                const auto* img = intro_src.get_frame(static_cast<int>(c), f);
                require(img && img->width == 320 && img->height == 200 &&
                            img->pixels.size() == 320u * 200u * 4u,
                        "invalid exported intro PNG frame for " + std::string(spec.id));
                for (std::size_t p = 0; p < indexed.size(); ++p) {
                    const auto col = pal[indexed[p]];
                    const std::size_t o = p * 4u;
                    require(img->pixels[o] == col.r && img->pixels[o + 1] == col.g &&
                                img->pixels[o + 2] == col.b && img->pixels[o + 3] == 255u,
                            "intro PNG pixel mismatch in " + std::string(spec.id) + " frame " +
                                std::to_string(f));
                }
            }
        }
    }

    // Selective category exports.
    rd::assets::MediaExportSummary sfx_only{};
    require(rd::assets::export_media_assets(files, root / "media-sfx-only", error,
                                            {true, false}, &sfx_only),
            "SFX-only export failed: " + error);
    require(sfx_only.sfx_count == 131 && sfx_only.video_clip_count == 0 &&
                sfx_only.video_frame_count == 0,
            "SFX-only export summary mismatch");
    rd::assets::MediaExportSummary video_only{};
    require(rd::assets::export_media_assets(files, root / "media-video-only", error,
                                            {false, true}, &video_only),
            "video-only export failed: " + error);
    require(video_only.sfx_count == 0 && video_only.video_clip_count == 6 &&
                video_only.video_frame_count == 522,
            "video-only export summary mismatch");
}

void test_phase6_textures(const fs::path& root) {
    require(rd::assets::texture_pages().size() == 164, "expected 164 3D texture page IDs");
    for (const auto& spec : rd::assets::texture_pages()) {
        require(spec.id != "tex.menu_bg.canada.page.16",
                "tex.menu_bg.canada.page.16 must not be in texture catalog");
    }

    auto write_solid_png = [](const fs::path& file, unsigned w, unsigned h, std::uint8_t r,
                              std::uint8_t g, std::uint8_t b, std::uint8_t a) {
        fs::create_directories(file.parent_path());
        png_image png{};
        png.version = PNG_IMAGE_VERSION;
        png.width = w;
        png.height = h;
        png.format = PNG_FORMAT_RGBA;
        std::vector<std::uint8_t> pixels(static_cast<std::size_t>(w) * h * 4u);
        for (std::size_t i = 0; i < pixels.size(); i += 4u) {
            pixels[i + 0] = r;
            pixels[i + 1] = g;
            pixels[i + 2] = b;
            pixels[i + 3] = a;
        }
        require(png_image_write_to_file(&png, file.c_str(), 0, pixels.data(), 0, nullptr),
                "cannot create PNG: " + file.string());
        png_image_free(&png);
    };
    auto write_file_text = [](const fs::path& file, const std::string& bytes) {
        fs::create_directories(file.parent_path());
        write(file, bytes);
    };

    const fs::path p6a = root / "p6_a";
    const fs::path p6b = root / "p6_b";
    write_solid_png(p6a / "textures" / "c0.png", 256, 256, 0xFF, 0x10, 0xF0, 0xFF);
    write_solid_png(p6a / "textures" / "patch0.png", 128, 128, 0x10, 0xFF, 0x20, 0xFF);
    write_solid_png(p6b / "textures" / "patch1.png", 64, 64, 0x20, 0x40, 0xFF, 0x80);
    write_solid_png(p6b / "textures" / "mc0.png", 512, 512, 0xEE, 0xCC, 0x11, 0xFF);
    write_file_text(p6b / "textures" / "corrupt.png", "not a png");
    write_file_text(p6a / "pack.json", R"({
        "schema_version": 1,
        "id": "p6_a",
        "textures": {
            "tex.track.canada.page.0": {"path": "textures/c0.png", "mipmaps": true, "anisotropy": 8},
            "tex.cars.page.0": {"patches": [{"path": "textures/patch0.png", "uv_rect": [0, 0, 128, 128]}]}
        }
    })");
    write_file_text(p6b / "pack.json", R"({
        "schema_version": 1,
        "id": "p6_b",
        "overrides": {
            "tex.menucar.page.0": "textures/mc0.png",
            "tex.cars.page.0.sub.hood": {"path": "textures/patch1.png", "uv_rect": [128, 0, 64, 64]},
            "tex.cars.page.1": {"path": "textures/patch1.png", "uv_rect": [200, 0, 100, 64]},
            "tex.cars.page.2": "textures/corrupt.png",
            "tex.cars.page.3": "../escape.png"
        }
    })");

    rd::assets::PackOptions opts;
    opts.cli_packs = {p6a, p6b};
    AssetRegistry reg;
    reg.load(opts);
    require(reg.diagnostics().size() == 3, "expected 3 diagnostics for bad uv_rect/corrupt/traversal");

    const auto* c0 = reg.find_texture("tex.track.canada.page.0");
    require(c0 && c0->base_width == 256 && c0->base_height == 256 && c0->mipmaps &&
                c0->anisotropy == 8 && c0->patches.empty(),
            "whole-page texture override mismatch");
    const auto* mc0 = reg.find_texture("tex.menucar.page.0");
    require(mc0 && mc0->base_width == 512 && mc0->base_height == 512,
            "menucar whole-page override mismatch");
    const auto* cars0 = reg.find_texture("tex.cars.page.0");
    require(cars0 && cars0->base_width == 0 && cars0->patches.size() == 2 &&
                cars0->patches[0].x == 0 && cars0->patches[0].w == 128 &&
                cars0->patches[1].x == 128 && cars0->patches[1].w == 64,
            "layered uv_rect patches mismatch");
    require(!reg.find_texture("tex.cars.page.1") && !reg.find_texture("tex.cars.page.2") &&
                !reg.find_texture("tex.cars.page.3"),
            "invalid texture entries must be rejected");

    // Verify optional tfx_path whole-page 3Dfx variant validation.
    {
        const fs::path p6tfx = root / "p6_tfx";
        write_solid_png(p6tfx / "textures" / "base.png", 256, 256, 0x10, 0x20, 0x30, 0xFF);
        write_solid_png(p6tfx / "textures_tfx" / "ok.png", 512, 512, 0x40, 0x50, 0x60, 0xFF);
        write_file_text(p6tfx / "textures_tfx" / "bad.png", "not-a-png");
        write_file_text(p6tfx / "pack.json", R"({
            "schema_version": 1,
            "id": "p6_tfx",
            "textures": {
                "tex.general.smoke": {"path": "textures/base.png", "tfx_path": "textures_tfx/ok.png"},
                "tex.general.light": {"path": "textures/base.png", "tfx_path": "textures_tfx/bad.png"},
                "tex.general.boom": {"path": "textures/base.png", "tfx_path": "textures_tfx/missing.png"}
            }
        })");
        rd::assets::PackOptions topts;
        topts.cli_packs = {p6tfx};
        AssetRegistry treg;
        treg.load(topts);
        require(treg.diagnostics().size() == 2,
                "expected 2 diagnostics for bad/missing tfx_path");
        const auto* sm = treg.find_texture("tex.general.smoke");
        require(sm && sm->base_width == 256 && sm->tfx_width == 512 && sm->tfx_height == 512,
                "valid tfx_path fields mismatch");
        require(!treg.find_texture("tex.general.light") && !treg.find_texture("tex.general.boom"),
                "texture entries with invalid/missing tfx_path must be rejected");
    }

    // Verify fast 33-byte IHDR CRC rejection and 64-patch per-page limit.
    {
        const fs::path p6lim = root / "p6_limits";
        write_solid_png(p6lim / "textures" / "ok_patch.png", 16, 16, 0x10, 0x20, 0x30, 0xFF);
        write_solid_png(p6lim / "textures" / "bad_crc.png", 16, 16, 0x10, 0x20, 0x30, 0xFF);
        {
            std::ifstream in(p6lim / "textures" / "bad_crc.png", std::ios::binary);
            std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
            require(bytes.size() > 33u, "expected valid PNG size");
            bytes[32] ^= 0xFFu; // corrupt IHDR CRC32 LSB
            write_bytes(p6lim / "textures" / "bad_crc.png", bytes);
        }
        Json patches = Json::array();
        for (int i = 0; i < 65; ++i) {
            patches.push_back({{"path", "textures/ok_patch.png"}, {"uv_rect", {0, 0, 16, 16}}});
        }
        write(p6lim / "pack.json", Json{
                                       {"schema_version", 1},
                                       {"id", "p6_limits"},
                                       {"textures",
                                        {
                                            {"tex.cars.page.4", {{"patches", patches}}},
                                            {"tex.cars.page.5", "textures/bad_crc.png"},
                                        }},
                                   }
                                       .dump(2));
        PackOptions lopts;
        lopts.cli_packs = {p6lim};
        AssetRegistry lreg;
        lreg.load(lopts);
        require(!lreg.find_texture("tex.cars.page.4") && !lreg.find_texture("tex.cars.page.5") &&
                    lreg.diagnostics().size() == 2,
                "65-patch page and corrupt IHDR CRC must both be rejected");
    }

    rd::assets::RgbaImage decoded;
    std::string derr;
    require(rd::assets::decode_texture_image(c0->base_pack_root, c0->base_relative_path, decoded,
                                             &derr) &&
                decoded.width == 256 && decoded.height == 256 &&
                decoded.pixels[0] == 0xFF && decoded.pixels[1] == 0x10 &&
                decoded.pixels[2] == 0xF0 && decoded.pixels[3] == 0xFF,
            "decode_texture_image pixel mismatch: " + derr);

    // Export all 164 retail .TEX pages and verify round-trip load with zero diagnostics.
    if (fs::is_directory("build/port-assets/data")) {
        rd::headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
        const fs::path tex_out = root / "exported-textures";
        std::string err;
        std::size_t exported = 0;
        require(rd::assets::export_texture_assets(files, tex_out, err, &exported) &&
                    exported == 164,
                "export_texture_assets failed: " + err);
        require(!rd::assets::export_texture_assets(files, tex_out, err),
                "export_texture_assets must refuse existing directory");

        rd::assets::PackOptions eopts;
        eopts.cli_packs = {tex_out};
        AssetRegistry ereg;
        ereg.load(eopts);
        require(ereg.diagnostics().empty(),
                "exported texture pack produced diagnostics: " +
                    (ereg.diagnostics().empty() ? "" : ereg.diagnostics().front()));
        for (const auto& spec : rd::assets::texture_pages()) {
            const auto* ov = ereg.find_texture(spec.id);
            require(ov && ov->base_width == 256 && ov->base_height == 256,
                    "missing exported texture page " + std::string(spec.id));
        }
    }
}

void write_u32_le_at(std::vector<std::uint8_t>& buf, std::size_t off, std::uint32_t v) {
    buf[off + 0] = static_cast<std::uint8_t>(v & 0xFFu);
    buf[off + 1] = static_cast<std::uint8_t>((v >> 8) & 0xFFu);
    buf[off + 2] = static_cast<std::uint8_t>((v >> 16) & 0xFFu);
    buf[off + 3] = static_cast<std::uint8_t>((v >> 24) & 0xFFu);
}

void write_i32_le_at(std::vector<std::uint8_t>& buf, std::size_t off, std::int32_t v) {
    write_u32_le_at(buf, off, static_cast<std::uint32_t>(v));
}

void write_bin_file(const fs::path& p, std::span<const std::uint8_t> data) {
    fs::create_directories(p.parent_path());
    std::ofstream out(p, std::ios::binary);
    out.write(reinterpret_cast<const char*>(data.data()),
              static_cast<std::streamsize>(data.size()));
    require(out.good(), "failed to write " + p.string());
}

void test_phase7_custom_bundles(const fs::path& root) {
    if (!fs::is_directory("build/port-assets/data")) return;
    rd::headless::PosixCaseInsensitiveVfs files("build/port-assets/data");

    // 1. export_car_assets: export all 11 retail cars and round-trip through AssetRegistry.
    const fs::path cars_out = root / "exported-cars";
    std::string err;
    std::size_t exported_cars = 0;
    require(rd::assets::export_car_assets(files, cars_out, err, &exported_cars) &&
                exported_cars == 11,
            "export_car_assets failed: " + err);
    require(!rd::assets::export_car_assets(files, cars_out, err),
            "export_car_assets must refuse existing directory");

    PackOptions car_opts;
    car_opts.cli_packs = {cars_out};
    AssetRegistry car_reg;
    car_reg.load(car_opts);
    require(car_reg.diagnostics().empty(),
            "exported car pack produced diagnostics: " +
                (car_reg.diagnostics().empty() ? "" : car_reg.diagnostics().front()));
    require(car_reg.custom_cars().size() == 11, "expected 11 custom cars from exported pack");
    std::array<bool, 11> seen_slot{};
    for (const auto& c : car_reg.custom_cars()) {
        require(c.base_slot >= 0 && c.base_slot < 11, "invalid exported car base_slot");
        require(!c.plc_bytes.empty() && !c.msh_bytes.empty() && !c.menucar_msh_bytes.empty(),
                "exported car missing PLC/MSH/MENUCAR bytes");
        seen_slot[static_cast<std::size_t>(c.base_slot)] = true;
    }
    for (bool ok : seen_slot) require(ok, "missing car slot in exported pack");

    // 2. Wheel 520-DWORD vanilla buffer rejection.
    {
        const auto& c0 = car_reg.custom_cars().front();
        // Build a wheel submesh with 40 vertices + 40 polygons => 2 + 120 + 440 = 562 DWORDs > 520.
        std::vector<std::uint8_t> big_wheel(8u + 40u * 12u + 40u * 44u, 0u);
        write_i32_le_at(big_wheel, 0, 40);
        write_i32_le_at(big_wheel, 4, 40);
        std::vector<std::uint8_t> bad_plc = c0.plc_bytes;
        std::vector<std::uint8_t> bad_msh = c0.msh_bytes;
        const std::uint32_t new_off = static_cast<std::uint32_t>(bad_msh.size() / 4u);
        bad_msh.insert(bad_msh.end(), big_wheel.begin(), big_wheel.end());
        // Point part #1 (wheel, object index 1 at byte offset 4 + 20) to big_wheel.
        write_i32_le_at(bad_plc, 4u + 20u, static_cast<std::int32_t>(new_off));
        std::string werr;
        require(!rd::assets::validate_compiled_car(c0.base_slot, bad_plc, bad_msh, {}, {}, werr),
                "validate_compiled_car must reject wheel > 520 DWORDs");
    }

    // 3. Valid custom track pack from retail CANADA + hard rejection of invalid variants.
    std::vector<std::uint8_t> plc, msh, srf, tri, pos;
    require(files.read_file("LEVELS/CANADA/CANADA.PLC", plc) &&
                files.read_file("LEVELS/CANADA/CANADA.MSH", msh) &&
                files.read_file("LEVELS/CANADA/CANADA.SRF", srf) &&
                files.read_file("LEVELS/CANADA/CANADA.TRI", tri) &&
                files.read_file("LEVELS/CANADA/CANADA.POS", pos),
            "cannot read retail CANADA files");

    auto make_track_pack = [&](const std::string& name, std::span<const std::uint8_t> p,
                               std::span<const std::uint8_t> m, std::span<const std::uint8_t> s,
                               std::span<const std::uint8_t> t, std::span<const std::uint8_t> po,
                               bool write_srf = true, bool symlink_plc = false) -> fs::path {
        const fs::path pdir = root / name;
        const fs::path tdir = pdir / "tracks" / "canada_custom";
        fs::create_directories(tdir);
        if (symlink_plc) {
            const fs::path outside = root / (name + "_outside.plc");
            write_bin_file(outside, p);
            fs::create_symlink(outside, tdir / "track.plc");
        } else {
            write_bin_file(tdir / "track.plc", p);
        }
        write_bin_file(tdir / "track.msh", m);
        if (write_srf) write_bin_file(tdir / "track.srf", s);
        write_bin_file(tdir / "track.tri", t);
        write_bin_file(tdir / "track.pos", po);
        std::ofstream mf(pdir / "pack.json", std::ios::binary);
        mf << Json{
                  {"schema_version", 1},
                  {"id", name},
                  {"name", name},
                  {"tracks", Json::array({Json{
                                 {"id", "canada_custom"},
                                 {"name", "Canada Custom"},
                                 {"version", "1.0.0"},
                                 {"dir", "tracks/canada_custom"},
                                 {"base_theme", 0},
                                 {"mount_slot", 0},
                             }})},
              }
                  .dump(2);
        return pdir;
    };

    // Valid pack
    {
        const fs::path valid_dir = make_track_pack("p7_valid", plc, msh, srf, tri, pos);
        PackOptions opts;
        opts.cli_packs = {valid_dir};
        AssetRegistry reg;
        reg.load(opts);
        require(reg.diagnostics().empty(),
                "valid custom track pack produced diagnostics: " +
                    (reg.diagnostics().empty() ? "" : reg.diagnostics().front()));
        require(reg.custom_tracks().size() == 1, "expected 1 valid custom track");
        const auto* ct = reg.find_custom_track("p7_valid:canada_custom");
        require(ct && ct->base_theme == 0 && ct->mount_slot == 0 && ct->plc_object_count > 0,
                "custom track metadata mismatch");
    }

    // Missing .SRF
    {
        const fs::path bad_dir = make_track_pack("p7_nosrf", plc, msh, srf, tri, pos, false, false);
        PackOptions opts;
        opts.cli_packs = {bad_dir};
        AssetRegistry reg;
        reg.load(opts);
        require(reg.custom_tracks().empty() && !reg.diagnostics().empty(),
                "missing .SRF track pack must be rejected");
    }

    // Symlinked .PLC
    {
        const fs::path bad_dir = make_track_pack("p7_sym", plc, msh, srf, tri, pos, true, true);
        PackOptions opts;
        opts.cli_packs = {bad_dir};
        AssetRegistry reg;
        reg.load(opts);
        require(reg.custom_tracks().empty() && !reg.diagnostics().empty(),
                "symlinked track .PLC must be rejected");
    }

    // Out-of-range page_offset >= 16 * 65536
    {
        auto bad_msh = msh;
        rd::formats::PlcFile parsed_plc{};
        require(rd::formats::load_plc_file(plc, parsed_plc) && !parsed_plc.objects.empty(),
                "cannot parse CANADA.PLC");
        const std::size_t boff =
            static_cast<std::size_t>(parsed_plc.objects[0].submesh_offset) * 4u;
        rd::formats::MshSubmesh sub{};
        require(rd::formats::parse_msh_submesh(bad_msh,
                                               static_cast<rd::u32>(parsed_plc.objects[0].submesh_offset),
                                               sub) &&
                    !sub.polygons.empty(),
                "cannot parse first CANADA submesh");
        const std::size_t poly_page_off = boff + 8u + sub.vertices.size() * 12u + 40u;
        write_u32_le_at(bad_msh, poly_page_off, 16u * 65536u);
        std::string terr;
        require(!rd::assets::validate_compiled_track(0, plc, bad_msh, srf, tri, pos, terr),
                "out-of-range page_offset must be rejected");
    }

    // XZ position >= 25600
    {
        auto bad_plc = plc;
        write_i32_le_at(bad_plc, 4u + 8u, 25600);
        std::string terr;
        require(!rd::assets::validate_compiled_track(0, bad_plc, msh, srf, tri, pos, terr),
                "XZ >= 25600 must be rejected");
    }

    // Drivable road vertex Y > 1800 (Ignition world Y = pos_y - vertex.y)
    {
        auto bad_msh = msh;
        rd::formats::PlcFile parsed_plc{};
        require(rd::formats::load_plc_file(plc, parsed_plc), "cannot parse CANADA.PLC");
        bool patched = false;
        for (const auto& o : parsed_plc.objects) {
            if ((o.model_type & 0x0FFF) >= 100 || o.submesh_offset < 0) continue;
            rd::formats::MshSubmesh sub{};
            if (!rd::formats::parse_msh_submesh(bad_msh, static_cast<rd::u32>(o.submesh_offset),
                                                sub)) {
                continue;
            }
            for (const auto& p : sub.polygons) {
                if ((p.header >> 16) < 30u && p.vi0 < sub.vertices.size()) {
                    const std::size_t road_boff =
                        static_cast<std::size_t>(o.submesh_offset) * 4u;
                    write_i32_le_at(bad_msh, road_boff + 8u + p.vi0 * 12u + 4u, -2500);
                    patched = true;
                    break;
                }
            }
            if (patched) break;
        }
        require(patched, "expected drivable road polygon in CANADA.PLC");
        std::string terr;
        require(!rd::assets::validate_compiled_track(0, plc, bad_msh, srf, tri, pos, terr),
                "drivable road vertex Y > 1800 must be rejected");
    }

    // Unsupported obstacle tag 151
    {
        auto bad_plc = plc;
        write_i32_le_at(bad_plc, 4u + 4u, 151);
        std::string terr;
        require(!rd::assets::validate_compiled_track(0, bad_plc, msh, srf, tri, pos, terr),
                "unsupported obstacle tag 151 must be rejected");
    }

    // Orphan menucar.plc without menucar.msh must be rejected.
    {
        const auto& c0 = car_reg.custom_cars().front();
        std::string cerr;
        require(!rd::assets::validate_compiled_car(c0.base_slot, c0.plc_bytes, c0.msh_bytes,
                                                   c0.menucar_plc_bytes, {}, cerr),
                "orphan menucar.plc without menucar.msh must be rejected");
    }

    // Sidecar mount_slot fallback for tracks and cars when omitted in pack.json.
    {
        const fs::path sc_pack = root / "p7_sidecar_slot";
        const fs::path tdir = sc_pack / "tracks" / "sc_trk";
        const fs::path cdir = sc_pack / "cars" / "sc_car";
        fs::create_directories(tdir);
        fs::create_directories(cdir);
        write_bin_file(tdir / "track.plc", plc);
        write_bin_file(tdir / "track.msh", msh);
        write_bin_file(tdir / "track.srf", srf);
        write_bin_file(tdir / "track.tri", tri);
        write_bin_file(tdir / "track.pos", pos);
        write(tdir / "track.json", R"({"id":"sc_trk","base_theme":0,"mount_slot":0})");
        const auto& c0 = car_reg.custom_cars().front();
        write_bin_file(cdir / "car.plc", c0.plc_bytes);
        write_bin_file(cdir / "car.msh", c0.msh_bytes);
        write(cdir / "car.json",
              Json{{"id", "sc_car"}, {"base_slot", c0.base_slot}, {"mount_slot", c0.base_slot}}
                  .dump(2));
        write(sc_pack / "pack.json", R"({
            "schema_version": 1,
            "id": "p7_sc",
            "tracks": [{"id":"sc_trk","dir":"tracks/sc_trk","base_theme":0}],
            "cars": [{"id":"sc_car","dir":"cars/sc_car","base_slot":)" +
                                         std::to_string(c0.base_slot) + R"(}]
        })");
        PackOptions sc_opts;
        sc_opts.cli_packs = {sc_pack};
        AssetRegistry sc_reg;
        sc_reg.load(sc_opts);
        const auto* st = sc_reg.find_custom_track("p7_sc:sc_trk");
        const auto* sc = sc_reg.find_custom_car("p7_sc:sc_car");
        require(sc_reg.diagnostics().empty() && st && st->mount_slot == 0 && sc &&
                    sc->mount_slot == c0.base_slot,
                "sidecar mount_slot fallback failed for tracks/cars");
    }

    // 64 MiB replacement budget: overriding two ~24 MiB custom cars across two CLI packs with the
    // same pack ID (~48 MiB live, ~96 MiB cumulative) must succeed without overflowing the budget.
    {
        constexpr std::size_t kPadBytes = 12u * 1024u * 1024u;
        const auto& c0 = car_reg.custom_cars().front();
        std::vector<std::uint8_t> big_msh = c0.msh_bytes;
        big_msh.resize(kPadBytes, 0u);
        std::vector<std::uint8_t> big_menu_msh = c0.menucar_msh_bytes;
        big_menu_msh.resize(kPadBytes, 0u);
        auto make_big_car_pack = [&](const fs::path& dir) {
            for (const char* cid : {"big_a", "big_b"}) {
                const fs::path cd = dir / "cars" / cid;
                write_bin_file(cd / "car.plc", c0.plc_bytes);
                write_bin_file(cd / "car.msh", big_msh);
                write_bin_file(cd / "menucar.plc", c0.menucar_plc_bytes);
                write_bin_file(cd / "menucar.msh", big_menu_msh);
            }
            write(dir / "pack.json", Json{
                                         {"schema_version", 1},
                                         {"id", "budget_rep"},
                                         {"cars",
                                          Json::array({
                                              Json{{"id", "big_a"},
                                                   {"dir", "cars/big_a"},
                                                   {"base_slot", c0.base_slot}},
                                              Json{{"id", "big_b"},
                                                   {"dir", "cars/big_b"},
                                                   {"base_slot", c0.base_slot}},
                                          })},
                                     }
                                         .dump(2));
        };
        const fs::path bp1 = root / "budget_p1";
        const fs::path bp2 = root / "budget_p2";
        make_big_car_pack(bp1);
        make_big_car_pack(bp2);
        PackOptions bopts;
        bopts.cli_packs = {bp1, bp2};
        AssetRegistry breg;
        breg.load(bopts);
        require(breg.diagnostics().empty() && breg.custom_cars().size() == 2,
                "custom car replacement must credit previous bundle size toward 64 MiB budget: " +
                    (breg.diagnostics().empty() ? "" : breg.diagnostics().front()));
    }
}

void write_synthetic_tfx_dir(const std::filesystem::path& root) {
    for (std::size_t i = 0; i < rd::assets::kTfxGeneralCount; ++i) {
        std::vector<rd::u8> data(rd::assets::kTfxGeneralSheetBytes, static_cast<rd::u8>(0x20u + i));
        data[0] = static_cast<rd::u8>(0xA0u + i);
        data[65535] = static_cast<rd::u8>(0xB0u + i);
        const auto p = root / "general" / rd::assets::kTfxGeneralNames[i];
        std::filesystem::create_directories(p.parent_path());
        std::ofstream out(p, std::ios::binary);
        out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    }
    for (std::size_t t = 0; t < rd::assets::kTfxTrackCount; ++t) {
        const auto& spec = rd::assets::kTfxTrackSpecs[t];
        // Round up to a multiple of 4 tiles (16 KiB strip) so 256-wide sub-tile indexing covers all tiles.
        const std::size_t tiles = ((spec.min_tiles + 3u) / 4u) * 4u;
        std::vector<rd::u8> data(tiles * rd::assets::kTfxTileBytes, 0u);
        for (std::size_t tile = 0; tile < tiles; ++tile) {
            const std::size_t off = (((tile & 0xFFFCu) << 6) + (tile & 3u)) << 6;
            const rd::u8 val = static_cast<rd::u8>((t + 1u) * 20u + tile);
            for (std::size_t row = 0; row < 64u; ++row) {
                std::memset(data.data() + off + row * 256u, val, 64u);
            }
        }
        const auto p = root / "levels" / spec.dir_name / spec.file_name;
        std::filesystem::create_directories(p.parent_path());
        std::ofstream out(p, std::ios::binary);
        out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    }
}

void test_tfx_patch(const std::filesystem::path& tmp) {
    // 1. Sub-tile copy exact placement & bounds rejection
    {
        std::vector<rd::u8> dst(16u * 65536u, 0x11u);
        std::vector<rd::u8> src(16384u, 0x00u);
        const std::size_t src_off = (((3u & 0xFFFCu) << 6) + (3u & 3u)) << 6;
        for (std::size_t row = 0; row < 64u; ++row) {
            for (std::size_t col = 0; col < 64u; ++col) {
                src[src_off + row * 256u + col] = static_cast<rd::u8>((row + col) & 0xFFu);
            }
        }
        require(rd::assets::copy_tfx_subtile_64x64(dst, 0x58, src, 3), "subtile copy 0x58 failed");
        const std::size_t dst_off = (((0x58u & 0xFFFCu) << 6) + (0x58u & 3u)) << 6;
        for (std::size_t row = 0; row < 64u; ++row) {
            for (std::size_t col = 0; col < 64u; ++col) {
                require(dst[dst_off + row * 256u + col] == static_cast<rd::u8>((row + col) & 0xFFu),
                        "subtile byte mismatch");
            }
        }
        // Adjacent tile 0x59 untouched
        const std::size_t adj_off = (((0x59u & 0xFFFCu) << 6) + (0x59u & 3u)) << 6;
        require(dst[adj_off] == 0x11u, "adjacent tile corrupted");
        require(!rd::assets::copy_tfx_subtile_64x64(dst, -1, src, 0), "negative dst accepted");
        require(!rd::assets::copy_tfx_subtile_64x64(dst, 0x55, src, 4), "oob src accepted");
        require(!rd::assets::copy_tfx_subtile_64x64(dst, 0x100, src, 0), "oob dst accepted");
    }

    // 2. Validation, symlink rejection, discovery precedence, and bundle loading
    const auto tfx_dir = tmp / "tfx_valid";
    write_synthetic_tfx_dir(tfx_dir);
    const auto rep = rd::assets::validate_tfx_patch(tfx_dir);
    require(rep.valid && rep.general_found == 6 && rep.tracks_found == 7,
            "synthetic TFX patch should validate");

    // Truncated general file fails validation
    const auto tfx_bad = tmp / "tfx_bad";
    write_synthetic_tfx_dir(tfx_bad);
    {
        std::ofstream out(tfx_bad / "general/DIVSPR.TFX", std::ios::binary | std::ios::trunc);
        std::vector<rd::u8> short_buf(32768u, 1u);
        out.write(reinterpret_cast<const char*>(short_buf.data()),
                  static_cast<std::streamsize>(short_buf.size()));
    }
    require(!rd::assets::validate_tfx_patch(tfx_bad).valid, "truncated general TFX must fail");

    // Unaligned track file fails validation
    const auto tfx_unaligned = tmp / "tfx_unaligned";
    write_synthetic_tfx_dir(tfx_unaligned);
    {
        std::ofstream out(tfx_unaligned / "levels/JAPAN/JAPAN.TFX",
                          std::ios::binary | std::ios::trunc);
        std::vector<rd::u8> odd_buf(12288u + 123u, 1u);
        out.write(reinterpret_cast<const char*>(odd_buf.data()),
                  static_cast<std::streamsize>(odd_buf.size()));
    }
    require(!rd::assets::validate_tfx_patch(tfx_unaligned).valid,
            "unaligned track TFX must fail");

    // Symlink file fails validation
    const auto tfx_sym = tmp / "tfx_sym";
    write_synthetic_tfx_dir(tfx_sym);
    std::filesystem::remove(tfx_sym / "general/BOOM.TFX");
    std::filesystem::create_symlink(tfx_dir / "general/BOOM.TFX", tfx_sym / "general/BOOM.TFX");
    require(!rd::assets::validate_tfx_patch(tfx_sym).valid, "symlinked TFX must fail");

    // Discovery precedence: explicit fails closed, saved beats assets/3dfx
    const auto assets_fake = tmp / "assets_fake";
    write_synthetic_tfx_dir(assets_fake / "3dfx");
    require(rd::assets::discover_tfx_root(tfx_bad, assets_fake, tfx_dir, false).empty(),
            "invalid explicit --3dfx-dir must fail closed");
    require(rd::assets::discover_tfx_root({}, assets_fake, tfx_dir, false) == tfx_dir,
            "saved_tfx_dir should win over assets/3dfx");
    require(rd::assets::discover_tfx_root({}, assets_fake, {}, false) == (assets_fake / "3dfx"),
            "assets/3dfx should be discovered");

    rd::assets::TfxPatchBundle bundle;
    std::string err;
    require(bundle.load_from_dir(tfx_dir, &err) && bundle.loaded && bundle.generation == 1,
            "bundle load failed: " + err);

    // 3. Race composition across all 7 tracks (non-destructive on base)
    for (rd::i32 track_id = 0; track_id < 7; ++track_id) {
        rd::gfx::LisaTextures base;
        std::vector<rd::u8> track_sheet(16u * 65536u, 0x05u);
        std::vector<rd::u8> cars_sheet(65536u, 0x33u);
        std::vector<rd::u8> names_sheet(65536u, 0x77u);
        require(base.generate_mipmaps(0, track_sheet, 0), "base sheet 0");
        require(base.generate_mipmaps(1, cars_sheet, 0), "base sheet 1");
        for (rd::u32 s = 2; s < 8; ++s) {
            std::vector<rd::u8> g(65536u, static_cast<rd::u8>(s));
            require(base.generate_mipmaps(s, g, 0), "base general sheet");
        }
        require(base.generate_mipmaps(8, names_sheet, 0), "base sheet 8");

        rd::gfx::LisaTextures composed;
        require(rd::assets::compose_race_tfx_textures(base, track_id, bundle, composed),
                "compose_race_tfx_textures failed for track " + std::to_string(track_id));

        // Base must be 100% untouched
        const auto base0 = base.sheets[0].mip_level(0);
        require(std::all_of(base0.begin(), base0.end(), [](rd::u8 b) { return b == 0x05u; }),
                "base track sheet was mutated!");
        require(base.sheets[2].mip_level(0)[0] == 2u, "base general sheet was mutated!");

        // Composed sheet 1 (CARS) and sheet 8 (names) preserved; sheets 2..7 replaced
        require(composed.sheets[1].mip_level(0)[0] == 0x33u, "CARS sheet altered");
        require(composed.sheets[8].mip_level(0)[0] == 0x77u, "names sheet altered");
        for (std::size_t i = 0; i < rd::assets::kTfxGeneralCount; ++i) {
            require(composed.sheets[2u + i].mip_level(0)[0] == static_cast<rd::u8>(0xA0u + i),
                    "general TFX sheet not applied");
        }

        // Verify at least one track-specific patched tile and one unmapped tile
        constexpr rd::i32 kSampleDst[7] = {0x55, 0xAC, 0x00, 0xA6, 0x1D, 0x4B, 0x20};
        const std::size_t dst_off =
            (((static_cast<std::size_t>(kSampleDst[track_id]) & 0xFFFCu) << 6) +
             (static_cast<std::size_t>(kSampleDst[track_id]) & 3u)) << 6;
        const rd::u8 expected_val = static_cast<rd::u8>((track_id + 1) * 20);
        require(composed.sheets[0].mip_level(0)[dst_off] == expected_val,
                "patched track tile mismatch on track " + std::to_string(track_id));
        const std::size_t unmapped_off = (((0xFEu & 0xFFFCu) << 6) + (0xFEu & 3u)) << 6;
        require(composed.sheets[0].mip_level(0)[unmapped_off] == 0x05u,
                "unmapped track tile corrupted");
    }

    // 4. Menu TEST.PFM 29-sheet composition (non-destructive on base)
    {
        rd::gfx::LisaTextures base;
        for (rd::u32 s = 0; s < 29u; ++s) {
            std::vector<rd::u8> page(65536u, static_cast<rd::u8>(0x40u + s));
            require(base.generate_mipmaps(s, page, 0), "menu base sheet");
        }
        rd::gfx::LisaTextures composed;
        require(rd::assets::compose_menu_tfx_textures(base, bundle, composed),
                "compose_menu_tfx_textures failed");
        // Base untouched
        const auto base5 = base.sheets[5].mip_level(0);
        require(std::all_of(base5.begin(), base5.end(), [](rd::u8 b) { return b == 0x45u; }),
                "menu base sheet 5 mutated");
        // Page 5 local tiles 5..8 patched with CANADA.TFX tiles 0..3
        for (int idx = 0; idx < 4; ++idx) {
            const std::size_t tile = static_cast<std::size_t>(5 + idx);
            const std::size_t off = (((tile & 0xFFFCu) << 6) + (tile & 3u)) << 6;
            require(composed.sheets[5].mip_level(0)[off] == static_cast<rd::u8>(20 + idx),
                    "menu page 5 patched tile mismatch");
        }
        // Page 5 local tile 0 untouched, CARS sheet 16 untouched, general 23..28 replaced
        require(composed.sheets[5].mip_level(0)[0] == 0x45u, "menu page 5 tile 0 altered");
        require(composed.sheets[16].mip_level(0)[0] == static_cast<rd::u8>(0x40u + 16u),
                "menu CARS sheet altered");
        for (std::size_t i = 0; i < rd::assets::kTfxGeneralCount; ++i) {
            require(composed.sheets[23u + i].mip_level(0)[0] == static_cast<rd::u8>(0xA0u + i),
                    "menu general TFX sheet not applied");
        }
    }

    // 5. Live retail ../3DFX check if present in workspace
    std::error_code ec;
    if (std::filesystem::is_directory("../3DFX", ec)) {
        const auto live_rep = rd::assets::validate_tfx_patch("../3DFX");
        require(live_rep.valid && live_rep.general_found == 6 && live_rep.tracks_found == 7,
                "live ../3DFX validation failed");
        rd::assets::TfxPatchBundle live_bundle;
        require(live_bundle.load_from_dir("../3DFX", &err) && live_bundle.loaded,
                "live ../3DFX bundle load failed: " + err);
    }
}
} // namespace

int main() {
    try {
        TestDirectory tmp;
        test_order(tmp.root);
        test_validation(tmp.root);
        test_partial_pack(tmp.root);
        test_decoded_size(tmp.root);
        test_export(tmp.root);
        test_menu_fonts(tmp.root);
        test_discover_packs(tmp.root);
        test_phase5_media(tmp.root);
        test_export_media_assets(tmp.root);
        test_phase6_textures(tmp.root);
        test_phase7_custom_bundles(tmp.root);
        test_tfx_patch(tmp.root);
        std::cout << "Asset pack order, discovery, validation, image/font/tex/audio/video/custom/3dfx budget, fallback and exporters passed\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}
