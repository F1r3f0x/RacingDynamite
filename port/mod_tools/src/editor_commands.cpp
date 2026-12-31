#include <rd/mod_tools/editor_commands.hpp>

#include <algorithm>
#include <cstdlib>

namespace rd::mod_tools {

void EditorCommandStack::clear() {
    stack_.clear();
    cursor_ = 0;
    saved_cursor_ = 0;
}

void EditorCommandStack::execute(std::unique_ptr<IEditorCommand> cmd, EditableTrackDocument& doc) {
    if (!cmd) return;
    if (cursor_ < stack_.size()) {
        stack_.erase(stack_.begin() + static_cast<std::ptrdiff_t>(cursor_), stack_.end());
        if (saved_cursor_ > cursor_) saved_cursor_ = static_cast<std::size_t>(-1);
    }
    cmd->redo(doc);
    stack_.push_back(std::move(cmd));
    cursor_ = stack_.size();
    if (stack_.size() > max_depth_) {
        const std::size_t drop = stack_.size() - max_depth_;
        stack_.erase(stack_.begin(), stack_.begin() + static_cast<std::ptrdiff_t>(drop));
        cursor_ -= drop;
        if (saved_cursor_ != static_cast<std::size_t>(-1)) {
            saved_cursor_ = saved_cursor_ >= drop ? (saved_cursor_ - drop)
                                                  : static_cast<std::size_t>(-1);
        }
    }
}

bool EditorCommandStack::undo(EditableTrackDocument& doc) {
    if (!can_undo()) return false;
    --cursor_;
    stack_[cursor_]->undo(doc);
    return true;
}

bool EditorCommandStack::redo(EditableTrackDocument& doc) {
    if (!can_redo()) return false;
    stack_[cursor_]->redo(doc);
    ++cursor_;
    return true;
}

std::string EditorCommandStack::undo_label() const {
    return can_undo() ? stack_[cursor_ - 1]->label() : std::string{};
}

std::string EditorCommandStack::redo_label() const {
    return can_redo() ? stack_[cursor_]->label() : std::string{};
}

void MovePlacementCmd::redo(EditableTrackDocument& doc) {
    if (index_ < 0 || static_cast<std::size_t>(index_) >= doc.placements.size()) return;
    auto& p = doc.placements[static_cast<std::size_t>(index_)];
    p.pos_x = nx_;
    p.pos_y = ny_;
    p.pos_z = nz_;
    if (shift_pos_track_) {
        if (auto* tr = doc.find_pos_track(index_)) {
            const i32 dx = nx_ - ox_;
            const i32 dy = ny_ - oy_;
            const i32 dz = nz_ - oz_;
            for (auto& kf : tr->frames) {
                kf.pos_x += dx;
                kf.pos_y += dy;
                kf.pos_z += dz;
            }
        }
    }
}

void MovePlacementCmd::undo(EditableTrackDocument& doc) {
    if (index_ < 0 || static_cast<std::size_t>(index_) >= doc.placements.size()) return;
    auto& p = doc.placements[static_cast<std::size_t>(index_)];
    p.pos_x = ox_;
    p.pos_y = oy_;
    p.pos_z = oz_;
    if (shift_pos_track_) {
        if (auto* tr = doc.find_pos_track(index_)) {
            const i32 dx = nx_ - ox_;
            const i32 dy = ny_ - oy_;
            const i32 dz = nz_ - oz_;
            for (auto& kf : tr->frames) {
                kf.pos_x -= dx;
                kf.pos_y -= dy;
                kf.pos_z -= dz;
            }
        }
    }
}

void SetPlacementMetaCmd::redo(EditableTrackDocument& doc) {
    if (index_ < 0 || static_cast<std::size_t>(index_) >= doc.placements.size()) return;
    doc.placements[static_cast<std::size_t>(index_)] = after_;
}

void SetPlacementMetaCmd::undo(EditableTrackDocument& doc) {
    if (index_ < 0 || static_cast<std::size_t>(index_) >= doc.placements.size()) return;
    doc.placements[static_cast<std::size_t>(index_)] = before_;
}

void AddPlacementCmd::redo(EditableTrackDocument& doc) {
    inserted_index_ = static_cast<i32>(doc.placements.size());
    doc.placements.push_back(placement_);
    doc.tri_chunks.push_back(tri_);
}

void AddPlacementCmd::undo(EditableTrackDocument& doc) {
    if (inserted_index_ < 0 || static_cast<std::size_t>(inserted_index_) >= doc.placements.size()) {
        return;
    }
    doc.placements.erase(doc.placements.begin() + inserted_index_);
    if (static_cast<std::size_t>(inserted_index_) < doc.tri_chunks.size()) {
        doc.tri_chunks.erase(doc.tri_chunks.begin() + inserted_index_);
    }
}

void DeletePlacementCmd::redo(EditableTrackDocument& doc) {
    if (index_ < 0 || static_cast<std::size_t>(index_) >= doc.placements.size()) return;
    if (!captured_) {
        saved_placement_ = doc.placements[static_cast<std::size_t>(index_)];
        if (static_cast<std::size_t>(index_) < doc.tri_chunks.size()) {
            saved_tri_ = doc.tri_chunks[static_cast<std::size_t>(index_)];
        }
        if (auto* tr = doc.find_pos_track(index_)) {
            had_pos_ = true;
            saved_pos_ = *tr;
        }
        captured_ = true;
    }
    doc.placements.erase(doc.placements.begin() + index_);
    if (static_cast<std::size_t>(index_) < doc.tri_chunks.size()) {
        doc.tri_chunks.erase(doc.tri_chunks.begin() + index_);
    }
    std::erase_if(doc.pos_tracks, [&](const formats::PosTrack& tr) {
        return static_cast<i32>(tr.object_index) == index_;
    });
    for (auto& tr : doc.pos_tracks) {
        if (static_cast<i32>(tr.object_index) > index_) --tr.object_index;
    }
}

void DeletePlacementCmd::undo(EditableTrackDocument& doc) {
    if (!captured_ || index_ < 0 || static_cast<std::size_t>(index_) > doc.placements.size()) {
        return;
    }
    doc.placements.insert(doc.placements.begin() + index_, saved_placement_);
    doc.tri_chunks.insert(doc.tri_chunks.begin() +
                              std::min<std::ptrdiff_t>(index_, static_cast<std::ptrdiff_t>(doc.tri_chunks.size())),
                          saved_tri_);
    for (auto& tr : doc.pos_tracks) {
        if (static_cast<i32>(tr.object_index) >= index_) ++tr.object_index;
    }
    if (had_pos_) {
        auto copy = saved_pos_;
        copy.object_index = static_cast<u32>(index_);
        doc.pos_tracks.push_back(std::move(copy));
    }
}

void PaintPolygonsCmd::redo(EditableTrackDocument& doc) {
    for (const auto& e : edits_) {
        const i32 sm_idx = doc.ensure_unique_submesh(e.placement_index);
        if (sm_idx < 0) continue;
        auto& polys = doc.submeshes[static_cast<std::size_t>(sm_idx)].polygons;
        if (e.poly_index >= 0 && static_cast<std::size_t>(e.poly_index) < polys.size()) {
            auto& poly = polys[static_cast<std::size_t>(e.poly_index)];
            poly.header = e.new_header;
            poly.page_offset = e.new_page_offset;
            if (e.edit_uvs) {
                poly.tu0 = e.new_uvs[0];
                poly.tv0 = e.new_uvs[1];
                poly.tu1 = e.new_uvs[2];
                poly.tv1 = e.new_uvs[3];
                poly.tu2 = e.new_uvs[4];
                poly.tv2 = e.new_uvs[5];
            }
        }
    }
}

void PaintPolygonsCmd::undo(EditableTrackDocument& doc) {
    for (const auto& e : edits_) {
        if (e.placement_index < 0 ||
            static_cast<std::size_t>(e.placement_index) >= doc.placements.size()) {
            continue;
        }
        const i32 sm_idx = doc.placements[static_cast<std::size_t>(e.placement_index)].submesh_index;
        if (sm_idx < 0 || static_cast<std::size_t>(sm_idx) >= doc.submeshes.size()) continue;
        auto& polys = doc.submeshes[static_cast<std::size_t>(sm_idx)].polygons;
        if (e.poly_index >= 0 && static_cast<std::size_t>(e.poly_index) < polys.size()) {
            auto& poly = polys[static_cast<std::size_t>(e.poly_index)];
            poly.header = e.old_header;
            poly.page_offset = e.old_page_offset;
            if (e.edit_uvs) {
                poly.tu0 = e.old_uvs[0];
                poly.tv0 = e.old_uvs[1];
                poly.tu1 = e.old_uvs[2];
                poly.tv1 = e.old_uvs[3];
                poly.tu2 = e.old_uvs[4];
                poly.tv2 = e.old_uvs[5];
            }
        }
    }
}

void MoveVerticesCmd::redo(EditableTrackDocument& doc) {
    for (const auto& e : edits_) {
        const i32 sm_idx = doc.ensure_unique_submesh(e.placement_index);
        if (sm_idx < 0) continue;
        auto& verts = doc.submeshes[static_cast<std::size_t>(sm_idx)].vertices;
        if (e.vertex_index >= 0 && static_cast<std::size_t>(e.vertex_index) < verts.size()) {
            verts[static_cast<std::size_t>(e.vertex_index)] = e.new_pos;
        }
    }
}

void MoveVerticesCmd::undo(EditableTrackDocument& doc) {
    for (const auto& e : edits_) {
        if (e.placement_index < 0 ||
            static_cast<std::size_t>(e.placement_index) >= doc.placements.size()) {
            continue;
        }
        const i32 sm_idx = doc.placements[static_cast<std::size_t>(e.placement_index)].submesh_index;
        if (sm_idx < 0 || static_cast<std::size_t>(sm_idx) >= doc.submeshes.size()) continue;
        auto& verts = doc.submeshes[static_cast<std::size_t>(sm_idx)].vertices;
        if (e.vertex_index >= 0 && static_cast<std::size_t>(e.vertex_index) < verts.size()) {
            verts[static_cast<std::size_t>(e.vertex_index)] = e.old_pos;
        }
    }
}

void EditTriChunkCmd::redo(EditableTrackDocument& doc) {
    if (index_ >= 0 && static_cast<std::size_t>(index_) < doc.tri_chunks.size()) {
        doc.tri_chunks[static_cast<std::size_t>(index_)] = after_;
    }
}

void EditTriChunkCmd::undo(EditableTrackDocument& doc) {
    if (index_ >= 0 && static_cast<std::size_t>(index_) < doc.tri_chunks.size()) {
        doc.tri_chunks[static_cast<std::size_t>(index_)] = before_;
    }
}

void EditPosTrackCmd::redo(EditableTrackDocument& doc) {
    std::erase_if(doc.pos_tracks, [&](const formats::PosTrack& tr) {
        return static_cast<i32>(tr.object_index) == placement_index_;
    });
    if (has_after_) {
        auto copy = after_;
        copy.object_index = static_cast<u32>(placement_index_);
        copy.frame_count = static_cast<i32>(copy.frames.size());
        doc.pos_tracks.push_back(std::move(copy));
    }
}

void EditPosTrackCmd::undo(EditableTrackDocument& doc) {
    std::erase_if(doc.pos_tracks, [&](const formats::PosTrack& tr) {
        return static_cast<i32>(tr.object_index) == placement_index_;
    });
    if (had_before_) {
        auto copy = before_;
        copy.object_index = static_cast<u32>(placement_index_);
        copy.frame_count = static_cast<i32>(copy.frames.size());
        doc.pos_tracks.push_back(std::move(copy));
    }
}

void EditSubmeshCmd::redo(EditableTrackDocument& doc) {
    const i32 sm_idx = doc.ensure_unique_submesh(placement_index_);
    if (sm_idx >= 0 && static_cast<std::size_t>(sm_idx) < doc.submeshes.size()) {
        doc.submeshes[static_cast<std::size_t>(sm_idx)] = after_;
    }
}

void EditSubmeshCmd::undo(EditableTrackDocument& doc) {
    if (placement_index_ < 0 ||
        static_cast<std::size_t>(placement_index_) >= doc.placements.size()) {
        return;
    }
    const i32 sm_idx = doc.placements[static_cast<std::size_t>(placement_index_)].submesh_index;
    if (sm_idx >= 0 && static_cast<std::size_t>(sm_idx) < doc.submeshes.size()) {
        doc.submeshes[static_cast<std::size_t>(sm_idx)] = before_;
    }
}

void AddGeometryPlacementCmd::redo(EditableTrackDocument& doc) {
    if (inserted_submesh_index_ >= 0 &&
        static_cast<std::size_t>(inserted_submesh_index_) < doc.submeshes.size()) {
        doc.submeshes[static_cast<std::size_t>(inserted_submesh_index_)] = submesh_;
    } else {
        inserted_submesh_index_ = static_cast<i32>(doc.submeshes.size());
        doc.submeshes.push_back(submesh_);
    }
    placement_.submesh_index = inserted_submesh_index_;
    inserted_index_ = static_cast<i32>(doc.placements.size());
    doc.placements.push_back(placement_);
    doc.tri_chunks.push_back(tri_);
}

void AddGeometryPlacementCmd::undo(EditableTrackDocument& doc) {
    if (inserted_index_ >= 0 &&
        static_cast<std::size_t>(inserted_index_) < doc.placements.size()) {
        doc.placements.erase(doc.placements.begin() + inserted_index_);
        if (static_cast<std::size_t>(inserted_index_) < doc.tri_chunks.size()) {
            doc.tri_chunks.erase(doc.tri_chunks.begin() + inserted_index_);
        }
    }
    if (inserted_submesh_index_ >= 0 &&
        static_cast<std::size_t>(inserted_submesh_index_) < doc.submeshes.size()) {
        if (static_cast<std::size_t>(inserted_submesh_index_) + 1 == doc.submeshes.size()) {
            doc.submeshes.pop_back();
            inserted_submesh_index_ = -1;
        } else {
            doc.submeshes[static_cast<std::size_t>(inserted_submesh_index_)].vertices.clear();
            doc.submeshes[static_cast<std::size_t>(inserted_submesh_index_)].polygons.clear();
        }
    }
}

std::vector<VertexEdit> build_seam_locked_vertex_edits(const EditableTrackDocument& doc,
                                                       i32 target_placement, i32 target_vertex,
                                                       i32 dx, i32 dy, i32 dz, bool seam_lock) {
    std::vector<VertexEdit> edits;
    if (target_placement < 0 ||
        static_cast<std::size_t>(target_placement) >= doc.placements.size()) {
        return edits;
    }
    const auto& tp = doc.placements[static_cast<std::size_t>(target_placement)];
    if (tp.submesh_index < 0 || static_cast<std::size_t>(tp.submesh_index) >= doc.submeshes.size()) {
        return edits;
    }
    const auto& tsm = doc.submeshes[static_cast<std::size_t>(tp.submesh_index)];
    if (target_vertex < 0 || static_cast<std::size_t>(target_vertex) >= tsm.vertices.size()) {
        return edits;
    }
    const auto& tv = tsm.vertices[static_cast<std::size_t>(target_vertex)];
    if (!seam_lock || tp.archetype_id >= 100) {
        edits.push_back({target_placement, target_vertex, tv, {tv.x + dx, tv.y + dy, tv.z + dz}});
        return edits;
    }

    const i64 wx = static_cast<i64>(tp.pos_x) + static_cast<i64>(tv.x);
    const i64 wy = static_cast<i64>(tp.pos_y) - static_cast<i64>(tv.y);
    const i64 wz = static_cast<i64>(tp.pos_z) + static_cast<i64>(tv.z);

    for (std::size_t pi = 0; pi < doc.placements.size(); ++pi) {
        const auto& p = doc.placements[pi];
        if (p.archetype_id >= 100 || p.submesh_index < 0 ||
            static_cast<std::size_t>(p.submesh_index) >= doc.submeshes.size()) {
            continue;
        }
        const auto& sm = doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
        for (std::size_t vi = 0; vi < sm.vertices.size(); ++vi) {
            const auto& v = sm.vertices[vi];
            const i64 vx = static_cast<i64>(p.pos_x) + static_cast<i64>(v.x);
            const i64 vy = static_cast<i64>(p.pos_y) - static_cast<i64>(v.y);
            const i64 vz = static_cast<i64>(p.pos_z) + static_cast<i64>(v.z);
            if (std::abs(vx - wx) <= 15 && std::abs(vy - wy) <= 15 && std::abs(vz - wz) <= 15) {
                edits.push_back({static_cast<i32>(pi), static_cast<i32>(vi), v,
                                 {v.x + dx, v.y + dy, v.z + dz}});
            }
        }
    }
    return edits;
}

} // namespace rd::mod_tools
