/* Windows ghost trajectory motion; original source filename unknown. */
#include "race_ghost_motion.h"
#include "race.h"
#include "race_countdown.h"
#include "crt_float_to_integer.h"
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

/* @original sub_00445940 (IGN_WIN.EXE @ 0x00445940, original source unknown)
 * Hardware exception: FSIN and an extended ST(0) operand for the private ftol ABI.
 * See windows_particle_ghost_hud_native.md for the complete native schedule.
 */
__declspec(naked)
void sub_00445940(void)
{
    /* The coordinate slots first hold signed conversion words, then doubles;
     * x/y/z later retain their converted low DWORDs across real callbacks. */
#pragma pack(push,4)
    typedef union GhostMotionCoordinate { double value; int32_t low_word; } GhostMotionCoordinate;
    typedef struct GhostMotionNativeFrame {
        unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
        GhostMotionCoordinate x, y, z, rotation_y, rotation_x, rotation_z;
        void *return_address;
    } GhostMotionNativeFrame;
#pragma pack(pop)
    enum {
        GH_X=offsetof(GhostMotionNativeFrame,x), GH_Y=offsetof(GhostMotionNativeFrame,y),
        GH_Z=offsetof(GhostMotionNativeFrame,z), GH_RY=offsetof(GhostMotionNativeFrame,rotation_y),
        GH_RX=offsetof(GhostMotionNativeFrame,rotation_x), GH_RZ=offsetof(GhostMotionNativeFrame,rotation_z),
        GH_LOCAL_BYTES=offsetof(GhostMotionNativeFrame,return_address)-GH_X
    };
    typedef char GhostMotionCoordinate8[(sizeof(GhostMotionCoordinate)==8)?1:-1];
    typedef char GhostMotionFrame68[(sizeof(GhostMotionNativeFrame)==68)?1:-1];
    typedef char GhostMotionPositions[(GH_X==16 && GH_Y==24 && GH_Z==32)?1:-1];
    typedef char GhostMotionRotations[(GH_RY==40 && GH_RX==48 && GH_RZ==56 && GH_LOCAL_BYTES==48)?1:-1];
    __asm {
        sub esp, GH_LOCAL_BYTES
        mov eax, dword ptr [g_raceTrialLimitFlag563C60]
        cmp eax, 1
        nop
        push ebx
        push esi
        push edi
        push ebp
        je ghost_done
        mov ecx, dword ptr [g_raceOrderingTrackIndex552F54]
        mov eax, ecx
        shl ecx, 3
        sub ecx, eax
        mov eax, dword ptr [g_pRaceOrderingTrackRecords563D7C]
        movsx edx, word ptr [eax + ecx*2 + 2]
        lea ecx, [eax + ecx*2]
        mov dword ptr [esp + GH_Y], edx
        fild dword ptr [esp + GH_Y]
        movsx eax, word ptr [ecx]
        fstp qword ptr [esp + GH_Y]
        add eax, 0x6400
        mov dword ptr [esp + GH_X], eax
        fild dword ptr [esp + GH_X]
        movsx eax, word ptr [ecx + 4]
        fstp qword ptr [esp + GH_X]
        movsx edx, word ptr [ecx + 6]
        add eax, 0x6400
        mov dword ptr [esp + GH_RX], edx
        fild dword ptr [esp + GH_RX]
        movsx ebx, word ptr [ecx + 0xa]
        fmul qword ptr [g_ghostRecordAngleScale]
        mov dword ptr [esp + GH_Z], eax
        mov dword ptr [esp + GH_RY], ebx
        fild dword ptr [esp + GH_Z]
        fild dword ptr [esp + GH_RY]
        fxch st(2)
        fstp qword ptr [esp + GH_RX]
        fstp qword ptr [esp + GH_Z]
        fmul qword ptr [g_ghostRecordAngleScale]
        fld qword ptr [g_raceOrderingElapsedTime5285D8]
        fmul qword ptr [g_ghostAnimationScale]
        fxch st(1)
        fstp qword ptr [esp + GH_RZ]
        fsin
        movsx eax, word ptr [ecx + 8]
        mov dword ptr [esp + GH_RY], eax
        fmul qword ptr [g_ghostAnimationAmplitude]
        fild dword ptr [esp + GH_RY]
        fmul qword ptr [g_ghostRecordAngleScale]
        fstp qword ptr [esp + GH_RY]
        call _ftol
        mov ecx, dword ptr [g_ghostCarMesh6016A0 + 4]
        add eax, 0x31
        xor edx, edx
        lea ebx, [ecx + ecx*4]
        test ebx, ebx
        jle short ghost_wheel_phase
ghost_car_polygon:
        mov ecx, dword ptr [g_ghostCarMesh6016A0]
        lea ecx, [ecx + ecx*2]
        add ecx, edx
        add edx, 5
        mov dword ptr [g_ghostCarMesh6016A0 + 24 + ecx*4], eax
        mov ebx, dword ptr [g_ghostCarMesh6016A0 + 4]
        lea ecx, [ebx + ebx*4]
        cmp ecx, edx
        jg short ghost_car_polygon
ghost_wheel_phase:
        fld qword ptr [g_raceOrderingElapsedTime5285D8]
        fadd qword ptr [g_ghostWheelPhaseShift]
        fmul qword ptr [g_ghostAnimationScale]
        fsin
        fmul qword ptr [g_ghostAnimationAmplitude]
        call _ftol
        add eax, 0x31
        mov ecx, dword ptr [g_ghostCarId563D30]
        shl ecx, 4
        xor edi, edi
        lea edx, [g_ghostWheelModels552E60 + ecx]
ghost_wheel_model:
        mov ebx, dword ptr [edx]
        xor esi, esi
        mov ecx, dword ptr [ebx + 4]
        lea ebp, [ecx + ecx*4]
        test ebp, ebp
        jle short ghost_wheel_next
ghost_wheel_polygon:
        mov ecx, dword ptr [ebx]
        lea ecx, [ecx + ecx*2]
        add ecx, esi
        add esi, 5
        add ecx, edi
        mov dword ptr [g_ghostWheelMeshes525EA0 + 24 + ecx*4], eax
        mov ebp, dword ptr [ebx + 4]
        lea ecx, [ebp + ebp*4]
        cmp ecx, esi
        jg short ghost_wheel_polygon
ghost_wheel_next:
        add edi, 0x208
        add edx, 4
        cmp edi, 0x820
        jl short ghost_wheel_model
        fld qword ptr [esp + GH_X]
        call _ftol
        fld qword ptr [esp + GH_Y]
        mov dword ptr [esp + GH_X], eax
        mov eax, dword ptr [g_ghostDescriptors525E40]
        mov ecx, dword ptr [esp + GH_X]
        mov dword ptr [eax + 4], ecx
        call _ftol
        fld qword ptr [esp + GH_Z]
        mov edx, dword ptr [g_ghostDescriptors525E40]
        mov dword ptr [esp + GH_Y], eax
        mov dword ptr [edx + 8], eax
        call _ftol
        fld qword ptr [esp + GH_RX]
        fmul qword ptr [g_ghostRadiansToDegrees]
        mov edx, dword ptr [g_ghostDescriptors525E40]
        mov dword ptr [esp + GH_Z], eax
        fmul qword ptr [g_ghostDescriptorAngleScale]
        mov dword ptr [edx + 0xc], eax
        call _ftol
        mov esi, eax
        mov ecx, dword ptr [g_ghostDescriptors525E40]
        mov dword ptr [ecx + 0x10], esi
        fld qword ptr [esp + GH_RY]
        fmul qword ptr [g_ghostRadiansToDegrees]
        fmul qword ptr [g_ghostDescriptorAngleScale]
        call _ftol
        mov edi, eax
        mov eax, dword ptr [g_ghostDescriptors525E40]
        mov dword ptr [eax + 0x14], edi
        fld qword ptr [esp + GH_RZ]
        fmul qword ptr [g_ghostRadiansToDegrees]
        fmul qword ptr [g_ghostDescriptorAngleScale]
        call _ftol
        mov ebx, eax
        mov eax, dword ptr [g_ghostDescriptors525E40]
        mov dword ptr [eax + 0x18], ebx
        mov eax, dword ptr [g_ghostDescriptors525E40]
        mov ecx, dword ptr [eax + 0x1c]
        test ecx, ecx
        jne short ghost_first_update
        push eax
        call Lisa_MoveDynamicObject
        jmp short ghost_first_cleanup
ghost_first_update:
        mov eax, dword ptr [g_ghostDescriptors525E40]
        push eax
        call Lisa_UpdateObjectSpatialGrid
        add esp, 4
        test eax, eax
        je short ghost_wheel_start
        push offset g_ghostDiagnosticText + GH_TEXT_CAR_ERROR
        call Log_Printf
ghost_first_cleanup:
        add esp, 4
ghost_wheel_start:
        mov ebp, 0x20
ghost_wheel_descriptor:
        mov eax, dword ptr [g_ghostDescriptors525E40]
        mov ecx, dword ptr [esp + GH_X]
        mov edx, dword ptr [esp + GH_Y]
        nop
        mov dword ptr [eax + ebp + 4], ecx
        mov eax, dword ptr [g_ghostDescriptors525E40]
        mov dword ptr [eax + ebp + 8], edx
        mov eax, dword ptr [g_ghostDescriptors525E40]
        mov ecx, dword ptr [esp + GH_Z]
        nop
        mov dword ptr [eax + ebp + 0xc], ecx
        mov eax, dword ptr [g_ghostDescriptors525E40]
        mov dword ptr [eax + ebp + 0x10], esi
        mov eax, dword ptr [g_ghostDescriptors525E40]
        mov dword ptr [eax + ebp + 0x14], edi
        mov eax, dword ptr [g_ghostDescriptors525E40]
        mov dword ptr [eax + ebp + 0x18], ebx
        mov eax, dword ptr [g_ghostDescriptors525E40]
        add eax, ebp
        push eax
        mov ecx, dword ptr [eax + 0x1c]
        test ecx, ecx
        jne short ghost_wheel_update
        call Lisa_MoveDynamicObject
        jmp short ghost_wheel_cleanup
ghost_wheel_update:
        call Lisa_UpdateObjectSpatialGrid
        add esp, 4
        test eax, eax
        je short ghost_wheel_advance
        push offset g_ghostDiagnosticText + GH_TEXT_WHEEL_ERROR
        call Log_Printf
ghost_wheel_cleanup:
        add esp, 4
ghost_wheel_advance:
        add ebp, 0x20
        cmp ebp, 0xa0
        jl short ghost_wheel_descriptor
ghost_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, GH_LOCAL_BYTES
        ret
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

/* @original sub_00420240 (IGN_WIN.EXE @ 0x00420240, original source unknown)
 * Loads a fixed-size ghost image, preserving native failures and in-place mesh
 * compaction. See windows_race_ghost_loader_matching.md; not a byte-match claim.
 */
void sub_00420240(void)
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
