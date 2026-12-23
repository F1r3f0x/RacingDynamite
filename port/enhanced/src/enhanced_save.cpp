#include <rd/enhanced/enhanced_save.hpp>

#include <rd/enhanced/atomic_io.hpp>

#include <fstream>

namespace rd::enhanced {

EnhancedSave::EnhancedSave() {
    ensure_defaults();
}

void EnhancedSave::ensure_defaults() {
    if (!root_.is_object()) {
        root_ = nlohmann::json::object();
    }
    if (!root_.contains("schema_version") || !root_["schema_version"].is_number_integer()) {
        root_["schema_version"] = 1;
    }
    for (const char* key : {"unlocks", "track_records", "championships", "custom_content"}) {
        if (!root_.contains(key) || !root_[key].is_object()) {
            root_[key] = nlohmann::json::object();
        }
    }
}

int EnhancedSave::schema_version() const noexcept {
    if (root_.is_object() && root_.contains("schema_version") &&
        root_["schema_version"].is_number_integer()) {
        return root_["schema_version"].get<int>();
    }
    return 1;
}

bool EnhancedSave::load(const std::filesystem::path& path, std::string* error) {
    root_ = nlohmann::json::object();
    ensure_defaults();
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        return true;
    }
    std::ifstream input(path);
    if (!input) {
        if (error) *error = "Cannot open enhanced save: " + path.string();
        return false;
    }
    try {
        auto parsed = nlohmann::json::parse(input);
        if (!parsed.is_object()) {
            if (error) *error = "Enhanced save must be a JSON object: " + path.string();
            return false;
        }
        root_ = std::move(parsed);
        ensure_defaults();
        return true;
    } catch (const nlohmann::json::exception& e) {
        if (error) *error = std::string("Invalid enhanced save JSON: ") + e.what();
        return false;
    }
}

bool EnhancedSave::save(const std::filesystem::path& path, std::string* error) const {
    try {
        atomic_write_text(path, root_.dump(2) + "\n");
        return true;
    } catch (const std::exception& e) {
        if (error) *error = e.what();
        return false;
    }
}

EnhancedProfileExtension::EnhancedProfileExtension(std::filesystem::path profile_root)
    : root_(std::move(profile_root)) {}

bool EnhancedProfileExtension::load(std::string* error) {
    if (root_.empty()) return true;
    if (!load_enhanced_config(config_path(), config_, error)) return false;
    if (!save_.load(save_path(), error)) return false;
    return true;
}

bool EnhancedProfileExtension::save_config(std::string* error) const {
    if (root_.empty()) return true;
    return save_enhanced_config(config_path(), config_, error);
}

bool EnhancedProfileExtension::save_progress(std::string* error) const {
    if (root_.empty()) return true;
    return save_.save(save_path(), error);
}

bool EnhancedProfileExtension::ensure_ghosts_dir(std::string* error) const {
    if (root_.empty()) return true;
    std::error_code ec;
    std::filesystem::create_directories(ghosts_dir(), ec);
    if (ec) {
        if (error) *error = "Cannot create enhanced ghosts directory: " + ec.message();
        return false;
    }
    return true;
}

} // namespace rd::enhanced
