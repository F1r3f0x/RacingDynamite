#include <rd/core/gfx/lisa/lisa_packets.h>
#include <algorithm>
#include <array>
#include <iostream>
#include <rd/core/gfx/lisa/lisa_grid.hpp>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {
using namespace rd;
using namespace rd::gfx;

#define CHECK(expr)                                                                                        \
    do {                                                                                                   \
        if (!(expr)) throw std::runtime_error(#expr);                                                      \
    } while (false)

void raster_comparison() {
    LisaSystem s;
    CHECK(s.init_rasterizer_bridge(48, 32));
    std::vector<u8> table(65536), frame(48 * 32);
    for (u32 i = 0; i < table.size(); ++i)
        table[i] = u8((i >> 8) * 37 + i * 13);
    LisaRasterContext ctx{frame, {3, 2, 42, 28}, table, table};
    // Hash each full framebuffer including the untouched border. Expected
    // values come from the C command handlers, 1024 packets per opcode.
    struct Case {
        u32 opcode, expected;
    };
    constexpr Case cases[] = {{0, 1871586816u},  {1, 3983950768u},  {2, 4234171070u},
                              {11, 1827599530u}, {12, 2931756871u}, {13, 4167057500u},
                              {15, 2770531641u}, {16, 2650089458u}, {19, 950933944u}};
    for (auto [op, expected] : cases) {
        u32 hash = 0, seed = 12345;
        auto next = [&] {
            seed = seed * 1664525 + 1013904223;
            return seed >> 8;
        };
        for (int k = 0; k < 1024; ++k) {
            for (u32 i = 0; i < frame.size(); ++i)
                frame[i] = u8(i * 7 + k);
            LisaRasterCommand packet;
            packet.opcode = op;
            auto& p = packet.vertices;
            for (auto& v : p) {
                v.x = i32(next() % (80 * 256)) - 16 * 256;
                v.y = i32(next() % (64 * 256)) - 16 * 256;
            }
            if (k % 7 == 0) p[0].y = p[1].y;
            if (k % 11 == 0) p[1].y = p[2].y;
            if (k % 13 == 0) p[0].x = p[1].x;
            packet.line_attributes = {next() & 65535, next() & 65535};
            packet.shading_word = packet.line_attributes[0];
            packet.payload = next() & 255;
            packet.vertex_shades = {packet.line_attributes[0], packet.line_attributes[1],
                                    packet.payload << 8};
            if (op == 2 || op == 13 || op == 19) packet.lookup = LisaLookup::active_shade;
            CHECK(s.execute_raster_commands(ctx, {&packet, 1}));
            for (auto pixel : frame)
                hash = hash * 31 + pixel;
        }
        if (hash != expected)
            throw std::runtime_error("Framebuffer mismatch for opcode " + std::to_string(op));
    }
}

void opaque_tail_carry() {
    // A clipped Canada triangle with a column ramp in place of the track
    // texture. Windows carries into column 85 on the 12th tail sample.
    LisaSystem s;
    CHECK(s.init_rasterizer_bridge(320, 200));
    std::vector<u8> texture(65536), frame(64000);
    for (u32 i = 0; i < texture.size(); ++i) texture[i] = u8(i);
    CHECK(s.textures.generate_mipmaps(0, texture, 0));
    LisaRasterContext ctx{frame, {16, 0, 142, 199}, {}, {}};
    LisaRasterCommand packet;
    packet.opcode = 20;
    packet.vertices = {{{41156, 27602, 1960}, {47947, -25227, 1426}, {-58903, 63716, 497}}};
    packet.uv = {32256, 65024, 32256, 49643, 16875, 65024};
    CHECK(s.execute_raster_commands(ctx, {&packet, 1}));
    CHECK(frame[142 * 320 + 19] == 85);
    u32 hash = 0;
    for (auto pixel : frame) hash = hash * 31 + pixel;
    CHECK(hash == 2178557319u);
}

void texture_comparison() {
    LisaSystem s;
    CHECK(s.init_rasterizer_bridge(48, 32));
    std::vector<u8> table(65536), texture(65536), frame(48 * 32);
    for (u32 i = 0; i < table.size(); ++i) {
        table[i] = u8((i >> 8) * 37 + i * 13);
        texture[i] = u8((i >> 8) * 31 + i * 11);
    }
    CHECK(s.textures.generate_mipmaps(0, texture, 0));
    LisaRasterContext ctx{frame, {3, 2, 42, 28}, {}, table};
    struct Case {
        u32 opcode, expected;
    };
    // The opcode 21 checksum uses the Windows handler with its x87 precision change.
    constexpr Case cases[] = {{17, 2751680649u}, {18, 3151222167u}, {22, 2428978692u},
                              {7, 2627754773u},  {20, 2939597192u}, {21, 2373826724u}};
    for (auto [op, expected] : cases) {
        // Seed 351235 includes a flat top exactly on a scanline at frame 595.
        const bool perspective = op == 20 || op == 21;
        u32 hash = 0, seed = perspective ? 351235 : 12345;
        auto next = [&] {
            seed = seed * 1664525 + 1013904223;
            return seed >> 8;
        };
        for (int k = 0; k < 1024; ++k) {
            for (u32 i = 0; i < frame.size(); ++i)
                frame[i] = u8(i * 7 + k);
            LisaRasterCommand packet;
            packet.opcode = op;
            auto& p = packet.vertices;
            for (int i = 0; i < 3; ++i) {
                p[i].x = i32(next() % (80 * 256)) - 16 * 256;
                p[i].y = i32(next() % (64 * 256)) - 16 * 256;
                packet.uv[2 * i] = next() & 65535;
                packet.uv[2 * i + 1] = next() & 65535;
                if (perspective) p[i].depth = 100 + next() % 4000;
            }
            if (k % 7 == 0) p[0].y = p[1].y;
            if (k % 11 == 0) p[1].y = p[2].y;
            if (k % 13 == 0) p[0].x = p[1].x;
            if (op == 7 || op == 18 || op == 21) packet.lookup = LisaLookup::active_shade;
            if (op == 7) {
                packet.half_u = 2048;
                packet.half_v = 1024;
                packet.width = packet.uv[0] * 2;
                packet.u_axis_y = packet.uv[1] - 32768;
                packet.v_axis_x = packet.uv[2] - 32768;
                packet.height = packet.uv[3] * 2;
                packet.uv = {256, 512, 4352, 2560};
            }
            CHECK(s.execute_raster_commands(ctx, {&packet, 1}));
            for (auto pixel : frame)
                hash = hash * 31 + pixel;
        }
        if (hash != expected)
            throw std::runtime_error("Framebuffer mismatch for opcode " + std::to_string(op));
    }
}

void raster_bounds() {
    LisaSystem s;
    std::vector<u8> pixels(40, 55), palette(65536), active(65536);
    palette[0x3412] = 93;
    active[0x345d] = 74;
    LisaRasterContext ctx{pixels, {2, 1, 5, 3}, palette, active};
    LisaRasterCommand clear{.opcode = 0, .payload = 0x1234, .shading_word = 0x127f};
    CHECK(!s.execute_raster_commands(ctx, {&clear, 1}));
    CHECK(!s.init_rasterizer_tables(0, 5));
    CHECK(!s.init_rasterizer_tables(-1, 5));
    CHECK(!s.init_rasterizer_tables(1401, 1));
    CHECK(!s.init_rasterizer_tables(1, 601));
    CHECK(s.init_rasterizer_bridge(-3, 0));
    CHECK(!s.execute_raster_commands(ctx, {&clear, 1}));
    CHECK(s.init_rasterizer_tables(8, 5));
    // The wrapper reports success on rejection and leaves the old stride live.
    CHECK(s.init_rasterizer_bridge(1401, 1));
    CHECK(s.init_rasterizer_bridge(1, 601));
    // A clip narrower than one 16-byte block would underflow the C loop.
    CHECK(s.execute_raster_commands(ctx, {&clear, 1}));
    for (int y = 0; y < 5; ++y)
        for (int x = 0; x < 8; ++x)
            CHECK(pixels[y * 8 + x] == (x >= 2 && x <= 5 && y >= 1 && y <= 3 ? 93 : 55));

    LisaRasterCommand point{.opcode = 2, .payload = 0x34, .lookup = LisaLookup::active_shade};
    point.vertices[0] = {6 * 256 - 1, 4 * 256 - 1, 0};
    s.raster_packet_storage = {point, clear};
    s.draw_commands = {1, 0};
    CHECK(s.execute_raster_commands(ctx));
    CHECK(pixels[3 * 8 + 5] == 74);
    point.vertices[0].x++;
    CHECK(s.execute_raster_commands(ctx, {&point, 1}));
    CHECK(pixels[3 * 8 + 6] == 55);
    point.vertices[0] = {2 * 256 - 1, 256, 0};
    CHECK(s.execute_raster_commands(ctx, {&point, 1}));
    CHECK(pixels[9] == 55);

    const auto before = pixels;
    s.draw_commands = {2};
    CHECK(!s.execute_raster_commands(ctx));
    auto invalid = ctx;
    invalid.framebuffer = ctx.framebuffer.first(39);
    CHECK(!s.execute_raster_commands(invalid, {&clear, 1}));
    invalid = ctx;
    invalid.lookup = ctx.lookup.first(65535);
    CHECK(!s.execute_raster_commands(invalid, {&clear, 1}));
    invalid = ctx;
    invalid.clip = {0, 0, 8, 4};
    CHECK(!s.execute_raster_commands(invalid, {&clear, 1}));
    invalid.clip = {3, 1, 2, 1};
    CHECK(!s.execute_raster_commands(invalid, {&clear, 1}));
    LisaRasterCommand textured{.opcode = 17};
    CHECK(!s.execute_raster_commands(ctx, {&textured, 1}));
    CHECK(s.textures.generate_mipmaps(0, pixels, 0));
    textured.opcode = 20;
    CHECK(!s.execute_raster_commands(ctx, {&textured, 1}));
    for (auto& vertex : textured.vertices)
        vertex.depth = 512;
    CHECK(s.execute_raster_commands(ctx, {&textured, 1}));
    invalid = ctx;
    invalid.lookup = {};
    textured.opcode = 21;
    CHECK(!s.execute_raster_commands(invalid, {&textured, 1}));
    LisaRasterCommand unknown{.opcode = 99};
    CHECK(!s.execute_raster_commands(ctx, {&unknown, 1}));
    invalid.clip = {0, 0, 8, 4};
    CHECK(!s.mirror_viewport(invalid));
    CHECK(pixels == before);
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--dispatch") {
        struct Log {
            std::vector<u32> codes;
            std::size_t cursor;
        } log{};
        RdRasterQueue queue{&log, [](void* context) -> const u32* {
            auto& l = *static_cast<Log*>(context);
            return l.cursor < l.codes.size() ? &l.codes[l.cursor++] : nullptr;
        }, [](void*, RdRasterHandler handler) -> int {
            std::cout << int(handler) << ' ';
            return 1;
        }};
        int length;
        while (std::cin >> length) {
            log.cursor = 0;
            log.codes.resize(length);
            for (auto& code : log.codes) CHECK(std::cin >> code);
            const int result = rd_race_execute(&queue);
            std::cout << result << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--immediate") {
        LisaSystem s;
        std::vector<u8> pixels, lookup(65536);
        for (unsigned i = 0; i < lookup.size(); ++i) lookup[i] = u8(17 + (i >> 8) * 37 + i * 13);
        i32 op, width, height, l, t, r, b, x1, y1, x2, y2;
        u32 color, shade;
        while (std::cin >> op >> width >> height >> l >> t >> r >> b >> x1 >> y1 >> x2 >> y2 >> color >> shade) {
            CHECK(s.init_rasterizer_bridge(width, height));
            pixels.resize(width * height);
            for (unsigned i = 0; i < pixels.size(); ++i) pixels[i] = u8(i * 7);
            LisaRasterContext frame{pixels, {l, t, r, b}, lookup};
            auto& packet = s.immediate_packet;
            packet.fill(0xabababab);
            packet[8] = shade;
            if (op == -1) {
                CHECK(s.mirror_viewport(frame));
            } else {
                if (op == 0) CHECK(s.reset_scene(frame));
                if (op == 1) CHECK(s.draw_immediate_point(frame, x1, y1, color));
                if (op == 11) CHECK(s.draw_immediate_line(frame, x1, y1, x2, y2, color));
                CHECK(s.draw_commands.size() == 1 && s.draw_commands[0] == 0);
                std::cout.write(reinterpret_cast<const char*>(packet.data()), sizeof(packet));
                const i32 clip[] = {s.raster_clip_left_fixed, s.raster_clip_top_bound,
                                    s.raster_clip_right_bound, s.raster_clip_bottom_bound};
                std::cout.write(reinterpret_cast<const char*>(clip), sizeof(clip));
            }
            std::cout.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--tables") {
        RdRasterState state{};
        std::vector<u32> reciprocals(15002);
        i32 bridge, width, height, mode;
        while (std::cin >> bridge >> width >> height >> mode) {
            auto init = bridge ? rd_raster_bridge : rd_raster_tables;
            i32 result = init(&state, reciprocals.data(), width, height, mode);
            static_assert(sizeof(state) == (2 + 600 + 6 + 17 + 17 + 1) * 4);
            std::cout.write(reinterpret_cast<const char*>(&result), sizeof(result));
            std::cout.write(reinterpret_cast<const char*>(&state), sizeof(state));
            std::cout.write(reinterpret_cast<const char*>(reciprocals.data()), 15002 * sizeof(u32));
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--opaque") {
        i32 bias, mode, batch, reset, op, material, expanded, xyz[9], uv[6];
        u32 offset;
        RdSceneView view{};
        while (std::cin >> bias >> mode >> batch >> reset >> op >> material >> expanded >>
               view.left >> view.top >> view.right >> view.bottom >> view.orientation) {
            for (auto& word : xyz) CHECK(std::cin >> word);
            for (auto& word : uv) CHECK(std::cin >> word);
            CHECK(std::cin >> offset);
            auto h = rd_select_handlers(bias, mode, batch, reset);
            std::cout << h.normal << ' ' << h.extended << ' ' << h.quarter << ' ' << h.remainder
                      << ' ' << h.primary_count << ' ' << h.secondary_count;
            RdOpaque out{};
            int emitted = rd_opaque(&view, op == 17 ? h.normal : h.extended, material, xyz, uv, offset, expanded, &out);
            CHECK(emitted >= 0);
            if (emitted) {
                std::cout << ' ' << out.bucket << ' ' << out.opcode << ' ' << out.slot << ' ' << out.mip
                          << ' ' << out.offset;
                if (out.opcode == 20) {
                    std::cout << ' ' << out.z0 << ' ' << out.z1 << ' ' << out.z2;
                    for (auto word : out.uv) std::cout << ' ' << word;
                }
            }
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--scene") {
        u32 header, payload[7];
        i32 xyz[9];
        i16 material;
        RdSceneView view{};
        while (std::cin >> header >> material >> view.left >> view.top >> view.right >> view.bottom >>
               view.projection_y >> view.orientation >> view.active_shade >> view.shade >>
               view.transparency >> view.perspective) {
            for (auto& word : xyz) CHECK(std::cin >> word);
            for (auto& word : payload) CHECK(std::cin >> word);
            u32 packet[18];
            std::ranges::fill(packet, 0xababababu);
            i32 bucket = -1;
            int bytes = rd_emit_scene(&view, header, material, xyz, payload, packet, &bucket);
            std::cout << bytes << ' ' << bucket;
            for (auto word : packet) std::cout << ' ' << word;
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--emit") {
        u32 header, xyz[6], payload[3], shade;
        i16 material;
        while (std::cin >> header >> material >> shade) {
            for (auto& word : xyz) CHECK(std::cin >> word);
            for (auto& word : payload) CHECK(std::cin >> word);
            u32 packet[10];
            std::ranges::fill(packet, 0xababababu);
            i32 bucket = -1;
            int bytes = rd_emit_primitive(header, material, xyz, payload, shade, packet, &bucket);
            std::cout << bytes << ' ' << bucket;
            for (auto word : packet) std::cout << ' ' << word;
            std::cout << '\n';
        }
        return 0;
    }
    if ((argc == 2 || argc == 4) && std::string_view(argv[1]) == "--primitives") {
        LisaSystem system;
        int width = argc == 4 ? std::stoi(argv[2]) : 320;
        int height = argc == 4 ? std::stoi(argv[3]) : 200;
        CHECK(system.init_rasterizer_tables(width, height));
        std::vector<u8> table(65536), shade(65536), frame(width * height);
        for (u32 i = 0; i < table.size(); ++i) {
            table[i] = u8((i >> 8) * 37 + i * 13);
            shade[i] = u8((i >> 8) * 31 + i * 11);
        }
        LisaRasterContext ctx{frame, {}, table, shade};
        auto& c = ctx.clip;
        int count;
        while (std::cin >> c.left >> c.top >> c.right >> c.bottom >> count) {
            for (u32 i = 0; i < frame.size(); ++i) frame[i] = u8(i * 7);
            std::vector<LisaRasterCommand> packets(count);
            for (auto& p : packets) {
                CHECK(std::cin >> p.opcode >> p.vertices[0].x >> p.vertices[0].y >> p.payload >> p.shading_word);
                if (p.opcode >= 15) {
                    CHECK(std::cin >> p.vertices[1].x >> p.vertices[1].y >> p.vertices[2].x >> p.vertices[2].y);
                    for (auto& shade : p.vertex_shades) CHECK(std::cin >> shade);
                } else if (p.opcode >= 11)
                    CHECK(std::cin >> p.vertices[1].x >> p.vertices[1].y >> p.line_attributes[0] >> p.line_attributes[1]);
                if (p.opcode == 2 || p.opcode == 13 || p.opcode == 19) p.lookup = LisaLookup::active_shade;
            }
            CHECK(system.execute_raster_commands(ctx, packets));
            std::cout.write(reinterpret_cast<const char*>(frame.data()), frame.size());
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--quads") {
        LisaSystem system;
        CHECK(system.init_rasterizer_bridge(320, 200));
        std::vector<u8> table(65536), texture(65536), frame(64000);
        for (u32 i = 0; i < table.size(); ++i) {
            table[i] = u8((i >> 8) * 37 + i * 13);
            texture[i] = u8((i >> 8) * 31 + i * 11);
        }
        CHECK(system.textures.generate_mipmaps(0, texture, 0));
        LisaRasterContext ctx{frame, {0, 0, 319, 199}, {}, table};
        LisaRasterCommand p{.opcode = 7, .lookup = LisaLookup::active_shade};
        auto& center = p.vertices[0];
        int draw;
        while (std::cin >> draw >> center.x >> center.y >> p.half_u >> p.half_v >> p.uv[0] >>
               p.uv[1] >> p.uv[2] >> p.uv[3] >> p.width >> p.u_axis_y >> p.v_axis_x >> p.height) {
            RdQuadCorner corners[6];
            rd_quad_triangles(center.x, center.y, p.half_u, p.half_v, p.uv.data(),
                              p.width, p.u_axis_y, p.v_axis_x, p.height, corners);
            static_assert(sizeof(corners) == 96);
            std::cout.write(reinterpret_cast<const char*>(corners), sizeof(corners));
            if (!draw) continue;
            for (u32 i = 0; i < frame.size(); ++i) frame[i] = u8(i * 7);
            CHECK(system.execute_raster_commands(ctx, {&p, 1}));
            std::cout.write(reinterpret_cast<const char*>(frame.data()), frame.size());
        }
        return 0;
    }
    raster_bounds();
    raster_comparison();
    opaque_tail_carry();
    texture_comparison();
    std::cout << "Checked 15,361 Lisa3D primitive framebuffers\n";
}
