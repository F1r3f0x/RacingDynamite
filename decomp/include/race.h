#ifndef IGNITION_RACE_H
#define IGNITION_RACE_H
#include "race_network_state.h"
#include "game_saved_settings.h"
#include "resources.h"

#include <stdint.h>
#include "raster_context.h"
#include <stdio.h>
#include "geputget.h"
#include "math3d.h"
#include "lisa3d.h"
#include "scenery_particle.h"

#define RACE_MAX_NOTIFICATIONS 5

typedef struct RaceNotification {
    int32_t active;             /* +0x00: 1 if active, 0 if inactive/free */
    char text[100];             /* +0x04: message string */
    int32_t duration_ticks;     /* +0x68: maximum duration in ticks */
    int32_t y_offset;           /* +0x6C: Y position offset */
    int32_t elapsed_ticks;      /* +0x70: elapsed ticks */
    int32_t target_player;      /* +0x74: target player index (-1 for all) */
} RaceNotification;             /* sizeof == 120 (0x78) */

extern RaceNotification * volatile g_pRaceNotifications; /* VA 0x00552F24 */
extern uint8_t * volatile g_pTrackCOL; /* VA 0x0054F900 */
extern uint8_t * volatile g_pActiveTAB; /* VA 0x00563BE4 */
extern uint8_t * volatile g_pGameRacerStates; /* VA 0x005DAFFC */
extern int32_t g_NumRacers; /* VA 0x006192F0 */
extern volatile double g_raceOrderingElapsedTime5285D8; /* VA 0x005285D8; 250-second standings branch input */
extern volatile int32_t g_raceOrderingModeFlag553068; /* VA 0x00553068; exact trigger value is 1 */
extern volatile int32_t g_raceOrderingTrackIndex552F54; /* VA 0x00552F54 */
extern uint8_t * volatile g_pRaceOrderingTrackRecords563D7C; /* VA 0x00563D7C */
extern volatile int32_t g_raceOrderingResult6035E0; /* VA 0x006035E0; output codes 1 or 2 */
extern volatile int32_t g_raceOrderingResetState5530E0; /* VA 0x005530E0; reset to zero on entry */
extern volatile int32_t g_gameMode527F6C; /* VA 0x00527F6C */
extern volatile double g_raceTime553090; /* VA 0x00553090 */
extern volatile int32_t g_raceHudFontLayoutIndex527F2C; /* VA 0x00527F2C */
extern volatile int32_t g_ScreenSizeSetting; /* VA 0x00527F28 */
extern volatile int32_t g_IsSplitScreen; /* VA 0x0055306C */
extern int32_t g_ActiveFontColor; /* VA 0x0054F9D4 */
extern const int32_t * volatile g_SpeedoPosition; /* VA 0x00553770 */
extern int32_t g_raceHudLayoutSelectorTable[24]; /* VA 0x00563C80; scene-initialized writable view */
extern int32_t g_raceHudPositionCompact[8];
extern int32_t g_raceHudPositionStandard[8];
extern int32_t g_raceHudPositionWide[8];
extern uint8_t * volatile g_raceHudAssetSourceA;
extern uint8_t * volatile g_raceHudAssetSourceB;
extern uint8_t * volatile g_raceHudAssetSourceWideA;
extern uint8_t * volatile g_raceHudAssetSourceWideB;
extern uint8_t * volatile g_raceHudAssetSecondarySource;
extern uint8_t * volatile g_raceHudAssetSecondarySourceStandard;
extern uint8_t * volatile g_raceHudAssetSecondarySourceWide;
extern uint8_t * volatile g_raceHudAssetSourceBaseA;
extern uint8_t * volatile g_raceHudAssetSourceBaseB;
extern const int32_t * volatile g_raceHudAssetTable;
extern const int32_t * volatile g_raceHudCoordinateTable;
extern volatile int32_t g_raceHudAssetPitch;
extern volatile int32_t g_raceHudAssetTilePitch;
extern uint8_t * volatile g_raceHudAssetSecondaryBase;
extern GfxSpriteHandle * volatile g_raceHudAssetHandles[49];
extern uint8_t * volatile g_raceHudAlternateSource; /* VA 0x0060166C */
extern GfxSpriteHandle * volatile g_raceHudResultHandles[6]; /* VA 0x005286F4 */
extern GfxSpriteHandle * volatile g_raceHudSystemGridHandles[12]; /* VA 0x0052870C */
extern GfxSpriteHandle * volatile g_raceHudSmallGridHandles[10]; /* VA 0x0052873C */
extern GfxSpriteHandle * volatile g_raceHudAssetGridHandles[12]; /* VA 0x00528764 */
extern GfxSpriteHandle * volatile g_raceHudPanelHandle; /* VA 0x00528794 */
extern GfxSpriteHandle * volatile g_raceHudSecondaryPanelHandles[3]; /* VA 0x00528798 */
extern GfxSpriteHandle * volatile g_raceHudAlternateHandles[4][3]; /* VA 0x005287B8 */
extern GfxSpriteHandle * volatile g_raceHudTallHandle; /* VA 0x005287EC */
extern GfxSpriteHandle * volatile g_raceHudWideTallHandle; /* VA 0x005287F0 */
extern GfxSpriteHandle * volatile g_raceHudMarkerHandle; /* VA 0x005287F4 */
extern char g_raceFormattedTime4CD888[16]; /* VA 0x004CD888 */
extern uint8_t g_raceFadedPalette4CD8A8[768]; /* VA 0x004CD8A8 */
extern int32_t g_leaderVehicle4949A4; /* VA 0x004949A4 */
extern int32_t g_leaderDebounceTimer4949A8; /* VA 0x004949A8 */
extern volatile int32_t g_ActiveVehicleIndex; /* VA 0x005285C0 */
extern uint8_t * volatile g_pVehicleCameraStates; /* VA 0x00563D54 */
extern volatile double g_RaceTimer_P2; /* VA 0x00552E48 */
extern double g_carSpeedThresholds492418[12]; /* VA 0x00492418 */
extern double g_carSpeedScales492478[12]; /* VA 0x00492478 */
extern int32_t g_carCameraDivisors4924D8[12]; /* VA 0x004924D8 */
extern uint8_t * volatile g_pShadeTable5DFE64; /* VA 0x005DFE64 */
extern uint8_t * volatile g_pGameSurfaceBuffer563D40; /* VA 0x00563D40 */
extern volatile int32_t g_variable55307C; /* VA 0x0055307C */
extern int32_t g_variable494980; /* VA 0x00494980 */
/* These callers observe or publish the live accounting word between other stores. */
#define RACE_LIVE_ALLOCATION_BYTES (*(volatile int32_t *)&g_variable494980)
extern volatile int32_t g_ConfirmationPromptType; /* VA 0x00601674 */
extern volatile int32_t g_racePaused; /* VA 0x00494990 */
extern volatile int32_t g_racePauseElapsedMilliseconds; /* VA 0x00525E48 */
#define g_FontId_Medium (g_SystemFonts[1]) /* VA 0x00552FD4 */
extern char g_restartConfirmStrings[6][30]; /* VA 0x00495300 */
extern char g_quitConfirmStrings[6][30]; /* VA 0x00495248 */
extern char g_pauseMenuStrings[6][7][30]; /* VA 0x00494D58 */
extern volatile int32_t g_TimeTrialActive; /* VA 0x00563DA0 */
extern volatile int32_t g_IsAttractDemoMode; /* VA 0x005DAFF0 */
extern volatile int32_t g_ChampionshipCredits; /* VA 0x00552F28 */
extern volatile int32_t g_PlayerCarChoice; /* VA 0x005530A8 */
extern volatile int32_t g_pauseMenuSelection; /* VA 0x00563C04 */
extern volatile int32_t g_CurrentCdTrackNumber; /* VA 0x00552E54 */
extern GfxSpriteHandle * volatile g_pCreditIconSprite; /* VA 0x005287E8 */

