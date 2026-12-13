#ifndef IGNITION_RACE_CHECKPOINT_COLLISION_H
#define IGNITION_RACE_CHECKPOINT_COLLISION_H
#include <stddef.h>
#include <stdint.h>
/* Native Windows allocation/iteration stride152, independently recovered from
 * 41BB2C..41BB4B and29A40. Original source name/declaration remains unknown. */
#pragma pack(push, 4)
typedef struct RaceCheckpointRecord {
    int32_t kind, descriptor_index, active_state;
    double position[3];
    double velocity[3];
    double angles[3];
    double angular_velocity[3];
    double collision_velocity[2];
    double collision_angular_velocity;
    float collision_mass, collision_inertia, collision_impact;
    float animation_timer;
    int32_t animation_ticks;
} RaceCheckpointRecord;
#pragma pack(pop)
extern RaceCheckpointRecord * volatile g_raceCheckpointRecords; /* VA0054F904 */
/* Original native call passes four8-byte rows from each32-byte live buffer. */
extern volatile float g_raceCheckpointCarPolygon[4][2]; /* VA004CD848 */
extern volatile float g_raceCheckpointObjectPolygon[4][2]; /* VA004CD868 */
extern char g_raceCheckpointMoveError[40]; /* VA00499344; original writable data */
extern const double g_raceCheckpointHeightSeparation; /* VA00479E70 */
extern const double g_raceCheckpointHorizontalSeparation; /* VA00479E78 */
extern const double g_raceCheckpointPolygonHalfWidth; /* VA00479E80 */
extern const double g_raceCheckpointTwo; /* VA00479E88 */
extern const float g_raceCheckpointInitialSpinScale; /* VA00479E90 */
extern const double g_raceCheckpointSoundImpactThreshold; /* VA00479E98 */
extern const double g_raceCheckpointSoundVolumeScale; /* VA00479EA0 */
extern const double g_raceCheckpointHorizontalDrag; /* VA00479EA8 */
extern const double g_raceCheckpointGravity; /* VA00479EB0 */
extern const double g_raceCheckpointAngleTurn; /* VA00479EC0 */
extern const double g_raceCheckpointAngleUpperBound; /* VA00479EC8 */
extern const double g_raceCheckpointAngularDrag; /* VA00479ED0 */
extern const double g_raceCheckpointHorizontalLimit; /* VA00479ED8 */
extern const double g_raceCheckpointLowerHeight; /* VA00479EE0 */
extern const double g_raceCheckpointUpperHeight; /* VA00479EE8 */
extern const double g_raceCheckpointGroundClearance; /* VA00479EF0 */
extern const double g_raceCheckpointHorizontalBounce; /* VA00479EF8 */
extern const double g_raceCheckpointVerticalBounce; /* VA00479F00 */
extern const double g_raceCheckpointMaximumRise; /* VA00479F08 */
extern const double g_raceCheckpointBounceSpinScale; /* VA00479F10 */
extern const double g_raceCheckpointParticlePositionScale; /* VA00479F18 */
extern const float g_raceCheckpointAnimationIncrement; /* VA00479F20 */
typedef char RaceCheckpointSize152[(sizeof(RaceCheckpointRecord) == 152) ? 1 : -1];
typedef char RaceCheckpointHeader0[(offsetof(RaceCheckpointRecord, kind) == 0 && offsetof(RaceCheckpointRecord, descriptor_index) == 4 && offsetof(RaceCheckpointRecord, active_state) == 8) ? 1 : -1];
typedef char RaceCheckpointPosition12[(offsetof(RaceCheckpointRecord, position) == 12) ? 1 : -1];
typedef char RaceCheckpointVelocity36[(offsetof(RaceCheckpointRecord, velocity) == 36) ? 1 : -1];
typedef char RaceCheckpointAngles60[(offsetof(RaceCheckpointRecord, angles) == 60) ? 1 : -1];
typedef char RaceCheckpointAngular84[(offsetof(RaceCheckpointRecord, angular_velocity) == 84) ? 1 : -1];
typedef char RaceCheckpointCollisionVelocity108[(offsetof(RaceCheckpointRecord, collision_velocity) == 108) ? 1 : -1];
typedef char RaceCheckpointCollisionAngular124[(offsetof(RaceCheckpointRecord, collision_angular_velocity) == 124) ? 1 : -1];
typedef char RaceCheckpointMass132[(offsetof(RaceCheckpointRecord, collision_mass) == 132) ? 1 : -1];
typedef char RaceCheckpointInertia136[(offsetof(RaceCheckpointRecord, collision_inertia) == 136) ? 1 : -1];
typedef char RaceCheckpointImpact140[(offsetof(RaceCheckpointRecord, collision_impact) == 140) ? 1 : -1];
typedef char RaceCheckpointTimer144[(offsetof(RaceCheckpointRecord, animation_timer) == 144) ? 1 : -1];
typedef char RaceCheckpointTicks148[(offsetof(RaceCheckpointRecord, animation_ticks) == 148) ? 1 : -1];
typedef char RaceCheckpointPolygon32[(sizeof(g_raceCheckpointCarPolygon) == 32 && sizeof(g_raceCheckpointObjectPolygon) == 32) ? 1 : -1];
typedef char RaceCheckpointCoordinates4[(sizeof(float) == 4 && sizeof(double) == 8) ? 1 : -1];
typedef char RaceCheckpointPointer4[(sizeof(g_raceCheckpointRecords) == 4) ? 1 : -1];
typedef char RaceCheckpointError40[(sizeof(g_raceCheckpointMoveError) == 40) ? 1 : -1];
extern int32_t g_raceCheckpointTextureRects[16][4]; /* VA00497EF8 */
typedef char RaceCheckpointTexture256[(sizeof(g_raceCheckpointTextureRects)==256)?1:-1];
typedef char RaceCheckpointRectangle16[(sizeof(g_raceCheckpointTextureRects[0])==16)?1:-1];
#endif
