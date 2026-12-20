/* Windows ghost trajectory motion; original source filename unknown. */
#include "race_ghost_motion.h"
#include "race.h"
#include "race_countdown.h"
#include <math.h>
#include "log.h"
#include <stddef.h>

extern volatile LisaObjectDescriptor * volatile g_ghostDescriptors525E40;
extern volatile int32_t g_ghostCarId563D30;
extern volatile int32_t g_ghostCarMesh6016A0[2000];
extern volatile int32_t g_ghostWheelMeshes525EA0[4][0x208];
extern volatile LisaObjectMesh * volatile g_ghostWheelModels552E60[11][4];

/* Original numeric constants; hardware FSIN must retain extended intermediates. */
const volatile double g_ghostRecordAngleScale = 0.0009765625;
const volatile double g_ghostAnimationScale = 0.3333333333333333;
const volatile double g_ghostAnimationAmplitude = 3.0;
const volatile double g_ghostWheelPhaseShift = 9.0;
const volatile double g_ghostRadiansToDegrees = 57.295779513082195;
const volatile double g_ghostDescriptorAngleScale = 10.0;

#pragma pack(push, 1)
typedef struct GhostTrackRecord {
    int16_t x, y, z;
    int16_t rotation_x, rotation_y, rotation_z;
    int16_t opaque_0c;
} GhostTrackRecord;
#pragma pack(pop)
typedef char GhostTrack14[(sizeof(GhostTrackRecord) == 14) ? 1 : -1];
typedef char GhostRotationY8[(offsetof(GhostTrackRecord, rotation_y) == 8) ? 1 : -1];
typedef char GhostDescriptor32[(sizeof(LisaObjectDescriptor) == 32) ? 1 : -1];
typedef char GhostMeshFaces4[(offsetof(LisaObjectMesh, polygon_count) == 4) ? 1 : -1];
typedef char GhostCarScratch8000[(sizeof(g_ghostCarMesh6016A0) == 8000) ? 1 : -1];
typedef char GhostWheelScratch8320[(sizeof(g_ghostWheelMeshes525EA0) == 8320) ? 1 : -1];
typedef char GhostWheelTable176[(sizeof(g_ghostWheelModels552E60) == 176) ? 1 : -1];


typedef struct GhostDiagnosticText {
    char wheel_error[42];
    unsigned char opaque_2a[2];
    char car_error[36];
} GhostDiagnosticText;
GhostDiagnosticText g_ghostDiagnosticText = {
    "FEL VID LI_MOVEOBJECT HANDLE GHOST WHEEL\n",
    {0},
    "FEL VID LI_MOVEOBJECT HANDLE GHOST\n"
};
enum {
    GH_TEXT_WHEEL_ERROR = offsetof(GhostDiagnosticText,wheel_error),
    GH_TEXT_CAR_ERROR = offsetof(GhostDiagnosticText,car_error)
};
typedef char GhostDiagnosticTextSize[(sizeof(GhostDiagnosticText)==80)?1:-1];
typedef char GhostDiagnosticTextFields[(
    GH_TEXT_WHEEL_ERROR==0 &&
    sizeof(((GhostDiagnosticText *)0)->wheel_error)==42 &&
    GH_TEXT_CAR_ERROR==44 &&
    sizeof(((GhostDiagnosticText *)0)->car_error)==36
)?1:-1];