/* Partial Windows racer record used by Race_RecalculateStandings. Gaps are
 * intentionally opaque; this is not a declaration of the whole racer ABI. */
typedef struct RaceStandingFields {
    uint8_t reserved_0000[0x364];
    int32_t current_road_node_index;       /* +0x364 */
    uint8_t reserved_0368[0x374 - 0x368];
    int32_t completed_laps;                /* +0x374 */
    int32_t quarter_node_progress_gate;    /* +0x378; zero suppresses node contribution past threshold */
    uint8_t reserved_037C[0x39C - 0x37C];
    int32_t current_standing_rank;         /* +0x39C */
    int32_t finish_order_group;             /* +0x3A0 */
    uint32_t race_time_snapshot_low;         /* +0x3A4; unaligned binary64 */
    uint32_t race_time_snapshot_high;        /* +0x3A8 */
    uint8_t reserved_03AC[0x528 - 0x3AC];
    int32_t has_quit_or_finished;            /* +0x528 */
    uint8_t reserved_052C[0x608 - 0x52C];
    int32_t race_progress_adjustment;        /* +0x608; standings-key contribution */
} RaceStandingFields;

char *Race_FormatLapTime(double seconds); /* VA 0x004407C0 */
void Race_UpdateLapTimes(void); /* VA 0x004410C0 */
void Race_UpdateNotifications(void); /* VA 0x00441210 */
int32_t Race_AddNotification(const char *text, int32_t duration_ticks, int32_t y_offset, int32_t target_player); /* VA 0x00441170 */
void Race_DrawNotifications(void); /* VA 0x00441250 */
void Race_SelectHudLayout(void); /* VA 0x0041F3A0 */
void Race_InitHudAssets(void); /* VA 0x0041E990 */
void Race_ReleaseHudAssets(void); /* VA 0x00420990 */
void Race_RebuildHudAssets(void); /* VA 0x0041F410 */
int32_t Race_RestorePalette(void); /* VA 0x00441360 */
void Race_UpdateVehicleCamera(int32_t progress); /* VA 0x00442D70 */
void Race_UpdateCameraSmoothing(int32_t delta_time); /* VA 0x00444C20 */
uint8_t *Race_FadePalette(const uint8_t *src_palette, int32_t target_r, int32_t target_g, int32_t target_b, double factor, const int32_t *mask); /* VA 0x00445F20 */
int32_t Race_UpdateLeader(void); /* VA 0x00438050 */
void Race_RecalculateStandings(void); /* VA 0x00440C90 */
void Race_MirrorViewportH(int32_t player_index); /* VA 0x00438180 */
void Race_DrawTransitionWave(int32_t progress); /* VA 0x00438210 */
void Race_ShadeBlit(
    const uint8_t *pSrc,
    int32_t srcLeft,
    int32_t srcTop,
    int32_t srcRight,
    int32_t srcBottom,
    uint8_t *pDest,
    int32_t destX,
    int32_t destY,
    const uint8_t *pShadeTable,
    int32_t srcStride,
    int32_t destStride
); /* VA 0x00446240 */
void Race_DrawPauseMenu(void); /* VA 0x004383B0 */
void Race_DrawConfirmDialog(void); /* VA 0x00438880 */
extern volatile int32_t g_raceViewportMode4949C4; /* VA 0x004949C4 */
void Race_PresentScreen(void); /* VA 0x00446410 */
void Race_PresentScreenThunk(void); /* VA 0x0043E6C0 */
int32_t Race_ExecuteRasterCommands(const volatile MenuRasterContext *context); /* VA 0x00438030 */
void Race_SceneReset(void); /* VA 0x0043E6D0 */

