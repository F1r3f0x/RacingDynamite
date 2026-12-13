#ifndef IGNITION_MENU_RUNTIME_H
#define IGNITION_MENU_RUNTIME_H

/* Verified shared Windows menu storage; see windows_menu_page_transitions.md. */
#include <stdint.h>
#include <stddef.h>
#pragma pack(push, 1)
typedef struct MenuWidgetSpriteRequest {
    uint32_t untouched_name;
    int32_t width, height;
    uint32_t untouched_word3;
    uint32_t pixels;
    int32_t options;
    int32_t origin_x, origin_y;
} MenuWidgetSpriteRequest;

typedef struct MenuPageRuntime {
    char editor_text[256]; /* VA 0x004C4FC8 */
    uint32_t unknown_4c50c8; /* VA 0x004C50C8 */
    uint32_t selected_item; /* VA 0x004C50CC */
    int32_t screen_width; /* VA 0x004C50D0 */
    int32_t screen_height; /* VA 0x004C50D4 */
    void *root_page; /* VA 0x004C50D8 */
    uint32_t callbacks; /* VA 0x004C50DC */
    uint8_t *settings_control; /* VA 0x004C50E0 */
    uint32_t accepted_keys; /* VA 0x004C50E4 */
    uint32_t pages; /* VA 0x004C50E8 */
    uint32_t routes; /* VA 0x004C50EC */
    int32_t route_count; /* VA 0x004C50F0 */
    int32_t audio_active; /* VA 0x004C50F4 */
    int32_t *font_table; /* VA 0x004C50F8 */
    int32_t center_flag; /* VA 0x004C50FC */
    int32_t scale_mode; /* VA 0x004C5100 */
    int32_t remember_selection; /* VA 0x004C5104 */
    void *model_data; /* VA 0x004C5108 */
    int32_t selected_route; /* VA 0x004C510C */
    MenuWidgetSpriteRequest sprite_request; /* VA 0x004C5110 */
    uint32_t unknown_4c5130; /* VA 0x004C5130 */
    int32_t exit_flag; /* VA 0x004C5134 */
    int32_t step_index; /* VA 0x004C5138 */
    int32_t editor_length; /* VA 0x004C513C */
    uint32_t page_history[16]; /* VA 0x004C5140 */
    double delta_time; /* VA 0x004C5180 */
    uint8_t unclassified_4c5188[264]; /* VA 0x004C5188 */
    double preview_time; /* VA 0x004C5290 */
    uint32_t current_page; /* VA 0x004C5298 */
    uint32_t depth; /* VA 0x004C529C */
    uint32_t saved_page_history[16]; /* VA 0x004C52A0 */
    uint32_t saved_selection_history[16]; /* VA 0x004C52E0 */
    uint32_t saved_current_page; /* VA 0x004C5320 */
    uint32_t saved_previous_page; /* VA 0x004C5324 */
    uint32_t saved_depth; /* VA 0x004C5328 */
    uint32_t saved_selection; /* VA 0x004C532C */
    uint32_t saved_previous_selection; /* VA 0x004C5330 */
    uint16_t saved_editor_mode; /* VA 0x004C5334 */
    int32_t page_changed; /* VA 0x004C5336 */
} MenuPageRuntime;
#pragma pack(pop)
typedef char MenuRuntimeCheck_editor_text[(offsetof(MenuPageRuntime, editor_text) == 0x0) ? 1 : -1];
typedef char MenuRuntimeCheck_unknown_4c50c8[(offsetof(MenuPageRuntime, unknown_4c50c8) == 0x100) ? 1 : -1];
typedef char MenuRuntimeCheck_selected_item[(offsetof(MenuPageRuntime, selected_item) == 0x104) ? 1 : -1];
typedef char MenuRuntimeCheck_screen_width[(offsetof(MenuPageRuntime, screen_width) == 0x108) ? 1 : -1];
typedef char MenuRuntimeCheck_screen_height[(offsetof(MenuPageRuntime, screen_height) == 0x10c) ? 1 : -1];
typedef char MenuRuntimeCheck_root_page[(offsetof(MenuPageRuntime, root_page) == 0x110) ? 1 : -1];
typedef char MenuRuntimeCheck_callbacks[(offsetof(MenuPageRuntime, callbacks) == 0x114) ? 1 : -1];
typedef char MenuRuntimeCheck_settings_control[(offsetof(MenuPageRuntime, settings_control) == 0x118) ? 1 : -1];
typedef char MenuRuntimeCheck_accepted_keys[(offsetof(MenuPageRuntime, accepted_keys) == 0x11c) ? 1 : -1];
typedef char MenuRuntimeCheck_pages[(offsetof(MenuPageRuntime, pages) == 0x120) ? 1 : -1];
typedef char MenuRuntimeCheck_routes[(offsetof(MenuPageRuntime, routes) == 0x124) ? 1 : -1];
typedef char MenuRuntimeCheck_route_count[(offsetof(MenuPageRuntime, route_count) == 0x128) ? 1 : -1];
typedef char MenuRuntimeCheck_audio_active[(offsetof(MenuPageRuntime, audio_active) == 0x12c) ? 1 : -1];
typedef char MenuRuntimeCheck_font_table[(offsetof(MenuPageRuntime, font_table) == 0x130) ? 1 : -1];
typedef char MenuRuntimeCheck_center_flag[(offsetof(MenuPageRuntime, center_flag) == 0x134) ? 1 : -1];
typedef char MenuRuntimeCheck_scale_mode[(offsetof(MenuPageRuntime, scale_mode) == 0x138) ? 1 : -1];
typedef char MenuRuntimeCheck_remember_selection[(offsetof(MenuPageRuntime, remember_selection) == 0x13c) ? 1 : -1];
typedef char MenuRuntimeCheck_model_data[(offsetof(MenuPageRuntime, model_data) == 0x140) ? 1 : -1];
typedef char MenuRuntimeCheck_selected_route[(offsetof(MenuPageRuntime, selected_route) == 0x144) ? 1 : -1];
typedef char MenuRuntimeCheck_sprite_request[(offsetof(MenuPageRuntime, sprite_request) == 0x148) ? 1 : -1];
typedef char MenuRuntimeCheck_unknown_4c5130[(offsetof(MenuPageRuntime, unknown_4c5130) == 0x168) ? 1 : -1];
typedef char MenuRuntimeCheck_exit_flag[(offsetof(MenuPageRuntime, exit_flag) == 0x16c) ? 1 : -1];
typedef char MenuRuntimeCheck_step_index[(offsetof(MenuPageRuntime, step_index) == 0x170) ? 1 : -1];
typedef char MenuRuntimeCheck_editor_length[(offsetof(MenuPageRuntime, editor_length) == 0x174) ? 1 : -1];
typedef char MenuRuntimeCheck_page_history[(offsetof(MenuPageRuntime, page_history) == 0x178) ? 1 : -1];
typedef char MenuRuntimeCheck_delta_time[(offsetof(MenuPageRuntime, delta_time) == 0x1b8) ? 1 : -1];
typedef char MenuRuntimeCheck_unclassified_4c5188[(offsetof(MenuPageRuntime, unclassified_4c5188) == 0x1c0) ? 1 : -1];
typedef char MenuRuntimeCheck_preview_time[(offsetof(MenuPageRuntime, preview_time) == 0x2c8) ? 1 : -1];
typedef char MenuRuntimeCheck_current_page[(offsetof(MenuPageRuntime, current_page) == 0x2d0) ? 1 : -1];
typedef char MenuRuntimeCheck_depth[(offsetof(MenuPageRuntime, depth) == 0x2d4) ? 1 : -1];
typedef char MenuRuntimeCheck_saved_page_history[(offsetof(MenuPageRuntime, saved_page_history) == 0x2d8) ? 1 : -1];
typedef char MenuRuntimeCheck_saved_selection_history[(offsetof(MenuPageRuntime, saved_selection_history) == 0x318) ? 1 : -1];
typedef char MenuRuntimeCheck_saved_current_page[(offsetof(MenuPageRuntime, saved_current_page) == 0x358) ? 1 : -1];
typedef char MenuRuntimeCheck_saved_previous_page[(offsetof(MenuPageRuntime, saved_previous_page) == 0x35c) ? 1 : -1];
typedef char MenuRuntimeCheck_saved_depth[(offsetof(MenuPageRuntime, saved_depth) == 0x360) ? 1 : -1];
typedef char MenuRuntimeCheck_saved_selection[(offsetof(MenuPageRuntime, saved_selection) == 0x364) ? 1 : -1];
typedef char MenuRuntimeCheck_saved_previous_selection[(offsetof(MenuPageRuntime, saved_previous_selection) == 0x368) ? 1 : -1];
typedef char MenuRuntimeCheck_saved_editor_mode[(offsetof(MenuPageRuntime, saved_editor_mode) == 0x36c) ? 1 : -1];
typedef char MenuRuntimeCheck_page_changed[(offsetof(MenuPageRuntime, page_changed) == 0x36e) ? 1 : -1];
typedef char MenuRuntimeCheck_size[(sizeof(MenuPageRuntime) == 0x372) ? 1 : -1];

