#ifndef RD_MOD_TOOLS_EDITOR_HELP_HPP
#define RD_MOD_TOOLS_EDITOR_HELP_HPP

#include <array>

namespace rd::mod_tools {

enum class HelpTopic : int {
    move_tool = 0,
    material_paint = 1,
    vertex_sculpt = 2,
    tri_spline = 3,
    pos_anim = 4,
    spline_creator = 5,
    pick_filter = 6,
    cursor_3d = 7,
    prop_palette = 8,
    playtest = 9,
    seam_lock = 10,
    camera = 11,
    save_export = 12,
    geometry_tool = 13,
    count = 14,
};

struct EditorHelpState {
    bool show_tool_guide = true;
    bool pinned = false;
    HelpTopic inspected_topic = HelpTopic::move_tool;
    bool show_manual = false;
    int manual_chapter = 0;
    std::array<char, 64> manual_search{};

    void inspect(HelpTopic topic) noexcept {
        if (topic >= HelpTopic::move_tool && topic < HelpTopic::count) {
            inspected_topic = topic;
            pinned = true;
            show_tool_guide = true;
        }
    }

    void open_manual_chapter(int chapter) noexcept {
        manual_chapter = chapter;
        show_manual = true;
    }
};

const char* help_topic_name(HelpTopic topic) noexcept;
HelpTopic active_tool_to_help_topic(int edit_tool_index) noexcept;
int editor_manual_chapter_count() noexcept;

// Attach a hover tooltip AND optional middle-click Tool Guide inspection to the previous ImGui item.
void attach_item_help(EditorHelpState& help, const char* title, const char* description,
                      const char* shortcut = nullptr, HelpTopic topic = HelpTopic::count);

// Dockable Tool Guide panel showing the active tool or the topic pinned via middle-click.
void draw_tool_guide_panel(EditorHelpState& help, int active_edit_tool);

// Searchable, chapter-indexed in-app Track Editor Manual window (toggled via F2 / Help menu).
void draw_editor_manual_window(EditorHelpState& help);

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_EDITOR_HELP_HPP
