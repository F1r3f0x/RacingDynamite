#pragma once
#include <rd/core/gfx/menu_panels.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int x, y;
    char text[48];
} RdRecordCaption;

typedef struct {
    RdMenuPanel panels[15];
    RdRecordCaption captions[15];
} RdRecordLayer;

void rd_record_defaults(uint8_t records[840]);
void rd_record_layer(RdRecordLayer *layer, const char names[20], const double times[5]);
void rd_race_time(char text[48], double seconds);

#ifdef __cplusplus
}
#endif
