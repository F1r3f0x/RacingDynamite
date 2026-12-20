#ifndef MAIN_H
#define MAIN_H
#include "race_network_state.h"
#include "game_saved_settings.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mem.h"
#include "getsurf.h"
#include "lisa3d.h"
#include "geputget.h"
#include "scenery_particle.h"

/* Global Game Engine State */
extern int g_GameStage;             /* 0=Init, 1=Run, 2=Shutdown (MAINDOS @ 0x000D7C58, MAINDOS @ 0x00493734) */
extern int g_MenuState;             /* Active menu state (MAINDOS @ 0x00563C3C) */
extern int g_MenuSelection;         /* Selected menu item (MAINDOS @ 0x00563D9C) */
extern int g_SelectedCar;
extern int g_SelectedTrack;
extern int g_InRace;                /* 1 if in race (MAINDOS @ 0x00525E5C) */
extern uint8_t *g_pMenuCol;
extern uint8_t *g_pMenuTab;
extern int g_CheckpointCount;
extern uint8_t *g_pCheckpoints;
extern char g_TrackDir[64];
extern char g_TrackName[64];
extern uint8_t * volatile g_pTrackCOL;
extern uint8_t *g_pTrackPIC;
extern uint8_t *g_pTrackSHD;
extern uint8_t *g_pTrackTAB;
extern uint8_t *g_pTrackPOS;
extern uint8_t *g_pTrackTRI;
extern uint8_t *g_pAIControllers;
extern int g_TrackWaypointCount;
extern uint8_t *g_pTrackSHD_Copy;
extern int g_MemoryAllocated;

#pragma pack(push, 4)
typedef struct SceneryObstacle {
    int type;                /* 0x00 */
    int model_index;         /* 0x04 */
    int active_state;        /* 0x08: 0=idle/checkpoint, 1=dynamic/flying, -1=disabled */
    double pos_x;            /* 0x0C */
    double pos_y;            /* 0x14 */
    double pos_z;            /* 0x1C */
    double vel_x;            /* 0x24 */
    double vel_y;            /* 0x2C */
    double vel_z;            /* 0x34 */
    double rot_x;            /* 0x3C */
    double rot_y;            /* 0x44 */
    double rot_z;            /* 0x4C */
    double ang_vel_x;        /* 0x54 */
    double ang_vel_y;        /* 0x5C */
    double ang_vel_z;        /* 0x64 */
    double bbox_min_x;       /* 0x6C */
    double bbox_max_x;       /* 0x74 */
    double bbox_min_z;       /* 0x7C */
    double bbox_max_z;       /* 0x84 */
    float mass;              /* 0x8C */
    float anim_timer;        /* 0x90 */
    int anim_max_ticks;      /* 0x94 */
} SceneryObstacle;
#pragma pack(pop)

extern int g_SceneryObstacleCount;
extern SceneryObstacle *g_pSceneryObstacles;

extern int g_ScreenWidth;
extern int g_ScreenHeight;
extern int g_ScreenBPP;
extern int g_ScreenMode;

extern int g_TimerTickCount;
extern double g_LastFrameTime;
extern int g_FrameStep;
extern int g_AccumulatedFrames;
extern int g_TotalFrameCount;
extern int g_IsGamePaused;
extern int g_GameMode;
extern int g_PauseStartTime;
extern double g_RaceTimeSeconds;
extern uint8_t *g_pVehicleShadowTable;

extern double g_CollisionContactX;
extern double g_CollisionContactZ;
extern double g_CollisionNormalAngle;

#pragma pack(push, 4)


typedef struct CameraEffect {
    int type;                /* 0x00 */
    int pos_x;               /* 0x04 */
    int pos_y;               /* 0x08 */
    int pos_z;               /* 0x0C */
    int target_car;          /* 0x10 */
    int duration;            /* 0x14 */
    int active;              /* 0x18 */
} CameraEffect;

typedef struct DynamicObject {
    int field_0;             /* 0x00 */
    int pos_x;               /* 0x04 */
    int pos_y;               /* 0x08 */
    int pos_z;               /* 0x0C */
    int rot_x;               /* 0x10 */
    int rot_y;               /* 0x14 */
    int rot_z;               /* 0x18 */
    int field_1c;            /* 0x1C */
} DynamicObject;

