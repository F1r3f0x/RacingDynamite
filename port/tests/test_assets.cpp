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
    overrides["ui.lobby_car.*"] = {{"path", "ui/logo.png"}};
    overrides["ui.flag.12"] = {{"path", "ui/logo.png"}};
    write(lower / "pack.json", base.dump());
    write(higher / "pack.json", partial.dump());

    PackOptions options;
    options.cli_packs = {lower, higher};
    AssetRegistry registry;
    registry.load(options);
    require(registry.diagnostics().size() == 2, "only invalid registered IDs should produce warnings");
    require(!registry.find("ui.flag.12") && !registry.find("ui.lobby_car.*"), "unexpected extra ID");
    for (const auto& spec : rd::assets::menu_images()) {
        const auto* found = registry.find(spec.id);
        const bool replaced = spec.id == "ui.logo" || spec.id == "ui.car_banner.10" ||
                              spec.id == "ui.credit_logo.1";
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
    // so the round trip also checks that MENU.COL supplies the output colors.
    std::vector<rd::u8> col(rd::formats::kColFileSize);
    rd::BinaryWriter palette(col);
    palette.write_u32_le(col.size());
    palette.write_u32_le(rd::formats::kColSignature);
    for (int i = 0; i < 256; ++i) {
        palette.write_u8(i);
        palette.write_u8(255 - i);
        palette.write_u8(42);
    }
    require(files.write_user_file("BALTAZAR/DATA/MENU.COL", col), "cannot create test palette");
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
    sheet("N_SYSGFX.PIC", 256, 411);
    require(!rd::assets::export_menu_assets(files, dest, error) && !fs::exists(dest) &&
                error.find("N_SYSGFX.PIC") != std::string::npos,
            "bad final sheet must not leave a partial pack");
    sheet("N_SYSGFX.PIC", 256, 412);
    require(rd::assets::export_menu_assets(files, dest, error), error);
    require(error.empty(), "successful exporter left an error");
    require(!rd::assets::export_menu_assets(files, dest, error), "refuse existing destination");

    PackOptions options;
    options.cli_packs = {dest};
    AssetRegistry registry;
    registry.load(options);
    require(rd::assets::menu_images().size() == 46 && registry.diagnostics().empty(),
            "exported pack or menu catalog is incomplete");
    auto check = [&](const std::string& id, int w, int h, int left, int top) {
        const auto* img = registry.find(id);
        require(img && img->width == w && img->height == h, "wrong size for " + id);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const auto index = (x + left + 13 * (y + top)) & 255;
                const auto* p = img->pixels.data() + 4 * (x + y * w);
                if (p[0] != index || p[1] != 255 - index || p[2] != 42 || p[3] != (index ? 255 : 0))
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
        std::cout << "Asset pack order, validation, image budget, fallback and menu export passed\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}
