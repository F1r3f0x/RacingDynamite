/* Whole native type7 vehicle-wreck lifecycle; original source filename unknown. */
#include "race_vehicle_wreck.h"
#include "audio.h"
#include "random.h"
#include "menu.h"
#include "platform.h"
#include <math.h>
#pragma intrinsic(fabs)

const volatile double g_raceWreck7FixedScale = 1024.0; /* VA0047A278 */
const volatile double g_raceWreck7AngleRange = 359.0; /* VA0047A280 */
const volatile double g_raceWreck7HalfPi = 1.5707963267949; /* VA0047A288 */
const volatile double g_raceWreck7Zero = 0.0; /* VA0047A290 */
const volatile double g_raceWreck7FullTurn = 6.2831853071796; /* VA0047A298 */
const volatile double g_raceWreck7PhaseScale = 0.025; /* VA0047A2A0 */
const volatile double g_raceWreck7Pi = 3.1415926535898; /* VA0047A2A8 */
const volatile double g_raceWreck7NegativePi = -3.1415926535898; /* VA0047A2B0 */
const volatile double g_raceWreck7Separation = 120.0; /* VA0047A2B8 */

typedef char RaceWreck7Frames176[(sizeof(g_raceWreck7Frames) == 176) ? 1 : -1];

#define WRECK7_RACER() ((volatile uint8_t *)((uint32_t)g_pGameRacerStates + racer_offset))
#define WRECK7_WORD(p, n) (*(volatile int32_t *)((uint8_t *)(p) + (n)))
#define WRECK7_ADD(a,b) ((int32_t)((uint32_t)(a) + (uint32_t)(b)))
#define WRECK7_SUB(a,b) ((int32_t)((uint32_t)(a) - (uint32_t)(b)))
#define WRECK7_DESCRIPTOR(base, off) ((volatile LisaObjectDescriptor *)((uint32_t)(base) + (off)))
#define WRECK7_ROAD_ANGLE() do { \
    angle.value = *(const volatile double *)angle_address - g_raceWreck7HalfPi; \
    status = (angle.value < g_raceWreck7Zero) ? 0x100 : 0; \
} while (0)
#define WRECK7_SAVE_ROAD_ANGLE() ((void)0)
#define WRECK7_ADD_TURN() (angle.value += g_raceWreck7FullTurn)
#define WRECK7_EASE() Race_LookupEasingSample(fraction.value)
/* @original Race_UpdateWreckParticleType7 (IGN_WIN.EXE @ 0x004307B0, original source unknown)
 * @fidelity EXACT
 * Complete vehicle-wreck effect. Private x87 conversion/easing uses live ST0.
 */
