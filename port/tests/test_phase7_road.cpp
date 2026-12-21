#include <fstream>
#include <iostream>
#include <rd/core/context.hpp>
#include <stdexcept>

namespace {
using namespace rd;
void check(bool value) {
    if (!value) throw std::runtime_error("road sequence check failed");
}
template <typename T> void output(T value) {
    u8 bytes[sizeof(T)];
    detail::write_le_raw(bytes, value);
    std::cout.write(reinterpret_cast<const char*>(bytes), sizeof(T));
}
std::vector<u8> read_bytes(const char* path) {
    std::ifstream file(path, std::ios::binary);
    check(bool(file));
    return {std::istreambuf_iterator<char>(file), {}};
}
void dump(const char* plc, const char* msh, const char* tri, int index) {
    TrackData track;
    check(formats::load_plc_file(read_bytes(plc), track.placements));
    track.attributes = formats::unpack_plc_segments(track.placements);
    track.meshes = read_bytes(msh);
    check(track.build_road_sequence());
    if (tri) {
        track.index = index;
        check(formats::load_tri_file(read_bytes(tri), track.road) && track.build_splines());
        for (const auto& row : track.splines)
            for (const auto& n : row) {
                output(u8(n.kind));
                output(n.tag);
                for (auto v : n.start)
                    output(v);
                for (auto v : n.end)
                    output(v);
                for (auto v : n.inset)
                    output(v);
                for (auto v : n.heading)
                    output(v);
                output(n.split);
            }
        return;
    }
    output(track.road_candidates);
    output(u32(track.sequence.size()));
    for (auto a : track.attributes) {
        output(a.nibble_12_15);
        output(a.byte_16_23);
        output(a.byte_24_31);
    }
    for (auto p : track.placements.objects) {
        output(p.submesh_offset);
        output(p.model_type);
        output(p.pos_x);
        output(p.pos_y);
        output(p.pos_z);
    }
    std::cout.write(reinterpret_cast<const char*>(track.meshes.data()), track.meshes.size());
    for (auto row : track.sequence) {
        for (auto link : {row.forward, row.alternate}) {
            output(link.placement);
            output(link.angle);
        }
    }
    for (auto l : track.lookup) {
        output(l.step);
        output(l.angle);
    }
}
TrackData fixture(std::initializer_list<i32> types) {
    TrackData track;
    for (auto t : types) {
        const i32 i = static_cast<i32>(track.placements.objects.size());
        track.placements.objects.push_back({i * 22, t, i * 100, 2, 0});
        for (i32 word :
             {3, 1, 0, 0, 0, 6, 0, 0, 0, 0, 6, (i == 1 ? 5 : 45) << 16, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0}) {
            track.meshes.resize(track.meshes.size() + 4);
            detail::write_le_raw(track.meshes.data() + track.meshes.size() - 4, word);
        }
    }
    return track;
}
void tests() {
    auto track = fixture({0, 1, 3, 4, 5, 6, 2, 8, 50, 300});
    check(track.build_road_sequence());
    check(track.road_candidates == 7 && track.sequence.size() == 6);
    check(track.lookup[2].step == -2 && track.lookup[7].step == 10000);
    check(track.sequence[3].forward.placement == 3 && track.sequence[3].alternate.placement == 4);
    check(track.placements.objects[0].pos_x == 2 && track.placements.objects[1].pos_y == -2);
    check(track.placements.objects[8].pos_z == 2 && track.placements.objects[9].pos_z == 0);
    check(!track.build_road_sequence());
    check(!fixture({0, 1, 3, 4, 5, 2}).build_road_sequence());
    check(!fixture({1, 2, 2}).build_road_sequence());
    auto invalid = fixture({0, 1, 2});
    invalid.meshes[48] = 9;
    check(!invalid.build_road_sequence());
    auto jumps = fixture({0, 1, 7, 7, 9, 2});
    check(jumps.build_road_sequence());
    check(jumps.sequence[2].forward.placement == 2 && jumps.sequence[3].forward.placement == 3);
}
} // namespace
int main(int argc, char** argv) {
    if (argc == 3 || argc == 5)
        dump(argv[1], argv[2], argc == 5 ? argv[3] : nullptr, argc == 5 ? std::stoi(argv[4]) : -1);
    else
        tests();
}
