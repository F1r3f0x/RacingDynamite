#include <rd/core/formats/menu_3d_formats.hpp>

#include <cstdio>
#include <cstring>
#include <memory>
#include <rd/core/gfx/image_resources.hpp>
#include <rd/core/foundation/chunk_reader.hpp>
#include <sstream>

namespace rd::formats {

bool load_psq_file(std::span<const u8> data, std::vector<PsqSequence>& out) {
    out.clear();
    if (data.empty() || (data.size() % 12u) != 0u) return false;
    const std::size_t count = data.size() / 12u;
    BinaryReader br(data);
    out.resize(count);
    for (auto& s : out) {
        if (!br.read_i32_le(s.start_frame) || !br.read_i32_le(s.frame_count) ||
            !br.read_i32_le(s.flags)) {
            return false;
        }
    }
    return true;
}

bool scan_pfm_file(std::span<const u8> data, PfmChunkSummary& out) {
    out = PfmChunkSummary{};
    std::size_t pos = 0;
    while (pos + 8u <= data.size()) {
        const u8* tag = data.data() + pos;
        const u32 payload_bytes = detail::read_le_raw<u32>(data.data() + pos + 4u);
        pos += 8u;
        if (payload_bytes > data.size() - pos) {
            return false;
        }
        if (std::memcmp(tag, "li01", 4) == 0) {
            ++out.li01_count;
        } else if (std::memcmp(tag, "li00", 4) == 0) {
            ++out.li00_count;
        } else if (std::memcmp(tag, "li02", 4) == 0) {
            out.li02_records += payload_bytes / 16u;
        } else if (std::memcmp(tag, "li03", 4) == 0) {
            out.li03_records += payload_bytes / 16u;
        } else if (std::memcmp(tag, "lixx", 4) == 0) {
            ++out.lixx_count;
            return true;
        }
        pos += payload_bytes;
    }
    return out.lixx_count > 0;
}

std::size_t text_mesh_next_line(std::string_view text, std::size_t pos) noexcept {
    const std::size_t nl = text.find_first_of("\r\n", pos);
    if (nl == std::string_view::npos) return std::string_view::npos;
    std::size_t cur = nl;
    while (cur < text.size() && (text[cur] == '\r' || text[cur] == '\n')) ++cur;
    return cur < text.size() ? cur : std::string_view::npos;
}

bool parse_text_mesh(std::string_view text, f32 coord_scale, ImportedMesh& out) {
    out = ImportedMesh{};
    std::size_t pos = text_mesh_next_line(text, 0);
    if (pos == std::string_view::npos) return false;

    i32 vcount = 0;
    {
        std::istringstream hdr(std::string(text.substr(pos)));
        if (!(hdr >> vcount) || vcount < 0 || vcount >= 100000) return false;
    }
    pos = text_mesh_next_line(text, pos);
    out.vertices.resize(static_cast<std::size_t>(vcount));
    float coords[3] = {0.0f, 0.0f, 0.0f};
    for (i32 i = 0; i < vcount; ++i) {
        if (pos == std::string_view::npos) return false;
        const std::size_t nl = text.find_first_of("\r\n", pos);
        const std::string line_str(text.substr(pos, nl == std::string_view::npos ? std::string_view::npos : nl - pos));
        // Preserve partial-line coordinate reuse from Gfx_TextMeshLoad.
        std::sscanf(line_str.c_str(), "%f %f %f", &coords[0], &coords[1], &coords[2]);
        auto& v = out.vertices[static_cast<std::size_t>(i)];
        v.x = coords[0] * coord_scale;
        v.y = coords[1] * coord_scale;
        v.z = coords[2] * coord_scale;
        pos = text_mesh_next_line(text, pos);
    }
    while (pos != std::string_view::npos) {
        const std::size_t nl = text.find_first_of("\r\n", pos);
        const std::string line_str(text.substr(pos, nl == std::string_view::npos ? std::string_view::npos : nl - pos));
        int ignored = 0;
        unsigned int i0 = 0, i1 = 0, i2 = 0;
        if (std::sscanf(line_str.c_str(), "%d %u %u %u", &ignored, &i0, &i1, &i2) == 4) {
            out.faces.push_back(ImportedFace{static_cast<u32>(i0), static_cast<u32>(i1), static_cast<u32>(i2), 0, 0, 0, 0, 0, 0, {}});
        }
        pos = text_mesh_next_line(text, pos);
    }
    return true;
}

bool parse_legacy_binary_mesh_f3(std::span<const u8> data, std::vector<ImportedMesh>& out,
                                 LegacyMeshImport* context) {
    out.clear();
    BinaryReader br(data);
    i32 instances;
    if (!br.read_i32_le(instances) || instances < 0) return false;
    for (i32 n = 0; n < instances; ++n) {
        i32 vertices, faces;
        if (!br.read_i32_le(vertices) || !br.read_i32_le(faces)) return false;
        if (vertices >= 50000) break; // Windows keeps earlier instances.
        if (vertices < 0 || faces < 0 || std::size_t(vertices) > br.remaining() / 20 ||
            std::size_t(faces) > (br.remaining() - std::size_t(vertices) * 20) / 13) return false;

        RdPrimitive primitive{};
        if (!rd_mesh_template(&primitive, vertices, faces)) return false;
        std::unique_ptr<RdPrimitive, decltype(&rd_primitive_free_owned)> owner(&primitive, rd_primitive_free_owned);
        auto* params = static_cast<RdMeshParameters*>(primitive.parameters);
        auto* points = static_cast<const float*>(params->storage4);
        auto* corners = static_cast<const float*>(params->storage20);
        auto* triangles = static_cast<const u32*>(params->storage16);
        std::vector<i32> uv(std::size_t(vertices) * 2);
        ImportedMesh mesh{};
        mesh.vertices.reserve(vertices);
        for (i32 i = 0; i < vertices; ++i) {
            i32 xyz[3];
            float texture[2];
            if (!br.read_i32_le(xyz[0]) || !br.read_i32_le(xyz[1]) || !br.read_i32_le(xyz[2]) ||
                !br.read_f32_le(texture[0]) || !br.read_f32_le(texture[1]) ||
                !rd_mesh_vertex(params, i, xyz, texture, uv.data())) return false;
            mesh.vertices.push_back({points[3*i], points[3*i+1], points[3*i+2],
                                     uv[2*i] / 65536.f, uv[2*i+1] / 65536.f});
        }
        mesh.faces.reserve(faces);
        for (i32 i = 0; i < faces; ++i) {
            u32 indices[3];
            for (auto& index : indices)
                if (!br.read_u32_le(index) || index >= u32(vertices)) return false;
            rd_mesh_face(params, i, indices, uv.data());
            const auto* f = triangles + 4*i;
            const auto* t = corners + 6*i;
            ImportedFace face{f[1], f[2], f[3], t[0], t[1], t[2], t[3], t[4], t[5], {}};
            for (;;) {
                u8 ch;
                if (!br.read_u8(ch)) return false;
                if (!ch) break;
                face.material.push_back(char(ch));
            }
            if (context) {
                auto& resources = context->resources;
                face.material_id = resources.find(face.material);
                if (!face.material_id)
                    face.material_id = resources.load(context->files, context->prefix, face.material.c_str(),
                                                      gfx::ImageResources::Format::legacy);
                if (!face.material_id) return false;
                static_cast<u32*>(params->storage28)[i] = face.material_id;
            }
            mesh.faces.push_back(std::move(face));
        }
        if (context) {
            mesh.primitive_id = context->resources.publish_mesh(primitive);
            if (!mesh.primitive_id) return false;
        }
        out.push_back(std::move(mesh));
    }
    if (context && context->placement) {
        auto& resources = context->resources;
        const auto& placement = *context->placement;
        if (!resources.place_meshes(resources.mesh_ids().last(out.size()), placement.position.data(),
                                    placement.rotation.data())) return false;
        const auto ids = resources.instance_ids().last(out.size());
        for (std::size_t i = 0; i < out.size(); ++i) out[i].instance_id = i32(ids[i]);
    }
    return true;
}

namespace {

void rewrite_ext_tga(std::string& filename) {
    const std::size_t dot = filename.rfind('.');
    if (dot != std::string::npos && dot + 1 < filename.size()) {
        filename.replace(dot + 1, std::string::npos, "TGA");
    }
}

void walk_3ds(ChunkStream& cs, std::vector<ImportedMesh>& meshes, std::vector<std::string>& textures) {
    if (cs.depth() >= 64u) return;
    while (cs.has_remaining()) {
        u16 id = 0;
        if (!cs.enter(id)) break;
        if (id == 0x4D4Du || id == 0x3D3Du || id == 0x4100u || id == 0xAFFFu) {
            walk_3ds(cs, meshes, textures);
        } else if (id == 0x4000u) {
            ImportedMesh m{};
            if (cs.read_cstring(m.name)) {
                meshes.push_back(std::move(m));
                walk_3ds(cs, meshes, textures);
            }
        } else if (id == 0x4110u && !meshes.empty()) {
            u16 count = 0;
            if (cs.read_u16(count)) {
                auto& verts = meshes.back().vertices;
                verts.clear();
                verts.reserve(count);
                for (u16 i = 0; i < count; ++i) {
                    float x = 0.0f, y = 0.0f, z = 0.0f;
                    if (!cs.read_f32(x) || !cs.read_f32(y) || !cs.read_f32(z)) break;
                    verts.push_back({x, y, z, 0.0f, 0.0f});
                }
            }
        } else if (id == 0x4120u && !meshes.empty()) {
            u16 count = 0;
            if (cs.read_u16(count)) {
                auto& faces = meshes.back().faces;
                const std::size_t vcount = meshes.back().vertices.size();
                faces.clear();
                faces.reserve(count);
                for (u16 i = 0; i < count; ++i) {
                    u16 a = 0, b = 0, c = 0, flags = 0;
                    if (!cs.read_u16(a) || !cs.read_u16(b) || !cs.read_u16(c) ||
                        !cs.read_u16(flags)) {
                        break;
                    }
                    if (a >= vcount || b >= vcount || c >= vcount) continue;
                    faces.push_back(ImportedFace{a, b, c, 0, 0, 0, 0, 0, 0, {}});
                }
            }
            walk_3ds(cs, meshes, textures);
        } else if (id == 0x4140u && !meshes.empty()) {
            u16 count = 0;
            if (cs.read_u16(count)) {
                for (u16 i = 0; i < count && i < meshes.back().vertices.size(); ++i) {
                    float u = 0.0f, v = 0.0f;
                    if (!cs.read_f32(u) || !cs.read_f32(v)) break;
                    meshes.back().vertices[i].u = u;
                    meshes.back().vertices[i].v = v;
                }
            }
        } else if (id == 0xA300u) {
            std::string tex;
            if (cs.read_cstring(tex)) {
                rewrite_ext_tga(tex);
                textures.push_back(std::move(tex));
            }
        }
        cs.leave();
    }
}

} // namespace

bool parse_3ds_mesh_f4(std::span<const u8> data, std::vector<ImportedMesh>& out) {
    out.clear();
    if (data.size() < 6u) return false;
    ChunkStream cs(data);
    u16 root_id = 0;
    if (!cs.enter(root_id) || root_id != 0x4D4Du) {
        return false;
    }
    std::vector<std::string> textures;
    walk_3ds(cs, out, textures);
    cs.leave();
    if (!out.empty()) {
        out.front().texture_files = std::move(textures);
    }
    return true;
}

} // namespace rd::formats
