#include <rd/mod_tools/editor_help.hpp>

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <string_view>

namespace rd::mod_tools {
namespace {

struct KeyBindingRow {
    const char* input;
    const char* action;
};

struct TopicGuide {
    const char* title;
    const char* summary;
    const char* steps[5];
    KeyBindingRow controls[6];
    const char* tips[3];
    int manual_chapter;
};

bool icontains(std::string_view hay, std::string_view needle) noexcept {
    if (needle.empty()) return true;
    if (needle.size() > hay.size()) return false;
    for (std::size_t i = 0; i + needle.size() <= hay.size(); ++i) {
        bool ok = true;
        for (std::size_t j = 0; j < needle.size(); ++j) {
            if (std::tolower(static_cast<unsigned char>(hay[i + j])) !=
                std::tolower(static_cast<unsigned char>(needle[j]))) {
                ok = false;
                break;
            }
        }
        if (ok) return true;
    }
    return false;
}

constexpr TopicGuide kTopicGuides[static_cast<int>(HelpTopic::count)] = {
    // 0: move_tool
    {
        "Move Tool & 3D Gizmos (Pos / Rot / Scl)",
        "Select any placement in the viewport and translate, rotate, or scale it with the 3D gizmos "
        "(Pos=4, Rot=5, Scl=6), numeric Inspector fields, or the 3D Crosshair.",
        {
            "Left-click a placement in the viewport (or Outliner) to select it.",
            "Switch Gizmo mode in the toolbar or with keys 4 (Pos), 5 (Rot), 6 (Scl).",
            "Pos: drag X/Y/Z arrows or 2-axis squares (Blue=XY, Green=XZ, Red=YZ). Rot: drag X/Y/Z rings (Shift = 15 deg snap).",
            "Scl: drag X/Y/Z cube handles, 2-axis squares, or the white center cube for uniform XYZ scale (Shift = 0.1x snap).",
            "Release to commit an undoable edit (Ctrl+Z / Ctrl+Y) and rebuild .SRF, or press Esc to cancel mid-drag.",
        },
        {
            {"4 / 5 / 6", "Switch 3D Gizmo: Translate (Pos) / Rotate (Rot) / Scale (Scl)"},
            {"Drag Arrows / Squares", "Translate or Scale along 1 axis or 2 axes (Center cube = uniform)"},
            {"Drag X/Y/Z Rings", "Rotate around axis (Shift = 15 deg snap, Esc = cancel)"},
            {"Ctrl+D / Del", "Duplicate (at 3D Cursor if moved) / Delete selected"},
            {"F", "Focus camera on selected placement"},
            {nullptr, nullptr},
        },
        {
            "Moving a .POS-animated prop (like the CANADA tractor) automatically shifts all of its keyframes together.",
            "Enable Grid Snap (16/64/128/256) in the Inspector for aligned prop placement.",
            "If you keep hitting road geometry instead of props, switch Pick Filter to Props.",
        },
        3,
    },
    // 1: material_paint
    {
        "Material Painter",
        "Paint surface grip materials, polygon opcodes, and texture pages onto individual track "
        "triangles by left-clicking in the viewport.",
        {
            "Choose a Material (e.g. 0: Asphalt, 2: Dirt, 6: Ice, 80: Solid Wall) in the Inspector.",
            "Pick a Texture Page, then click a tile on the 256x256 atlas preview (or click Pick Brush from Poly) to preview the exact sub-texture.",
            "Choose Sub-Tex Grid (Keep UVs, Full 1x1, 2x2, or 4x4) and optionally adjust Opcode.",
            "Left-click any triangle in the viewport to paint Material, Texture Page, and UVs (Ctrl+Z undoable).",
            nullptr,
        },
        {
            {"LMB Click", "Paint hovered triangle with selected Material/Opcode/Tex Page"},
            {"Ctrl+Z / Ctrl+Y", "Undo / Redo painted polygons"},
            {"View -> Material Tint", "Overlay color-coded drivable/off-road/wall materials"},
            {nullptr, nullptr},
            {nullptr, nullptr},
            {nullptr, nullptr},
        },
        {
            "Materials 0..29 are drivable; 10..19 enable raised bridge/overpass terrain; 40..79 are off-road; >= 80 trigger wall collision.",
            "Switch Pick Filter to Road so nearby props do not block road triangles.",
            nullptr,
        },
        5,
    },
    // 2: vertex_sculpt
    {
        "Vertex Sculpt",
        "Raise, lower, or pull individual mesh vertices to reshape hills, ramps, banking, and "
        "track borders while keeping chunk seams airtight.",
        {
            "Left-click a track surface in the viewport to select the nearest vertex (shows the 3D Vertex Translate Gizmo).",
            "Drag the gizmo arrows (X/Y/Z) or 2-axis squares (XY/XZ/YZ) to move the vertex freely in 3D space.",
            "Keep SeamLock enabled so adjacent road chunk vertices within 16 units move together.",
            "Or use Raise (+Y) / Lower (-Y) or Move Vertex to 3D Cursor in the Inspector.",
            nullptr,
        },
        {
            {"LMB Click", "Pick nearest vertex on clicked triangle"},
            {"Drag Gizmo", "Move vertex along X/Y/Z arrows or XY/XZ/YZ planes"},
            {"Raise / Lower", "Move selected vertex (+SeamLock neighbors) vertically"},
            {"Move Vertex -> Cursor", "Pull vertex to the 3D Crosshair position"},
            {"SeamLock Checkbox", "Keep shared chunk boundary vertices stitched"},
            {nullptr, nullptr},
        },
        {
            "Open drivable edges separated by >= 16 units become invisible rebound walls! Keep SeamLock ON for road seams.",
            "Turn on View -> Auto-Derived Wall Edges to inspect red wall edges live.",
            "Keep drivable elevation below Y = 1800 (the engine's vertical reset ceiling).",
        },
        6,
    },
    // 3: tri_spline
    {
        "AI Splines (.TRI)",
        "Inspect and tune per-chunk AI racing gates (left/right rail vertices, grip hint tag, and "
        "split/fork mode) stored in the track's .TRI file.",
        {
            "Enable View -> AI .TRI Spline Rails to visualize AI gates and 18u inset corridors.",
            "Select a road chunk (tag 0..8) in the viewport or Outliner.",
            "Edit AI Tag (grip/braking hint), Rail0 Vertex, Rail1 Vertex, and Split (0/1/2) in Inspector.",
            "Press F5 with AI Opponents enabled to verify AI cars navigate the updated gates cleanly.",
            nullptr,
        },
        {
            {"View -> AI .TRI Rails", "Show left/right AI spline rails and inset sightline corridor"},
            {"Rail0 / Rail1", "Local vertex indices defining the left and right gate posts"},
            {"Split (0/1/2)", "0 = single span, 1/2 = split gate for forks"},
            {nullptr, nullptr},
            {nullptr, nullptr},
            {nullptr, nullptr},
        },
        {
            "AI sightlines look up to 6 gates ahead with an 18-unit inset from each rail vertex.",
            "Use Pick Filter -> Road when selecting road chunks to edit their .TRI data.",
            nullptr,
        },
        7,
    },
    // 4: pos_anim
    {
        "Animations (.POS)",
        "View and edit cyclic 36 Hz per-tick keyframe paths (trains, tractors, windmills, hazards) "
        "attached to placements in the .POS file.",
        {
            "Enable View -> .POS Animation Paths to see cyan animation paths in 3D.",
            "Select a placement (e.g. CANADA tractor #208, tag 300) and scroll to .POS Keyframe Track.",
            "Scrub Frame and edit KF Pos, or middle-click the viewport and click Move Frame / Add Keyframe at 3D Cursor.",
            "For static props, click Create .POS Track (Here -> 3D Cursor) to start a 2-keyframe path.",
            "Click Resume or Step in the toolbar to watch the animation advance.",
        },
        {
            {"View -> .POS Paths", "Draw cyan animation keyframe paths in the viewport"},
            {"Frame Slider", "Select which keyframe index to inspect or edit"},
            {"Move/Add at Cursor", "Place or append a keyframe at the 3D Crosshair"},
            {"Resume / Step", "Preview live 36 Hz animation or advance 1 tick"},
            {nullptr, nullptr},
            {nullptr, nullptr},
        },
        {
            "The engine steps 1 keyframe per ~28 ms tick (36 Hz) with no runtime tweening, so smooth motion uses closely spaced frames.",
            "Dragging an animated prop with the Move gizmo shifts ALL of its .POS keyframes together.",
            nullptr,
        },
        7,
    },
    // 5: spline_creator
    {
        "Spline Track Creator",
        "Build brand-new custom circuits from a closed 3D Catmull-Rom road ribbon with width, "
        "banking, materials, shortcuts, and theme props.",
        {
            "Start from Oval, Figure-8, or Forked template (File menu or Inspector buttons).",
            "Choose a Retail Theme (0..6) to borrow its textures, palette, sky, and prop library.",
            "Middle-click the viewport to place the 3D Crosshair, then click Insert at 3D Cursor or Move Node to 3D Cursor.",
            "Click any item in Prop Palette to place persistent Spline Props at the 3D Crosshair.",
            "Press F5 to playtest immediately, Ctrl+S to save, or Bake to edit individual triangles.",
        },
        {
            {"Insert / Move @ Cursor", "Add or reposition mainline spline nodes at the 3D Crosshair"},
            {"Add Shortcut @ Cursor", "Create a fork/shortcut passing through the 3D Crosshair"},
            {"Prop Palette Click", "Append a persistent Spline Prop at the 3D Crosshair"},
            {"Bake to Editable", "Convert spline project into a retail-style editable track"},
            {nullptr, nullptr},
            {nullptr, nullptr},
        },
        {
            "Adjacent spline chunks emit bit-identical seam vertices (0-unit gap) so walls never appear across the road.",
            "Keep sampled chunks <= 440 by raising Chunk Length on very large loops.",
            nullptr,
        },
        8,
    },
    // 6: pick_filter
    {
        "Pick Filter (All / Props / Road)",
        "Control which object classes respond to hover highlights and left-click selection in the "
        "Scene Viewport.",
        {
            "All: select both road chunks and standalone props; props show subtle full-geometry highlights.",
            "Props: ignore road geometry completely and enable padded click boxes for tiny cones and markers.",
            "Road: ignore props so they never get in the way while painting or sculpting road chunks.",
            nullptr,
            nullptr,
        },
        {
            {"Hover", "Highlights all geometry of the pickable object in bright cyan"},
            {"LMB Click", "Selects the hovered object (highlighted in gold/amber)"},
            {"MMB Click", "Always picks All geometry so the 3D Crosshair snaps to the road"},
            {nullptr, nullptr},
            {nullptr, nullptr},
            {nullptr, nullptr},
        },
        {
            "On retail tracks, roadside cliffs, start gantries, and fences are often baked into road chunks (tag 0..8) rather than separate props.",
            "Standalone props have Archetype Tag >= 150 (obstacles 150..199, scenery 200, hazards 300..349, emitters/audio 350+).",
            "Turn on View -> .PLC Markers to see color-coded crosses on every standalone object.",
        },
        2,
    },
    // 7: cursor_3d
    {
        "3D Crosshair (Cursor)",
        "A precision 3D placement target set by middle-clicking anywhere in the viewport. Every "
        "placeable tool can spawn, move, or drop at the 3D Crosshair.",
        {
            "Middle-click (< 5 px drag) any surface in the viewport to snap the cyan/pink 3D Crosshair there.",
            "Middle-drag (>= 5 px) still pans the camera without moving the crosshair.",
            "Use the crosshair to spawn Props, Move/Duplicate placements, pull Vertices, place .POS keyframes, add Spline nodes, or Drop Car in Playtest.",
            nullptr,
            nullptr,
        },
        {
            {"MMB Click", "Place 3D Crosshair on picked surface (or current Y plane in empty space)"},
            {"MMB Drag", "Pan camera without moving the 3D Crosshair"},
            {"Prop Palette -> Focus", "Fly camera to the 3D Crosshair"},
            {"Inspector -> Snap Here", "Move 3D Crosshair to the selected placement"},
            {nullptr, nullptr},
            {nullptr, nullptr},
        },
        {
            "Props (tag >= 150) automatically base-snap onto the crosshair (pos_y = cursor_y + max_local_y) so they sit flush on the ground.",
            "Toggle visibility under View -> 3D Cursor (MMB Click).",
            nullptr,
        },
        1,
    },
    // 8: prop_palette
    {
        "Prop Palette & Previews",
        "Visual card grid of deduplicated props from the active retail theme (80x80 textured 3/4 "
        "previews, plus procedural icons for invisible sound/emitter markers).",
        {
            "Middle-click the viewport to place the 3D Crosshair where you want the prop.",
            "Filter props by category (All, Obst, Scen, Haz, Emit) or search by tag/name.",
            "Click any prop card to spawn it at the 3D Crosshair with automatic ground base-snapping.",
            "In Spline mode, clicked props are added to Spline Props so they survive spline recompiles.",
            nullptr,
        },
        {
            {"LMB on Card", "Spawn prop at the 3D Crosshair (auto-selects new prop)"},
            {"Category Pills", "Filter Obstacles (150+), Scenery (200/250), Hazards (300+), Emitters (350+)"},
            {"Search Box", "Filter by archetype tag number or category name"},
            {nullptr, nullptr},
            {nullptr, nullptr},
            {nullptr, nullptr},
        },
        {
            "Identical meshes in a retail track are grouped into one card showing 'xN' instance count.",
            "Stay within the 1,500-slot spatial budget shown in Validation & Diagnostics (~500-550 .PLC slots safe).",
            nullptr,
        },
        4,
    },
    // 9: playtest
    {
        "Playtest & Live Simulation",
        "Drive your edited or spline track immediately inside the viewport at locked 1.0x retail "
        "36 Hz physics speed with smooth high-FPS interpolation.",
        {
            "Press F5 (or click Play (F5)) to recompile and start driving immediately.",
            "Drive with Arrow keys or WASD while the Scene Viewport is hovered/focused.",
            "Click Drop @ Cursor (or Playtest -> Drop Car at 3D Cursor / Camera) to teleport your car to any spot on the track.",
            "Press F5 again to stop Playtest and restore your exact Edit Mode camera.",
            nullptr,
        },
        {
            {"F5 / Play Button", "Toggle instant Playtest (compiles .SRF in ~1-3 ms)"},
            {"Drop @ Cursor", "Drop car at 3D Crosshair aligned to nearest road heading"},
            {"Pause / Resume", "Freeze or run live 36 Hz simulation in Edit Mode"},
            {"Step", "Advance exactly 1 race tick (28 ms) while paused"},
            {"Playtest -> AI Opponents", "Toggle AI cars during Playtest"},
            {nullptr, nullptr},
        },
        {
            "Playtest uses EnhancedClock::accumulate_race_ns() + InterpolationState so physics always run at 1.0x speed regardless of monitor refresh rate.",
            "F1 toggles the Original 320x200 software preview inside the viewport.",
            nullptr,
        },
        9,
    },
    // 10: seam_lock
    {
        "Seam-Lock (Vertex Stitching)",
        "Automatically moves co-located road/world boundary vertices across adjacent chunks within "
        "16 units together when sculpting.",
        {
            "Leave SeamLock checked whenever sculpting road chunks (tag < 100).",
            "Uncheck SeamLock only if you intentionally want to separate a single chunk edge.",
            "Check Validation & Diagnostics -> Seam gaps to verify zero accidental 16..48u gaps.",
            nullptr,
            nullptr,
        },
        {
            {"SeamLock Checkbox", "Toggle co-located boundary vertex locking (within 16u)"},
            {"View -> Open Walls", "Visualize red auto-derived wall edges"},
            {nullptr, nullptr},
            {nullptr, nullptr},
            {nullptr, nullptr},
            {nullptr, nullptr},
        },
        {
            "Racing Dynamite derives wall collisions automatically from open drivable edges that do not match an adjacent reversed edge within 16 units.",
            "A 16+ unit tear between road chunks creates an invisible wall across the track.",
            nullptr,
        },
        6,
    },
    // 11: camera
    {
        "Viewport Camera Controls",
        "Navigate 3D tracks using Free-Fly (1), Orbit (2), or Top-Down (3) modes with full 64-bit "
        "Hor+ projection matching the Enhanced race renderer.",
        {
            "Hold Right Mouse Button (RMB) and move mouse to look around; WASD + Q/E (or Space/C) to fly.",
            "Hold Left Shift for fast fly speed or Left Ctrl for slow precision movement.",
            "Hold Alt + Left Mouse Button to orbit; Middle-drag (>= 5 px) to pan; Mouse Wheel to zoom/speed.",
            "Press F to focus on the selected placement, or double-click any row in Outliner (.PLC).",
            nullptr,
        },
        {
            {"1 / 2 / 3", "Switch Camera: Free-Fly / Orbit / Top-Down"},
            {"RMB + WASD / QE", "Free-fly look and movement (Shift fast, Ctrl slow)"},
            {"Alt + LMB Drag", "Orbit camera around focus point"},
            {"MMB Drag / Wheel", "Pan camera / Zoom or adjust fly speed"},
            {"F", "Focus camera on selected placement"},
            {nullptr, nullptr},
        },
        {
            "Your Edit Mode camera pose is automatically saved when entering Playtest (F5) and restored when you exit Playtest.",
            nullptr,
            nullptr,
        },
        1,
    },
    // 12: save_export
    {
        "Saving Overlays & Native Export",
        "Save edits non-destructively into your profile's tracks/ folder without ever modifying "
        "retail assets, or export standalone native track files.",
        {
            "Press Ctrl+S (or File -> Save Overlay) to atomically save into <profile>/tracks/<id>/.",
            "Saved overlays appear in Track Browser -> Saved Profile Overlays and in Enhanced Settings -> CUSTOM TRACKS.",
            "To export standalone .PLC/.MSH/.SRF/.TRI/.POS files, enter a folder outside retail data and click Export.",
            nullptr,
            nullptr,
        },
        {
            {"Ctrl+S", "Save non-destructive track overlay to <profile>/tracks/<id>/"},
            {"Track Browser", "Load retail base tracks or saved profile overlays"},
            {"Export Dir", "Write standalone native files (blocks retail data directory)"},
            {nullptr, nullptr},
            {nullptr, nullptr},
            {nullptr, nullptr},
        },
        {
            "Retail assets under data/ are strictly read-only. Custom overlays are automatically bypassed in Original Edition, LAN, and .GST ghost trials.",
            "All untouched files (.TEX, .COL, .TAB, .SHD, .PAN, SOUND/) pass through from the retail base track.",
            nullptr,
        },
        9,
    },
    // 13: geometry_tool
    {
        "Geometry Tool (Bridge, Copy & Snap)",
        "Select and copy faces, quickly drop a rectangular face and drag-snap its corners to existing "
        "geometry, Auto-Bridge gaps between road chunks, or plot arbitrary triangles/quads/strips.",
        {
            "Select, Move & Copy Faces: click faces (Shift+LMB to multi-select), drag the 3D Translate Gizmo (or click Move Faces -> 3D Cursor) to move the entire group, or Ctrl+C / Ctrl+V / Ctrl+D to copy and paste.",
            "Quick Drop & Snap: click Drop Rect Face (or press R) to drop a quad in Grab Verts mode; use the 3D Vertex Gizmo (arrows/squares) to move corners freely anywhere, or drag a cyan center cross to magnetically snap onto an existing vertex.",
            "Auto-Bridge Gap: select Chunk A -> Set A, select Chunk B -> Set B, then click Auto-Bridge Gap (A -> B).",
            "Plot Arbitrary Geometry: switch to Plot Points, click corners with magnetic vertex snapping, then Commit (Enter).",
            "Edit Selected Mesh: Flip Winding, Subdivide (1 -> 4), Delete Polygon(s), or Weld Vertex (64u).",
        },
        {
            {"LMB / Shift+LMB", "Select face / multi-select faces (Select Faces mode)"},
            {"Ctrl+C / Ctrl+V / Ctrl+D", "Copy / Paste @ 3D Cursor / Duplicate selected faces"},
            {"R", "Quick Drop Rectangular Face at 3D Cursor (or view center)"},
            {"Drag Gizmo / Center Cross", "Free 3D axis/plane vertex move / Magnetic snap to existing vertices"},
            {"Esc / Backspace / Enter", "Cancel drag or clear selection / Undo plot point / Commit plot"},
            {nullptr, nullptr},
        },
        {
            "New Drivable (tag=50) is fully drivable and cancels < 16u seam walls without disrupting build_road_sequence() chaining.",
            "Snapping all 4 corners of a dropped rectangular face onto adjacent road corners creates a 0u airtight seam (zero invisible walls).",
            "Enable View -> Auto-Derived Wall Edges to confirm your bridge or snapped quad leaves zero red seam walls.",
        },
        6,
    },
};

struct ManualChapter {
    const char* title;
    const char* search_keywords;
};

constexpr ManualChapter kManualChapters[] = {
    {"1. Quick Start & Workspace", "start layout dock browser outliner inspector reset panel"},
    {"2. Camera & 3D Crosshair", "camera fly orbit top-down wasd pan zoom mmb cursor crosshair 3d"},
    {"3. Picking, Filter & Highlights", "pick filter all props road hover highlight geometry marker plc"},
    {"4. Move Tool & 3D Gizmo", "move gizmo axis square xy xz yz snap duplicate ctrl+d"},
    {"5. Prop Palette & Archetype Tags", "prop palette preview thumbnail tag archetype 150 200 250 300 350 400"},
    {"6. Material Painter", "material paint asphalt dirt mud snow ice water bridge wall opcode texture page"},
    {"7. Vertex Sculpt, Geometry & Seam-Lock", "vertex sculpt geometry bridge gap primitive ramp box plot snap weld flip subdivide delete seam lock wall edge 16 units"},
    {"8. AI Splines (.TRI) & Animations (.POS)", "tri ai spline rail split pos animation keyframe path frame"},
    {"9. Spline Track Creator", "spline creator oval figure8 forked ribbon node shortcut bake prop"},
    {"10. Playtest, Saving & Custom Tracks", "playtest f5 36hz drop car save overlay profile custom tracks export"},
    {"11. Diagnostics, Limits & Shortcuts", "diagnostics limits 1500 1800 bounds shortcuts keyboard mouse reference"},
};

constexpr int kChapterCount = static_cast<int>(sizeof(kManualChapters) / sizeof(kManualChapters[0]));

void draw_kv_table(const char* id, const char* col0, const char* col1,
                   const KeyBindingRow* rows, std::size_t count) {
    if (ImGui::BeginTable(id, 2,
                          ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn(col0, ImGuiTableColumnFlags_WidthFixed, 175.0f);
        ImGui::TableSetupColumn(col1, ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();
        for (std::size_t i = 0; i < count; ++i) {
            if (!rows[i].input) break;
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(ImVec4(0.45f, 0.90f, 1.0f, 1.0f), "%s", rows[i].input);
            ImGui::TableSetColumnIndex(1);
            ImGui::TextWrapped("%s", rows[i].action);
        }
        ImGui::EndTable();
    }
}

void draw_manual_chapter_body(int chapter) {
    const ImVec4 hdr_col(1.0f, 0.85f, 0.35f, 1.0f);
    const ImVec4 tip_col(0.45f, 0.92f, 0.65f, 1.0f);

    switch (chapter) {
    case 0: // Quick Start & Workspace
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.30f, 1.0f), "Status: Work in Progress (WIP)");
        ImGui::TextWrapped(
            "Core viewing, editing, playtesting, and overlay saving are functional, while features such as "
            "expanded .POS animation authoring and additional QoL improvements are still in progress.");
        ImGui::Spacing();
        ImGui::TextWrapped(
            "The Track Editor lets you inspect retail tracks, edit geometry/materials/props/animations, "
            "or build brand-new spline circuits — and drive them immediately inside the viewport with F5.");
        ImGui::Spacing();
        ImGui::TextColored(hdr_col, "Workspace Panels");
        ImGui::BulletText("Scene Viewport: Live OpenGL 3D view, toolbar, Pick Filter, 3D Crosshair, and Playtest.");
        ImGui::BulletText("Track Browser: Open any of the 7 retail tracks (read-only base) or your saved overlays.");
        ImGui::BulletText("Outliner (.PLC): Searchable list of every placement (double-click any row to fly there).");
        ImGui::BulletText("Inspector: Edit the selected placement, polygon, vertex, .TRI AI gate, .POS frames, or Spline.");
        ImGui::BulletText("Textures & Props: Texture page picker for painting and visual Prop Palette cards.");
        ImGui::BulletText("Validation & Diagnostics: Real-time .PLC slot budget, world bounds, Y ceiling, and seam gaps.");
        ImGui::BulletText("Tool Guide: Live help for the active tool — or middle-click any button to inspect it.");
        ImGui::Spacing();
        ImGui::TextColored(tip_col, "Tip: Use View -> Reset Workspace Layout anytime if you want to restore default docking.");
        break;

    case 1: // Camera & 3D Crosshair
        ImGui::TextWrapped(
            "The viewport camera supports Free-Fly (1), Orbit (2), and Top-Down (3) modes using the exact "
            "64-bit Hor+ projection of the Enhanced Edition race renderer.");
        ImGui::Spacing();
        {
            static constexpr KeyBindingRow kCamRows[] = {
                {"1 / 2 / 3", "Switch between Free-Fly, Orbit, and Top-Down camera modes"},
                {"RMB Drag", "Look around (Free-Fly yaw/pitch)"},
                {"W A S D", "Fly forward / left / backward / right"},
                {"E / Space", "Move camera up"},
                {"Q / C", "Move camera down"},
                {"Left Shift / Ctrl", "Boost speed / Slow precision speed"},
                {"Alt + LMB Drag", "Orbit around focus point"},
                {"MMB Drag (>= 5 px)", "Pan camera parallel to screen"},
                {"Mouse Wheel", "Zoom / adjust fly speed"},
                {"F", "Focus camera on selected placement"},
            };
            draw_kv_table("ManCamTbl", "Input", "Action", kCamRows, std::size(kCamRows));
        }
        ImGui::Spacing();
        ImGui::TextColored(hdr_col, "The 3D Crosshair (Middle-Click)");
        ImGui::TextWrapped(
            "Middle-clicking (< 5 px movement) anywhere in the Scene Viewport places the cyan/pink 3D Crosshair "
            "onto the clicked surface (or onto the current Y plane if clicking empty sky). Every placeable tool "
            "works with the 3D Crosshair:");
        ImGui::BulletText("Prop Palette: Clicking a prop spawns it at the crosshair (base-snapped onto the ground).");
        ImGui::BulletText("Move & Duplicate: Move to 3D Cursor, Edit -> Duplicate at 3D Cursor, and smart Ctrl+D.");
        ImGui::BulletText("Vertex Sculpt: Move Vertex to 3D Cursor (respecting SeamLock).");
        ImGui::BulletText(".POS Animations: Create .POS Track (Here -> 3D Cursor), Add Keyframe, or Move Frame.");
        ImGui::BulletText("Spline Creator: Insert Node at 3D Cursor, Move Node, and Add Shortcut via 3D Cursor.");
        ImGui::BulletText("Playtest: Drop Car at 3D Cursor (or toolbar Drop @ Cursor) with auto road heading.");
        break;

    case 2: // Picking, Filter & Highlights
        ImGui::TextWrapped(
            "Use the Pick Filter in the Scene Viewport toolbar (Pick: All | Props | Road) to choose what "
            "hover highlights and left-clicks target.");
        ImGui::Spacing();
        ImGui::BulletText("All: Pick any road chunk or standalone prop. Standalone props show a subtle full-geometry wireframe.");
        ImGui::BulletText("Props: Ignores road/world chunks (tag < 150) and enables padded hit boxes for small cones & markers.");
        ImGui::BulletText("Road: Ignores props (tag >= 150) so you can paint or sculpt road surfaces cleanly.");
        ImGui::Spacing();
        ImGui::TextColored(hdr_col, "Full-Geometry Highlighting");
        ImGui::BulletText("Hovering any pickable object lights up ALL of its triangles and edges in bright cyan.");
        ImGui::BulletText("The selected object stays highlighted in gold/amber (and moves live while dragging the gizmo).");
        ImGui::BulletText("Toggle View -> Highlight Selectable Geometry or View -> .PLC Markers anytime.");
        ImGui::Spacing();
        ImGui::TextColored(tip_col,
                           "Why did clicking a roadside tree or fence select the road? In retail tracks, many roadside "
                           "cliffs, fences, start gantries, and buildings are baked into the road chunk submeshes (tag 0..8). "
                           "Only standalone .PLC entries (tag >= 150) are separate props.");
        break;

    case 3: // Move Tool & 3D Gizmo
        ImGui::TextWrapped(
            "In Move mode, selecting a placement displays a 3D Translate Gizmo at the object's live position.");
        ImGui::Spacing();
        {
            static constexpr KeyBindingRow kGizmoRows[] = {
                {"Red / Green / Blue Arrow", "Drag along a single axis: X (red), Y (green), or Z (blue)"},
                {"Blue Square (XY)", "Drag simultaneously on X and Y (locks Z)"},
                {"Green Square (XZ)", "Drag simultaneously on X and Z (ground plane, locks Y)"},
                {"Red Square (YZ)", "Drag simultaneously on Y and Z (locks X)"},
                {"Grid Snap (Inspector)", "Snap dragged coordinates to Off, 16, 64, 128, or 256 units"},
                {"Ctrl+D", "Duplicate at 3D Crosshair (if >= 32u away), else offset (+128, 0, +128)"},
                {"Delete", "Delete selected placement (undoable with Ctrl+Z)"},
            };
            draw_kv_table("ManGizmoTbl", "Handle / Key", "Behavior", kGizmoRows, std::size(kGizmoRows));
        }
        ImGui::Spacing();
        ImGui::TextColored(tip_col,
                           "Animated .POS props (such as the CANADA tractor or train) shift ALL of their .POS "
                           "keyframes together when moved, and restore them cleanly on Ctrl+Z.");
        break;

    case 4: // Prop Palette & Archetype Tags
        ImGui::TextWrapped(
            "Every placement in a track's .PLC file carries an Archetype Tag (bits 0..11 of model_type) "
            "that tells the engine whether it is road geometry, a knockable obstacle, scenery, a hazard, "
            "an emitter, or an ambient 3D sound.");
        ImGui::Spacing();
        {
            static constexpr KeyBindingRow kTagRows[] = {
                {"0", "Start / Finish road chunk"},
                {"1", "Direction road chunk (sets race forward direction)"},
                {"2", "Standard mainline road chunk"},
                {"3 / 4 / 5 / 6", "Fork entry / alternate branch / merge road chunks"},
                {"7", "Paired jump ramp / landing chunk"},
                {"8", "Auxiliary road / shortcut chunk"},
                {"50", "Static drivable world geometry (not chained into road sequence)"},
                {"150 .. 199", "Knockable obstacles & checkpoints (cones, barrels, crates, signs)"},
                {"200", "Static scenery props (trees, rocks, huts, structures)"},
                {"250", "Animated UV surface props (flowing water, conveyors)"},
                {"300 .. 349", "Dynamic hazards & moving obstacles (trains, tractors, boulders)"},
                {"350 .. 359", "Particle / light / flare emitters"},
                {"400 .. 499", "3D ambient sound emitters (referencing LEVELS/<TRACK>/SOUND/)"},
            };
            draw_kv_table("ManTagTbl", "Archetype Tag", "Meaning in Engine", kTagRows, std::size(kTagRows));
        }
        ImGui::Spacing();
        ImGui::TextWrapped(
            "The Prop Palette automatically deduplicates identical meshes in the current retail theme, "
            "renders 80x80 textured 3/4 previews (or procedural icons for invisible sound/emitter markers), "
            "and base-snaps spawned props onto the 3D Crosshair.");
        break;

    case 5: // Material Painter
        ImGui::TextWrapped(
            "Each polygon in a .MSH submesh stores a surface material ID in the upper 16 bits of its header "
            "(header >> 16), an 8-bit rendering opcode in the low byte, and a texture page offset.");
        ImGui::Spacing();
        {
            static constexpr KeyBindingRow kMatRows[] = {
                {"0 / 1", "Asphalt / Asphalt Alt (high grip drivable)"},
                {"2 / 3", "Dirt / Mud (lower grip + dust/mud effects)"},
                {"4", "Grass / Rough drivable"},
                {"5 / 6", "Snow / Ice (slippery)"},
                {"7", "Water (triggers splash particles)"},
                {"10 / 11", "Bridge Deck / Raised Road (sets raised_terrain for overpasses)"},
                {"40 / 50", "Off-Road / Deep Off-Road (> 5 grounded ticks triggers wreck recovery)"},
                {"80", "Solid Wall (triggers rebound wall collision)"},
            };
            draw_kv_table("ManMatTbl", "Material ID", "Physics & Effect", kMatRows, std::size(kMatRows));
        }
        ImGui::Spacing();
        ImGui::TextColored(hdr_col, "Polygon Render Opcodes");
        {
            static constexpr KeyBindingRow kOpRows[] = {
                {"0x11: Opaque Textured", "Standard solid textured triangle (.TAB lighting)"},
                {"0x12: Cutout (Alpha Key 0)", "Palette index 0 is transparent (trees, fences, signs)"},
                {"0x13: Translucent (.SHD)", "Alpha-blended textured triangle (water, glass, glow)"},
                {"0x15: Opaque Priority", "Opaque textured decal with -80 depth bias (road stripes/markings)"},
                {"0x16: Cutout Priority", "Cutout textured decal with -80 depth bias"},
                {"0x17: Translucent Priority", "Translucent textured decal with -80 depth bias"},
            };
            draw_kv_table("ManOpTbl", "Opcode", "Rendering Behavior", kOpRows, std::size(kOpRows));
        }
        ImGui::Spacing();
        ImGui::TextWrapped(
            "Select the Paint tool, choose Material / Opcode / Tex Page, click a 4x4 (64x64) or 2x2 (128x128) "
            "tile on the atlas preview (or click Pick Brush from Poly), and left-click any triangle in the viewport. "
            "Turn on View -> Surface Material Tint to inspect.");
        break;

    case 6: // Vertex Sculpt & Seam-Lock
        ImGui::TextWrapped(
            "Use the Sculpt tool to select vertices on any submesh and raise/lower them or pull them directly "
            "to the 3D Crosshair.");
        ImGui::Spacing();
        ImGui::TextColored(hdr_col, "Why Seam-Lock Matters");
        ImGui::TextWrapped(
            "Racing Dynamite has NO separate wall file on disk. Instead, when a car approaches a barrier, "
            "RacerPhysics::collect_edges() collects nearby drivable triangles and cancels shared reversed edges "
            "whose endpoints match within 16 units. Any unpaired open edge becomes a solid 2D rebound wall.");
        ImGui::BulletText("With SeamLock ON (default), moving a road boundary vertex moves all co-located neighbor vertices within 16u.");
        ImGui::BulletText("Enable View -> Auto-Derived Wall Edges to see the exact red walls the physics engine computes.");
        ImGui::BulletText("Watch Validation & Diagnostics -> Seam gaps for warnings about 16..48u tears.");
        ImGui::Spacing();
        ImGui::TextColored(hdr_col, "Geometry Tool (Geo): Face Copy, Quick Rect Snap & Auto-Bridge");
        ImGui::TextWrapped(
            "Switch to the Geo tool in the viewport toolbar to copy faces, quickly drop and snap rectangular "
            "faces, or auto-bridge road gaps using your active Material Painter brush.");
        ImGui::BulletText("Select, Move & Copy Faces: in Select Faces mode, click a face or Shift+LMB to multi-select faces (highlighted magenta). Drag the 3D Translate Gizmo at the group center (or click Move Faces -> 3D Cursor) to move all selected faces together, or use Ctrl+C / Ctrl+V / Ctrl+D (Copy / Paste @ Cursor / Duplicate).");
        ImGui::BulletText("Quick Drop Rect & Grab Verts: click Drop Rect Face (or press R) to drop a 4-vertex quad aligned to camera yaw; in Grab Verts mode, use the 3D Vertex Translate Gizmo (X/Y/Z arrows + XY/XZ/YZ squares) to move vertices freely anywhere in 3D space without snapping, or drag a cyan center cross to magnetically snap onto existing mesh vertices (lime-green snap box; Shift = vertical Y, Esc = cancel).");
        ImGui::BulletText("Auto-Bridge Gap: pick Chunk A and Chunk B (Set A / Set B), optionally toggle Side Walls (Mat 80), and click Auto-Bridge Gap to stitch their facing open edges with 0u seams.");
        ImGui::BulletText("Spawn Primitives & Plot Points: spawn Road Quad / Ramp / Box at the 3D Crosshair, or switch to Plot Points to plot Triangles, Quads, or Quad Strips with vertex snapping (Backspace removes last point, Enter commits).");
        ImGui::BulletText("Storage Targets & Mesh Edits: New Drivable (tag=50), New Scenery (tag=200), or Append to Selected; Flip Winding, Subdivide (1 -> 4), Delete Polygon(s), and Weld Vertex (<= 64u).");
        break;

    case 7: // AI Splines (.TRI) & Animations (.POS)
        ImGui::TextColored(hdr_col, "AI Spline Gates (.TRI)");
        ImGui::TextWrapped(
            "Each road chunk has a .TRI record defining its AI racing gate: AI Tag (braking/grip hint), "
            "Rail0 Vertex & Rail1 Vertex (left/right gate post indices in the chunk's .MSH), and Split (0 single, "
            "1/2 split gate). Enable View -> AI .TRI Spline Rails to inspect the gates and 18u inset corridor.");
        ImGui::Spacing();
        ImGui::TextColored(hdr_col, "Keyframe Animations (.POS)");
        ImGui::TextWrapped(
            "Animated props (trains, tractors, windmills, hazards) store a cyclic list of keyframes in .POS. "
            "The engine advances 1 frame per race tick (~36 Hz, 28 ms/frame) with no runtime tweening.");
        ImGui::BulletText("Enable View -> .POS Animation Paths to visualize cyan keyframe paths.");
        ImGui::BulletText("Select a placement and use Inspector -> .POS Keyframe Track to scrub Frame, drag KF Pos, Move Frame to 3D Cursor, Add Keyframe at 3D Cursor, or Delete Frame.");
        ImGui::BulletText("On static props, click Create .POS Track (Here -> 3D Cursor) to start a new track.");
        ImGui::BulletText("Dragging an animated prop with the Move gizmo translates its entire .POS path.");
        break;

    case 8: // Spline Track Creator
        ImGui::TextWrapped(
            "Create completely new circuits from scratch using a closed 3D Catmull-Rom road ribbon.");
        ImGui::Spacing();
        ImGui::BulletText("Start from File -> New Spline Track (Oval / Figure-8 / Forked) or Inspector template buttons.");
        ImGui::BulletText("Pick a Retail Theme (0..6) for textures, sky, palette, and theme props.");
        ImGui::BulletText("Middle-click the viewport to place the 3D Crosshair, then click Insert at 3D Cursor, Move Node to 3D Cursor, or Add Shortcut via 3D Cursor.");
        ImGui::BulletText("Adjust Half Width, Banking (deg), Surface Mat, Texture Page, Cam Height, and HUD Sign per node.");
        ImGui::BulletText("Click any card in Prop Palette to append a persistent Spline Prop at the 3D Crosshair.");
        ImGui::BulletText("Click Bake to Retail-Style Editable Track when you want to paint individual polygons or sculpt vertices.");
        break;

    case 9: // Playtest, Saving & Custom Tracks
        ImGui::TextColored(hdr_col, "Instant Playtest (F5)");
        ImGui::TextWrapped(
            "Press F5 (or click Play (F5)) to compile your track in ~1-3 ms and drive immediately in the viewport "
            "at locked 1.0x retail 36 Hz physics with smooth high-FPS interpolation. Use Drop @ Cursor (or Playtest "
            "menu) to drop the car onto any road spot aligned to the nearest road heading.");
        ImGui::Spacing();
        ImGui::TextColored(hdr_col, "Non-Destructive Overlays & Custom Tracks");
        ImGui::TextWrapped(
            "Press Ctrl+S to save atomically to <profile>/tracks/<id>/ (track.json, optional spline.json, and "
            "compiled .PLC/.MSH/.SRF/.TRI/.POS). Retail files under data/ are never modified.");
        ImGui::BulletText("Use Save Overlay As... (Ctrl+Shift+S) to keep multiple named customization saves per track, or Save Fixed to save the canonical Fixed version (<track>_fixed) for each of the 7 standard tracks.");
        ImGui::BulletText("Enable saved tracks in Enhanced Edition via F2 Settings -> CUSTOM TRACKS (use APPLY FIXED STANDARD to activate all saved Fixed versions, or RESET ALL TO RETAIL to clear all 7 overrides).");
        ImGui::BulletText("Use Track Browser -> Use Fixed, Use (per save), or Clear Std (protects Fixed saves unless incl. Fixed is chosen).");
        ImGui::BulletText("Custom overlays are automatically bypassed in Original Edition, LAN multiplayer, and retail .GST ghost trials.");
        ImGui::BulletText("Use Track Browser -> Export to write standalone native files to any directory outside retail data.");
        break;

    case 10: // Diagnostics, Limits & Shortcuts
        ImGui::TextColored(hdr_col, "Engine Limits (Vanilla Compatibility)");
        ImGui::BulletText("World XZ Bounds: [-25,600 .. +25,600] (51,200 x 51,200 total grid).");
        ImGui::BulletText("Vertical Reset Ceiling: Keep drivable Y <= 1,800 (higher triggers forced car reset).");
        ImGui::BulletText("Spatial Object Budget: 1,500 total slots (~920+ used by cars/skids/particles/weather, leaving ~500-550 .PLC slots).");
        ImGui::BulletText("Seam Gaps: Adjacent road edges >= 16u apart become solid rebound walls.");
        ImGui::Spacing();
        ImGui::TextColored(hdr_col, "Complete Keyboard & Mouse Reference");
        {
            static constexpr KeyBindingRow kAllKeys[] = {
                {"F2", "Toggle this Track Editor Manual"},
                {"F5", "Start / Stop instant Playtest"},
                {"F1", "Toggle Original 320x200 software preview"},
                {"O", "Toggle all 3D track overlays on/off"},
                {"1 / 2 / 3", "Camera mode: Free-Fly / Orbit / Top-Down"},
                {"4 / 5 / 6", "3D Gizmo mode: Translate (Pos) / Rotate (Rot) / Scale (Scl)"},
                {"F", "Focus camera on selected placement"},
                {"MMB Click", "Place 3D Crosshair (viewport) / Inspect in Tool Guide (UI buttons)"},
                {"MMB Drag", "Pan viewport camera"},
                {"RMB + WASD / QE", "Free-fly look and movement (Shift fast, Ctrl slow)"},
                {"Alt + LMB Drag", "Orbit camera"},
                {"Ctrl+Z / Ctrl+Y", "Undo / Redo"},
                {"Ctrl+D", "Duplicate selected (at 3D Crosshair if moved)"},
                {"Ctrl+S", "Save track overlay to profile"},
                {"Delete", "Delete selected placement"},
                {"Alt+F4", "Exit application"},
            };
            draw_kv_table("ManKeysTbl", "Shortcut", "Action", kAllKeys, std::size(kAllKeys));
        }
        break;
    }
}

} // namespace

const char* help_topic_name(HelpTopic topic) noexcept {
    const int idx = static_cast<int>(topic);
    if (idx < 0 || idx >= static_cast<int>(HelpTopic::count)) return "Unknown";
    return kTopicGuides[idx].title;
}

HelpTopic active_tool_to_help_topic(int edit_tool_index) noexcept {
    switch (edit_tool_index) {
    case 0: return HelpTopic::move_tool;
    case 1: return HelpTopic::material_paint;
    case 2: return HelpTopic::vertex_sculpt;
    case 3: return HelpTopic::geometry_tool;
    case 4: return HelpTopic::tri_spline;
    case 5: return HelpTopic::pos_anim;
    case 6: return HelpTopic::spline_creator;
    default: return HelpTopic::move_tool;
    }
}

int editor_manual_chapter_count() noexcept {
    return kChapterCount;
}

void attach_item_help(EditorHelpState& help, const char* title, const char* description,
                      const char* shortcut, HelpTopic topic) {
    if (topic != HelpTopic::count && ImGui::IsItemClicked(ImGuiMouseButton_Middle)) {
        help.inspect(topic);
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal | ImGuiHoveredFlags_NoSharedDelay)) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(320.0f);
        ImGui::TextColored(ImVec4(1.0f, 0.88f, 0.42f, 1.0f), "%s", title ? title : "");
        if (shortcut && shortcut[0]) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.45f, 0.90f, 1.0f, 1.0f), "[%s]", shortcut);
        }
        if (description && description[0]) {
            ImGui::TextWrapped("%s", description);
        }
        if (topic != HelpTopic::count) {
            ImGui::TextColored(ImVec4(0.55f, 0.80f, 0.95f, 0.90f),
                               "Middle-click: open in Tool Guide");
        }
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

