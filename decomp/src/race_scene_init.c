/* Complete scene initialization; original filename and TU boundaries unknown. */
#include "race_scene_init.h"
#include "platform.h"
#include "race_checkpoint_collision.h"
#include "race_doppler_update.h"
#include "race_road_sequence.h"
#include "race_vehicle_setup.h"
#include "race_vehicle_object_update.h"
#include "race_ghost_motion.h"
#include "pos_animation.h"
#include "mem.h"
#include "log.h"
#include "crt_exit.h"
#include <stdlib.h>
extern volatile int32_t g_raceSetting525E68, g_raceSetting527F78;
extern volatile int32_t g_raceSetting553084, g_raceTrackStyle563CE8;
extern volatile int32_t g_raceHudFontLayoutIndex527F2C;
extern volatile int32_t g_raceCheckpointCount54F954, g_raceDopplerCount563CF0;
extern volatile int32_t g_raceEnvironmentalCount563D78, g_raceWeatherParticleCount552F78;
extern volatile uint32_t g_raceTrackTextureBytes54F974;
extern uint8_t *volatile g_raceTrackTexture5530F0;
extern uint8_t *volatile g_raceTextureEnd553110;
extern uint8_t *volatile g_raceTrackPositions553064;
extern const unsigned char *volatile g_spriteRenderLookup;
extern int32_t g_CurrentTrackIndex;
/* Same C record tags/layout as the existing complete race.c consumers. Only
 * pointer cells are external; no independent list backing or limit is added. */
typedef struct RaceEnvironmentalSource {
    int32_t descriptor, kind, timer;
} RaceEnvironmentalSource;
typedef struct RaceSceneryParticleSource {
    int32_t descriptor, kind, timer, phase;
} RaceSceneryParticleSource;
extern volatile RaceEnvironmentalSource *volatile g_raceEnvironmentalSources;
extern volatile RaceSceneryParticleSource *volatile g_raceSceneryParticleSources;
typedef char SceneEnvironmental12
    [(sizeof(RaceEnvironmentalSource) == 12 && offsetof(RaceEnvironmentalSource, kind) == 4) ? 1 : -1];
typedef char SceneWeather16[(sizeof(RaceSceneryParticleSource) == 16 &&
                             offsetof(RaceSceneryParticleSource, phase) == 12)
                                ? 1
                                : -1];
const double g_sceneAngleScale = 572.957795130822;
char g_sceneArrowError[] = "Error while creating car arrow obj\n";
char g_sceneNameError[] = "Error while creating car name obj\n";
char g_sceneShadowError[] = "Error while creating shadow\n";
char g_sceneWheelError[] = "Error while creating wheel\n";
char g_sceneCarError[] = "Error while creating car\n";
char g_sceneFlareError[] = "Error while creating lens flaires";
char g_sceneCheckpointError[] = "Ingen info om kollisions objektet!!\n";
char g_sceneWorldError[] = "Error while creating the world";
char g_sceneSurfaceFormat[] = "LEVELS\\%s%s.SRF";
#define PLC(o) (*(volatile int32_t *)((uint8_t *)g_pActivePLC + (uint32_t)(o)))
#define POS(o) (*(volatile int32_t *)(g_raceTrackPositions553064 + (uint32_t)(o)))
#define PLAYER(o) (*(volatile int32_t *)(g_pGamePlayers + (uint32_t)(o)))
#define RACER(o) (*(volatile double *)(g_pGameRacerStates + racer_offset + (uint32_t)(o)))
#define LIVE_COUNT (*(volatile int32_t *)&g_NumRacers)
#define TRACK (*(volatile int32_t *)&g_CurrentTrackIndex)
#define DESC(base, off) ((volatile LisaObjectDescriptor *)((uint8_t *)(base) + (uint32_t)(off)))
#define ADD32(a, b) ((int32_t)((uint32_t)(a) + (uint32_t)(b)))
#define ACCOUNT(bytes) (g_variable494980 = ADD32(g_variable494980, (bytes)))
/* Ordinary C casts use the compiler's real private ST(0) _ftol. Keep the low
 * DWORD of its signed64 result, including invalid/overflow conversions. */
#define CONVERT(base, off, field, value)                                                                \
    do {                                                                                                \
        converted = (int32_t)(__int64)(value);                                                          \
        DESC(base, off)->field = converted;                                                             \
    } while (0)
