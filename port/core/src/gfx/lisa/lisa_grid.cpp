#include <rd/core/gfx/lisa/lisa_grid.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace rd::gfx {
namespace {

void copy_pose(LisaSpatialObject& obj, const LisaObjectDescriptor& d) {
    obj.position = d.position;
    for (int i = 0; i < 3; ++i)
        obj.parameter[i] = static_cast<u16>(d.parameter[i]);
}

bool resolve_radius(LisaMeshBinding& b, bool replacing) {
    if (b.radius != 0xffff) return true;
    BinaryReader reader(b.mesh);
    i32 count;
    if (!reader.read_i32_le(count) || !reader.skip(4) || count < 0 ||
        static_cast<u32>(count) > reader.remaining() / 12)
        return false;
    i32 maximum = -1000;
    auto magnitude = [](i32 v) { return v < 0 ? 0u - u32(v) : u32(v); };
    for (i32 i = 0; i < count; ++i) {
        i32 x, y, z;
        if (!reader.read_i32_le(x) || !reader.read_i32_le(y) || !reader.read_i32_le(z)) return false;
        // The original compares the wrapped Manhattan distance as a signed word.
        if (i32(magnitude(x) + magnitude(y) + magnitude(z)) <= maximum) continue;
        const f64 xx = f64(x) * x, yy = f64(y) * y, zz = f64(z) * z;
        const f64 length = std::sqrt(replacing ? (xx + zz) + yy : (xx + yy) + zz);
        if (length < 2147483648.0) maximum = std::max(maximum, i32(length));
    }
    b.radius = static_cast<u16>(maximum);
    return true;
}
} // namespace

void LisaSystem::free_engine_memory() { *this = LisaSystem{}; }

void LisaSystem::init_engine_memory() {
    free_engine_memory();
    visible_objects.reserve(1500);
    sine.resize(8100);
    for (i32 i = 0; i < 8100; ++i)
        sine[i] = f32(std::sin((i - 1800) * 0.1 * 0.017453292519943334));
}

bool LisaSystem::init_spatial_grid(i32 width, i32 height, u32 count) {
    if (width <= 0 || height <= 0) return false;
    const i32 columns = (width - 1) / 256 + 1;
    const i32 rows = (height - 1) / 256 + 1;
    if (i64(columns) * rows > std::numeric_limits<i32>::max()) return false;
    width_ = width;
    height_ = height;
    columns_ = columns;
    cells_.assign(std::size_t(columns) * rows, {});
    spatial_objects.assign(count, {});
    free_object_slots.resize(count);
    for (u32 i = 0; i < count; ++i)
        free_object_slots[i] = LisaHandle{i};
    next_slot_ = 0;
    visible_objects.clear();
    visible_submeshes.clear();
    vertices.clear();
    raster_packet_storage.clear();
    draw_commands.clear();
    buckets_pending_=false;
    camera.transformed_vertex_count=camera.depth_command_count=camera.secondary_command_count=0;
    camera.visible_object_count = camera.candidate_count = 0;
    return true;
}

LisaSpatialObject* LisaSystem::lookup(LisaHandle h) {
    if (h.value >= spatial_objects.size()) return nullptr;
    auto& obj = spatial_objects[h.value];
    return obj.self == h ? &obj : nullptr;
}

LisaHandle* LisaSystem::cell(const std::array<i32, 3>& p) {
    const auto [x, y, z] = p;
    if (x < 0 || z < 0 || x > width_ || z > height_ || x / 256 >= columns_) return nullptr;
    const auto index = std::size_t(z / 256) * columns_ + x / 256;
    return index < cells_.size() ? &cells_[index] : nullptr;
}

bool LisaSystem::create_dynamic_object(LisaObjectDescriptor& d, LisaMeshBinding b) {
    if (next_slot_ == free_object_slots.size() || !resolve_radius(b, false)) return false;
    d.object = free_object_slots[next_slot_++];
    d.runtime_state = 0;
    auto& obj = spatial_objects[d.object.value];
    obj = {d.object, {}, b};
    copy_pose(obj, d);
    return true;
}

bool LisaSystem::set_dynamic_object_mesh(const LisaObjectDescriptor& d, LisaMeshBinding b) {
    auto* obj = lookup(d.object);
    if (!obj || !resolve_radius(b, true)) return false;
    obj->binding = b;
    return true;
}

bool LisaSystem::move_dynamic_object(LisaObjectDescriptor& d) {
    auto* obj = lookup(d.object);
    if (!obj) return false;
    if (d.runtime_state == 1) return obj->linked;
    if (obj->linked) return false;
    auto* head = cell(d.position);
    if (!head) return false;
    copy_pose(*obj, d);
    obj->spatial_link = *head;
    *head = d.object;
    obj->linked = true;
    d.runtime_state = 1;
    return true;
}

bool LisaSystem::unlink(LisaSpatialObject& obj) {
    auto* link = cell(obj.position);
    while (link && link->valid()) {
        if (*link == obj.self) {
            *link = obj.spatial_link;
            return true;
        }
        auto* previous = lookup(*link);
        if (!previous) return false;
        link = &previous->spatial_link;
    }
    return false;
}

bool LisaSystem::update_object_spatial_grid(const LisaObjectDescriptor& d) {
    auto* obj = lookup(d.object);
    auto* head = cell(d.position);
    if (!obj || !head || obj->linked != (d.runtime_state == 1)) return false;
    if (d.runtime_state == 1 && head != cell(obj->position)) {
        if (!unlink(*obj)) return false;
        obj->spatial_link = *head;
        *head = d.object;
    }
    copy_pose(*obj, d);
    return true;
}

bool LisaSystem::remove_object_from_cell(LisaObjectDescriptor& d) {
    if (d.runtime_state != 1) return true;
    auto* obj = lookup(d.object);
    if (!obj || !obj->linked || !unlink(*obj)) return false;
    obj->linked = false;
    d.runtime_state = 0;
    return true;
}

bool LisaSystem::return_dynamic_object_slot(LisaObjectDescriptor& d) {
    auto* obj = lookup(d.object);
    if (!obj || obj->linked || d.runtime_state == 1 || !next_slot_) return false;
    free_object_slots[--next_slot_] = d.object;
    obj->self = {};
    d.object = {};
    return true;
}
} // namespace rd::gfx
