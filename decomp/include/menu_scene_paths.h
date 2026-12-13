#ifndef IGNITION_MENU_SCENE_PATHS_H
#define IGNITION_MENU_SCENE_PATHS_H
#include <stddef.h>
/* Initialized writable text spans, including original inter-string zero gaps.
 * Widths describe this static image span, not heap buffer capacities. */
typedef struct MenuSceneResourcePaths {
    char texture[28];
    char mesh[28];
    char placements[28];
    char script_models[24];
    char script_table[26];
} MenuSceneResourcePaths;
extern MenuSceneResourcePaths g_menuSceneResourcePaths;
#define MENU_SCENE_TEXTURE_PATH 0
#define MENU_SCENE_MESH_PATH 28
#define MENU_SCENE_PLACEMENT_PATH 56
#define MENU_SCENE_MODEL_PATH 84
#define MENU_SCENE_TABLE_PATH 108
#endif