typedef struct SoundSample {
    uint8_t  *data;              /* 0x00 */
    uint32_t  num_samples;       /* 0x04 */
    uint32_t  loop_start;        /* 0x08 */
    uint32_t  loop_len;          /* 0x0C */
    uint32_t  field_10;          /* 0x10 */
    uint32_t  field_14;          /* 0x14 */
    uint32_t  field_18;          /* 0x18 */
    uint32_t  field_1c;          /* 0x1C */
    uint32_t  field_20;          /* 0x20 */
    uint32_t  field_24;          /* 0x24 */
    uint32_t  field_28;          /* 0x28 */
    uint32_t  field_2c;          /* 0x2C */
    uint32_t  field_30;          /* 0x30 */
    uint32_t  field_34;          /* 0x34 */
    uint32_t  field_38;          /* 0x38 */
    uint32_t  field_3c;          /* 0x3C */
    uint32_t  field_40;          /* 0x40 */
    uint32_t  field_44;          /* 0x44 */
    uint32_t  field_48;          /* 0x48 */
    uint32_t  field_4c;          /* 0x4C */
    uint32_t  bits_per_sample;   /* 0x50 */
    uint32_t  sample_rate;       /* 0x54 */
    uint32_t  field_58;          /* 0x58 */
    uint32_t  field_5c;          /* 0x5C */
} SoundSample;

typedef struct SoundChannel {
    int id;                  /* 0x00 */
    int sample_idx;          /* 0x04 */
    int pitch;               /* 0x08 */
    int volume;              /* 0x0C */
    int active;              /* 0x10 */
} SoundChannel;

typedef struct AmbientSoundEmitter {
    int sound_id;            /* 0x00 */
    int channel_id;          /* 0x04 */
    int pos_x;               /* 0x08 */
    int pos_y;               /* 0x0C */
    int pos_z;               /* 0x10 */
} AmbientSoundEmitter;

typedef struct TrackParticleEmitter {
    int particle_type;       /* 0x00 */
    int pos_x;               /* 0x04 */
    int pos_y;               /* 0x08 */
    int pos_z;               /* 0x0C */
    int interval;            /* 0x10 */
    int timer;               /* 0x14 */
    int lifetime;            /* 0x18 */
} TrackParticleEmitter;

typedef struct WeatherEmitter {
    int type;                /* 0x00 */
    int spawn_y;             /* 0x04 */
    int timer;               /* 0x08 */
} WeatherEmitter;

typedef struct TrackObject {
    int field_0;             /* 0x00 */
    void *mesh_data;         /* 0x04 */
    int dummy8;              /* 0x08 */
    int pos_x;               /* 0x0C */
    int pos_y;               /* 0x10 */
    int pos_z;               /* 0x14 */
    short dummy18;           /* 0x18 */
    short dummy1a;           /* 0x1A */
    short dummy1c;           /* 0x1C */
    short field_1e;          /* 0x1E */
    short field_20;          /* 0x20 */
} TrackObject;
#pragma pack(pop)

/* Additional engine global variables */
extern uint8_t *g_pTrackCollisions;
extern uint8_t *g_CarConfigs;
extern uint8_t *g_CarMeshes;
extern uint8_t *g_DynamicMeshBuffer;
extern void *g_DynamicObjectPointers;
extern DynamicObject *g_pDynamicObjects;
extern int g_ActiveVehicleCount;
extern int g_EliminationFlag;
extern int g_EliminationTargetCar;
extern int g_LanguageId;
extern volatile int32_t g_SplitScreenMode;
extern int g_EliminatedCarCount;
extern int g_RemainingCarCount;
extern int *g_pObstacleTriggerTable;
extern int *g_pObstacleStateTable;
extern double g_CountdownTimer;
extern int g_CurrentTick;
extern int g_StartTick;
extern int g_RacePhase;
extern int g_TotalRaceFrames;
extern int g_DemoMode;
extern int g_SelectedCameraView;
extern int g_ParticleEffectsEnabled;
extern uint8_t *g_pAIThreatTable;
extern CameraEffect g_CameraEffect;
extern int g_AmbientEmitterCount;
extern AmbientSoundEmitter *g_pAmbientEmitters;
extern int g_SoundMuted;
extern int g_SoundStateTable[32];
extern int g_TrackEmitterCount;
extern TrackParticleEmitter *g_pTrackEmitters;
extern int g_WeatherParticleCount;
extern WeatherEmitter *g_pWeatherEmitters;
extern int g_TrackCandidateCount;
extern TrackObject **g_pTrackCandidates;
extern void *g_pSRF_RaycastTable;
extern uint8_t g_GhostDataBuffer[0x49d4c];
extern int g_GhostCarLoaded;
extern uint8_t g_TrackBinaryCache[0x597];
extern int g_TickInt;                            /* ds:0xab5dc - authentic timer tick counter */

/* Engine helper declarations */
double Math_RandomFloat(void);
void   Audio_PlaySample(int ch, int sample, int pan, int unk, int volume, int freq, int loop);
SoundChannel *Audio_GetChannel(int ch);
/* Windows Lisa_CreateDynamicObject is declared by lisa3d.h. Unmigrated DOS
 * callers below the reconstruction boundary require independent recovery. */
