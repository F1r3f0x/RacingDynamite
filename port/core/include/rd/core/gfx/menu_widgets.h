#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    const char *heading, *names[3], *prompt;
    int sprite, bottom;
} RdCredits;

const char *rd_menu_message(int language, int index);
double rd_menu_idle(double timer, double delta, int page);
int rd_menu_credits(RdCredits *out, double timer, int language, int32_t now);
int rd_menu_wake(double *timer);

typedef struct RdWidgetPage {
    int32_t language, page, selected, courses, championship;
    int32_t width, height, scale, center, time, editing;
    int32_t values[8];
    uint8_t keys[8];
    char name[16], draft[16];
} RdWidgetPage;

typedef struct RdWidgetCaption {
    const char *text, *panel_text;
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