/* @original Race_UpdateGhostMotion (IGN_WIN.EXE @ 0x00445940, original source unknown) */
void Race_UpdateGhostMotion(void)
{
    const volatile GhostTrackRecord *record;
    const volatile LisaObjectMesh *model;
    volatile LisaObjectDescriptor *descriptor;
    double elapsed, degrees;
    volatile double px, py, pz, pitch, yaw, roll;
    int32_t x, y, z, rx, ry, rz, shade;
    uint32_t wheel, face, car;

    if (g_raceTrialLimitFlag563C60 == 1)
        return;

    record = (const volatile GhostTrackRecord *)((uintptr_t)g_pRaceOrderingTrackRecords563D7C +
                                                  (uint32_t)g_raceOrderingTrackIndex552F54 * 14u);
    py = record->y;
    px = record->x + 25600;
    pz = record->z + 25600;
    pitch = record->rotation_x * g_ghostRecordAngleScale;
    roll = record->rotation_z * g_ghostRecordAngleScale;
    elapsed = g_raceOrderingElapsedTime5285D8;
    yaw = record->rotation_y * g_ghostRecordAngleScale;

    /* Faces follow the vertex triples. Update only the final DWORD of each face. */
    shade = 49u + (int32_t)(sin(elapsed * g_ghostAnimationScale) *
                            g_ghostAnimationAmplitude);
    for (face = 0; (int32_t)face < (int32_t)(5u * g_ghostCarMesh6016A0[1]); face += 5)
        g_ghostCarMesh6016A0[6 + 3u * g_ghostCarMesh6016A0[0] + face] = shade;

    shade = 49u + (int32_t)(sin((g_raceOrderingElapsedTime5285D8 + g_ghostWheelPhaseShift) *
                                g_ghostAnimationScale) * g_ghostAnimationAmplitude);
    car = g_ghostCarId563D30;
    for (wheel = 0; wheel < 4; ++wheel) {
        model = g_ghostWheelModels552E60[car][wheel];
        for (face = 0; (int32_t)face < (int32_t)(5u * model->polygon_count); face += 5)
            g_ghostWheelMeshes525EA0[wheel][6 + 3u * model->vertex_count + face] = shade;
    }

    /* Keep the pose across callbacks, but reload the destination for each field. */
    x = (int32_t)px;
    g_ghostDescriptors525E40->position_x = x;
    y = (int32_t)py;
    g_ghostDescriptors525E40->position_y = y;
    z = (int32_t)pz;
    g_ghostDescriptors525E40->position_z = z;
    /* Separate products keep VC4.2 from regrouping the x87 scales. */
    degrees = pitch * g_ghostRadiansToDegrees;
    rx = (int32_t)(degrees * g_ghostDescriptorAngleScale);
    g_ghostDescriptors525E40->parameter_x = rx;
    degrees = yaw * g_ghostRadiansToDegrees;
    ry = (int32_t)(degrees * g_ghostDescriptorAngleScale);
    g_ghostDescriptors525E40->parameter_y = ry;
    degrees = roll * g_ghostRadiansToDegrees;
    rz = (int32_t)(degrees * g_ghostDescriptorAngleScale);
    g_ghostDescriptors525E40->parameter_z = rz;

    descriptor = g_ghostDescriptors525E40;
    if (!descriptor->runtime_state)
        Lisa_MoveDynamicObject(descriptor);
    else if (Lisa_UpdateObjectSpatialGrid(g_ghostDescriptors525E40))
        Log_Printf(g_ghostDiagnosticText.car_error);

    for (wheel = 1; wheel <= 4; ++wheel) {
        g_ghostDescriptors525E40[wheel].position_x = x;
        g_ghostDescriptors525E40[wheel].position_y = y;
        g_ghostDescriptors525E40[wheel].position_z = z;
        g_ghostDescriptors525E40[wheel].parameter_x = rx;
        g_ghostDescriptors525E40[wheel].parameter_y = ry;
        g_ghostDescriptors525E40[wheel].parameter_z = rz;
        descriptor = &g_ghostDescriptors525E40[wheel];
        if (!descriptor->runtime_state)
            Lisa_MoveDynamicObject(descriptor);
        else if (Lisa_UpdateObjectSpatialGrid(descriptor))
            Log_Printf(g_ghostDiagnosticText.wheel_error);
    }
}

/* The file loader shares all ghost scratch with the motion consumer above. */
#include "mem.h"
#include "file.h"
extern void exit(int status);
extern int32_t g_CurrentTrackIndex;
extern char g_raceTrackDisplayName5532A0[12];
extern char g_ghostSaveFilenameFormat[];
extern volatile int32_t g_variable5530B8;