void Race_UpdateWreckParticleType7(SceneryParticle *particle, int32_t slot)
{
    volatile SceneryParticle *p = particle;
    volatile uint8_t *racer, *other, *vertices, *polygon, *road, *angle_address, *reverse_address;
    /* VC4.2 otherwise delays the MSH-base read past the guarded PLC z read. */
    volatile uint8_t * volatile mesh;
    volatile RaceMovingPlacementView *placement;
    volatile LisaObjectDescriptor *descriptor;
    SoundVoice *voice;
    uint32_t racer_offset, descriptor_offset, wheel_offset, model_offset;
    int32_t x, y, z, index, age, lifetime, i, temporary, sound_x, sound_z;
    int32_t node, magnitude, section, skipped, sum_x, sum_y, sum_z, count;
    int32_t base_x, base_y, base_z, polygons, a, b, c, vx, vz, mean_x, mean_y, mean_z, blocked;
    RaceMovingDouble angle, target_angle, alternate_angle, step, fraction;
    unsigned short status;

    sum_x = 0; sum_z = 0; count = 0; sum_y = 0;
    x = p->pos_x; y = p->pos_y; z = p->pos_z;
    index = p->vel_x; age = p->vel_y; lifetime = p->vel_z;
    racer_offset = (uint32_t)index * 0x484cu;
    racer = WRECK7_RACER(); WRECK7_WORD(racer,0x534) = 0; WRECK7_WORD(racer,0x538) = 0x40590000;
    racer = WRECK7_RACER(); WRECK7_WORD(racer,0x53c) = 0;
    descriptor_offset = (uint32_t)index * 32u; wheel_offset = (uint32_t)index * 128u;
    if (age == 0) {
        descriptor = WRECK7_DESCRIPTOR(g_pRaceCarDescriptors5DB02C,descriptor_offset);
        if (descriptor->runtime_state != 0 && g_raceObjectUpdateSuppression54F930 == 0) Lisa_RemoveObjectFromCell((uint8_t *)descriptor);
        descriptor = WRECK7_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset);
        if (descriptor->runtime_state != 0) Lisa_RemoveObjectFromCell((uint8_t *)descriptor);
        descriptor = WRECK7_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 32u);
        if (descriptor->runtime_state != 0) Lisa_RemoveObjectFromCell((uint8_t *)descriptor);
        descriptor = WRECK7_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 64u);
        if (descriptor->runtime_state != 0) Lisa_RemoveObjectFromCell((uint8_t *)descriptor);
        descriptor = WRECK7_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 96u);
        if (descriptor->runtime_state != 0) Lisa_RemoveObjectFromCell((uint8_t *)descriptor);
        descriptor = WRECK7_DESCRIPTOR(g_pRaceShadowDescriptors552F20,descriptor_offset);
        if (descriptor->runtime_state != 0 && g_raceObjectUpdateSuppression54F930 == 0) Lisa_RemoveObjectFromCell((uint8_t *)descriptor);
        if (*(volatile int32_t *)((uint32_t)g_pGamePlayers + (uint32_t)index * 76u) == 7 && g_raceObjectUpdateSuppression54F930 == 0) {
            descriptor = WRECK7_DESCRIPTOR(g_pRaceModel7Descriptors552F70,descriptor_offset);
            if (descriptor->runtime_state != 0) Lisa_RemoveObjectFromCell((uint8_t *)descriptor);
        }
        racer = WRECK7_RACER(); temporary = WRECK7_WORD(racer,4); WRECK7_WORD(racer,0x388) = temporary; temporary = WRECK7_WORD(racer,0); WRECK7_WORD(racer,0x384) = temporary;
        racer = WRECK7_RACER(); temporary = WRECK7_WORD(racer,12); WRECK7_WORD(racer,0x390) = temporary; temporary = WRECK7_WORD(racer,8); WRECK7_WORD(racer,0x38c) = temporary;
        racer = WRECK7_RACER(); temporary = WRECK7_WORD(racer,20); WRECK7_WORD(racer,0x398) = temporary; temporary = WRECK7_WORD(racer,16); WRECK7_WORD(racer,0x394) = temporary;
        racer = WRECK7_RACER(); temporary = WRECK7_WORD(racer,0xfc); WRECK7_WORD(racer,0x380) = temporary; temporary = WRECK7_WORD(racer,0xf8); WRECK7_WORD(racer,0x37c) = temporary;
        racer = WRECK7_RACER(); WRECK7_WORD(racer,0x270) = 1;
        racer = WRECK7_RACER();
        if (WRECK7_WORD(racer,0x298) == 1) {
            voice = Audio_ResolveVoiceHandle((uint32_t)WRECK7_WORD(racer,0x99c));
            if (voice != NULL) ((volatile SoundVoice *)voice)->frequency = 0;
            racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + (uint32_t)g_ActiveVehicleIndex * 0x484cu);
            WRECK7_WORD(racer,0x298) = 0;
        }
        racer = WRECK7_RACER();
        if (WRECK7_WORD(racer,0x29c) == 1) {
            voice = Audio_ResolveVoiceHandle((uint32_t)WRECK7_WORD(racer,0x9a0));
            if (voice != NULL) ((volatile SoundVoice *)voice)->frequency = 0;
            racer = (volatile uint8_t *)((uint32_t)g_pGameRacerStates + (uint32_t)g_ActiveVehicleIndex * 0x484cu);
            WRECK7_WORD(racer,0x29c) = 0;
        }
        WRECK7_WORD(&g_raceParticleScratch,4) = -60;
        WRECK7_WORD(&g_raceParticleScratch,8) = 0;
        WRECK7_WORD(&g_raceParticleScratch,16) = -60;
        WRECK7_WORD(&g_raceParticleScratch,24) = 0;
        WRECK7_WORD(&g_raceParticleScratch,0) = 9;
        WRECK7_WORD(&g_raceParticleScratch,36) = 0;
        WRECK7_WORD(&g_raceParticleScratch,28) = 60;
        WRECK7_WORD(&g_raceParticleScratch,40) = 60;
        WRECK7_WORD(&g_raceParticleScratch,12) = -40;
        WRECK7_WORD(&g_raceParticleScratch,20) = -300;
        WRECK7_WORD(&g_raceParticleScratch,32) = -300;
        racer = WRECK7_RACER();
        WRECK7_WORD(&g_raceParticleScratch,44) = 0;
        WRECK7_WORD(&g_raceParticleScratch,48) = -40;
        WRECK7_WORD(&g_raceParticleScratch,52) = (int32_t)(uint32_t)g_raceWreck7Frames;
        WRECK7_WORD(&g_raceParticleScratch,56) = 3;
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 60) = (int32_t)(*(const volatile double *)racer * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 64) = (int32_t)(*(const volatile double *)(racer + 8) * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 68) = (int32_t)(*(const volatile double *)(racer + 16) * g_raceWreck7FixedScale);
        WRECK7_WORD(&g_raceParticleScratch,72) = 0;
        WRECK7_WORD(&g_raceParticleScratch,80) = 0;
        WRECK7_WORD(&g_raceParticleScratch,76) = 358;
        WRECK7_WORD(&g_raceParticleScratch,84) = 31;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        WRECK7_WORD(&g_raceParticleScratch,4) = 60;
        WRECK7_WORD(&g_raceParticleScratch,8) = 0;
        WRECK7_WORD(&g_raceParticleScratch,16) = 60;
        WRECK7_WORD(&g_raceParticleScratch,24) = 0;
        WRECK7_WORD(&g_raceParticleScratch,28) = -60;
        WRECK7_WORD(&g_raceParticleScratch,0) = 9;
        WRECK7_WORD(&g_raceParticleScratch,36) = 0;
        WRECK7_WORD(&g_raceParticleScratch,40) = -60;
        WRECK7_WORD(&g_raceParticleScratch,12) = -40;
        WRECK7_WORD(&g_raceParticleScratch,20) = -300;
        WRECK7_WORD(&g_raceParticleScratch,32) = -300;
        racer = WRECK7_RACER();
        WRECK7_WORD(&g_raceParticleScratch,44) = 0;
        WRECK7_WORD(&g_raceParticleScratch,48) = -40;
        WRECK7_WORD(&g_raceParticleScratch,52) = (int32_t)(uint32_t)g_raceWreck7Frames;
        WRECK7_WORD(&g_raceParticleScratch,56) = 3;
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 60) = (int32_t)(*(const volatile double *)racer * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 64) = (int32_t)(*(const volatile double *)(racer + 8) * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 68) = (int32_t)(*(const volatile double *)(racer + 16) * g_raceWreck7FixedScale);
        WRECK7_WORD(&g_raceParticleScratch,72) = 0;
        WRECK7_WORD(&g_raceParticleScratch,80) = 0;
        WRECK7_WORD(&g_raceParticleScratch,76) = 358;
        WRECK7_WORD(&g_raceParticleScratch,84) = 31;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        WRECK7_WORD(&g_raceParticleScratch,8) = 0;
        WRECK7_WORD(&g_raceParticleScratch,12) = 60;
        WRECK7_WORD(&g_raceParticleScratch,16) = 0;
        WRECK7_WORD(&g_raceParticleScratch,24) = 60;
        WRECK7_WORD(&g_raceParticleScratch,28) = 0;
        WRECK7_WORD(&g_raceParticleScratch,0) = 9;
        WRECK7_WORD(&g_raceParticleScratch,4) = -40;
        WRECK7_WORD(&g_raceParticleScratch,36) = -60;
        WRECK7_WORD(&g_raceParticleScratch,44) = 0;
        WRECK7_WORD(&g_raceParticleScratch,20) = -300;
        WRECK7_WORD(&g_raceParticleScratch,32) = -300;
        racer = WRECK7_RACER();
        WRECK7_WORD(&g_raceParticleScratch,48) = -60;
        WRECK7_WORD(&g_raceParticleScratch,40) = -40;
        WRECK7_WORD(&g_raceParticleScratch,52) = (int32_t)(uint32_t)g_raceWreck7Frames;
        WRECK7_WORD(&g_raceParticleScratch,56) = 3;
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 60) = (int32_t)(*(const volatile double *)racer * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 64) = (int32_t)(*(const volatile double *)(racer + 8) * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 68) = (int32_t)(*(const volatile double *)(racer + 16) * g_raceWreck7FixedScale);
        WRECK7_WORD(&g_raceParticleScratch,72) = 0;
        WRECK7_WORD(&g_raceParticleScratch,80) = 0;
        WRECK7_WORD(&g_raceParticleScratch,76) = 358;
        WRECK7_WORD(&g_raceParticleScratch,84) = 31;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        WRECK7_WORD(&g_raceParticleScratch,8) = 0;
        WRECK7_WORD(&g_raceParticleScratch,12) = -60;
        WRECK7_WORD(&g_raceParticleScratch,16) = 0;
        WRECK7_WORD(&g_raceParticleScratch,24) = -60;
        WRECK7_WORD(&g_raceParticleScratch,28) = 0;
        WRECK7_WORD(&g_raceParticleScratch,0) = 9;
        WRECK7_WORD(&g_raceParticleScratch,4) = -40;
        WRECK7_WORD(&g_raceParticleScratch,36) = 60;
        WRECK7_WORD(&g_raceParticleScratch,44) = 0;
        WRECK7_WORD(&g_raceParticleScratch,20) = -300;
        WRECK7_WORD(&g_raceParticleScratch,32) = -300;
        WRECK7_WORD(&g_raceParticleScratch,40) = -40;
        WRECK7_WORD(&g_raceParticleScratch,48) = 60;
        WRECK7_WORD(&g_raceParticleScratch,52) = (int32_t)(uint32_t)g_raceWreck7Frames;
        WRECK7_WORD(&g_raceParticleScratch,56) = 3;
        racer = WRECK7_RACER();
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 60) = (int32_t)(*(const volatile double *)racer * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 64) = (int32_t)(*(const volatile double *)(racer + 8) * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 68) = (int32_t)(*(const volatile double *)(racer + 16) * g_raceWreck7FixedScale);
        WRECK7_WORD(&g_raceParticleScratch,72) = 0;
        WRECK7_WORD(&g_raceParticleScratch,80) = 0;
        WRECK7_WORD(&g_raceParticleScratch,76) = 358;
        WRECK7_WORD(&g_raceParticleScratch,84) = 31;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        WRECK7_WORD(&g_raceParticleScratch,4) = -60;
        WRECK7_WORD(&g_raceParticleScratch,8) = 0;
        WRECK7_WORD(&g_raceParticleScratch,16) = -60;
        WRECK7_WORD(&g_raceParticleScratch,24) = 0;
        WRECK7_WORD(&g_raceParticleScratch,28) = 60;
        WRECK7_WORD(&g_raceParticleScratch,0) = 9;
        WRECK7_WORD(&g_raceParticleScratch,36) = 0;
        WRECK7_WORD(&g_raceParticleScratch,40) = 60;
        WRECK7_WORD(&g_raceParticleScratch,12) = 40;
        WRECK7_WORD(&g_raceParticleScratch,20) = -300;
        WRECK7_WORD(&g_raceParticleScratch,32) = -300;
        racer = WRECK7_RACER();
        WRECK7_WORD(&g_raceParticleScratch,44) = 0;
        WRECK7_WORD(&g_raceParticleScratch,48) = 40;
        WRECK7_WORD(&g_raceParticleScratch,52) = (int32_t)(uint32_t)g_raceWreck7Frames;
        WRECK7_WORD(&g_raceParticleScratch,56) = 3;
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 60) = (int32_t)(*(const volatile double *)racer * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 64) = (int32_t)(*(const volatile double *)(racer + 8) * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 68) = (int32_t)(*(const volatile double *)(racer + 16) * g_raceWreck7FixedScale);
        WRECK7_WORD(&g_raceParticleScratch,72) = 0;
        WRECK7_WORD(&g_raceParticleScratch,80) = 0;
        WRECK7_WORD(&g_raceParticleScratch,76) = 358;
        WRECK7_WORD(&g_raceParticleScratch,84) = 31;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        WRECK7_WORD(&g_raceParticleScratch,4) = 60;
        WRECK7_WORD(&g_raceParticleScratch,0) = 9;
        WRECK7_WORD(&g_raceParticleScratch,8) = 0;
        WRECK7_WORD(&g_raceParticleScratch,16) = 60;
        WRECK7_WORD(&g_raceParticleScratch,24) = 0;
        WRECK7_WORD(&g_raceParticleScratch,28) = -60;
        WRECK7_WORD(&g_raceParticleScratch,36) = 0;
        WRECK7_WORD(&g_raceParticleScratch,40) = -60;
        WRECK7_WORD(&g_raceParticleScratch,44) = 0;
        WRECK7_WORD(&g_raceParticleScratch,12) = 40;
        WRECK7_WORD(&g_raceParticleScratch,20) = -300;
        WRECK7_WORD(&g_raceParticleScratch,32) = -300;
        WRECK7_WORD(&g_raceParticleScratch,48) = 40;
        WRECK7_WORD(&g_raceParticleScratch,52) = (int32_t)(uint32_t)g_raceWreck7Frames;
        WRECK7_WORD(&g_raceParticleScratch,56) = 3;
        racer = WRECK7_RACER();
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 60) = (int32_t)(*(const volatile double *)racer * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 64) = (int32_t)(*(const volatile double *)(racer + 8) * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 68) = (int32_t)(*(const volatile double *)(racer + 16) * g_raceWreck7FixedScale);
        WRECK7_WORD(&g_raceParticleScratch,72) = 0;
        WRECK7_WORD(&g_raceParticleScratch,80) = 0;
        WRECK7_WORD(&g_raceParticleScratch,76) = 358;
        WRECK7_WORD(&g_raceParticleScratch,84) = 31;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        WRECK7_WORD(&g_raceParticleScratch,8) = 0;
        WRECK7_WORD(&g_raceParticleScratch,12) = 60;
        WRECK7_WORD(&g_raceParticleScratch,16) = 0;
        WRECK7_WORD(&g_raceParticleScratch,24) = 60;
        WRECK7_WORD(&g_raceParticleScratch,28) = 0;
        WRECK7_WORD(&g_raceParticleScratch,0) = 9;
        WRECK7_WORD(&g_raceParticleScratch,4) = 40;
        WRECK7_WORD(&g_raceParticleScratch,36) = -60;
        WRECK7_WORD(&g_raceParticleScratch,44) = 0;
        WRECK7_WORD(&g_raceParticleScratch,20) = -300;
        WRECK7_WORD(&g_raceParticleScratch,32) = -300;
        racer = WRECK7_RACER();
        WRECK7_WORD(&g_raceParticleScratch,48) = -60;
        WRECK7_WORD(&g_raceParticleScratch,40) = 40;
        WRECK7_WORD(&g_raceParticleScratch,52) = (int32_t)(uint32_t)g_raceWreck7Frames;
        WRECK7_WORD(&g_raceParticleScratch,56) = 3;
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 60) = (int32_t)(*(const volatile double *)racer * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 64) = (int32_t)(*(const volatile double *)(racer + 8) * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 68) = (int32_t)(*(const volatile double *)(racer + 16) * g_raceWreck7FixedScale);
        WRECK7_WORD(&g_raceParticleScratch,72) = 0;
        WRECK7_WORD(&g_raceParticleScratch,76) = 358;
        WRECK7_WORD(&g_raceParticleScratch,84) = 31;
        WRECK7_WORD(&g_raceParticleScratch,80) = 0;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        WRECK7_WORD(&g_raceParticleScratch,8) = 0;
        WRECK7_WORD(&g_raceParticleScratch,12) = -60;
        WRECK7_WORD(&g_raceParticleScratch,16) = 0;
        WRECK7_WORD(&g_raceParticleScratch,24) = -60;
        WRECK7_WORD(&g_raceParticleScratch,28) = 0;
        WRECK7_WORD(&g_raceParticleScratch,0) = 9;
        WRECK7_WORD(&g_raceParticleScratch,4) = 40;
        WRECK7_WORD(&g_raceParticleScratch,36) = 60;
        WRECK7_WORD(&g_raceParticleScratch,44) = 0;
        WRECK7_WORD(&g_raceParticleScratch,20) = -300;
        WRECK7_WORD(&g_raceParticleScratch,32) = -300;
        racer = WRECK7_RACER();
        WRECK7_WORD(&g_raceParticleScratch,48) = 60;
        WRECK7_WORD(&g_raceParticleScratch,40) = 40;
        WRECK7_WORD(&g_raceParticleScratch,52) = (int32_t)(uint32_t)g_raceWreck7Frames;
        WRECK7_WORD(&g_raceParticleScratch,56) = 3;
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 60) = (int32_t)(*(const volatile double *)racer * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 64) = (int32_t)(*(const volatile double *)(racer + 8) * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 68) = (int32_t)(*(const volatile double *)(racer + 16) * g_raceWreck7FixedScale);
        WRECK7_WORD(&g_raceParticleScratch,72) = 0;
        WRECK7_WORD(&g_raceParticleScratch,80) = 0;
        WRECK7_WORD(&g_raceParticleScratch,76) = 358;
        WRECK7_WORD(&g_raceParticleScratch,84) = 31;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        WRECK7_WORD(&g_raceParticleScratch,4) = -60;
        WRECK7_WORD(&g_raceParticleScratch,12) = 0;
        WRECK7_WORD(&g_raceParticleScratch,16) = -60;
        WRECK7_WORD(&g_raceParticleScratch,24) = 60;
        WRECK7_WORD(&g_raceParticleScratch,28) = 60;
        WRECK7_WORD(&g_raceParticleScratch,0) = 9;
        WRECK7_WORD(&g_raceParticleScratch,36) = 60;
        WRECK7_WORD(&g_raceParticleScratch,40) = 60;
        WRECK7_WORD(&g_raceParticleScratch,8) = 10;
        WRECK7_WORD(&g_raceParticleScratch,20) = 10;
        WRECK7_WORD(&g_raceParticleScratch,32) = 10;
        racer = WRECK7_RACER();
        WRECK7_WORD(&g_raceParticleScratch,48) = 0;
        WRECK7_WORD(&g_raceParticleScratch,44) = 10;
        WRECK7_WORD(&g_raceParticleScratch,52) = (int32_t)(uint32_t)g_raceWreck7Frames;
        WRECK7_WORD(&g_raceParticleScratch,56) = 3;
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 60) = (int32_t)(*(const volatile double *)racer * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 64) = (int32_t)(*(const volatile double *)(racer + 8) * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 68) = (int32_t)(*(const volatile double *)(racer + 16) * g_raceWreck7FixedScale);
        WRECK7_WORD(&g_raceParticleScratch,72) = 0;
        WRECK7_WORD(&g_raceParticleScratch,80) = 0;
        WRECK7_WORD(&g_raceParticleScratch,76) = 358;
        WRECK7_WORD(&g_raceParticleScratch,84) = 31;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        WRECK7_WORD(&g_raceParticleScratch,4) = 60;
        WRECK7_WORD(&g_raceParticleScratch,12) = 0;
        WRECK7_WORD(&g_raceParticleScratch,16) = 60;
        WRECK7_WORD(&g_raceParticleScratch,24) = 60;
        WRECK7_WORD(&g_raceParticleScratch,28) = -60;
        WRECK7_WORD(&g_raceParticleScratch,0) = 9;
        WRECK7_WORD(&g_raceParticleScratch,36) = 60;
        WRECK7_WORD(&g_raceParticleScratch,40) = -60;
        WRECK7_WORD(&g_raceParticleScratch,8) = 10;
        WRECK7_WORD(&g_raceParticleScratch,20) = 10;
        WRECK7_WORD(&g_raceParticleScratch,32) = 10;
        racer = WRECK7_RACER();
        WRECK7_WORD(&g_raceParticleScratch,48) = 0;
        WRECK7_WORD(&g_raceParticleScratch,44) = 10;
        WRECK7_WORD(&g_raceParticleScratch,52) = (int32_t)(uint32_t)g_raceWreck7Frames;
        WRECK7_WORD(&g_raceParticleScratch,56) = 3;
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 60) = (int32_t)(*(const volatile double *)racer * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 64) = (int32_t)(*(const volatile double *)(racer + 8) * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 68) = (int32_t)(*(const volatile double *)(racer + 16) * g_raceWreck7FixedScale);
        WRECK7_WORD(&g_raceParticleScratch,72) = 0;
        WRECK7_WORD(&g_raceParticleScratch,80) = 0;
        WRECK7_WORD(&g_raceParticleScratch,76) = 358;
        WRECK7_WORD(&g_raceParticleScratch,84) = 31;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        WRECK7_WORD(&g_raceParticleScratch,4) = -60;
        WRECK7_WORD(&g_raceParticleScratch,12) = -60;
        WRECK7_WORD(&g_raceParticleScratch,16) = -60;
        WRECK7_WORD(&g_raceParticleScratch,24) = 0;
        WRECK7_WORD(&g_raceParticleScratch,28) = 60;
        WRECK7_WORD(&g_raceParticleScratch,0) = 9;
        WRECK7_WORD(&g_raceParticleScratch,8) = 10;
        WRECK7_WORD(&g_raceParticleScratch,20) = 10;
        WRECK7_WORD(&g_raceParticleScratch,32) = 10;
        WRECK7_WORD(&g_raceParticleScratch,36) = 0;
        WRECK7_WORD(&g_raceParticleScratch,40) = 60;
        WRECK7_WORD(&g_raceParticleScratch,48) = -60;
        WRECK7_WORD(&g_raceParticleScratch,44) = 10;
        WRECK7_WORD(&g_raceParticleScratch,52) = (int32_t)(uint32_t)g_raceWreck7Frames;
        WRECK7_WORD(&g_raceParticleScratch,56) = 3;
        racer = WRECK7_RACER();
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 60) = (int32_t)(*(const volatile double *)racer * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 64) = (int32_t)(*(const volatile double *)(racer + 8) * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 68) = (int32_t)(*(const volatile double *)(racer + 16) * g_raceWreck7FixedScale);
        WRECK7_WORD(&g_raceParticleScratch,72) = 0;
        WRECK7_WORD(&g_raceParticleScratch,80) = 0;
        WRECK7_WORD(&g_raceParticleScratch,76) = 358;
        WRECK7_WORD(&g_raceParticleScratch,84) = 31;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        WRECK7_WORD(&g_raceParticleScratch,4) = 60;
        WRECK7_WORD(&g_raceParticleScratch,12) = -60;
        WRECK7_WORD(&g_raceParticleScratch,16) = 60;
        WRECK7_WORD(&g_raceParticleScratch,24) = 0;
        WRECK7_WORD(&g_raceParticleScratch,28) = -60;
        WRECK7_WORD(&g_raceParticleScratch,0) = 9;
        WRECK7_WORD(&g_raceParticleScratch,36) = 0;
        WRECK7_WORD(&g_raceParticleScratch,40) = -60;
        WRECK7_WORD(&g_raceParticleScratch,8) = 10;
        WRECK7_WORD(&g_raceParticleScratch,20) = 10;
        WRECK7_WORD(&g_raceParticleScratch,32) = 10;
        WRECK7_WORD(&g_raceParticleScratch,44) = 10;
        WRECK7_WORD(&g_raceParticleScratch,52) = (int32_t)(uint32_t)g_raceWreck7Frames;
        WRECK7_WORD(&g_raceParticleScratch,56) = 3;
        WRECK7_WORD(&g_raceParticleScratch,48) = -60;
        racer = WRECK7_RACER();
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 60) = (int32_t)(*(const volatile double *)racer * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 64) = (int32_t)(*(const volatile double *)(racer + 8) * g_raceWreck7FixedScale);
        *(volatile int32_t *)((uint8_t *)&g_raceParticleScratch + 68) = (int32_t)(*(const volatile double *)(racer + 16) * g_raceWreck7FixedScale);
        WRECK7_WORD(&g_raceParticleScratch,72) = 0;
        WRECK7_WORD(&g_raceParticleScratch,80) = 0;
        WRECK7_WORD(&g_raceParticleScratch,76) = 358;
        WRECK7_WORD(&g_raceParticleScratch,84) = 31;
        Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        sound_z = z / 1024; sound_x = x / 1024;
        Race_PlaySpatialSound(0,2,5,0,0x10000,22000,0,(float)sound_x,(float)sound_z);
    }
    if (WRECK7_SUB(lifetime,age) == 20) {
        i = 10;
        do {
            g_raceParticleScratch.type = 11; g_raceParticleScratch.pos_x = index; g_raceParticleScratch.pos_y = 0;
            g_raceParticleScratch.pos_z = (int32_t)(Random_GetUnitFloat() * g_raceWreck7AngleRange * g_raceWreck7FixedScale);
            g_raceParticleScratch.vel_x = (int32_t)(Random_GetUnitFloat() * g_raceWreck7AngleRange * g_raceWreck7FixedScale);
            g_raceParticleScratch.vel_y = 0; g_raceParticleScratch.vel_z = 0;
            g_raceParticleScratch.drag = 0x2800; g_raceParticleScratch.gravity = 0; g_raceParticleScratch.field_24 = 60;
            Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);
        } while (--i != 0);
        racer = WRECK7_RACER();
        {
            float sx = (float)(int32_t)(*(const volatile double *)racer);
            float sz = (float)(int32_t)(*(const volatile double *)(racer + 16));
            Race_PlaySpatialSound(0, 4, 3, 0, 0xe000, 0, 0, sx, sz);
        }
    }
    if (age > WRECK7_SUB(lifetime,40)) {
        racer = WRECK7_RACER(); /* Retained through the first easing call. */
        node = WRECK7_WORD(racer,0x364);
        temporary = node >> 31;
        magnitude = WRECK7_SUB((uint32_t)node ^ (uint32_t)temporary,temporary);
        temporary = *(volatile int32_t *)&g_TrackSplineCount;
        if (WRECK7_ADD(magnitude,2) < temporary) {
            if (node >= 0) {
                road = (volatile uint8_t *)((uint32_t)g_pTrackRoadSequence + (uint32_t)node * 24u);
                angle_address = road + 52;
                WRECK7_ROAD_ANGLE();
                section = WRECK7_WORD(road,48);
                WRECK7_SAVE_ROAD_ANGLE();
                if (status & 0x100) { WRECK7_ADD_TURN(); }
            } else {
                road = (volatile uint8_t *)((uint32_t)g_pTrackRoadSequence + (uint32_t)magnitude * 24u);
                angle_address = road + 64; reverse_address = road + 60;
                WRECK7_ROAD_ANGLE();
                section = WRECK7_WORD(reverse_address,0);
                WRECK7_SAVE_ROAD_ANGLE();
                if (status & 0x100) { WRECK7_ADD_TURN(); }
                if (section == 10000) {
                    road = (volatile uint8_t *)((uint32_t)g_pTrackRoadSequence + (uint32_t)node * 24u);
                    angle_address = road + 52;
                    WRECK7_ROAD_ANGLE();
                    section = WRECK7_WORD(road,48);
                    WRECK7_SAVE_ROAD_ANGLE();
                    if (status & 0x100) { WRECK7_ADD_TURN(); }
                }
                if (section == -2) {
                    skipped = 0;
                    do {
                        section = WRECK7_WORD(reverse_address,24);
                        reverse_address += 24;
                        ++skipped;
                    } while (section == -2);
                    road = (volatile uint8_t *)((uint32_t)g_pTrackRoadSequence + (uint32_t)WRECK7_ADD(magnitude,skipped) * 24u);
                    angle_address = road + 52;
                    WRECK7_ROAD_ANGLE();
                    section = WRECK7_WORD(road,48);
                    WRECK7_SAVE_ROAD_ANGLE();
                    if (status & 0x100) { WRECK7_ADD_TURN(); }
                }
            }
        } else {
            road = (volatile uint8_t *)g_pTrackRoadSequence; angle_address = road + 4;
            /* Native fallback fetches the section before the FP comparison. */
            angle.value = *(const volatile double *)angle_address - g_raceWreck7HalfPi;
            section = WRECK7_WORD(road,0);
            status = (angle.value < g_raceWreck7Zero) ? 0x100 : 0;
            if (status & 0x100) { WRECK7_ADD_TURN(); }
        }
        placement = (volatile RaceMovingPlacementView *)((uint32_t)g_pActivePLC + (uint32_t)section * 20u);
        base_x = WRECK7_ADD(placement->x,25600); base_y = placement->y;
        mesh = (volatile uint8_t *)g_pActiveMSH;
        base_z = WRECK7_ADD(placement->z,25600);
        model_offset = (uint32_t)placement->mesh_word_offset * 4u;
        mesh = (volatile uint8_t *)((uint32_t)mesh + model_offset);
        temporary = WRECK7_WORD(mesh,0);
        polygons = WRECK7_WORD(mesh,4);
        vertices = mesh + 8;
        polygon = (volatile uint8_t *)((uint32_t)mesh + (uint32_t)temporary * 12u + 8u);
        if (polygons > 0) {
            do {
                a = WRECK7_WORD(polygon,4); b = WRECK7_WORD(polygon,8); c = WRECK7_WORD(polygon,12);
                if (((uint32_t)WRECK7_WORD(polygon,0) & 0xffff0000u) < 0x280000u) {
                    temporary = WRECK7_WORD(vertices,(uint32_t)a * 12u); sum_x = WRECK7_ADD(sum_x,WRECK7_ADD(temporary,base_x));
                    temporary = WRECK7_WORD(vertices,(uint32_t)b * 12u); sum_x = WRECK7_ADD(sum_x,WRECK7_ADD(temporary,base_x));
                    temporary = WRECK7_WORD(vertices,(uint32_t)c * 12u); sum_x = WRECK7_ADD(sum_x,WRECK7_ADD(temporary,base_x));
                    temporary = WRECK7_WORD(vertices,(uint32_t)a * 12u + 4u); sum_y = WRECK7_SUB(sum_y,temporary);
                    vx = WRECK7_WORD(vertices,(uint32_t)a * 12u + 8u); sum_y = WRECK7_ADD(sum_y,base_y);
                    temporary = WRECK7_WORD(vertices,(uint32_t)b * 12u + 4u); sum_y = WRECK7_SUB(sum_y,temporary);
                    vz = WRECK7_WORD(vertices,(uint32_t)b * 12u + 8u); sum_y = WRECK7_ADD(sum_y,base_y);
                    temporary = WRECK7_WORD(vertices,(uint32_t)c * 12u + 4u); sum_y = WRECK7_SUB(sum_y,temporary); sum_y = WRECK7_ADD(sum_y,base_y);
                    sum_z = WRECK7_ADD(sum_z,WRECK7_ADD(vx,base_z)); sum_z = WRECK7_ADD(sum_z,WRECK7_ADD(vz,base_z));
                    temporary = WRECK7_WORD(vertices,(uint32_t)c * 12u + 8u);
                    count = WRECK7_ADD(count,3); sum_z = WRECK7_ADD(sum_z,WRECK7_ADD(temporary,base_z));
                }
                polygon += 44;
            } while (--polygons != 0);
        }
        mean_x = sum_x / count; mean_y = WRECK7_ADD(sum_y / count,250);
        mean_z = sum_z / count;
        target_angle.value = angle.value;
        if (0.0 > angle.value) {
            target_angle.value = angle.value + g_raceWreck7FullTurn;
        }
        temporary = WRECK7_ADD(WRECK7_SUB(age,lifetime),40);
        step.value = (double)temporary;
        fraction.value = step.value * g_raceWreck7PhaseScale;
        {
            double ease = Race_LookupEasingSample(fraction.value);
            double start_x = *(const volatile double *)(racer + 0x384);
            *(volatile double *)racer = ((double)mean_x - start_x) * ease + start_x;
            racer = WRECK7_RACER();
            {
                double start_y = *(const volatile double *)(racer + 0x38c);
                *(volatile double *)(racer + 8) = ((double)mean_y - start_y) * step.value * g_raceWreck7PhaseScale + start_y;
            }
            racer = WRECK7_RACER();
            ease = Race_LookupEasingSample(fraction.value);
            alternate_angle.value = target_angle.value - g_raceWreck7FullTurn;
            {
                double start_z = *(const volatile double *)(racer + 0x394);
                *(volatile double *)(racer + 16) = ((double)mean_z - start_z) * ease + start_z;
            }
            racer = WRECK7_RACER();
            {
                double start_yaw = *(const volatile double *)(racer + 0x37c);
                if (fabs(alternate_angle.value - start_yaw) < fabs(target_angle.value - start_yaw)) {
                    target_angle.value = alternate_angle.value;
                }
                *(volatile double *)(racer + 0xf8) = (target_angle.value - start_yaw) * step.value * g_raceWreck7PhaseScale + start_yaw;
            }
            racer = WRECK7_RACER();
            if (*(const volatile double *)(racer + 0xf8) > g_raceWreck7Pi) {
                *(volatile double *)(racer + 0xf8) = *(const volatile double *)(racer + 0xf8) - g_raceWreck7FullTurn;
            }
            racer = WRECK7_RACER();
            if (*(const volatile double *)(racer + 0xf8) < g_raceWreck7NegativePi) {
                *(volatile double *)(racer + 0xf8) = *(const volatile double *)(racer + 0xf8) + g_raceWreck7FullTurn;
            }
        }
    }
    age = WRECK7_ADD(age,1);
    if (age >= lifetime) {
        blocked = 0; i = 0;
        if (*(volatile int32_t *)&g_NumRacers > 0) {
            other = (volatile uint8_t *)g_pGameRacerStates;
            do {
                if (i != index) {
                    racer = WRECK7_RACER();
                    if (fabs(*(const volatile double *)other - *(const volatile double *)racer) < g_raceWreck7Separation &&
                        fabs(*(const volatile double *)(other + 8) - *(const volatile double *)(racer + 8)) < g_raceWreck7Separation &&
                        fabs(*(const volatile double *)(other + 16) - *(const volatile double *)(racer + 16)) < g_raceWreck7Separation &&
                        WRECK7_WORD(other,0x354) == 0 && WRECK7_WORD(other,0x358) == 0 && WRECK7_WORD(other,0x35c) == 0) {
                        blocked = 1;
                    }
                }
                other += 0x484c; ++i;
            } while (*(volatile int32_t *)&g_NumRacers > i);
        }
        if (!blocked) {
            racer = WRECK7_RACER();
            if (WRECK7_WORD(racer,0x528) != 0 && WRECK7_WORD(racer,0x604) != 1) blocked = 1;
        }
        if (blocked) age = WRECK7_SUB(age,1);
        else {
            p->type = 0;
            racer = WRECK7_RACER(); WRECK7_WORD(racer,0x350) = 1;
            racer = WRECK7_RACER(); WRECK7_WORD(racer,0x358) = 0;
            racer = WRECK7_RACER(); WRECK7_WORD(racer,0x534) = 0; WRECK7_WORD(racer,0x538) = 0x40590000;
            descriptor = WRECK7_DESCRIPTOR(g_pRaceCarDescriptors5DB02C,descriptor_offset);
            if (descriptor->runtime_state == 0 && g_raceObjectUpdateSuppression54F930 == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = WRECK7_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 0u);
            if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = WRECK7_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 32u);
            if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = WRECK7_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 64u);
            if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = WRECK7_DESCRIPTOR(g_pRaceWheelDescriptors552FBC,wheel_offset + 96u);
            if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            descriptor = WRECK7_DESCRIPTOR(g_pRaceShadowDescriptors552F20,descriptor_offset);
            if (descriptor->runtime_state == 0 && g_raceObjectUpdateSuppression54F930 == 0) Lisa_MoveDynamicObject(descriptor);
            if (*(volatile int32_t *)((uint32_t)g_pGamePlayers + (uint32_t)index * 76u) == 7 && g_raceObjectUpdateSuppression54F930 == 0) {
                descriptor = WRECK7_DESCRIPTOR(g_pRaceModel7Descriptors552F70,descriptor_offset);
                if (descriptor->runtime_state == 0) Lisa_MoveDynamicObject(descriptor);
            }
            Race_UpdateVehicleObjects(index);
        }
    }
    p->pos_y = y; p->pos_x = x; p->pos_z = z; p->vel_y = age;
}
#undef WRECK7_EASE
#undef WRECK7_ADD_TURN
#undef WRECK7_SAVE_ROAD_ANGLE
#undef WRECK7_ROAD_ANGLE
#undef WRECK7_DESCRIPTOR
#undef WRECK7_SUB
#undef WRECK7_ADD
#undef WRECK7_WORD
#undef WRECK7_RACER
