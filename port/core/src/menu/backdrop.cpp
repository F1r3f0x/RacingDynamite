#include <rd/core/gfx/menu_script.h>
#include <algorithm>
#include <cmath>
#include <rd/core/gfx/menu_backdrop.hpp>

namespace rd::gfx {
bool MenuBackdrop::load(hal::IFileSystem& files) {
    const std::string root = "BALTAZAR/DATA/";
    std::vector<u8> bytes;
    if (!files.read_file(root + "DEFAULT.PSQ", bytes) || !formats::load_psq_file(bytes, sequences_) ||
        !files.read_file(root + "TEST.PFM", data_) ||
        !files.read_file("LEVELS/CANADA/CANADA.SHD", shade_) || shade_.size() != 65536)
        return false;

    BinaryReader input(data_);
    std::span<const u8> points;
    frames_.clear();
    triangles_.clear();
    quads_.clear();
    for (;;) {
        u32 tag, length;
        if (!input.read_u32_le(tag) || !input.read_u32_le(length) || input.remaining() < length)
            return false;
        const auto body = std::span<const u8>(data_).subspan(input.tell(), length);
        input.skip(length);
        if (tag == 0x7878696c) break; // lixx
        switch (tag) {
        case 0x3130696c: // li01
            if (length % 4) return false;
            rd_script_size_b(&point_bytes_, length);
            points = body;
            break;
        case 0x3030696c: // li00
            rd_script_size_a(&command_bytes_, length);
            frames_.push_back({points, body});
            break;
        case 0x3230696c: // li02
            if (length % 16) return false;
            triangles_.resize(length / 16 * 7);
            rd_script_triangles(body.data(), length / 16, triangles_.data());
            break;
        case 0x3330696c: // li03
            if (length % 16) return false;
            quads_.resize(length / 16 * 8);
            rd_script_quads(body.data(), length / 16, quads_.data());
            break;
        default: return false;
        }
    }
    // Windows reserves a quarter of the command bytes for 32-bit packet pointers.
    packets_.reserve(command_bytes_ / 4 / sizeof(u32));
    coordinates_.reserve(point_bytes_ / sizeof(u32));
    for (auto s : sequences_)
        if (s.start_frame < 0 || s.frame_count <= 0 ||
            size_t(s.start_frame) + s.frame_count > frames_.size())
            return false;

    // Menu_LoadTexturePages pads each bank separately, with a 16-page cap.
    u32 slot = 0;
    for (auto name : {"CANADA", "CARS", "DIVSPR", "LIGHT", "SMOKE", "DARKSMOK", "BOOM", "EXSMOKE"}) {
        if (!files.read_file(root + "TEXTURES/" + name + ".TEX", bytes) || bytes.empty()) return false;
        bytes.resize((std::min<size_t>(bytes.size(), 0x100000) + 65535) & ~size_t(65535));
        for (size_t i = 0; i < bytes.size(); i += 65536)
            if (!raster_.textures.generate_mipmaps(slot++, std::span(bytes).subspan(i, 65536), 0))
                return false;
    }
    transparent_.resize(65536);
    for (int i = 0; i < 65536; ++i)
        transparent_[i] = u8(i < 256 ? i : i >> 8);
    sequence_ = offset_ = 0;
    phase_ = 0;
    pixels_.assign(320 * 200, 0);
    return raster_.init_rasterizer_bridge(320, 200);
}

bool MenuBackdrop::decode(Frame frame) {
    packets_.clear();
    coordinates_.resize(frame.points.size() / 2);
    rd_script_points(frame.points.data(), u32(coordinates_.size()), coordinates_.data());
    BinaryReader src(frame.commands);
    auto vertex = [&](LisaVertex& v) {
        u16 id;
        if (!src.read_u16_le(id) || id >= frame.points.size() / 4) return false;
        v.x = i32(coordinates_[id * 2]);
        v.y = i32(coordinates_[id * 2 + 1]);
        return true;
    };
    auto lookup = [](LisaRasterCommand& cmd, u32 index) {
        cmd.lookup = index ? LisaLookup::transparency : LisaLookup::shade;
        return index < 2;
    };
    for (;;) {
        u8 op, count;
        if (!src.read_u8(op)) return false;
        if (op == 255) return true;
        if (!src.read_u8(count)) return false;
        const auto stride = rd_script_stride(op);
        if (!stride || src.remaining() < count * stride) return false;
        if (op == 13) {
            if (!src.skip(count * stride)) return false;
            continue;
        }
        for (int j = 0; j < count; ++j) {
            auto& cmd = packets_.emplace_back();
            cmd.opcode = op;
            u16 index;
            if (op == 7) {
                u16 x, y;
                if (!src.read_u16_le(index) || index >= quads_.size() / 8 || !src.read_u16_le(x) ||
                    !src.read_u16_le(y) || !vertex(cmd.vertices[0]))
                    return false;
                const auto* q = quads_.data() + index * 8;
                cmd.half_u = i32(q[0]);
                cmd.half_v = i32(q[1]);
                std::copy_n(q + 2, 4, cmd.uv.begin());
                cmd.sheet = q[6];
                if (!lookup(cmd, q[7])) return false;
                cmd.width = x * 256;
                cmd.height = y * 256;
                continue;
            }
            if (!vertex(cmd.vertices[0]) || !vertex(cmd.vertices[1]) ||
                (op != 11 && !vertex(cmd.vertices[2])))
                return false;
            if (op == 17 || op == 18) {
                if (!src.read_u16_le(index) || index >= triangles_.size() / 7) return false;
                const auto* t = triangles_.data() + index * 7;
                std::copy_n(t, 6, cmd.uv.begin());
                cmd.sheet = t[6];
            } else {
                u8 color;
                if ((op != 11 && op != 15 && op != 19) || !src.read_u8(color)) return false;
                cmd.payload = color;
            }
            if (op == 18 || op == 19) {
                u8 table;
                if (!src.read_u8(table) || !lookup(cmd, table)) return false;
            }
        }
    }
}

bool MenuBackdrop::advance(double delta, std::span<const u8> lookup) {
    if (sequences_.empty()) return false;
    phase_ += delta;
    constexpr double interval = 36. / 17.;
    if (phase_ < interval) return true;
    // Windows advances at most once per display update, retaining the fraction.
    phase_ = std::fmod(phase_, interval);
    const auto& s = sequences_[sequence_];
    const auto frame = rd_script_next(s.start_frame, s.frame_count, i32(sequences_.size()),
                                      &sequence_, &offset_);
    if (!decode(frames_[frame])) return false;
    return raster_.execute_raster_commands({pixels_, {0, 0, 319, 199}, lookup, {}, shade_, transparent_},
                                           packets_);
}
} // namespace rd::gfx
