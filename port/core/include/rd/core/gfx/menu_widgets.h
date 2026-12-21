#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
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
