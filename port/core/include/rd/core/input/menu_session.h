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
    int32_t ready, racers, peers;
    uint32_t connected[7];
} RdMenuSession;

typedef struct RdLobbyOps {
    int32_t (*poll)(void *, uint32_t connected[7]);
    void (*send)(void *, int32_t peer, const void *packet, uint32_t size);
    uint32_t (*receive)(void *, int32_t *peer, void *packet, uint32_t capacity);
} RdLobbyOps;
typedef struct RdRacePackets {
    int32_t count, event, quitting, host_quit, host_restart, quit[8];
    uint32_t menu_setting_difficulty;
    uint8_t outgoing[198], players[8][76];
} RdRacePackets;
typedef void (*RdRaceNotice)(void *, const char *, int32_t, int32_t, int32_t);
void rd_race_packets(RdRacePackets *, const RdMenuSession *, const RdLobbyOps *, void *,
                     uint8_t *racers, uint8_t *cameras, double elapsed, RdRaceNotice, void *);
void rd_menu_ready(RdMenuSession *session, const RdLobbyOps *ops, void *context);
const char *rd_waiting_label(unsigned language, int width, int height, int *x, int *y);
int rd_menu_exchange(RdMenuSession *session, uint8_t image[1431], int sync,
                     const RdLobbyOps *ops, void *context);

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
