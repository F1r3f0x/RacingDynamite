#include <rd/assets/asset_registry.hpp>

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

void image(const fs::path& file, std::uint8_t red, unsigned width = 2) {
    png_image png{};
    png.version = PNG_IMAGE_VERSION;
    png.width = width;
    png.height = 1;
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
} // namespace

int main() {
    try {
        TestDirectory tmp;
        test_order(tmp.root);
        test_validation(tmp.root);
        std::cout << "Asset pack order, PNG decoding, validation and fallback passed\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}
