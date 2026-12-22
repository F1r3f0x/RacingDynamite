#include <rd/core/gfx/renderer_2d.hpp>
#include <rd/core/gfx/resource_projection.h>
#include <rd/core/math/scalar_math.hpp>
#include <cstdlib>
#include <new>
#include <rd/core/gfx/image_resources.hpp>
#include <rd/core/gfx/resource_c.h>

namespace rd::gfx {
bool read_resource(hal::IFileSystem& files, const char* prefix, const char* name, std::vector<u8>& data) {
    char path[256];
    return rd_resource_path(path, prefix, name) && files.read_file(path, data);
}

ImageResources::ImageResources() : lists_(static_cast<void**>(std::malloc(5 * sizeof(void*)))) {
    if (!lists_) throw std::bad_alloc();
    if (!rd_named_init(&registry_)) {
        std::free(lists_);
        throw std::bad_alloc();
    }
    rd_resource_init(lists_, counts_);
    rd_line_init(&meshes_);
    rd_instances_init(&instances_);
}

ImageResources::~ImageResources() {
    rd_instances_destroy(&instances_);
    rd_line_destroy(&meshes_);
    rd_named_destroy(&registry_);
    rd_resource_free(lists_);
}

i32 ImageResources::publish_mesh(const RdPrimitive& primitive) {
    const auto id = rd_line_op(&meshes_, &primitive, 0);
    if (!id) return 0;
    if (!rd_resource_append(&lists_[3], &counts_[3], id)) {
        rd_line_op(&meshes_, nullptr, id);
        return 0;
    }
    return id;
}

std::span<const u32> ImageResources::mesh_ids() const {
    return {static_cast<const u32*>(lists_[3]), size_t(counts_[3])};
}

bool ImageResources::copy_mesh(i32 id, RdPrimitive& out) const {
    return id >= 8 && id < meshes_.capacity && rd_line_copy(&meshes_, &out, id);
}

bool ImageResources::place_meshes(std::span<const u32> meshes, const double position[3], const u32 rotation[3]) {
    return rd_instances_transform(&instances_, meshes.data(), meshes.size(), nullptr, 0, position, rotation,
                                  &lists_[2], &counts_[2]);
}

bool ImageResources::transform_instances(std::span<const u32> ids, const double position[3], const u32 rotation[3]) {
    if (ids.empty()) return true;
    return rd_instances_transform(&instances_, nullptr, 0, ids.data(), ids.size(), position, rotation,
                                  &lists_[2], &counts_[2]);
}

std::span<const u32> ImageResources::instance_ids() const {
    return {static_cast<const u32*>(lists_[2]), size_t(counts_[2])};
}

bool ImageResources::project_instance(i32 id, const RdInstance& camera, std::vector<u32>& points) const {
    points.clear();
    const auto object = instance(id);
    if (object.primitive_id < 8 || object.primitive_id >= static_cast<u32>(meshes_.capacity) ||
        camera.primitive_id != 1) return false;
    const auto* surface = reinterpret_cast<const RdPrimitive*>(meshes_.records[object.primitive_id]);
    if (!surface || surface->kind != 1 || !surface->parameters) return false;
    const auto* mesh = static_cast<const RdMeshParameters*>(surface->parameters);
    if (!mesh->storage4 || mesh->count0 > mesh->vertex_capacity) return false;
    static const auto sine = [] { SineTable s; s.init(); return s; }();
    points.resize(3u * mesh->count0);
    RdPrimitive lens{};
    if (!rd_primitive_default(&lens, static_cast<i32>(camera.primitive_id))) {
        points.clear();
        return false;
    }
    const bool valid = lens.kind == 2 && lens.parameters;
    if (valid) {
        rd_project_instance(sine.table.data(), &object, &camera, mesh,
                            static_cast<const RdPrimitiveTwo*>(lens.parameters), points.data());
    } else {
        points.clear();
    }
    rd_primitive_free_owned(&lens);
    return valid;
}

bool ImageResources::draw_scene(const RdInstance& camera, Renderer2D& renderer) const {
    std::vector<RdTriangle> output;
    if (!scene_triangles(camera, output)) return false;
    if (output.empty()) return true;
    const RdDrawBatch batch{output.data(), output.size()};
    const RdDrawGroup group{1, &batch, 1};
    return renderer.draw_list({&group, 1}) == 1;
}

bool ImageResources::scene_triangles(const RdInstance& camera, std::vector<RdTriangle>& output) const {
    output.clear();
    if (camera.primitive_id != 1) return false;
    std::vector<u32> points, links;
    std::vector<RdTriangle> packets;
    RdDrawQueue queue{};
    rd_queue_reset(&queue);
    for (i32 id = 1; id < instances_.table.capacity; ++id) {
        if (!instances_.table.records[id]) continue;
        const auto object = instance(id);
        if (object.primitive_id < 8) continue;
        if (!project_instance(id, camera, points)) return false;
        const auto* surface = reinterpret_cast<const RdPrimitive*>(meshes_.records[object.primitive_id]);
        const auto& mesh = *static_cast<const RdMeshParameters*>(surface->parameters);
        if (!mesh.storage28 || !mesh.count12) continue;
        if (!mesh.storage16 || !mesh.storage20 || mesh.count12 > mesh.triangle_capacity ||
            mesh.count12 > UINT32_MAX - queue.count) return false;
        queue.capacity = queue.count + mesh.count12;
        links.resize(queue.capacity);
        packets.resize(queue.capacity);
        queue.next = links.data();
        queue.packets = packets.data();
        for (u32 i = 0; i < mesh.count12; ++i) {
            const auto* face = static_cast<const u32*>(mesh.storage16) + 4*i;
            RdScreenPoint corners[3];
            for (int j = 0; j < 3; ++j) {
                if (face[j+1] >= mesh.count0) return false;
                const auto* p = points.data() + 3*face[j+1];
                corners[j] = {static_cast<i32>(p[0]), static_cast<i32>(p[1]), static_cast<i32>(p[2])};
            }
            const auto material = packet(static_cast<const u32*>(mesh.storage28)[i]);
            if (material.empty() || material[1] != 1) continue;
            const auto sprite = image(material[2]);
            const RdTexture texture{static_cast<u32>(sprite.width), static_cast<u32>(sprite.height),
                                    sprite.atlas_u, sprite.atlas_v, sprite.atlas_page};
            const auto* uv = static_cast<const float*>(mesh.storage20) + 6*i;
            if (!rd_queue_face(&queue, corners, uv, &texture)) return false;
        }
    }
    output.resize(queue.count);
    rd_queue_flush(&queue, output.data());
    return true;
}

RdInstance ImageResources::instance(i32 id) const {
    RdInstance result{};
    rd_instance_copy(&instances_, &result, id);
    return result;
}

std::span<const u32> ImageResources::named_ids() const {
    return {static_cast<const u32*>(lists_[1]), size_t(counts_[1])};
}

std::span<const u32> ImageResources::image_ids() const {
    return {static_cast<const u32*>(lists_[4]), size_t(counts_[4])};
}

i32 ImageResources::find(std::string_view name) const {
    return rd_pairs_named(name.data(), name.size(), &registry_.names);
}

std::span<const u32> ImageResources::packet(i32 id) const {
    const auto* record = rd_named_get(&registry_, id);
    if (!record) return {};
    return {record->prefix.parameters, 4};
}

i32 ImageResources::load(hal::IFileSystem& files, const char* prefix, const char* name, Format format) {
    std::vector<u8> data;
    if (!read_resource(files, prefix, name, data)) return 0;
    RdImageLayout layout{};
    const auto decode = format == Format::legacy ? rd_legacy_layout : rd_tga_layout;
    if (!decode(data.data(), data.size(), &layout) || layout.width <= 0 || layout.height <= 0 ||
        layout.offset > data.size() || size_t(layout.height) > (data.size() - layout.offset) / layout.stride)
        return 0;

    const SpriteDesc desc{name, layout.width, layout.height, 0, data.data() + layout.offset,
                          i32(layout.stride)};
    const i32 image_id = atlas_.register_file_image(desc);
    if (!image_id) return 0;
    RdNamedDescriptor primitive{};
    if (!rd_named_copy(&registry_, &primitive, 0)) {
        atlas_.image_op(nullptr, image_id);
        return 0;
    }
    u32 packet[4];
    rd_resource_packet(packet, image_id);
    primitive.prefix.name = name;
    primitive.prefix.parameters = packet;
    const i32 named_id = rd_named_op(&registry_, &primitive, 0, sizeof(packet));
    rd_named_free(&primitive);
    if (!named_id) {
        atlas_.image_op(nullptr, image_id);
        return 0;
    }
    const bool added = rd_resource_append(&lists_[1], &counts_[1], named_id);
    if (!added || !rd_resource_append(&lists_[4], &counts_[4], image_id)) {
        if (added) --counts_[1];
        rd_named_op(&registry_, nullptr, named_id, 0);
        atlas_.image_op(nullptr, image_id);
        return 0;
    }
    return named_id;
}
} // namespace rd::gfx