void draw_tool_guide_panel(EditorHelpState& help, int active_edit_tool) {
    if (!help.show_tool_guide) return;
    ImGui::Begin("Tool Guide", &help.show_tool_guide);

    const HelpTopic effective =
        help.pinned ? help.inspected_topic : active_tool_to_help_topic(active_edit_tool);
    const int tidx = std::clamp(static_cast<int>(effective), 0,
                                static_cast<int>(HelpTopic::count) - 1);
    const auto& g = kTopicGuides[tidx];

    if (help.pinned) {
        ImGui::TextColored(ImVec4(0.40f, 0.92f, 1.0f, 1.0f), "[MMB Pinned]");
        ImGui::SameLine();
        if (ImGui::SmallButton("Follow Active")) {
            help.pinned = false;
        }
    } else {
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.30f, 1.0f), "[Active Tool]");
    }
    ImGui::SameLine();
    int sel = tidx;
    ImGui::SetNextItemWidth(175.0f);
    if (ImGui::BeginCombo("##guide_topic", g.title)) {
        for (int i = 0; i < static_cast<int>(HelpTopic::count); ++i) {
            const bool is_sel = (i == sel);
            if (ImGui::Selectable(kTopicGuides[i].title, is_sel)) {
                help.inspected_topic = static_cast<HelpTopic>(i);
                help.pinned = true;
            }
            if (is_sel) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Open Manual (F2)")) {
        help.open_manual_chapter(g.manual_chapter);
    }
    ImGui::Separator();

    ImGui::TextColored(ImVec4(1.0f, 0.88f, 0.42f, 1.0f), "%s", g.title);
    ImGui::TextWrapped("%s", g.summary);
    ImGui::Spacing();

    ImGui::TextColored(ImVec4(0.65f, 0.85f, 1.0f, 1.0f), "How to Use:");
    for (int i = 0; i < 5 && g.steps[i]; ++i) {
        ImGui::TextWrapped("%d. %s", i + 1, g.steps[i]);
    }
    ImGui::Spacing();

    if (g.controls[0].input) {
        draw_kv_table("ToolGuideCtrlTbl", "Control", "Action", g.controls, std::size(g.controls));
        ImGui::Spacing();
    }

    if (g.tips[0]) {
        ImGui::TextColored(ImVec4(0.45f, 0.92f, 0.65f, 1.0f), "Tips:");
        for (int i = 0; i < 3 && g.tips[i]; ++i) {
            ImGui::Bullet();
            ImGui::TextWrapped("%s", g.tips[i]);
        }
    }

    ImGui::Separator();
    ImGui::TextDisabled("Tip: Middle-click any toolbar or Inspector button to inspect it here.");
    ImGui::End();
}

