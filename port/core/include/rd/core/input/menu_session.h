#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct RdMenuNotices {
    double timeout[10];
    char text[10][256];
} RdMenuNotices;
typedef void (*RdNoticeDraw)(void *context, const char *text, int font, int x, int y);
int rd_menu_notify(RdMenuNotices *queue, const char *text, double timeout);
void rd_menu_notices(RdMenuNotices *queue, double delta, int font, RdNoticeDraw draw, void *context);

typedef struct RdMenuSession {
    uint32_t active[23];
    int32_t ticks, retry, host, selected;
    int32_t mode, stage, pending;
} RdMenuSession;

typedef struct RdSessionOps {
    void (*close)(void *);
    int (*setup)(void *);
    void (*poll)(void *);
} RdSessionOps;
void rd_preview_reset(RdMenuSession *state);
int32_t rd_preview_peer(const RdMenuSession *state, int32_t index);
int rd_menu_session(RdMenuSession *state, uint8_t event, const RdSessionOps *ops, void *context);
#ifdef __cplusplus
}
#endif
