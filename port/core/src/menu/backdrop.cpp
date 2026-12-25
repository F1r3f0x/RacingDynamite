#include <rd/core/audio/menu_audio.h>
#include <rd/core/gfx/menu_script.h>
#include <algorithm>
#include <rd/core/gfx/menu_widgets.h>
#include <rd/core/gfx/menu_backdrop.hpp>

namespace rd::gfx {
bool MenuBackdrop::load(hal::IFileSystem& files) {
    const std::string root = "BALTAZAR/DATA/";
    std::vector<u8> bytes;
    sequences_.clear();
    frames_.clear();
    packets_.clear();
    raster_.textures.sheets.clear();
    if (!files.read_file(root + "DEFAULT.PSQ", bytes) || !formats::load_psq_file(bytes, sequences_) ||
        !files.read_file(root + "TEST.PFM", data_))
        return false;

    // Menu_LoadTexturePages pads each bank separately, with a 16-page cap.
    u32 slot = 0;
    for (auto name : {"CANADA", "CARS", "DIVSPR", "LIGHT", "SMOKE", "DARKSMOK", "BOOM", "EXSMOKE"}) {
        if (!files.read_file(root + "TEXTURES/" + name + ".TEX", bytes) || bytes.empty()) return false;
        const auto pages = rd_script_page_count(i32(std::min<size_t>(bytes.size(), 0x7fffffff)));
        bytes.resize(pages * 65536u);
        for (size_t i = 0; i < bytes.size(); i += 65536)
            if (!raster_.textures.generate_mipmaps(slot++, std::span(bytes).subspan(i, 65536), 0))
                return false;
    }
    if (!files.read_file("LEVELS/CANADA/CANADA.SHD", shade_) || shade_.size() != 65536) return false;
    transparent_.resize(65536);
    rd_script_blend(transparent_.data());

    BinaryReader input(data_);
    std::span<const u8> points;
    point_bytes_ = command_bytes_ = 0;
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

    sequence_ = offset_ = 0;
    phase_ = 0;
    pixels_.assign(320 * 200, 0);
    return raster_.init_rasterizer_bridge(320, 200);
}

bool MenuBackdrop::decode(Frame frame) {
    packets_.clear();
    coordinates_.resize(frame.points.size() / 2);
    rd_script_points(frame.points.data(), u32(coordinates_.size()), coordinates_.data());
    auto submit = [](void* context, const RdScriptPacket* p) -> int {
        auto& self = *static_cast<MenuBackdrop*>(context);
        LisaRasterCommand cmd;
        cmd.opcode = p->opcode;
        cmd.payload = p->color;
        cmd.shading_word = p->shading;
        for (int i = 0; i < 3; ++i) {
            cmd.vertices[i].x = i32(p->xy[2 * i]);
            cmd.vertices[i].y = i32(p->xy[2 * i + 1]);
        }
        auto table = p->lookup;
        if (p->opcode == 7) {
            if (p->record >= self.quads_.size() / 8) return 0;
            const auto* q = self.quads_.data() + p->record * 8;
            cmd.half_u = i32(q[0]);
            cmd.half_v = i32(q[1]);
            std::copy_n(q + 2, 4, cmd.uv.begin());
            cmd.sheet = q[6];
            table = q[7];
            cmd.width = i32(p->width);
            cmd.height = i32(p->height);
        } else if (p->opcode == 17 || p->opcode == 18) {
            if (p->record >= self.triangles_.size() / 7) return 0;
            const auto* t = self.triangles_.data() + p->record * 7;
            std::copy_n(t, 6, cmd.uv.begin());
            cmd.sheet = t[6];
        }
        if (p->opcode == 7 || p->opcode == 18 || p->opcode == 19) {
            if (table > 1) return 0;
            cmd.lookup = table ? LisaLookup::transparency : LisaLookup::shade;
        }
        self.packets_.push_back(cmd);
        return 1;
    };
    return rd_script_build(frame.commands.data(), u32(frame.commands.size()), coordinates_.data(),
                           u32(frame.points.size() / 4), this, submit);
}

bool MenuBackdrop::advance(double delta, std::span<const u8> lookup, RdMenuIO* audio,
                           bool skip_raster) {
    if (sequences_.empty()) return false;
    if (!rd_menu_advance_script(&phase_, delta)) return true;
    if (audio) rd_menu_update_audio(audio);
    const auto& s = sequences_[sequence_];
    const auto frame = rd_script_next(s.start_frame, s.frame_count, i32(sequences_.size()),
                                      &sequence_, &offset_);
    if (!decode(frames_[frame])) return false;
    if (skip_raster) return true;
    return raster_.execute_raster_commands({pixels_, {0, 0, 319, 199}, lookup, {}, shade_, transparent_},
                                           packets_);
}
} // namespace rd::gfx
