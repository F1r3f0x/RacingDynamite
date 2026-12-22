#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    int32_t model, rotation;
    double distance;
    int32_t x, y;
} RdPreviewCar;

typedef struct {
    double position[3], zoom;
    int32_t target[3], roll, screen_center_x;
    int32_t cars[11][6];
} RdPreviewSetup;
void rd_preview_setup(RdPreviewSetup *scene, int32_t width);
int32_t rd_preview_slot(const int32_t ids[11], int32_t car_id);
uint32_t rd_preview_pose(const RdPreviewCar *pass, int32_t *angle, double *camera_y, double *camera_z);
double rd_menu_delta(int32_t now, double *clock);
double rd_preview_delta(int32_t now, double *clock);
int rd_set_view_distance(int32_t *delay, int dist);
int rd_menu_route(int depth, const int32_t history[16]);
int rd_menu_adjust(int action, uint32_t selection, int rows, uint32_t enabled,
                   int32_t *value, int minimum, int maximum);
void rd_menu_key_options(int current, int selection, int action,
                         int32_t *first, int32_t *second, int32_t *language);
void rd_menu_transition(int32_t *delay, double timers[2], int callback, uint8_t event);
typedef struct {
    uint32_t saved_page_history[16], saved_selection_history[16];
    uint32_t saved_current_page, saved_previous_page, saved_depth;
    uint32_t saved_selection, saved_previous_selection;
    uint16_t saved_editor_mode;
} RdPreviewSnapshot;

void rd_edit_player_name(char name[15], uint32_t scan);
void rd_preview_save(RdPreviewSnapshot *out, const int32_t pages[16], const int32_t selections[16],
                     uint32_t page, uint32_t previous, uint32_t depth, uint32_t selection,
                     uint32_t previous_selection, uint16_t mode);
typedef void (*RdPreviewPoll)(void *context);
typedef struct {
    int32_t step_index;
    double fraction;
} RdPreviewSteps;
void rd_preview_controls(double delta, int32_t *remaining, RdPreviewSteps *steps, RdPreviewPoll poll, void *context);
int rd_preview_cars(RdPreviewCar out[4], const int32_t *map, int32_t available, int32_t selected,
                    int32_t timer, int32_t direction, double delta);
#ifdef __cplusplus
}
#endif
