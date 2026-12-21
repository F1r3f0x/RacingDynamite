#include <iostream>
#include <rd/core/context.hpp>
#include <stdexcept>

namespace {
using namespace rd;
void check(bool ok) {
    if (!ok) throw std::runtime_error("ground query test failed");
}

void dump() {
    i32 x, y, z, margin, wide, wheel, prior;
    u32 count;
    while (std::cin >> x >> y >> z >> margin >> wide >> wheel >> prior >> count) {
        gfx::LisaSystem lisa;
        GroundQuery q;
        q.result.material = prior;
        q.result.normal_or_offset.fill(0x5a5a5a5a);
        for (auto& v : q.result.vertices)
            v.fill(0x5a5a5a5a);
        q.result.section = q.result.kind = 0x5a5a5a5a;
        std::vector<std::vector<u8>> meshes(count);
        for (u32 i = 0; i < count; ++i) {
            auto& obj = lisa.spatial_objects.emplace_back();
            obj.self = {i};
            lisa.visible_objects.push_back(obj.self);
            for (auto& v : obj.position)
                std::cin >> v;
            i32 tag, section;
            u32 size;
            std::cin >> tag >> section >> size;
            meshes[i].resize(size);
            for (auto& b : meshes[i]) {
                int v;
                check(bool(std::cin >> v));
                b = u8(v);
            }
            obj.binding = {meshes[i], 0, u16(tag), u16(section)};
        }
        check(q.run(lisa, {x, y, z}, wide, margin, wheel));
        auto& r = q.result;
        std::cout << r.material;
        for (auto v : r.normal_or_offset)
            std::cout << ' ' << v;
        for (auto& point : r.vertices)
            for (auto v : point)
                std::cout << ' ' << v;
        std::cout << ' ' << i32(r.object.value) << ' ' << r.section << ' ' << r.kind;
        if (wheel)
            for (auto hit : q.contacts[wheel - 1])
                std::cout << ' ' << hit.object.value << ' ' << hit.face;
        std::cout << '\n';
    }
}

void sequence() {
    gfx::LisaSystem lisa;
    GroundQuery q;
    std::vector<u8> mesh(88);
    BinaryWriter writer(mesh);
    for (auto v : {3, 1, -60, 0, -60, 60, 0, -60, 0, 0, 60, (7 << 16) | 5, 0, 1, 2})
        writer.write_i32_le(v);
    auto& obj = lisa.spatial_objects.emplace_back();
    obj.self = {0};
    lisa.visible_objects.push_back(obj.self);
    obj.binding = {mesh, 0, 0};
    check(q.run(lisa, {}, false, 0, 1) && q.result.material == 7 && q.contacts[0].size() == 1);
    auto normal = q.result.normal_or_offset;
    check(q.run(lisa, {600, 0, 0}, false, 0, 1) && q.result.material == -1 && q.contacts[0].empty());
    check(q.result.normal_or_offset == normal);
    obj.binding.option_a = 301;
    check(q.run(lisa, {}, false, 0) && q.result.material == -1);
    obj.binding.option_a = 0;
    check(q.run(lisa, {}, false, 0) && q.result.material == 7);
    obj.binding.option_a = 301;
    check(q.run(lisa, {}, false, 0) && q.result.material == 301);
    obj.binding.mesh = obj.binding.mesh.first(87);
    check(!q.run(lisa, {}, false, 0));
    obj.binding.mesh = mesh;
    mesh[48] = 3;
    check(!q.run(lisa, {}, false, 0));
}
} // namespace
int main(int argc, char** argv) {
    sequence();
    if (argc == 2 && std::string_view(argv[1]) == "--dump") dump();
}