/* Windows Lisa_MoveDynamicObject is declared in lisa3d.h; DOS callers remain unmigrated. */
int    Lisa_DeleteDynamicObject(void *obj);
void  *Surface_GetHeightAtPoint(int x, int y, int z);
void   Surface_FreeSRF(void);
unsigned int FX_SpawnParticle(SceneryParticle *p);
void   FX_SpawnCameraParticle(CameraEffect *c);
void   FX_UpdateEngineSmoke(void);
void   FX_UpdateTurboFlames(void);
void   FX_UpdateSparks(void);
void   HUD_ShowAnnouncementBanner(const char *msg, int param2, int param3, int param4);
void   HUD_DrawPlayerSplitTimer(int param1, int *param2);
void   HUD_DrawDemoWatermark(int a, int b, int c, int d);
void   HUD_UpdateLapCounters(void);
int    Input_IsKeyDown(int scancode);
int    Input_WasKeyPressed(int scancode);
int    Input_WasKeyRepeated(int scancode);
void   Input_PollKeyboard(void);
int    Input_InitKeyboard(int initial_delay, int repeat_interval);
int    Input_ShutdownKeyboard(void);
void   Obstacle_ResetActions(void);
void   Obstacle_SetTriggerState(int *state, int val);
void   Sound_FreeSample(int idx);

/* Function prototypes */
int  Menu_Init(void);
int  App_FrameTick(void);
int  App_Init(void);
void App_Shutdown(void);
void AI_FollowTrackSplines(int car_idx);
int  Game_Init(void);
int  Track_LoadAllAssets(void);
int  App_SetVideoMode(void);
void Track_LoadPlacementsAndCars(void);
void Mesh_LoadTrackAndCars(void);
void Texture_LoadAllPages(void);
int  Track_LoadSplines(void);
void Race_InitSceneAndCars(void);
void Race_ResolveVehicleCollisions(void);
void Race_CheckCheckpointTriggers(void);
void Car_UpdateAxleSpeeds(int car_idx);
void Car_VerticalDynamics(int car_idx);
void Car_PhysicsTick(int car_idx);
int  Math_Signum(int val);
void Physics_ReflectVelocityOffNormal(double *pVec);
void Car_CheckLandingStatus(int car_idx);
void Car_UpdateShadowTracking(int car_idx);
void Car_UpdateBodyVelocity(int car_idx);
double Timer_GetDeltaTime(void);
int  Collision_TestLineIntersection(double *car1, double *car2);
int  Collision_TestPolygonOverlap(float *poly1_x, float *poly1, int count1, float *poly2, int count2);
int  Collision_FilterTrackClearance(int tri_idx, int pos_x, int pos_y, int pos_z, int is_wall);
void *Collision_RaycastVehicleSphere(int x, int y, int z, int car_idx);
void *Collision_TestTrackTriangles(uint32_t world_x, uint32_t world_y, int world_z, int radius, int flags);
void Car_SpawnExplosionEffects(int car1_idx, int car2_idx);
void Car_HandleElimination(void);
void Car_ChangeMesh(int car_idx);
void Car_ApplyMeshDamage(int car_idx, int impact_severity);
void Car_UpdateEffects(void);
void Audio_UpdateDynamicDoppler(void);
void Track_SpawnEnvironmentalParticles(void);
void Track_SpawnWeatherParticles(void);
void FX_UpdateSkidMarks(void);
void FX_UpdateTransparentSpriteObject(void *particle, int instance_idx);
void FX_UpdateTransparentSpriteObject2(void *particle, int instance_idx);
void FX_UpdateHandlePlotObject(void *particle, int instance_idx);
void FX_UpdateSuperPlotObject(void *particle, int instance_idx);
void Obstacle_SimulateDynamics(void *obstacle);
void FX_UpdateFlyingParticles(void *particle, int instance_idx);
void Obstacle_TriggerAction(void);
void AI_InitSteeringConeLookup(void);
void Ghost_LoadCarAndPath(void);
void Track_LoadBinaryCache(void);
void Sound_FreeAllSounds(void);
void Audio_Init(void);
int  CDAudio_SetVolume(int volume);
int  Sound_LoadAsset(const char *path, int type, int bank);
int  Sound_LoadWAV(const char *path, int type, int bank, int sample_idx);
int  Sound_LoadPAT(const char *path, int type, int bank, int sample_idx);
int  Sound_LoadRW8(const char *path, int type, int bank, int sample_idx);
int  Sound_LoadXI(const char *path, int type, int bank, int sample_idx);
int  Sound_InsertSample(int type, int bank, int sample_idx, SoundSample *sample);
int  Sound_FreeSlot(int type, int bank);
void Sound_InitAndLoadPools(void);
void Game_Shutdown(void);
void Race_UpdateCountdownAndFinish(void);
void HUD_UpdateRaceTimes(void);
void Input_ProcessRaceHotkeys(void);
void Input_PollPlayerVehicleControls(void);
void Ghost_SaveCarAndPath(void);
void Track_SaveBinaryCache(void);
void VGA_SetPalette(const uint8_t *col_data);
void VGA_SetPaletteRaw(const uint8_t *pal);
int Menu_Init(void);
int Menu_Tick(void);

