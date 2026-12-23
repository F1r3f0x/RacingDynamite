#ifndef RD_CORE_FORMATS_MENU_3D_FORMATS_HPP
#define RD_CORE_FORMATS_MENU_3D_FORMATS_HPP

#include <array>
#include <rd/core/types.hpp>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rd::gfx { class ImageResources; }
namespace rd::hal { class IFileSystem; }

namespace rd::formats {

struct PsqSequence {
    i32 start_frame = 0;
    i32 frame_count = 0;
    i32 flags = 0;
};

bool load_psq_file(std::span<const u8> data, std::vector<PsqSequence>& out);

struct PfmChunkSummary {
    u32 li01_count = 0;
    u32 li00_count = 0;
    u32 li02_records = 0;
    u32 li03_records = 0;
    u32 lixx_count = 0;
};

bool scan_pfm_file(std::span<const u8> data, PfmChunkSummary& out);

struct ImportedVertex {
    f32 x = 0.0f, y = 0.0f, z = 0.0f;
    f32 u = 0.0f, v = 0.0f;
};

struct ImportedFace {
    u32 i0 = 0, i1 = 0, i2 = 0;
    f32 u0 = 0.0f, v0 = 0.0f;
    f32 u1 = 0.0f, v1 = 0.0f;
    f32 u2 = 0.0f, v2 = 0.0f;
    std::string material;
    i32 material_id = 0;
};

struct ImportedMesh {
    std::string name;
    std::vector<ImportedVertex> vertices;
    std::vector<ImportedFace> faces;
    std::vector<std::string> texture_files;
    i32 primitive_id = 0, instance_id = 0;
};

std::size_t text_mesh_next_line(std::string_view text, std::size_t pos) noexcept;
bool parse_text_mesh(std::string_view text, f32 coord_scale, ImportedMesh& out);
struct MeshPlacement {
    std::array<double, 3> position{};
    std::array<u32, 3> rotation{};
};
struct LegacyMeshImport {
    gfx::ImageResources& resources;
    hal::IFileSystem& files;
    const char* prefix;
    const MeshPlacement* placement = nullptr;
};
// Omit context for geometry-only inspection. IDs belong to the supplied registry.
bool parse_legacy_binary_mesh_f3(std::span<const u8> data, std::vector<ImportedMesh>& out,
                                 LegacyMeshImport* context = nullptr);
bool parse_3ds_mesh_f4(std::span<const u8> data, std::vector<ImportedMesh>& out);

} // namespace rd::formats

#endif // RD_CORE_FORMATS_MENU_3D_FORMATS_HPP
