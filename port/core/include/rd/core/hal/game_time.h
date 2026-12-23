#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t width, height, depth, buffers, failed;
    char error[32];
} RdDisplayMode;
/* Each engine supplies its own surface and input services. */
typedef int32_t (*RdSubsystemCall)(void *);
typedef struct {
    void *context;
    RdSubsystemCall install_surface, install_sprite;
    RdSubsystemCall surface_open, surface_rebuild, surface_shutdown;
    int (*sprite_open)(void);
    int (*sprite_shutdown)(void);
    RdSubsystemCall input_init, input_shutdown;
    int (*set_palette)(void *, const unsigned char *);
} RdSubsystems;

int rd_sprite_open(void);
int rd_sprite_shutdown(void);
int rd_select_backend(const RdSubsystems *ops, int backend);
int rd_gfx_open(const RdSubsystems *ops);
int rd_gfx_rebuild(const RdSubsystems *ops);
int rd_gfx_set_palette(const RdSubsystems *ops, const unsigned char *rgb);
int rd_gfx_shutdown(const RdSubsystems *ops);
int32_t rd_init_subsystems(const RdSubsystems *ops, int32_t *initialized);
void rd_shutdown_subsystems(const RdSubsystems *ops);

typedef int32_t (*RdRebuild)(void*, const RdDisplayMode*);
int32_t rd_set_resolution(int32_t mode, RdDisplayMode *state, RdRebuild rebuild, void *context);

typedef struct {
    uint32_t last, accumulated;
} RdGameClock;

typedef struct {
    double accumulator, seconds;
    int32_t rate;
    uint32_t sum, count, origin;
} RdRaceClock;

typedef struct {
    int32_t completed_laps, has_quit_or_finished;
    double lap_start;
    double *snapshot, *elapsed;
} RdLapClock;

typedef struct {
    double countdown, finish, delta;
    uint32_t origin, updates;
    int32_t skip, trials, limit, merged, signal;
} RdCountdown;

typedef double (*RdRestartClock)(void *);
// -1 keeps racing, 0 quits and 1 restarts.
int rd_host_ticks(int32_t *quit, int32_t *restart, double delta);

void rd_countdown(RdCountdown *state, uint32_t tick, int split, int mode, int size,
                  RdLapClock *rows, double seconds, RdRestartClock restart, void *context);

typedef struct {
    double x, z, dx, dz, previous_dx, previous_dz;
    double rear_x, rear_z, rear_dx, rear_dz, front_x, front_z, front_dx, front_dz;
    double rear_heading, rear_slip, front_heading, front_slip, yaw, heading, speed;
    int32_t skid_ticks;
} RdMotion;

void rd_publish_motion(RdMotion *r, int index, int mode, int kind, int front, int rear,
                       double angle, double x, double z, double speed, double steering);
void rd_midpoint(const double rear[2], const double front[2], double out[2]);

typedef struct {
    int32_t kind, follow, reset;
} RdTickDriver;

typedef enum {
    RD_TICK_VISUAL, RD_TICK_LOCAL, RD_TICK_REMOTE, RD_TICK_RESET, RD_TICK_SCENERY
} RdTickEvent;
typedef RdTickDriver (*RdReadDriver)(void *, int32_t);
typedef int (*RdRunEvent)(void *, RdTickEvent, int32_t);
int rd_pos_ticks(uint32_t now, uint32_t origin, double *fraction, double *elapsed);
int rd_race_ticks(double *accumulator, double delta, int32_t count, void *context,
                  RdReadDriver read_driver, RdRunEvent run_event);

enum { RD_AI_GEAR = 1, RD_AI_DECIDE = 2, RD_AI_CACHED = 4 };
int rd_ai_dispatch(uint32_t toggle, uint32_t cursor, int index, int mode, int kind,
                   int automatic, int gear, int follow, double countdown);

typedef void (*RdStartupStep)(void *engine);
int32_t rd_init_state(void *engine, RdStartupStep probe, RdStartupStep tracks,
                      const int32_t *present, const int32_t *lengths, volatile int32_t *shake,
                      int32_t *flag, int32_t *state);

typedef struct {
    const char *line1;
    const char *line2;
    const char *loading;
    int32_t x, y1, y2, y_loading;
} RdCdPromptLayout;
void rd_cd_prompt_layout(int32_t language, int32_t width, int32_t height, RdCdPromptLayout *out);

uint32_t rd_game_time(RdGameClock *clock, int active, int available, long long start,
                      long long counter, long long frequency, uint32_t fallback);
double rd_timer_delta(RdRaceClock *clock, uint32_t tick, int32_t paused, int32_t mode);
// Zero means the sample is due or the saved timestamp cannot predict a wakeup.
uint32_t rd_race_timer_wait_ms(uint32_t tick, double accumulator);

#ifdef __cplusplus
}
#endif
