#ifndef RD_ENHANCED_SAVE_HPP
#define RD_ENHANCED_SAVE_HPP

#include <rd/enhanced/enhanced_config.hpp>

#include <filesystem>
#include <nlohmann/json.hpp>
#include <string>

namespace rd::enhanced {

class EnhancedSave {
  public:
    EnhancedSave();

    bool load(const std::filesystem::path& path, std::string* error = nullptr);
    bool save(const std::filesystem::path& path, std::string* error = nullptr) const;

    int schema_version() const noexcept;

    nlohmann::json& root() noexcept { return root_; }
    const nlohmann::json& root() const noexcept { return root_; }

    nlohmann::json& unlocks() { return root_["unlocks"]; }
    const nlohmann::json& unlocks() const { return root_.at("unlocks"); }

    nlohmann::json& track_records() { return root_["track_records"]; }
    const nlohmann::json& track_records() const { return root_.at("track_records"); }

    nlohmann::json& championships() { return root_["championships"]; }
    const nlohmann::json& championships() const { return root_.at("championships"); }

    nlohmann::json& custom_content() { return root_["custom_content"]; }
    const nlohmann::json& custom_content() const { return root_.at("custom_content"); }

  private:
    nlohmann::json root_;
    void ensure_defaults();
};

class EnhancedProfileExtension {
  public:
    explicit EnhancedProfileExtension(std::filesystem::path profile_root);

    const std::filesystem::path& root() const noexcept { return root_; }
    std::filesystem::path config_path() const { return root_ / "enhanced.json"; }
    std::filesystem::path save_path() const { return root_ / "enhanced_save.json"; }
    std::filesystem::path ghosts_dir() const { return root_ / "enhanced_ghosts"; }

    bool load(std::string* error = nullptr);
    bool save_config(std::string* error = nullptr) const;
    bool save_progress(std::string* error = nullptr) const;
    bool ensure_ghosts_dir(std::string* error = nullptr) const;

    EnhancedConfig& config() noexcept { return config_; }
    const EnhancedConfig& config() const noexcept { return config_; }

    EnhancedSave& save_data() noexcept { return save_; }
    const EnhancedSave& save_data() const noexcept { return save_; }

  private:
    std::filesystem::path root_;
    EnhancedConfig config_{};
    EnhancedSave save_{};
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_SAVE_HPP