typedef struct ScreenScaleFactor {
    double x;
    double y;
} ScreenScaleFactor;

extern ScreenScaleFactor g_viewportScreenScaleTable[4]; /* VA 0x004949F0 */
extern volatile int32_t g_SplitScreenMode; /* VA 0x00552F58 */
extern volatile int32_t g_CameraViewportWidth; /* VA 0x005285C4 */
extern volatile int32_t g_CameraViewportHeight; /* VA 0x00552F50 */
extern volatile int32_t g_raceProjectionWidth552D80; /* VA 0x00552D80 */
extern volatile int32_t g_raceProjectionHeight552F5C; /* VA 0x00552F5C */
extern volatile int32_t g_raceProjectionScaleX498478; /* VA 0x00498478 */
extern volatile int32_t g_raceProjectionScaleY49847C; /* VA 0x0049847C */
extern uint8_t * volatile g_pVehicleConfigs; /* VA 0x005DAFF4 */
extern volatile int32_t g_WeatherActive[2]; /* VA 0x00552F30 */
extern volatile int32_t g_WeatherViewportCount; /* VA 0x0054F98C */
extern volatile int32_t g_WeatherType; /* VA 0x00553774 */
extern int32_t * volatile g_pRainMesh_P2; /* VA 0x00563C34 */

