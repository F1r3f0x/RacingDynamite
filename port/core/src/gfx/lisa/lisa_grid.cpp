#include <rd/core/gfx/lisa/lisa_grid.hpp>
#include <rd/core/gfx/lisa/lisa_scene.h>

#include <cmath>
#include <limits>

namespace rd::gfx {
namespace {

void copy_pose(LisaSpatialObject& obj, const LisaObjectDescriptor& d) {
    obj.position = d.position;
    for (int i = 0; i < 3; ++i)
        obj.parameter[i] = static_cast<u16>(d.parameter[i]);
}

bool is_render_only_kind(u16 option_a) noexcept {
    const i32 kind = i16(option_a);
    return kind >= 100 && !(kind >= 300 && kind < 350);
}

bool resolve_radius(LisaMeshBinding& b, bool replacing) {
    if (b.radius != 0xffff) return true;
    BinaryReader reader(b.mesh);
    i32 count;
    if (!reader.read_i32_le(count) || !reader.skip(4) || count < 0 ||
        static_cast<u32>(count) > reader.remaining() / 12)
        return false;
    b.radius = rd_mesh_radius(b.mesh.data() + 8, count, replacing);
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
    buckets_pending_ = false;
    camera.transformed_vertex_count = camera.depth_command_count = camera.secondary_command_count = 0;
    camera.visible_object_count = camera.candidate_count = 0;
    return true;
}

LisaSpatialObject* LisaSystem::lookup(LisaHandle h) {
    if (h.value >= spatial_objects.size()) return nullptr;
    auto& obj = spatial_objects[h.value];
    return !obj.released && obj.self == h ? &obj : nullptr;
}

LisaHandle* LisaSystem::cell(const std::array<i32, 3>& p) {
    // Initial placement and removal use a linear index with truncation
    // toward zero. Only the updater checks world coordinates first.
    const auto index = u32(p[2] / 256) * u32(columns_) + u32(p[0] / 256);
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
    if (obj->linked) {
        const bool want_grid = !(skip_render_only_grid_links_ && is_render_only_kind(b.option_a));
        if (obj->in_grid && !want_grid) {
            unlink(*obj);
            obj->in_grid = false;
        } else if (!obj->in_grid && want_grid) {
            if (auto* head = cell(obj->position)) {
                obj->spatial_link = *head;
                *head = obj->self;
                obj->in_grid = true;
            }
        }
    }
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
    obj->linked = true;
    d.runtime_state = 1;
    if (!(skip_render_only_grid_links_ && is_render_only_kind(obj->binding.option_a))) {
        obj->spatial_link = *head;
        *head = d.object;
        obj->in_grid = true;
    } else {
        obj->in_grid = false;
    }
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
    const auto x = d.position[0], z = d.position[2];
    if (!obj || obj->linked != (d.runtime_state == 1) || x < 0 || x > width_ || z < 0 || z > height_)
        return false;
    if (obj->in_grid && (x / 256 != obj->position[0] / 256 || z / 256 != obj->position[2] / 256)) {
        auto* head = cell(d.position);
        if (!head) return false;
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
    if (!obj || !obj->linked) return false;
    if (obj->in_grid) {
        if (!unlink(*obj)) return false;
        obj->in_grid = false;
    }
    obj->linked = false;
    d.runtime_state = 0;
    return true;
}

void LisaSystem::set_skip_render_only_grid_links(bool enabled) {
    if (enabled == skip_render_only_grid_links_) return;
    skip_render_only_grid_links_ = enabled;
    for (auto& obj : spatial_objects) {
        if (obj.released || !obj.linked) continue;
        if (enabled) {
            if (obj.in_grid && is_render_only_kind(obj.binding.option_a)) {
                unlink(obj);
                obj.in_grid = false;
            }
        } else if (!obj.in_grid) {
            if (auto* head = cell(obj.position)) {
                obj.spatial_link = *head;
                *head = obj.self;
                obj.in_grid = true;
            }
        }
    }
}

bool LisaSystem::return_dynamic_object_slot(const LisaObjectDescriptor& d) {
    auto* obj = lookup(d.object);
    if (!obj || obj->linked || d.runtime_state == 1 || !next_slot_) return false;
    free_object_slots[--next_slot_] = d.object;
    // Windows only pushes the pointer. Keep both records intact until
    // slot reuse and track double returns outside the original fields.
    obj->released = true;
    return true;
}
} // namespace rd::gfx