void draw_editor_manual_window(EditorHelpState& help) {
    if (!help.show_manual) return;
    ImGui::SetNextWindowSize(ImVec2(920.0f, 620.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Track Editor Manual", &help.show_manual)) {
        ImGui::End();
        return;
    }

    ImGui::SetNextItemWidth(340.0f);
    ImGui::InputTextWithHint("##manual_search",
                             "Search manual (e.g. gizmo, prop, cursor, seam, pos)...",
                             help.manual_search.data(), help.manual_search.size());
    ImGui::SameLine();
    if (ImGui::SmallButton("Clear")) {
        help.manual_search[0] = '\0';
    }
    ImGui::SameLine();
    ImGui::TextDisabled("| F2 toggles Manual | Middle-click any button for Tool Guide");
    ImGui::Separator();

    const std::string_view query(help.manual_search.data());
    help.manual_chapter = std::clamp(help.manual_chapter, 0, kChapterCount - 1);

    // Left chapter navigation pane
    ImGui::BeginChild("ManualChapters", ImVec2(235.0f, 0.0f), ImGuiChildFlags_Borders);
    int first_match = -1;
    bool current_matches = false;
    for (int i = 0; i < kChapterCount; ++i) {
        const bool match = query.empty() || icontains(kManualChapters[i].title, query) ||
                           icontains(kManualChapters[i].search_keywords, query);
        if (!match) continue;
        if (first_match < 0) first_match = i;
        if (i == help.manual_chapter) current_matches = true;
        if (ImGui::Selectable(kManualChapters[i].title, i == help.manual_chapter)) {
            help.manual_chapter = i;
        }
    }
    if (!query.empty() && !current_matches && first_match >= 0) {
        help.manual_chapter = first_match;
    }
    if (first_match < 0) {
        ImGui::TextDisabled("No matching chapters.");
    }
    ImGui::EndChild();

    ImGui::SameLine();

    // Right chapter content pane
    ImGui::BeginChild("ManualBody", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    ImGui::TextColored(ImVec4(1.0f, 0.88f, 0.42f, 1.0f), "%s",
                       kManualChapters[help.manual_chapter].title);
    ImGui::Separator();
    ImGui::Spacing();
    draw_manual_chapter_body(help.manual_chapter);
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::BeginDisabled(help.manual_chapter <= 0);
    if (ImGui::Button("<< Previous Chapter")) {
        --help.manual_chapter;
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(help.manual_chapter >= kChapterCount - 1);
    if (ImGui::Button("Next Chapter >>")) {
        ++help.manual_chapter;
    }
    ImGui::EndDisabled();
    ImGui::EndChild();

    ImGui::End();
}

} // namespace rd::mod_tools
