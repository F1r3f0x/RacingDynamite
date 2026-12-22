#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    int32_t car, track, direction, conflict, single, dual;
    int32_t car_dirty, track_dirty, redraw;
} RdMenuMotion;
void rd_menu_motion_step(RdMenuMotion *state, int page, double delta);
void rd_menu_motion_key(RdMenuMotion *state, int page, int action, int32_t *delay);
void rd_menu_motion_enter(RdMenuMotion *state, int page, int main_choice, int multiplayer_choice);
typedef struct {
    int32_t width, height, stride, origin_x, origin_y;
    uint32_t offset;
} RdMenuImage;
RdMenuImage rd_menu_image(int track, int selected);
int rd_menu_courses(int32_t limit);
int rd_menu_cars(uint32_t tier, uint32_t bonus, int32_t cars[11], int32_t selected[2]);
typedef struct {
    int32_t limit, count, maximum[2], redraw, preview_dirty;
} RdMenuLimits;
void rd_menu_codes(RdMenuLimits *limits, uint32_t flags[7], int32_t cars[11], void *context,
                   int (*match)(void *, const char *), void (*play)(void *, int, int));

typedef struct {
    const char *heading, *names[3], *prompt;
    int sprite;
} RdCredits;

typedef struct {
    uint32_t handle;
    int32_t x, y, transformed;
    float scale, angle;
} RdMenuSprite;
enum { RD_MENU_BLACK = 1, RD_MENU_BACKDROP = 2, RD_MENU_LOGO = 4, RD_MENU_CORNERS = 8 };
int rd_menu_layers(int page, double intro);
void rd_menu_confirm_defaults(int page, int32_t *selections);
int rd_menu_advance_script(double *stored, double delta);
void rd_menu_flags(RdMenuSprite out[4], const uint32_t flags[12], int language);
RdMenuSprite rd_menu_sprite(uint32_t handle, int32_t x, int32_t y);
RdMenuSprite rd_menu_transform(uint32_t handle, int32_t x, int32_t y, float scale, float angle_radians);
RdMenuSprite rd_menu_preview_sprite(uint32_t handle, int track, int32_t timer);

const char *rd_lobby_track(unsigned track);
void rd_lobby_position(int count, int slot, int *x, int *y);
const char *rd_menu_message(int language, int index);
enum { RD_FADE_NONE, RD_FADE_BLACK, RD_FADE_WHITE, RD_FADE_MOVIE, RD_FADE_MENU };
typedef struct { int from, to, factor, start, sample, volume, rate; } RdMenuFade;
RdMenuFade rd_menu_fade(double elapsed, int pending);
enum { RD_MENU_DECODE = 1, RD_MENU_REDRAW = 2, RD_MENU_RELEASE_CONTROLS = 4 };
int rd_menu_step(double *intro, double *frame, double *idle, double step, int page);
double rd_menu_idle(double timer, double delta, int page, int32_t *dirty);
double rd_menu_opening_step(double timer, double delta);
double rd_menu_opening_progress(double timer);
int rd_menu_credits(RdCredits *out, double timer, int language);
typedef struct { int left, top, right, bottom; } RdMenuBounds;
RdMenuBounds rd_menu_bounds(int page, int lang, double timer, int32_t now, double intro);
void rd_menu_actions(uint8_t keys[256], int page, int editing, const uint8_t bindings[8]);
/* -1 conflict, 0 reserved, 1 assigned */
int rd_menu_bind(uint8_t own[8], const uint8_t other[8], int value, uint8_t scan);
void rd_menu_key_redraw(int32_t *dirty, int action, int editor);
int rd_menu_wake(double *timer, double *intro, int32_t *dirty);

typedef struct MenuWidgetVisual {
    const void *picture;
    int16_t x, y, width, height, options;
    const char *text;
    int16_t text_x, text_y, font;
} MenuWidgetVisual;

typedef struct RdWidgetDraw {
    int32_t screen_width, screen_height, scale_mode, center_flag;
    const int32_t *font_table;
    const uint8_t *lookup, *game_lookup;
    void *context;
    void (*sprite)(void *, RdMenuSprite);
    void (*text)(void *, const char *, int32_t, int32_t, int32_t);
} RdWidgetDraw;
void rd_widget_draw(RdWidgetDraw *draw, const MenuWidgetVisual *element, uint32_t handle);

typedef struct RdWidgetPage {
    const int32_t *fonts;
    const uint8_t *lookup;
    int32_t language, page, selected, courses, championship;
    int32_t width, height, scale, center, time, editing;
    int32_t values[8];
    uint8_t keys[8];
    char name[16], draft[16];
} RdWidgetPage;

typedef struct RdWidgetCaption {
    const char *text, *panel_text;
    const uint8_t *lookup;
    int32_t x, y, font, panel_font, secondary;
} RdWidgetCaption;

typedef struct RdWidgetLayer {
    RdWidgetCaption captions[16];
    int32_t count, rows, first_y;
    char editor_text[18];
} RdWidgetLayer;

int rd_menu_widgets(const RdWidgetPage *input, RdWidgetLayer *layer);
#ifdef __cplusplus
}
#endif