void Race_InitGraphicsScene(void); /* VA 0x0043E2A0 */
extern const volatile double g_raceResolutionRainFactors[2]; /* VA 0x0047A830 */
int32_t Race_ConfigureScreenResolution(void); /* VA 0x0043DEA0 */
extern volatile double g_RaceTimer; /* VA 0x0054F980 */
void Race_UpdateIntroCamera(void); /* VA 0x0043D410 */
extern void *g_pTrackRoadSequence; /* VA 0x00552F60 */
void Race_UpdateWrongWayWarning(int32_t vehicle_index, double delta_time); /* VA 0x0043EDF0 */
extern volatile int32_t g_ShowDebugCoords; /* VA 0x004949BC */
extern volatile double g_CameraPosX; /* VA 0x005532C0 */
extern volatile double g_CameraPosY; /* VA 0x005532B8 */
extern volatile double g_CameraPosZ; /* VA 0x00553288 */
extern volatile double g_CameraAngleX; /* VA 0x006192F8 */
extern volatile double g_CameraAngleY; /* VA 0x00619318 */
extern volatile double g_CameraAngleZ; /* VA 0x00619308 */
extern volatile int32_t g_variable5532B0; /* VA 0x005532B0 */
extern const uint8_t * volatile g_pHudFontData525E58; /* VA 0x00525E58 */
void Race_DrawDebugCoords(void); /* VA 0x0043EC70 */
void Race_LoadStage1(void); /* VA 0x00418B70 */
void Race_LoadSavedSettings(void); /* VA 0x00419260 */
void Race_ResolveTrackNames(void); /* VA 0x004198D0 */
extern volatile int32_t g_raceFallbackOrder[8]; /* VA 0x004972B0 */
void Race_LoadTrackAssets(void); /* VA 0x00418DD0 */
void Race_LoadStage2(void); /* VA 0x00418BE0 */
void Race_InitTrackSegments(void); /* VA 0x0041B360 */
#define sub_0041B360 Race_InitTrackSegments
int32_t Race_BuildRoadSequence(void); /* VA 0x00416250 */
void Race_DrawLoadingProgress(int32_t progress); /* VA 0x00418A60 */
#define sub_00418A60 Race_DrawLoadingProgress
void Race_InitTransparencyTable(void); /* VA 0x0041B400 */
#define sub_0041B400 Race_InitTransparencyTable
extern uint8_t * volatile g_variable563CF8; /* VA 0x00563CF8 */
extern uint8_t * volatile g_pLisaTransparencyLUT; /* VA 0x0063C5B4 */
extern uint8_t * volatile g_pLisaShadeTable63C5F4; /* VA 0x0063C5F4 */
void Race_SetupVehicles(void); /* VA 0x0041D190 */
void Race_InitVehicleConfigs(void); /* VA 0x0041E740 */
#define sub_0041E740 Race_InitVehicleConfigs
void Race_InitSoundSystem(void); /* VA 0x0041F9B0 */
void Race_InitSceneAndCars(void); /* VA 0x0041B470 */
void PosAnim_PrepareKeyframes(void); /* VA 0x004356D0 */
int32_t Race_LoadTrackSplines(void); /* VA 0x00414E40 */
typedef struct RaceSkidGeometryRecord {
    LisaObjectMesh mesh;
    uint8_t opaque_tail[176]; /* remainder of the verified 0xc4-byte stride */
} RaceSkidGeometryRecord;
extern RaceSkidGeometryRecord g_skidGeometryRecords[700]; /* VA 0x005DFE70 */
extern struct LisaObjectDescriptor * volatile g_pSkidObjectDescriptors; /* VA 0x00563CEC */
extern volatile int32_t g_skidObjectCursor; /* VA 0x005532F0 */
void Race_InitSkidObjects(void); /* VA 0x0041CE20 */
typedef struct RaceSceneryGeometryRecord {
    LisaObjectMesh mesh;
    uint8_t opaque_tail[780]; /* remainder of the verified 0x320-byte stride */
} RaceSceneryGeometryRecord;
extern RaceSceneryGeometryRecord g_sceneryGeometryRecords[200]; /* VA 0x00528800 */
extern struct LisaObjectDescriptor * volatile g_pSceneryObjectDescriptors; /* VA 0x0054F994 */
struct SoundRequest;
extern volatile struct SoundRequest g_raceSpatialSoundRequest; /* VA 0x005532D0 */
extern int32_t g_CinematicCameraAngleState; /* VA 0x00563D20 */
extern float g_TrackFlybyCameras[105]; /* VA 0x00498538 */
int32_t Race_PlaySpatialSound(int32_t bank, int32_t group, int32_t sample,
    int32_t loops, int32_t volume, int32_t frequency, int32_t priority,
    float source_x, float source_z); /* VA 0x0043E710 */
