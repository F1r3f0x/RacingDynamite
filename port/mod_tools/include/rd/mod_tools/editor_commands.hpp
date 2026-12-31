#ifndef RD_MOD_TOOLS_EDITOR_COMMANDS_HPP
#define RD_MOD_TOOLS_EDITOR_COMMANDS_HPP

#include <rd/mod_tools/editable_track.hpp>

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace rd::mod_tools {

class IEditorCommand {
  public:
    virtual ~IEditorCommand() = default;
    virtual std::string label() const = 0;
    virtual void redo(EditableTrackDocument& doc) = 0;
    virtual void undo(EditableTrackDocument& doc) = 0;
};

class EditorCommandStack {
  public:
    explicit EditorCommandStack(std::size_t max_depth = 256) : max_depth_(max_depth) {}

    void clear();
    void execute(std::unique_ptr<IEditorCommand> cmd, EditableTrackDocument& doc);
    bool undo(EditableTrackDocument& doc);
    bool redo(EditableTrackDocument& doc);

    bool can_undo() const noexcept { return cursor_ > 0; }
    bool can_redo() const noexcept { return cursor_ < stack_.size(); }
    bool dirty() const noexcept { return cursor_ != saved_cursor_; }
    void mark_saved() noexcept { saved_cursor_ = cursor_; }

    std::string undo_label() const;
    std::string redo_label() const;

  private:
    std::vector<std::unique_ptr<IEditorCommand>> stack_;
    std::size_t cursor_ = 0;
    std::size_t saved_cursor_ = 0;
    std::size_t max_depth_ = 256;
};

class MovePlacementCmd final : public IEditorCommand {
  public:
    MovePlacementCmd(i32 index, i32 old_x, i32 old_y, i32 old_z, i32 new_x, i32 new_y, i32 new_z,
                     bool shift_pos_track = true)
        : index_(index),
          ox_(old_x),
          oy_(old_y),
          oz_(old_z),
          nx_(new_x),
          ny_(new_y),
          nz_(new_z),
          shift_pos_track_(shift_pos_track) {}
    std::string label() const override { return "Move Placement"; }
    void redo(EditableTrackDocument& doc) override;
    void undo(EditableTrackDocument& doc) override;

  private:
    i32 index_;
    i32 ox_, oy_, oz_;
    i32 nx_, ny_, nz_;
    bool shift_pos_track_ = true;
};

class SetPlacementMetaCmd final : public IEditorCommand {
  public:
    SetPlacementMetaCmd(i32 index, EditablePlacement before, EditablePlacement after)
        : index_(index), before_(before), after_(after) {}
    std::string label() const override { return "Edit Placement Metadata"; }
    void redo(EditableTrackDocument& doc) override;
    void undo(EditableTrackDocument& doc) override;

  private:
    i32 index_;
    EditablePlacement before_, after_;
};

class AddPlacementCmd final : public IEditorCommand {
  public:
    AddPlacementCmd(EditablePlacement p, formats::TriChunk tri = {})
        : placement_(p), tri_(tri) {}
    std::string label() const override { return "Add Placement"; }
    void redo(EditableTrackDocument& doc) override;
    void undo(EditableTrackDocument& doc) override;
    i32 inserted_index() const noexcept { return inserted_index_; }

  private:
    EditablePlacement placement_;
    formats::TriChunk tri_;
    i32 inserted_index_ = -1;
};

class DeletePlacementCmd final : public IEditorCommand {
  public:
    explicit DeletePlacementCmd(i32 index) : index_(index) {}
    std::string label() const override { return "Delete Placement"; }
    void redo(EditableTrackDocument& doc) override;
    void undo(EditableTrackDocument& doc) override;

  private:
    i32 index_;
    bool captured_ = false;
    EditablePlacement saved_placement_{};
    formats::TriChunk saved_tri_{};
    bool had_pos_ = false;
    formats::PosTrack saved_pos_{};
};

struct PolygonEdit {
    i32 placement_index = -1;
    i32 poly_index = -1;
    u32 old_header = 0;
    u32 new_header = 0;
    u32 old_page_offset = 0;
    u32 new_page_offset = 0;
    bool edit_uvs = false;
    std::array<i32, 6> old_uvs{}; // tu0, tv0, tu1, tv1, tu2, tv2
    std::array<i32, 6> new_uvs{};
};

class PaintPolygonsCmd final : public IEditorCommand {
  public:
    explicit PaintPolygonsCmd(std::vector<PolygonEdit> edits) : edits_(std::move(edits)) {}
    std::string label() const override { return "Paint Polygons"; }
    void redo(EditableTrackDocument& doc) override;
    void undo(EditableTrackDocument& doc) override;

  private:
    std::vector<PolygonEdit> edits_;
};

struct VertexEdit {
    i32 placement_index = -1;
    i32 vertex_index = -1;
    formats::MshVertex old_pos{};
    formats::MshVertex new_pos{};
};

class MoveVerticesCmd final : public IEditorCommand {
  public:
    explicit MoveVerticesCmd(std::vector<VertexEdit> edits) : edits_(std::move(edits)) {}
    std::string label() const override { return "Sculpt Vertices"; }
    void redo(EditableTrackDocument& doc) override;
    void undo(EditableTrackDocument& doc) override;

  private:
    std::vector<VertexEdit> edits_;
};

class EditTriChunkCmd final : public IEditorCommand {
  public:
    EditTriChunkCmd(i32 index, formats::TriChunk before, formats::TriChunk after)
        : index_(index), before_(before), after_(after) {}
    std::string label() const override { return "Edit .TRI Spline"; }
    void redo(EditableTrackDocument& doc) override;
    void undo(EditableTrackDocument& doc) override;

  private:
    i32 index_;
    formats::TriChunk before_, after_;
};

class EditPosTrackCmd final : public IEditorCommand {
  public:
    EditPosTrackCmd(i32 placement_index, bool had_before, formats::PosTrack before,
                    bool has_after, formats::PosTrack after)
        : placement_index_(placement_index),
          had_before_(had_before),
          before_(std::move(before)),
          has_after_(has_after),
          after_(std::move(after)) {}
    std::string label() const override { return "Edit .POS Animation"; }
    void redo(EditableTrackDocument& doc) override;
    void undo(EditableTrackDocument& doc) override;

  private:
    i32 placement_index_;
    bool had_before_;
    formats::PosTrack before_;
    bool has_after_;
    formats::PosTrack after_;
};

class EditSubmeshCmd final : public IEditorCommand {
  public:
    EditSubmeshCmd(i32 placement_index, formats::MshSubmesh before, formats::MshSubmesh after,
                   std::string desc = "Edit Mesh Geometry")
        : placement_index_(placement_index),
          before_(std::move(before)),
          after_(std::move(after)),
          desc_(std::move(desc)) {}
    std::string label() const override { return desc_; }
    void redo(EditableTrackDocument& doc) override;
    void undo(EditableTrackDocument& doc) override;

  private:
    i32 placement_index_;
    formats::MshSubmesh before_;
    formats::MshSubmesh after_;
    std::string desc_;
};

class AddGeometryPlacementCmd final : public IEditorCommand {
  public:
    AddGeometryPlacementCmd(EditablePlacement p, formats::MshSubmesh submesh,
                            formats::TriChunk tri = {}, std::string desc = "Add Geometry")
        : placement_(p),
          submesh_(std::move(submesh)),
          tri_(tri),
          desc_(std::move(desc)) {}
    std::string label() const override { return desc_; }
    void redo(EditableTrackDocument& doc) override;
    void undo(EditableTrackDocument& doc) override;
    i32 inserted_index() const noexcept { return inserted_index_; }
    i32 inserted_submesh_index() const noexcept { return inserted_submesh_index_; }

  private:
    EditablePlacement placement_;
    formats::MshSubmesh submesh_;
    formats::TriChunk tri_;
    std::string desc_;
    i32 inserted_index_ = -1;
    i32 inserted_submesh_index_ = -1;
};

// Collects all co-located road/static vertices within 16 units of the target world position.
std::vector<VertexEdit> build_seam_locked_vertex_edits(const EditableTrackDocument& doc,
                                                       i32 target_placement, i32 target_vertex,
                                                       i32 dx, i32 dy, i32 dz,
                                                       bool seam_lock = true);

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_EDITOR_COMMANDS_HPP
