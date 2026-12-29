#include "headless_backend.hpp"
#include <rd/assets/asset_exporter.hpp>
#include <rd/assets/asset_registry.hpp>
#include <rd/core/formats/images.hpp>
#include <rd/core/formats/palette_lut.hpp>

#include <nlohmann/json.hpp>
#include <png.h>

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
        std::cout << "Asset pack order, discovery, validation, image/font budget, fallback and menu export passed\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}