extern const volatile LisaObjectMesh * volatile g_ghostCarModels5DB000[11];
extern volatile int32_t g_ghostWheelOffsetZ553300[11][4];
extern volatile int32_t g_ghostWheelOffsetX5533B0[11][4];
extern volatile int32_t g_ghostBestTime525E44;
extern char g_ghostDisplayName601680[32];
const volatile double g_ghostLoaderAngleScale = 572.957795130822;

#pragma pack(push, 1)
typedef struct GhostFileImage {
    int16_t car_id;
    int16_t track_id;
    int16_t time;
    char name[4];
    GhostTrackRecord records[21600];
    uint16_t unused_tail;
} GhostFileImage;
#pragma pack(pop)
typedef char GhostFileBytes[(sizeof(GhostFileImage) == 0x49d4c) ? 1 : -1];
typedef char GhostFileRecords10[(offsetof(GhostFileImage, records) == 10) ? 1 : -1];
typedef char GhostCarModelTable44[(sizeof(g_ghostCarModels5DB000) == 44) ? 1 : -1];
typedef char GhostWheelOffsetTable176[(sizeof(g_ghostWheelOffsetZ553300) == 176) ? 1 : -1];
typedef char GhostWheelOffsetXTable176[(sizeof(g_ghostWheelOffsetX5533B0) == 176) ? 1 : -1];

#define GHOST_LOAD_RACER_DOUBLE(offset) (*(volatile double *)(uintptr_t)( \
    (uint32_t)(uintptr_t)g_pGameRacerStates + (uint32_t)(offset)))
#define GHOST_LOAD_MODEL_WORD(index) (*(const volatile int32_t *)(uintptr_t)( \
    (uint32_t)(uintptr_t)model + (uint32_t)(index) * 4u))
#define GHOST_LOAD_MODEL_WORDS() ((int32_t)( \
    (uint32_t)((const LisaObjectMesh *)model)->vertex_count * 3u + \
    (uint32_t)((const LisaObjectMesh *)model)->polygon_count * 11u + 2u))
typedef struct GhostSourcePolygon {
    int32_t kind;
    int32_t values[3];
    int32_t opaque_10[7];
} GhostSourcePolygon;
typedef struct GhostOutputPolygon {
    int32_t kind;
    int32_t values[3];
    int32_t flag;
} GhostOutputPolygon;
typedef char GhostSourcePolygon44[(sizeof(GhostSourcePolygon) == 44) ? 1 : -1];
typedef char GhostOutputPolygon20[(sizeof(GhostOutputPolygon) == 20) ? 1 : -1];
typedef char GhostPolygonFields[(offsetof(GhostSourcePolygon, values) == 4 &&
    offsetof(GhostOutputPolygon, values) == 4 &&
    offsetof(GhostOutputPolygon, flag) == 16) ? 1 : -1];

#define GHOST_LOAD_WHEEL_WORD(index) (*(volatile int32_t *)(uintptr_t)( \
    (uint32_t)(uintptr_t)g_ghostWheelMeshes525EA0 + (uint32_t)wheel_bytes + (uint32_t)(index) * 4u))

/* @original Race_LoadGhostData (IGN_WIN.EXE @ 0x00420240, original source unknown)
 * Loads a fixed-size ghost image, preserving native failures and in-place mesh
 * compaction. See windows_race_ghost_loader_matching.md; not a byte-match claim.
 */