#define POSITION(base, off)                                                                             \
    do {                                                                                                \
        CONVERT(base, off, position_x, RACER(0));                                                       \
        CONVERT(base, off, position_y, RACER(8));                                                       \
        CONVERT(base, off, position_z, RACER(16));                                                      \
    } while (0)
#define ANGLES(base, off)                                                                               \
    do {                                                                                                \
        CONVERT(base, off, parameter_x, RACER(0x108) * g_sceneAngleScale);                              \
        CONVERT(base, off, parameter_y, RACER(0xf8) * g_sceneAngleScale);                               \
        CONVERT(base, off, parameter_z, RACER(0x110) * g_sceneAngleScale);                              \
    } while (0)
#define ZERO_ANGLES(base, off)                                                                          \
    do {                                                                                                \
        DESC(base, off)->parameter_x = 0;                                                               \
        DESC(base, off)->parameter_y = 0;                                                               \
        DESC(base, off)->parameter_z = 0;                                                               \
    } while (0)
#define WORLD_POSITION(base, off, height)                                                               \
    do {                                                                                                \
        DESC(base, off)->position_x = ADD32(PLC(plc_offset + 12), 25600);                               \
        DESC(base, off)->position_y = ADD32(PLC(plc_offset + 16), height);                              \
        DESC(base, off)->position_z = ADD32(PLC(plc_offset + 20), 25600);                               \
        ZERO_ANGLES(base, off);                                                                         \
    } while (0)
#define WORLD_CREATE()                                                                                  \
    Lisa_CreateDynamicObject(                                                                           \
        DESC(g_posAnimatedDescriptors, descriptor_offset),                                              \
        (const volatile LisaObjectMesh *)(g_pActiveMSH + (uint32_t)PLC(plc_offset + 4)), 0,             \
        (uint32_t)tag, (uint32_t)g_roadPlacementLookup553784[index].section, 0xffffffffu,               \
        (uint32_t)g_TrackSegmentTable[(uint32_t)index * 3u])
