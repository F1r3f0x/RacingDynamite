#ifndef RD_ASSETS_CUSTOM_CONTENT_HPP
#define RD_ASSETS_CUSTOM_CONTENT_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace rd::assets {

struct CustomTrackBundle {
    std::string pack_id;
    std::string id;
    std::string name;
    std::string version;
    int base_theme = -1; // 0..6
    std::optional<int> mount_slot;
    std::vector<std::uint8_t> plc_bytes;
    std::vector<std::uint8_t> msh_bytes;
    std::vector<std::uint8_t> srf_bytes;
    std::vector<std::uint8_t> tri_bytes;
    std::vector<std::uint8_t> pos_bytes;
    std::size_t plc_object_count = 0;
    std::size_t polygon_count = 0;
    std::size_t road_step_count = 0;
    std::string selector() const { return pack_id + ":" + id; }
};

struct CustomCarBundle {
    std::string pack_id;
    std::string id;
    std::string name;
    std::string version;
    int base_slot = -1; // 0..10
    std::optional<int> mount_slot;
    std::vector<std::uint8_t> plc_bytes;
    std::vector<std::uint8_t> msh_bytes;
    std::vector<std::uint8_t> menucar_plc_bytes;
    std::vector<std::uint8_t> menucar_msh_bytes;
    std::size_t body_polygons = 0;
    std::size_t wheel_polygons = 0;
    std::string selector() const { return pack_id + ":" + id; }
};

// Retail .TEX page count for track theme 0..6 (CANADA..JAPAN).
int retail_track_tex_page_count(int base_theme) noexcept;

// Validate a complete compiled track bundle (.PLC/.MSH/.SRF/.TRI/.POS) against
// Ignition's engine constraints on a local copy without mutating caller buffers.
bool validate_compiled_track(int base_theme, std::span<const std::uint8_t> plc_bytes,
                             std::span<const std::uint8_t> msh_bytes,
                             std::span<const std::uint8_t> srf_bytes,
                             std::span<const std::uint8_t> tri_bytes,
                             std::span<const std::uint8_t> pos_bytes, std::string& error,
                             CustomTrackBundle* stats_out = nullptr);

// Validate a standalone 5-part race car (.PLC/.MSH) and optional 1-part menu car
// (.PLC/.MSH) against vehicles.cpp and menu/models.cpp limits.
bool validate_compiled_car(int base_slot, std::span<const std::uint8_t> plc_bytes,
                           std::span<const std::uint8_t> msh_bytes,
                           std::span<const std::uint8_t> menucar_plc_bytes,
                           std::span<const std::uint8_t> menucar_msh_bytes, std::string& error,
                           CustomCarBundle* stats_out = nullptr);

} // namespace rd::assets

#endif // RD_ASSETS_CUSTOM_CONTENT_HPP