void Race_InitSceneryObjects(void); /* VA 0x0041CD70 */
#define sub_0041CD70 Race_InitSceneryObjects
void Race_InitWeather(void); /* VA 0x0041CEA0; weather_init.c */
void Race_ResetState(void); /* VA 0x0041FE60 */
void Race_InitTrackModelGroups(void); /* VA 0x00420090 */
#define sub_00420090 Race_InitTrackModelGroups
void Race_LoadGhostData(void); /* VA 0x00420240 */
void Race_ResetRacerTiming(void); /* VA 0x0041F8F0 */
#define sub_0041F8F0 Race_ResetRacerTiming
extern volatile uint32_t g_raceTrackBestTimeWords[2]; /* VA 0x0054F9B0 */
void Race_LoadStage3(void); /* VA 0x00418C40 */
#define sub_00418C40 Race_LoadStage3

extern volatile uint8_t g_variable5531D0[176]; /* VA 0x005531D0 */
extern char g_variable553790[32];              /* VA 0x00553790 */
extern char g_variable552F40[32];              /* VA 0x00552F40 */
extern volatile int32_t g_variable563C18;      /* VA 0x00563C18 */
extern volatile int32_t g_raceExitFlag563D88;    /* VA 0x00563D88 */
extern uint8_t * volatile g_variable525E94;       /* VA 0x00525E94 */
extern char g_variable4953B8[6][30];         /* VA 0x004953B8 */
extern uint32_t * volatile g_pActivePLC;           /* VA 0x0054F9CC */
extern uint32_t * volatile g_pActiveMSH;            /* VA 0x00525E60 */
extern uint32_t * volatile g_pCarsMSH;              /* VA 0x00527F34 */
extern int32_t * volatile g_TrackSegmentTable;     /* VA 0x00552E40 */
void Race_LoadMeshFiles(void); /* VA 0x00419BD0 */

#endif /* IGNITION_RACE_H */