extern volatile MenuPageRuntime g_menuPageRuntime;
#define g_menuSettingsControl (g_menuPageRuntime.settings_control)
#define g_menuAudioActive (g_menuPageRuntime.audio_active)
#define g_menuVehicleModelData (g_menuPageRuntime.model_data)
#define g_menuVehicleStateA (g_menuPageRuntime.page_history)
#define g_menuSavedVehicleStateA (g_menuPageRuntime.saved_page_history)
#define g_menuSavedVehicleStateB (g_menuPageRuntime.saved_selection_history)
#define g_menuVehicleState4c5298 (g_menuPageRuntime.current_page)
#define g_menuVehicleState4c529c (g_menuPageRuntime.depth)
#define g_menuVehicleState4c50cc (g_menuPageRuntime.selected_item)
#define g_menuSavedVehicleState4c5320 (g_menuPageRuntime.saved_current_page)
#define g_menuSavedVehicleState4c5324 (g_menuPageRuntime.saved_previous_page)
#define g_menuSavedVehicleState4c5328 (g_menuPageRuntime.saved_depth)
#define g_menuSavedVehicleState4c532c (g_menuPageRuntime.saved_selection)
#define g_menuSavedVehicleState4c5330 (g_menuPageRuntime.saved_previous_selection)
#define g_menuSavedVehicleState4c5334 (g_menuPageRuntime.saved_editor_mode)
#define g_menuVehiclePreviewTime (g_menuPageRuntime.preview_time)
#define g_menuVehicleConfigRoot (g_menuPageRuntime.root_page)
#define g_menuVehiclePreviewExitFlag (g_menuPageRuntime.exit_flag)
#define g_menuVehiclePreviewSubIndex (g_menuPageRuntime.editor_length)
#define g_menuVehiclePreviewDeltaTime (g_menuPageRuntime.delta_time)
#define g_menuVehiclePreviewField4c5336 (g_menuPageRuntime.page_changed)
#define g_menuVehiclePreviewStepIndex (g_menuPageRuntime.step_index)
#define g_menuWidgetScreenW (g_menuPageRuntime.screen_width)
#define g_menuWidgetScreenH (g_menuPageRuntime.screen_height)
#define g_menuWidgetFontTable (g_menuPageRuntime.font_table)
#define g_menuWidgetCenterFlag (g_menuPageRuntime.center_flag)
#define g_menuWidgetScaleMode (g_menuPageRuntime.scale_mode)
#define g_menuWidgetSpriteRequest (g_menuPageRuntime.sprite_request)

typedef struct MenuSelectionHistory {
    uint32_t unknown_previous;
    uint32_t items[16];
} MenuSelectionHistory;
extern volatile MenuSelectionHistory g_menuSelectionHistory;
#define g_menuVehicleStateB (g_menuSelectionHistory.items)
typedef char Menu_HistoryOffset[(offsetof(MenuSelectionHistory, items) == 4) ? 1 : -1];

#endif