void Race_LoadGhostData(void)
{
    int pool;
    volatile GhostFileImage *image;
    const volatile LisaObjectMesh *model;
    int32_t record_offset, wheel_bytes;
    uint32_t index, wheel;
    int32_t offset_x, offset_z;
    char filename[52];

    pool = Mem_CreatePool((const char *)0);
    image = (volatile GhostFileImage *)Mem_Calloc(pool, 0x49d4cu);
    if (g_gameMode527F6C == 2) {
        if (g_raceOrderingModeFlag553068 == 1) {
            sprintf(filename, g_ghostSaveFilenameFormat, g_raceTrackDisplayName5532A0);
            if (File_ReadAt(filename, (void *)image, 0x49d4cu, 0) != 1) {
                g_raceOrderingModeFlag553068 = 0;
                g_ghostBestTime525E44 = 3000000;
            }
        }
        if (g_gameMode527F6C == 2 && g_raceOrderingModeFlag553068 == 1) {
            extern char g_logStringFormat[];
            int32_t track_id;
            g_ghostCarId563D30 = image->car_id;
            track_id = image->track_id;
            g_ghostBestTime525E44 = image->time;
            sprintf(g_ghostDisplayName601680, g_logStringFormat, (const char *)image->name);
            if (track_id == g_CurrentTrackIndex) {
                const GhostTrackRecord *record = (const GhostTrackRecord *)(const void *)image->records;
                record_offset = 0;
                do {
                    *(volatile int16_t *)(void *)(g_pRaceOrderingTrackRecords563D7C + record_offset + 0u) =
                        record->x;
                    *(volatile int16_t *)(void *)(g_pRaceOrderingTrackRecords563D7C + record_offset + 2u) =
                        record->y;
                    *(volatile int16_t *)(void *)(g_pRaceOrderingTrackRecords563D7C + record_offset + 4u) =
                        record->z;
                    *(volatile int16_t *)(void *)(g_pRaceOrderingTrackRecords563D7C + record_offset + 6u) =
                        record->rotation_x;
                    *(volatile int16_t *)(void *)(g_pRaceOrderingTrackRecords563D7C + record_offset + 8u) =
                        record->rotation_y;
                    *(volatile int16_t *)(void *)(g_pRaceOrderingTrackRecords563D7C + record_offset + 10u) =
                        record->rotation_z;
                    *(volatile int16_t *)(void *)(g_pRaceOrderingTrackRecords563D7C + record_offset + 12u) =
                        record->opaque_0c;
                    ++record;
                    record_offset += sizeof(GhostTrackRecord);
                } while (record_offset < 0x49d40);
                g_ghostDescriptors525E40 = (volatile LisaObjectDescriptor *)Mem_Calloc(g_variable55307C, 0xa0u);
                g_variable494980 = (int32_t)((uint32_t)g_variable494980 + 0xa0u);
                if (g_ghostDescriptors525E40 == 0) Mem_FatalOutOfMemory();
                g_ghostDescriptors525E40[0].position_x = (int32_t)GHOST_LOAD_RACER_DOUBLE(0);
                g_ghostDescriptors525E40[0].position_y = (int32_t)GHOST_LOAD_RACER_DOUBLE(8);
                g_ghostDescriptors525E40[0].position_z = (int32_t)GHOST_LOAD_RACER_DOUBLE(16);
                g_ghostDescriptors525E40[0].parameter_x = (int32_t)(GHOST_LOAD_RACER_DOUBLE(0x108) * g_ghostLoaderAngleScale);
                g_ghostDescriptors525E40[0].parameter_y = (int32_t)(GHOST_LOAD_RACER_DOUBLE(0xf8) * g_ghostLoaderAngleScale);
                g_ghostDescriptors525E40[0].parameter_z = (int32_t)(GHOST_LOAD_RACER_DOUBLE(0x110) * g_ghostLoaderAngleScale);
                model = *(const volatile LisaObjectMesh * volatile *)(uintptr_t)(
                    (uint32_t)(uintptr_t)g_ghostCarModels5DB000 + (uint32_t)g_ghostCarId563D30 * 4u);
                if (GHOST_LOAD_MODEL_WORDS() > 2000) {
                    Log_Printf("TO LITTLE CAR MSH MEMORY!!\n");
                    exit(1);
                }
                index = 0;
                if (GHOST_LOAD_MODEL_WORDS() > 0) {
                    const volatile int32_t *source_cursor = (const volatile int32_t *)model;
                    volatile int32_t *destination_cursor = g_ghostCarMesh6016A0;
                    do {
                        *destination_cursor++ = *source_cursor++;
                        ++index;
                    } while ((int32_t)index < GHOST_LOAD_MODEL_WORDS());
                }
                for (index = 0; (int32_t)index < GHOST_LOAD_MODEL_WORD(1); ++index) {
                    uint32_t vertex_bytes;
                    vertex_bytes = (uint32_t)GHOST_LOAD_MODEL_WORD(0) * 12u;
                    ((volatile GhostOutputPolygon *)((volatile uint8_t *)g_ghostCarMesh6016A0 + 8u + vertex_bytes))[index].kind = 0x14;
                    vertex_bytes = (uint32_t)GHOST_LOAD_MODEL_WORD(0) * 12u;
                    ((volatile GhostOutputPolygon *)((volatile uint8_t *)g_ghostCarMesh6016A0 + 8u + vertex_bytes))[index].values[0] =
                        ((volatile GhostSourcePolygon *)((volatile uint8_t *)g_ghostCarMesh6016A0 + 8u + vertex_bytes))[index].values[0];
                    vertex_bytes = (uint32_t)GHOST_LOAD_MODEL_WORD(0) * 12u;
                    ((volatile GhostOutputPolygon *)((volatile uint8_t *)g_ghostCarMesh6016A0 + 8u + vertex_bytes))[index].values[1] =
                        ((volatile GhostSourcePolygon *)((volatile uint8_t *)g_ghostCarMesh6016A0 + 8u + vertex_bytes))[index].values[1];
                    vertex_bytes = (uint32_t)GHOST_LOAD_MODEL_WORD(0) * 12u;
                    ((volatile GhostOutputPolygon *)((volatile uint8_t *)g_ghostCarMesh6016A0 + 8u + vertex_bytes))[index].values[2] =
                        ((volatile GhostSourcePolygon *)((volatile uint8_t *)g_ghostCarMesh6016A0 + 8u + vertex_bytes))[index].values[2];
                    vertex_bytes = (uint32_t)GHOST_LOAD_MODEL_WORD(0) * 12u;
                    ((volatile GhostOutputPolygon *)((volatile uint8_t *)g_ghostCarMesh6016A0 + 8u + vertex_bytes))[index].flag = 1;
                }
                if (Lisa_CreateDynamicObject(g_ghostDescriptors525E40,
                    (const volatile LisaObjectMesh *)g_ghostCarMesh6016A0, (void *)0,
                    0x6eu, 0, 0xffffffffu, 0) != 0) {
                    Log_Printf("Error while creating ghostcar\n");
                    exit(1);
                }
                wheel = 0;
                for (wheel_bytes = 0; wheel_bytes < (int32_t)sizeof(g_ghostWheelMeshes525EA0);
                     wheel_bytes += (int32_t)sizeof(g_ghostWheelMeshes525EA0[0]), ++wheel) {
                    model = *(volatile LisaObjectMesh * volatile *)(uintptr_t)(
                        (uint32_t)(uintptr_t)g_ghostWheelModels552E60 +
                        ((uint32_t)g_ghostCarId563D30 * 4u + wheel) * 4u);
                    if (GHOST_LOAD_MODEL_WORDS() > 0x208) {
                        Log_Printf("TO LITTLE WHEEL MSH MEMORY!!\n");
                        exit(1);
                    }
                    for (index = 0; (int32_t)index < GHOST_LOAD_MODEL_WORDS(); ++index)
                        GHOST_LOAD_WHEEL_WORD(index) = GHOST_LOAD_MODEL_WORD(index);
                    if (GHOST_LOAD_MODEL_WORD(0) > 0) {
                        uint32_t offset_bytes;
                        offset_bytes = ((uint32_t)g_ghostCarId563D30 * 4u + wheel) * 4u;
                        offset_x = *(volatile int32_t *)((volatile uint8_t *)g_ghostWheelOffsetX5533B0 + offset_bytes);
                        offset_z = *(volatile int32_t *)((volatile uint8_t *)g_ghostWheelOffsetZ553300 + offset_bytes);
                        for (index = 0; (int32_t)index < GHOST_LOAD_MODEL_WORD(0); ++index) {
                            GHOST_LOAD_WHEEL_WORD(2u + index * 3u) = (int32_t)(
                                (uint32_t)GHOST_LOAD_WHEEL_WORD(2u + index * 3u) + (uint32_t)offset_x);
                            GHOST_LOAD_WHEEL_WORD(4u + index * 3u) = (int32_t)(
                                (uint32_t)GHOST_LOAD_WHEEL_WORD(4u + index * 3u) + (uint32_t)offset_z);
                        }
                    }
                    for (index = 0; (int32_t)index < GHOST_LOAD_MODEL_WORD(1); ++index) {
                        uint32_t vertex_bytes;
                        vertex_bytes = (uint32_t)GHOST_LOAD_MODEL_WORD(0) * 12u;
                        ((volatile GhostOutputPolygon *)((volatile uint8_t *)g_ghostWheelMeshes525EA0 + (uint32_t)wheel_bytes + 8u + vertex_bytes))[index].kind = 0x14;
                        vertex_bytes = (uint32_t)GHOST_LOAD_MODEL_WORD(0) * 12u;
                        ((volatile GhostOutputPolygon *)((volatile uint8_t *)g_ghostWheelMeshes525EA0 + (uint32_t)wheel_bytes + 8u + vertex_bytes))[index].values[0] =
                            ((volatile GhostSourcePolygon *)((volatile uint8_t *)g_ghostWheelMeshes525EA0 + (uint32_t)wheel_bytes + 8u + vertex_bytes))[index].values[0];
                        vertex_bytes = (uint32_t)GHOST_LOAD_MODEL_WORD(0) * 12u;
                        ((volatile GhostOutputPolygon *)((volatile uint8_t *)g_ghostWheelMeshes525EA0 + (uint32_t)wheel_bytes + 8u + vertex_bytes))[index].values[1] =
                            ((volatile GhostSourcePolygon *)((volatile uint8_t *)g_ghostWheelMeshes525EA0 + (uint32_t)wheel_bytes + 8u + vertex_bytes))[index].values[1];
                        vertex_bytes = (uint32_t)GHOST_LOAD_MODEL_WORD(0) * 12u;
                        ((volatile GhostOutputPolygon *)((volatile uint8_t *)g_ghostWheelMeshes525EA0 + (uint32_t)wheel_bytes + 8u + vertex_bytes))[index].values[2] =
                            ((volatile GhostSourcePolygon *)((volatile uint8_t *)g_ghostWheelMeshes525EA0 + (uint32_t)wheel_bytes + 8u + vertex_bytes))[index].values[2];
                        vertex_bytes = (uint32_t)GHOST_LOAD_MODEL_WORD(0) * 12u;
                        ((volatile GhostOutputPolygon *)((volatile uint8_t *)g_ghostWheelMeshes525EA0 + (uint32_t)wheel_bytes + 8u + vertex_bytes))[index].flag = 1;
                    }
                    g_ghostDescriptors525E40[wheel + 1u].position_x = (int32_t)GHOST_LOAD_RACER_DOUBLE(0);
                    g_ghostDescriptors525E40[wheel + 1u].position_y = (int32_t)GHOST_LOAD_RACER_DOUBLE(8);
                    g_ghostDescriptors525E40[wheel + 1u].position_z = (int32_t)GHOST_LOAD_RACER_DOUBLE(16);
                    g_ghostDescriptors525E40[wheel + 1u].parameter_x = (int32_t)(GHOST_LOAD_RACER_DOUBLE(0x108) * g_ghostLoaderAngleScale);
                    g_ghostDescriptors525E40[wheel + 1u].parameter_y = (int32_t)(GHOST_LOAD_RACER_DOUBLE(0xf8) * g_ghostLoaderAngleScale);
                    g_ghostDescriptors525E40[wheel + 1u].parameter_z = (int32_t)(GHOST_LOAD_RACER_DOUBLE(0x110) * g_ghostLoaderAngleScale);
                    if (Lisa_CreateDynamicObject(g_ghostDescriptors525E40 + wheel + 1u,
                        (const volatile LisaObjectMesh *)((volatile uint8_t *)g_ghostWheelMeshes525EA0 + (uint32_t)wheel_bytes), (void *)1,
                        200, 0, 0xffffffffu, 0) != 0) {
                        Log_Printf("Error while creating ghost wheel\n");
                        exit(1);
                    }
                }
            } else {
                g_variable5530B8 = 1;
            }
        }
    }
    Mem_DestroyPool(pool);
}
