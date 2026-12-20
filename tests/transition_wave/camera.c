/* One real viewport window and a separate direct, compiled camera caller.
 * No gameplay path to the intro-camera symbol has been established. */
#include "platform.h"
#include "race.h"
#include "race_viewport.h"
#include "race_results_ui.h"
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { Stride = 0x484c, Vehicle = 200 };
static uint8_t racers[Stride * 8], vehicles[Vehicle * 8], original[Stride * 8], expected[Vehicle * 8];
typedef void (__cdecl *Viewport)(void);

static void fail(int phase, int step)
{
    printf("focus mismatch %d %d\n", phase, step);
    fflush(stdout);
    ExitProcess(181);
}

static void (*volatile s_keep_viewport)(double) = Race_RenderViewportFrame;

static void __cdecl run_leader_update(void)
{
    g_resultsState601664 = (uint32_t)Race_UpdateLeader();
    if ((int32_t)(g_NumRacers - g_resultsState601664) == -1) {
        g_CinematicCameraAngleState = 0;
        g_leaderVehicle4949A4 = 0;
    }
}

static int test_leader(int offset)
{
    int pass, step, i, choice, rank, count = 0;
    Viewport run = run_leader_update;
    (void)offset;
    if (!s_keep_viewport)
        ExitProcess(187);

    g_NumRacers = 4;
    for (pass=0; pass<2; ++pass) {
        g_gameMode527F6C = pass ? 3 : 0;
        g_leaderVehicle4949A4 = 3;
        g_leaderDebounceTimer4949A8 = 0;
        g_CinematicCameraAngleState = 777;
        for (i=0; i<4; ++i) {
            *(int32_t *)(racers+Stride*i+0x39c) = i ? (i==2 ? 1 : 4) : (pass ? 10 : -10);
            *(int32_t *)(racers+Stride*i+0x528) = !i;
        }
        choice = pass ? 1 : 2;
        rank = pass ? 4 : 1;
        memcpy(original, racers, sizeof(racers));
        for (step=1; step<=23; ++step) {
            run();
            if (g_resultsState601664 != (uint32_t)rank || g_CinematicCameraAngleState != 777 ||
                g_leaderVehicle4949A4 != (step > 20 ? choice : 3) ||
                g_leaderDebounceTimer4949A8 != (step > 21 ? 0 : step) ||
                memcmp(original, racers, sizeof(racers)))
                fail(pass, step);
            ++count;
        }
        for (i=0; i<4; ++i)
            *(int32_t *)(racers+Stride*i+0x528) = -1;
        run();
        if (g_resultsState601664 != 5 || g_leaderVehicle4949A4 || g_CinematicCameraAngleState)
            fail(pass, 24);
        ++count;
    }
    return count;
}

int Focus_TestCamera(void)
{
    static const double clocks[] = {-1., 30., 30.125, 51., 119.875, 120., 121.};
    unsigned int save = _controlfp(0, 0);
    int i, sign, k, id, pc, count = 0;
    for (pc=0; pc<2; ++pc) {
        unsigned flags = pc ? _PC_53 : _PC_64;
        _controlfp(flags, _MCW_PC | _MCW_RC);
        for (k=0; k<2; ++k) {
            id = k ? 7 : 0;
            g_ActiveVehicleIndex = id;
            for (sign=-1; sign<=1; sign+=2) {
                for (i=0; i<sizeof(clocks)/sizeof(clocks[0]); ++i) {
                    uint8_t *r = racers + id*Stride;
                    uint8_t *v = vehicles + id*Vehicle;
                    uint8_t *w = expected + id*Vehicle;
                    memset(vehicles, 0xa7, sizeof(vehicles));
                    memset(racers, 0x39, sizeof(racers));
                    *(double *)r = 30.+sign*15.;
                    *(double *)(r+16) = 60.+sign*15.;
                    *(uint32_t *)(r+0xf8) = 0x01234567;
                    *(uint32_t *)(r+0xfc) = 0x89abcdef;
                    *(double *)(v+8) = sign > 0 ? 0. : 3.141592653589793;
                    *(int32_t *)(v+0x54) = 30;
                    *(double *)(v+0x78) = 0.;
                    *(double *)(v+0x88) = 0.;
                    memcpy(original, racers, sizeof(racers));
                    memcpy(expected, vehicles, sizeof(vehicles));
                    if (i >= 2 && i <= 4) {
                        *(double *)(w+0x78) = 1.;
                        *(double *)(w+0x88) = 2.;
                        memcpy(w+0xa8, r+0xf8, 8);
                    }
                    g_RaceTimer = clocks[i];
                    Race_UpdateIntroCamera();
                    if (memcmp(original, racers, sizeof(racers)) ||
                        memcmp(expected, vehicles, sizeof(vehicles)) ||
                        g_ActiveVehicleIndex != id || g_RaceTimer != clocks[i] ||
                        (_controlfp(0, 0) & (_MCW_PC | _MCW_RC)) != flags)
                        fail(2+pc, count);
                    ++count;
                }
            }
        }
    }
    _controlfp(save, _MCW_PC | _MCW_RC);
    return count;
}

int main(void)
{
    char input[32];
    int offset;
    if (!GetEnvironmentVariableA("RACING_FOCUS_OFFSET", input, sizeof(input)) ||
        sscanf(input, "%d", &offset) != 1)
        ExitProcess(182);
    g_pGameRacerStates = racers;
    g_pVehicleConfigs = vehicles;
    printf("focus cases %d\n", offset < 0 ? Focus_TestCamera() : test_leader(offset));
    return 0;
}
