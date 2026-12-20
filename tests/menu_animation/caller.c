#include "menu.h"
#include "race.h"
#include "race_particle_gateway.h"
#include "race_scene_init.h"
#include <windows.h>

extern int32_t g_CurrentTrackIndex;
extern volatile float g_racePathTimer563D64;

static RaceNotification notices[RACE_MAX_NOTIFICATIONS];
static uint32_t triangle[11];
static uint32_t *first[] = {triangle, 0};
static uint32_t *empty[] = {0};
static void *items[] = {first, empty};
static int32_t coords[] = {1, 5, 7, 3};
static int32_t layers[] = {4, 15};
static MenuItemGroup group = {2, 1, 0, coords, layers, items};
static MenuItemGroup *groups[] = {&group};

int main(void)
{
    int i;

    g_pRaceNotifications = notices;
    g_menuGroups = groups;
    g_menuGroupCount = 1;
    g_CurrentTrackIndex = 0;
    if (g_racePathIntervals498480[0] != 6)
        ExitProcess(41);
    g_racePathTimer563D64 = 4.0f;
    Race_UpdateSceneryParticles();
    if (group.current_index != 1 || g_racePathTimer563D64 != 5.0f)
        ExitProcess(41);
    Race_UpdateSceneryParticles();
    if (triangle[10] != 11)
        ExitProcess(42);
    if (group.current_index != 2 || group.prev_index != 1 || g_racePathTimer563D64 != 0.0f)
        ExitProcess(43);
    for (i = 4; i < 10; i += 2)
        if (triangle[i] != 6 || triangle[i + 1] != (uint32_t)-2)
            ExitProcess(44);
    /* Crossing several periods in one update still moves the group once. */
    g_racePathTimer563D64 = 17.0f;
    Race_UpdateSceneryParticles();
    if (group.current_index != 3 || group.prev_index != 2 || g_racePathTimer563D64 != 0.0f)
        ExitProcess(45);
    for (i = 4; i <= 10; ++i)
        if (triangle[i])
            ExitProcess(46);
    return 0;
}