extern int FixedMul10(int a, int b);
#pragma aux FixedMul10 = \
    "imul edx" \
    "shrd eax, edx, 10" \
    parm [eax] [edx] value [eax] modify [edx];

/* Native Windows platform backing is declared in platform.h. */

/* Verified Windows Game State Dispatcher (IGN_WIN.EXE @ 0x004172B0) */
#ifdef _WIN32
int32_t Game_StateDispatcher(void);
#else
void Game_StateDispatcher(void);
#endif

/* Windows game-state dispatcher globals and child prototypes */
extern volatile int32_t g_variable54F9C8;            /* VA 0x0054F9C8 */
extern volatile int32_t g_variable527F70;            /* VA 0x00527F70 */
extern volatile int32_t g_variable5285C8;            /* VA 0x005285C8 */
extern volatile int32_t g_variable4949B8;            /* VA 0x004949B8 */
extern volatile double g_raceDeltaTime563D80;        /* VA 0x00563D80 */
extern volatile int32_t g_raceExitFlag563D88;        /* VA 0x00563D88 */
extern volatile int32_t g_variable5532C8;            /* VA 0x005532C8 */
extern volatile int32_t g_variable553070;            /* VA 0x00553070 */
extern volatile int32_t g_variable553280;            /* VA 0x00553280 */
extern uint8_t * volatile g_pCarNameHandles553788;   /* VA 0x00553788 */
extern volatile int32_t g_variable5DAFF8;            /* VA 0x005DAFF8 */
extern volatile int32_t g_variable5530B8;            /* VA 0x005530B8 */
extern volatile double g_subTickAccumulator54F9A0;   /* VA 0x0054F9A0 */
extern volatile double g_cameraTickAccumulator563BD0; /* VA 0x00563BD0 */
extern volatile double g_cameraTickTimeElapsed563D48; /* VA 0x00563D48 */
extern volatile int32_t g_variable4949A0;            /* VA 0x004949A0 */
extern volatile int32_t g_variable5532B0;            /* VA 0x005532B0 */

void Game_ProcessCDPrompt(void);
#define sub_004182D0 Game_ProcessCDPrompt
void Race_LoadStage3(void);
#define sub_00418C40 Race_LoadStage3
void Race_LoadStage2(void);
#define sub_00418BE0 Race_LoadStage2
void Race_LoadStage1(void);
#define sub_00418B70 Race_LoadStage1
void Race_UpdateCountdown(void);
void Menu_SendRaceState(int32_t *p_multiplayer_mode, uint8_t *p_racer_states, uint8_t *session);
#define sub_0040E0A0 Menu_SendRaceState
void Menu_ReceiveRaceState(int32_t *p_multiplayer_mode, uint8_t *p_racer_states, uint8_t *session, double elapsed_time);
#define sub_0040D7A0 Menu_ReceiveRaceState
void Race_UpdateRacerMidpoint(int32_t racer_index);
void Race_StepPhysicsFrame(double delta_time);
void Race_ResetVehicleToRoad(void);
void Race_UpdateVehicleObjects(int32_t racer_index);
int32_t Lisa_RemoveObjectFromCell(uint8_t *car_name_handle);
int32_t Log_Printf(const char *format, ...);
void Race_UpdateChaseCamera(void);
void Race_DispatchVehicleEffects(void);
void Audio_MixCallback(void);
void Race_UpdateWeatherBounds(void);
void Race_UpdateWrongWayWarning(int32_t racer_index, double delta_time);
void Race_UpdateGhostMotion(void);
void Race_PresentScreenThunk(void);
void Race_UpdateVehicleVisualEffects(void);
void Input_DispatchActiveControl(void);
void Race_UpdateVehicleTransitionParent(void);
void Race_SpawnPeriodicExhaustParticles(void);
void Race_UpdateSceneryParticles(void);
void PosAnim_UpdatePlayback(void);
void Race_RenderViewportFrame(double delta_time);
void Input_PollJoystickControls(void);
void Menu_WaitForLoadReady(int32_t *p_multiplayer_mode);
#define sub_0040D3D0 Menu_WaitForLoadReady
void Menu_WaitForStartReady(int32_t *p_multiplayer_mode);
#define sub_0040D5C0 Menu_WaitForStartReady
void Race_ResetRacerTiming(void); /* Windows VA 0x0041F8F0 */
void Race_Teardown(void);
int sprintf(char *buffer, const char *format, ...);

#endif /* MAIN_H */
