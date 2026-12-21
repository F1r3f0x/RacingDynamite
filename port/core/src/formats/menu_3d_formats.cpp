#include <rd/core/formats/menu_3d_formats.hpp>

#include <cstring>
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

bool parse_text_mesh(std::string_view text, f32 coord_scale, ImportedMesh& out) {
    out = ImportedMesh{};
    const std::size_t nl = text.find_first_of("\r\n");
    if (nl == std::string_view::npos) return false;
    std::size_t start = nl;
    while (start < text.size() && (text[start] == '\r' || text[start] == '\n')) ++start;

    std::istringstream iss(std::string(text.substr(start)));
    i32 vcount = 0;
    if (!(iss >> vcount) || vcount < 0 || vcount >= 100000) {
        return false;
    }
    out.vertices.resize(static_cast<std::size_t>(vcount));
    for (auto& v : out.vertices) {
        if (!(iss >> v.x >> v.y >> v.z)) break;
        v.x *= coord_scale;
        v.y *= coord_scale;
        v.z *= coord_scale;
    }
    u32 i0 = 0, i1 = 0, i2 = 0;
    while (iss >> i0 >> i1 >> i2) {
        out.faces.push_back(ImportedFace{i0, i1, i2, 0, 0, 0, 0, 0, 0, {}});
    }
    return true;
}

bool parse_legacy_binary_mesh_f3(std::span<const u8> data, std::vector<ImportedMesh>& out) {
    out.clear();
    BinaryReader br(data);
    while (br.remaining() >= 4u) {
        i32 vcount = 0;
        if (!br.read_i32_le(vcount)) break;
        if (vcount < 0 || vcount >= 50000) return true;
        ImportedMesh mesh{};
        mesh.vertices.resize(static_cast<std::size_t>(vcount));
        for (auto& v : mesh.vertices) {
            i32 x = 0, y = 0, z = 0;
            f32 u = 0.0f, vv = 0.0f;
            if (!br.read_i32_le(x) || !br.read_i32_le(y) || !br.read_i32_le(z) ||
                !br.read_f32_le(u) || !br.read_f32_le(vv)) {
                return false;
            }
            // Asymmetric UV scaling from RVA 0x62110.
            const i32 ui = static_cast<i32>(u * 65535.0f);
            const i32 vi = static_cast<i32>((1.0f - vv) * 65535.0f);
            v.x = static_cast<f32>(x);
            v.y = static_cast<f32>(y);
            v.z = static_cast<f32>(z);
            v.u = static_cast<f32>(ui) * (1.0f / 65536.0f);
            v.v = static_cast<f32>(vi) * (1.0f / 65536.0f);
        }
        i32 fcount = 0;
        if (br.remaining() >= 4u && br.read_i32_le(fcount) && fcount >= 0 && fcount < 50000) {
            for (i32 fi = 0; fi < fcount; ++fi) {
                ImportedFace face{};
                if (!br.read_u32_le(face.i0) || !br.read_u32_le(face.i1) || !br.read_u32_le(face.i2)) {
                    break;
                }
                std::string mat;
                u8 ch = 0;
                while (br.read_u8(ch) && ch != 0) {
                    mat.push_back(static_cast<char>(ch));
                }
                face.material = std::move(mat);
                if (face.i0 < mesh.vertices.size()) {
                    face.u0 = mesh.vertices[face.i0].u;
                    face.v0 = mesh.vertices[face.i0].v;
                }
                if (face.i1 < mesh.vertices.size()) {
                    face.u1 = mesh.vertices[face.i1].u;
                    face.v1 = mesh.vertices[face.i1].v;
                }
                if (face.i2 < mesh.vertices.size()) {
                    face.u2 = mesh.vertices[face.i2].u;
                    face.v2 = mesh.vertices[face.i2].v;
                }
                mesh.faces.push_back(std::move(face));
            }
        }
        out.push_back(std::move(mesh));
    }
    return !out.empty();
}

namespace {

void rewrite_ext_tga(std::string& filename) {
    const std::size_t dot = filename.rfind('.');
    if (dot != std::string::npos && dot + 1 < filename.size()) {
        filename.replace(dot + 1, std::string::npos, "TGA");
    }
}

void walk_3ds(ChunkStream& cs, std::vector<ImportedMesh>& meshes, std::vector<std::string>& textures) {
    while (cs.has_remaining()) {
        u16 id = 0;
        if (!cs.enter(id)) break;
        if (id == 0x4D4Du || id == 0x3D3Du || id == 0x4100u || id == 0xAFFFu) {
            walk_3ds(cs, meshes, textures);
        } else if (id == 0x4000u) {
            ImportedMesh m{};
            cs.read_cstring(m.name);
            meshes.push_back(std::move(m));
            walk_3ds(cs, meshes, textures);
        } else if (id == 0x4110u && !meshes.empty()) {
            u16 count = 0;
            if (cs.read_u16(count)) {
                meshes.back().vertices.resize(count);
                for (u16 i = 0; i < count; ++i) {
                    auto& v = meshes.back().vertices[i];
                    cs.read_f32(v.x);
                    cs.read_f32(v.y);
                    cs.read_f32(v.z);
                }
            }
        } else if (id == 0x4120u && !meshes.empty()) {
            u16 count = 0;
            if (cs.read_u16(count)) {
                meshes.back().faces.resize(count);
                for (u16 i = 0; i < count; ++i) {
                    u16 a = 0, b = 0, c = 0, flags = 0;
                    cs.read_u16(a); cs.read_u16(b); cs.read_u16(c); cs.read_u16(flags);
                    meshes.back().faces[i].i0 = a;
                    meshes.back().faces[i].i1 = b;
                    meshes.back().faces[i].i2 = c;
                }
            }
            walk_3ds(cs, meshes, textures);
        } else if (id == 0x4140u && !meshes.empty()) {
            u16 count = 0;
            if (cs.read_u16(count)) {
                for (u16 i = 0; i < count && i < meshes.back().vertices.size(); ++i) {
                    cs.read_f32(meshes.back().vertices[i].u);
                    cs.read_f32(meshes.back().vertices[i].v);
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