/* @original Race_InitSceneAndCars (IGN_WIN.EXE @ 0x0041B470, original source unknown) */
void Race_InitSceneAndCars(void)
{
    int32_t remembered = -1, index, tag, slot, phase, converted, wheel, option;
    uint32_t offset, plc_offset, descriptor_offset, racer_offset, player_offset;
    uint32_t wheel_offset, name_texture, aligned;
    void *temporary;
    volatile uint32_t *camera_words, *mesh;
    volatile uint8_t *name_mesh, *wheel_mesh, *shadow_mesh, *projection_mesh;
    char surface_path[52];

    Lisa_InitEngineMemory();
    *(volatile int32_t *)((uint8_t *)g_lisaCamera + 0x58) = g_raceSetting525E68;
    camera_words = (volatile uint32_t *)((uint8_t *)g_lisaCamera + 0x30);
    if (g_raceTrackStyle563CE8 < 3) {
        camera_words[0] = 0;
        camera_words[1] = 0x3ff00000u;
    } else {
        camera_words[0] = 0;
        camera_words[1] = 0xbff00000u;
    }
    offset = 0;
    do {
        g_lisaTextureSheets[offset / 4] =
            *(uint8_t *volatile *)((uint8_t *)&g_raceTrackTexture5530F0 + offset);
        offset += 4;
    } while (offset < 36);

    /* Align the scratch page even if calloc returned NULL. */
    temporary = calloc(0x20000, 1);
    aligned = ((uint32_t)temporary + 0xffffu) & 0xffff0000u;
    if (g_raceSetting527F78 == 0) {
        offset = 0;
        do {
            Lisa_GenerateMipmaps(g_lisaTextureSheets + offset / 4, 500, 0, 0, 64, 64, 100, aligned,
                                 g_pTrackCOL + 8);
            offset += 4;
        } while (offset < 36);
    } else if (g_raceSetting527F78 == 1) {
        Lisa_LoadOrCreateShadingTable(aligned, g_pTrackCOL + 8);
        Lisa_GenerateMipmaps(g_lisaTextureSheets, 800, 0, 3, 64, 64,
                             (int32_t)g_raceTrackTextureBytes54F974 / 256, aligned, g_pTrackCOL + 8);
        offset = 4;
        do {
            Lisa_GenerateMipmaps(g_lisaTextureSheets + offset / 4, 500, 0, 0, 64, 64, 100, aligned,
                                 g_pTrackCOL + 8);
            offset += 4;
        } while (offset < 36);
    }
    free(temporary);
    g_raceHudLayoutSelectorTable[0] = 1;
    g_raceHudLayoutSelectorTable[1] = 0;
    g_raceHudLayoutSelectorTable[2] = 0;
    g_raceHudLayoutSelectorTable[3] = 0;
    g_raceHudLayoutSelectorTable[4] = 0;
    g_raceHudLayoutSelectorTable[5] = 0;
    g_raceHudLayoutSelectorTable[6] = 0;
    g_raceHudLayoutSelectorTable[7] = 0;
    g_raceHudLayoutSelectorTable[8] = 2;
    g_raceHudLayoutSelectorTable[9] = 1;
    g_raceHudLayoutSelectorTable[10] = 1;
    g_raceHudLayoutSelectorTable[11] = 1;
    g_raceHudLayoutSelectorTable[12] = 1;
    g_raceHudLayoutSelectorTable[13] = 1;
    g_raceHudLayoutSelectorTable[14] = 1;
    g_raceHudLayoutSelectorTable[15] = 0;
    g_raceHudLayoutSelectorTable[16] = 2;
    g_raceHudLayoutSelectorTable[17] = 1;
    g_raceHudLayoutSelectorTable[18] = 1;
    g_raceHudLayoutSelectorTable[19] = 1;
    g_raceHudLayoutSelectorTable[20] = 1;
    g_raceHudLayoutSelectorTable[21] = 1;
    g_raceHudLayoutSelectorTable[22] = 1;
    g_raceHudLayoutSelectorTable[23] = 0;
    g_raceHudFontLayoutIndex527F2C = 6;
    g_ActiveFontColor =
        g_raceHudLayoutSelectorTable[(uint32_t)g_IsSplitScreen + ((uint32_t)g_ScreenSizeSetting +
                                                                  (uint32_t)g_gameResolutionMode * 4u) *
                                                                     2u];
    if (g_gameResolutionMode != 0) {
        g_raceHudFontLayoutIndex527F2C = 7;
    }
    if (Lisa_InitSpatialGrid(51200, 51200, 1500) == -1) {
        Mem_FatalOutOfMemory();
    }
    g_posAnimatedDescriptors =
        (LisaObjectDescriptor *)Mem_Calloc(g_variable55307C, (uint32_t)PLC(0) * 32u);
    ACCOUNT((uint32_t)PLC(0) * 32u);
    if (g_posAnimatedDescriptors == 0) {
        Mem_FatalOutOfMemory();
    }
    g_raceCheckpointCount54F954 = 0;
    g_raceDopplerCount563CF0 = 0;
    g_raceEnvironmentalCount563D78 = 0;
    g_raceWeatherParticleCount552F78 = 0;
    g_sceneLensFlareCount54F9B8 = 0;
    index = 0;
    plc_offset = 0;
    descriptor_offset = 0;
    if (PLC(0) > 0) {
        do {
            tag = PLC(plc_offset + 8);
            if (tag < 100) {
                if (WORLD_CREATE() == -1) {
                    Log_Printf(g_sceneWorldError);
                    exit(1);
                }
                WORLD_POSITION(g_posAnimatedDescriptors, descriptor_offset, 0);
                Lisa_MoveDynamicObject(DESC(g_posAnimatedDescriptors, descriptor_offset));
            }
            descriptor_offset += 32;
            plc_offset += 20;
            index = ADD32(index, 1);
        } while (index < PLC(0));
    }

    /* Only the second pass applies the scenery filters. */
    sprintf(surface_path, g_sceneSurfaceFormat, g_variable553790, g_variable552F40);
    index = 0;
    descriptor_offset = 0;
    plc_offset = 0;
    if (PLC(0) > 0) {
        do {
            tag = PLC(plc_offset + 8);
            if (tag > 99 && (tag < 300 || tag > 349 || g_raceSetting553084 != 0) &&
                (tag < 150 || tag > 199 || g_raceSetting553084 != 0) &&
                (tag != 357 || g_raceSetting553084 != 0) &&
                ((tag != 350 && tag != 351) || POS((uint32_t)index * 4u) == -1 ||
                 g_raceSetting553084 != 0)) {
                if (WORLD_CREATE() == -1) {
                    Log_Printf(g_sceneWorldError);
                    exit(1);
                }
                WORLD_POSITION(g_posAnimatedDescriptors, descriptor_offset, 0);
                Lisa_MoveDynamicObject(DESC(g_posAnimatedDescriptors, descriptor_offset));
                tag = PLC(plc_offset + 8);
                if (tag > 149 && tag < 200) {
                    g_raceCheckpointCount54F954 = ADD32(g_raceCheckpointCount54F954, 1);
                }
                tag = PLC(plc_offset + 8);
                if (tag > 399 && tag < 500 && (tag != 406 || TRACK != 1 || g_raceSetting553084 != 0)) {
                    g_raceDopplerCount563CF0 = ADD32(g_raceDopplerCount563CF0, 1);
                }
                tag = PLC(plc_offset + 8);
                if (((tag > 349 && tag < 360) || tag == 304) &&
                    (tag != 357 || g_raceSetting553084 != 0)) {
                    g_raceEnvironmentalCount563D78 = ADD32(g_raceEnvironmentalCount563D78, 1);
                    if (PLC(plc_offset + 8) == 357 && remembered == -1) {
                        g_raceDopplerCount563CF0 = ADD32(g_raceDopplerCount563CF0, 1);
                        remembered = index;
                    }
                }
                tag = PLC(plc_offset + 8);
                if (tag > 299 && tag < 350 && (tag != 302 || TRACK != 1 || g_raceSetting553084 != 0)) {
                    g_raceWeatherParticleCount552F78 = ADD32(g_raceWeatherParticleCount552F78, 1);
                }
                if (PLC(plc_offset + 8) == 354) {
                    g_sceneLensFlareCount54F9B8 = ADD32(g_sceneLensFlareCount54F9B8, 1);
                }
            }
            descriptor_offset += 32;
            plc_offset += 20;
            index = ADD32(index, 1);
        } while (index < PLC(0));
    }
    phase = 0;
    if (g_raceCheckpointCount54F954 > 0) {
        g_raceCheckpointRecords = (RaceCheckpointRecord *)Mem_Calloc(
            g_variable55307C, (uint32_t)g_raceCheckpointCount54F954 * 152u);
        ACCOUNT((uint32_t)g_raceCheckpointCount54F954 * 152u);
        if (g_raceCheckpointRecords == 0) {
            Mem_FatalOutOfMemory();
        }
        index = 0;
        slot = 0;
        plc_offset = 0;
        if (PLC(0) > 0) {
            do {
                tag = PLC(plc_offset + 8);
                if (tag > 149 && tag < 200) {
                    g_raceCheckpointRecords[slot].descriptor_index = index;
                    slot = ADD32(slot, 1);
                }
                plc_offset += 20;
                index = ADD32(index, 1);
            } while (index < PLC(0));
        }
        index = 0;
        if (g_raceCheckpointCount54F954 > 0) {
            do {
                plc_offset = (uint32_t)g_raceCheckpointRecords[index].descriptor_index * 20u;
                g_raceCheckpointRecords[index].kind = ADD32(PLC(plc_offset + 8), -150);
                g_raceCheckpointRecords[index].position[0] = (double)ADD32(PLC(plc_offset + 12), 25600);
                g_raceCheckpointRecords[index].position[1] = (double)PLC(plc_offset + 16);
                g_raceCheckpointRecords[index].position[2] = (double)ADD32(PLC(plc_offset + 20), 25600);
                /* Separate low/high stores and live base reloads, as in the root. */
                offset = 36;
                do {
                    camera_words = (volatile uint32_t *)((uint8_t *)g_raceCheckpointRecords +
                                                         (uint32_t)index * 152u + offset);
                    camera_words[0] = 0;
                    camera_words[1] = 0;
                    offset += 8;
                } while (offset < 132);
                g_raceCheckpointRecords[index].active_state = 0;
                tag = PLC(plc_offset + 8);
                if (tag == 150 || tag == 154) {
                    g_raceCheckpointRecords[index].collision_mass = 0.3f;
                    g_raceCheckpointRecords[index].collision_inertia = 100.0f;
                    g_raceCheckpointRecords[index].animation_timer = (float)phase;
                    phase = ADD32(phase, 4);
                    g_raceCheckpointRecords[index].animation_ticks = 30;
                    if (g_raceCheckpointRecords[index].animation_ticks <= phase) {
                        phase = 0;
                    }
                } else if (tag == 152) {
                    g_raceCheckpointRecords[index].collision_mass = 25.0f;
                    g_raceCheckpointRecords[index].collision_inertia = 8000.0f;
                } else if (tag == 153) {
                    g_raceCheckpointRecords[index].collision_mass = 2.0f;
                    g_raceCheckpointRecords[index].collision_inertia = 1500.0f;
                } else {
                    Log_Printf(g_sceneCheckpointError);
                    exit(0);
                }
                index = ADD32(index, 1);
            } while (index < g_raceCheckpointCount54F954);
        }
    }

    /* Tag 499 reserves a slot above but does not start a voice. */
    if (g_raceDopplerCount563CF0 > 0) {
        g_raceDopplerSources553078 = (volatile RaceDopplerSource *)Mem_Calloc(
            g_variable55307C, (uint32_t)g_raceDopplerCount563CF0 * 8u);
        ACCOUNT((uint32_t)g_raceDopplerCount563CF0 * 8u);
        if (g_raceDopplerSources553078 == 0) {
            Mem_FatalOutOfMemory();
        }
        index = 0;
        slot = 0;
        plc_offset = 0;
        if (PLC(0) > 0) {
            do {
                tag = PLC(plc_offset + 8);
                if (((tag > 399 && tag < 499) || index == remembered) &&
                    (tag != 406 || TRACK != 1 || g_raceSetting553084 != 0 || index == remembered)) {
                    g_raceDopplerSources553078[slot].descriptor = index;
                    tag = index == remembered ? 0 : ADD32(PLC(plc_offset + 8), -400);
                    g_raceDopplerSources553078[slot].voice =
                        Race_PlaySpatialSound(1, 0, tag, -1, 0, 11000, 0, 0.0f, 0.0f);
                    slot = ADD32(slot, 1);
                }
                plc_offset += 20;
                index = ADD32(index, 1);
            } while (index < PLC(0));
        }
    }
    if (g_raceEnvironmentalCount563D78 > 0) {
        g_raceEnvironmentalSources = (volatile RaceEnvironmentalSource *)Mem_Calloc(
            g_variable55307C, (uint32_t)g_raceEnvironmentalCount563D78 * 12u);
        ACCOUNT((uint32_t)g_raceEnvironmentalCount563D78 * 12u);
        if (g_raceEnvironmentalSources == 0) {
            Mem_FatalOutOfMemory();
        }
        if (g_sceneLensFlareCount54F9B8 > 0) {
            g_sceneLensFlareDescriptors553460 = (volatile LisaObjectDescriptor *)Mem_Calloc(
                g_variable55307C, (uint32_t)g_sceneLensFlareCount54F9B8 * 32u);
            ACCOUNT((uint32_t)g_sceneLensFlareCount54F9B8 * 32u);
            if (g_sceneLensFlareDescriptors553460 == 0) {
                Mem_FatalOutOfMemory();
            }
        }
        index = 0;
        slot = 0;
        plc_offset = 0;
        descriptor_offset = 0;
        if (PLC(0) > 0) {
            do {
                tag = PLC(plc_offset + 8);
                if (tag > 349 && tag < 360 && (tag != 357 || g_raceSetting553084 != 0) &&
                    ((tag != 350 && tag != 351) || POS((uint32_t)index * 4u) == -1 ||
                     g_raceSetting553084 != 0)) {
                    g_raceEnvironmentalSources[slot].descriptor = index;
                    g_raceEnvironmentalSources[slot].kind = ADD32(PLC(plc_offset + 8), -350);
                    if (g_raceEnvironmentalSources[slot].kind == 4 && g_sceneLensFlareCount54F9B8 > 0) {
                        if (Lisa_CreateDynamicObject(
                                DESC(g_sceneLensFlareDescriptors553460, descriptor_offset),
                                (const volatile LisaObjectMesh *)g_sceneFlareMeshPrefix, (void *)3, 200,
                                0, 0xffffffffu, 0) == -1) {
                            Log_Printf(g_sceneFlareError);
                            exit(1);
                        }
                        WORLD_POSITION(g_sceneLensFlareDescriptors553460, descriptor_offset, 80);
                        Lisa_MoveDynamicObject(
                            DESC(g_sceneLensFlareDescriptors553460, descriptor_offset));
                        descriptor_offset += 32;
                    }
                    slot = ADD32(slot, 1);
                }

                /* The count accepts any nonzero override. Filling requires exactly one. */
                if (PLC(plc_offset + 8) == 304 && g_raceSetting553084 == 1) {
                    g_raceEnvironmentalSources[slot].descriptor = index;
                    g_raceEnvironmentalSources[slot].kind = ADD32(PLC(plc_offset + 8), -350);
                    slot = ADD32(slot, 1);
                }
                plc_offset += 20;
                index = ADD32(index, 1);
            } while (index < PLC(0));
        }
    }
    if (g_raceWeatherParticleCount552F78 > 0) {
        g_raceSceneryParticleSources = (volatile RaceSceneryParticleSource *)Mem_Calloc(
            g_variable55307C, (uint32_t)g_raceWeatherParticleCount552F78 * 16u);
        ACCOUNT((uint32_t)g_raceWeatherParticleCount552F78 * 16u);
        if (g_raceSceneryParticleSources == 0) {
            Mem_FatalOutOfMemory();
        }
        index = 0;
        slot = 0;
        phase = 0;
        plc_offset = 0;
        if (PLC(0) > 0) {
            do {
                tag = PLC(plc_offset + 8);
                if (tag > 299 && tag < 350 && (tag != 302 || TRACK != 1 || g_raceSetting553084 != 0)) {
                    g_raceSceneryParticleSources[slot].descriptor = index;
                    g_raceSceneryParticleSources[slot].kind = PLC(plc_offset + 8);
                    if (PLC(plc_offset + 8) == 305) {
                        g_raceSceneryParticleSources[slot].timer = phase;
                        phase = ADD32(phase, 8);
                        if (phase > 32) {
                            phase = 0;
                        }
                    } else {
                        g_raceSceneryParticleSources[slot].timer = 0;
                    }
                    g_raceSceneryParticleSources[slot].phase = 0;
                    slot = ADD32(slot, 1);
                }
                plc_offset += 20;
                index = ADD32(index, 1);
            } while (index < PLC(0));
        }
    }
    g_pRaceCarDescriptors5DB02C =
        (volatile LisaObjectDescriptor *)Mem_Calloc(g_variable55307C, (uint32_t)LIVE_COUNT * 32u);
    ACCOUNT((uint32_t)LIVE_COUNT * 32u);
    if (g_pRaceCarDescriptors5DB02C == 0) {
        Mem_FatalOutOfMemory();
    }

    /* Both arrow slots are allocated but excluded from load accounting. */
    g_pCarNameHandles553788 = (uint8_t *)Mem_Calloc(g_variable55307C, ((uint32_t)LIVE_COUNT + 2u) * 32u);
    ACCOUNT((uint32_t)LIVE_COUNT * 32u);
    if (g_pCarNameHandles553788 == 0) {
        Mem_FatalOutOfMemory();
    }
    g_pRaceWheelDescriptors552FBC =
        (volatile LisaObjectDescriptor *)Mem_Calloc(g_variable55307C, (uint32_t)LIVE_COUNT * 128u);
    ACCOUNT((uint32_t)LIVE_COUNT * 128u);
    if (g_pRaceWheelDescriptors552FBC == 0) {
        Mem_FatalOutOfMemory();
    }
    g_pRaceModel7Descriptors552F70 =
        (volatile LisaObjectDescriptor *)Mem_Calloc(g_variable55307C, (uint32_t)LIVE_COUNT * 32u);
    ACCOUNT((uint32_t)LIVE_COUNT * 32u);
    if (g_pRaceModel7Descriptors552F70 == 0) {
        Mem_FatalOutOfMemory();
    }
    g_pRaceShadowDescriptors552F20 =
        (volatile LisaObjectDescriptor *)Mem_Calloc(g_variable55307C, (uint32_t)LIVE_COUNT * 32u);
    ACCOUNT((uint32_t)LIVE_COUNT * 32u);
    if (g_pRaceShadowDescriptors552F20 == 0) {
        Mem_FatalOutOfMemory();
    }
    index = 0;
    descriptor_offset = 0;
    racer_offset = 0;
    player_offset = 0;
    wheel_offset = 0;
    name_texture = 0;
    name_mesh = g_sceneCarNameMeshes639940;
    wheel_mesh = g_raceWheelGeometryScratch;
    shadow_mesh = g_raceShadowGeometryScratch;
    projection_mesh = g_raceSetupProjection;
    if (LIVE_COUNT > 0) {
        do {
            POSITION(g_pRaceCarDescriptors5DB02C, descriptor_offset);
            ANGLES(g_pRaceCarDescriptors5DB02C, descriptor_offset);
            option = index;
            *(uint16_t *)&option = (uint16_t)((uint16_t)option + 100u);
            if (Lisa_CreateDynamicObject(DESC(g_pRaceCarDescriptors5DB02C, descriptor_offset),
                                         g_ghostCarModels5DB000[PLAYER(player_offset)], (void *)1,
                                         (uint32_t)option, 0, 0xffffffffu, 0) != 0) {
                Log_Printf(g_sceneCarError);
                exit(1);
            }
            if (g_raceObjectUpdateSuppression54F930 == 0) {
                Lisa_MoveDynamicObject(DESC(g_pRaceCarDescriptors5DB02C, descriptor_offset));
            }
            wheel = 4;
            do {
                POSITION(g_pRaceWheelDescriptors552FBC, wheel_offset);
                ANGLES(g_pRaceWheelDescriptors552FBC, wheel_offset);
                if (Lisa_CreateDynamicObject(DESC(g_pRaceWheelDescriptors552FBC, wheel_offset),
                                             (const volatile LisaObjectMesh *)wheel_mesh, (void *)1, 210,
                                             0, 0xffffffffu, 0) != 0) {
                    Log_Printf(g_sceneWheelError);
                    exit(1);
                }
                Lisa_MoveDynamicObject(DESC(g_pRaceWheelDescriptors552FBC, wheel_offset));
                wheel_offset += 32;
                wheel_mesh += 2080;
                --wheel;
            } while (wheel != 0);
            if (PLAYER(player_offset) == 7 && g_raceObjectUpdateSuppression54F930 == 0) {
                POSITION(g_pRaceModel7Descriptors552F70, descriptor_offset);
                ANGLES(g_pRaceModel7Descriptors552F70, descriptor_offset);
                if (Lisa_CreateDynamicObject(DESC(g_pRaceModel7Descriptors552F70, descriptor_offset),
                                             (const volatile LisaObjectMesh *)projection_mesh, (void *)2,
                                             200, 0, 0xffffffffu, 0) != 0) {
                    Log_Printf(g_sceneCarError);
                    exit(1);
                }
                Lisa_MoveDynamicObject(DESC(g_pRaceModel7Descriptors552F70, descriptor_offset));
            }
            POSITION(g_pRaceShadowDescriptors552F20, descriptor_offset);
            ANGLES(g_pRaceShadowDescriptors552F20, descriptor_offset);
            if (Lisa_CreateDynamicObject(DESC(g_pRaceShadowDescriptors552F20, descriptor_offset),
                                         (const volatile LisaObjectMesh *)shadow_mesh, 0, 200, 0,
                                         0xffffffffu, 0) != 0) {
                Log_Printf(g_sceneShadowError);
                exit(1);
            }
            if (g_raceObjectUpdateSuppression54F930 == 0) {
                Lisa_MoveDynamicObject(DESC(g_pRaceShadowDescriptors552F20, descriptor_offset));
            }
            if (PLAYER(player_offset + 4) == 2 && descriptor_offset != 0) {
                POSITION(g_pCarNameHandles553788, descriptor_offset);
                ZERO_ANGLES(g_pCarNameHandles553788, descriptor_offset);
                mesh = (volatile uint32_t *)name_mesh;
                mesh[0] = 1;
                mesh[1] = 1;
                mesh[2] = 0;
                mesh[3] = 0xffffff9cu;
                mesh[4] = 0;
                mesh[5] = 8;
                mesh[6] = 0;
                mesh[7] = name_texture;
                mesh[8] = 0;
                mesh[9] = name_texture + 0x1700u;
                mesh[10] = 0x900;
                mesh[11] = 0;
                mesh[12] = 0x18000;
                mesh[13] = 0x16666;
                if (Lisa_CreateDynamicObject(DESC(g_pCarNameHandles553788, descriptor_offset),
                                             (const volatile LisaObjectMesh *)name_mesh, (void *)8, 200,
                                             0, 100, 0) != 0) {
                    Log_Printf(g_sceneNameError);
                    exit(1);
                }
                Lisa_MoveDynamicObject(DESC(g_pCarNameHandles553788, descriptor_offset));
            }
            name_mesh += 60;
            name_texture += 0x1800;
            shadow_mesh += 120;
            projection_mesh += 200;
            player_offset += 76;
            racer_offset += 0x484c;
            descriptor_offset += 32;
            index = ADD32(index, 1);
        } while (index < LIVE_COUNT);
    }

    /* The first arrow reads racer zero even when the loop was skipped. */
    mesh = (volatile uint32_t *)g_sceneArrowMesh552F80;
    mesh[0] = 1;
    mesh[1] = 1;
    mesh[2] = 0;
    mesh[4] = 0;
    mesh[3] = 0xffffff9cu;
    mesh[5] = 8;
    mesh[7] = 0x1f00;
    mesh[6] = 0;
    mesh[11] = 0;
    mesh[8] = 0x7500;
    mesh[9] = 0x4a00;
    mesh[10] = 0x9900;
    mesh[12] = 0xc000;
    mesh[13] = 0xb333;
    racer_offset = 0;
    CONVERT(g_pCarNameHandles553788, (uint32_t)LIVE_COUNT * 32u, position_x, RACER(0));
    CONVERT(g_pCarNameHandles553788, (uint32_t)LIVE_COUNT * 32u, position_y, RACER(8));
    CONVERT(g_pCarNameHandles553788, (uint32_t)LIVE_COUNT * 32u, position_z, RACER(16));
    ZERO_ANGLES(g_pCarNameHandles553788, (uint32_t)LIVE_COUNT * 32u);
    if (Lisa_CreateDynamicObject(DESC(g_pCarNameHandles553788, (uint32_t)LIVE_COUNT * 32u),
                                 (const volatile LisaObjectMesh *)g_sceneArrowMesh552F80, (void *)2, 200,
                                 0, 100, 0) != 0) {
        Log_Printf(g_sceneArrowError);
        exit(1);
    }
    if (g_IsSplitScreen == 1) {
        racer_offset = 0x484c;
        CONVERT(g_pCarNameHandles553788, ((uint32_t)LIVE_COUNT + 1u) * 32u, position_x, RACER(0));
        CONVERT(g_pCarNameHandles553788, ((uint32_t)LIVE_COUNT + 1u) * 32u, position_y, RACER(8));
        CONVERT(g_pCarNameHandles553788, ((uint32_t)LIVE_COUNT + 1u) * 32u, position_z, RACER(16));
        ZERO_ANGLES(g_pCarNameHandles553788, ((uint32_t)LIVE_COUNT + 1u) * 32u);
        if (Lisa_CreateDynamicObject(DESC(g_pCarNameHandles553788, ((uint32_t)LIVE_COUNT + 1u) * 32u),
                                     (const volatile LisaObjectMesh *)g_sceneArrowMesh552F80, (void *)2,
                                     200, 0, 100, 0) != 0) {
            Log_Printf(g_sceneArrowError);
            exit(1);
        }
    }
    if (g_raceNetworkState[0] != 2) {
        Gfx_ConfigureDispatch(g_raceTextureEnd553110, 256, 256, 10, 8);
        g_spriteRenderLookup = g_pGameColorLookup;
        *(volatile int32_t *)&g_fonts[g_SystemFonts[6]].alignment = 1;
        index = 0;
        player_offset = 0;
        phase = 12;
        if (LIVE_COUNT > 0) {
            do {
                Font_DrawText((char *)(g_pGamePlayers + player_offset + 60), g_SystemFonts[6], phase, 0);
                phase = ADD32(phase, 24);
                player_offset += 76;
                index = ADD32(index, 1);
            } while (index < LIVE_COUNT);
        }
        g_spriteRenderLookup = g_pShadeTable5DFE64;
        *(volatile int32_t *)&g_fonts[g_SystemFonts[6]].alignment = 0;
        Gfx_ConfigureDispatch(g_gameSurfaceBuffer563DB0, g_gameWidth553000, g_gameWidth553000,
                              g_gameHeight563C10, 8);
    }
    g_scenePostInitState563D98 = 0;
    g_lisaCamera->projection_mode = TRACK == 2 ? 25 : 0;
}
