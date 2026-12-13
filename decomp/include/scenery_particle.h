#ifndef IGNITION_SCENERY_PARTICLE_H
#define IGNITION_SCENERY_PARTICLE_H

typedef struct SceneryParticle {
    int type;                /* 0x00 */
    int pos_x;               /* 0x04 (scaled by 1024) */
    int pos_y;               /* 0x08 (scaled by 1024) */
    int pos_z;               /* 0x0C (scaled by 1024) */
    int vel_x;               /* 0x10 */
    int vel_y;               /* 0x14 */
    int vel_z;               /* 0x18 */
    int drag;                /* 0x1C */
    int gravity;             /* 0x20 */
    int field_24;            /* 0x24 */
    int field_28;            /* 0x28 */
    int field_2c;            /* 0x2C */
    int rot_x;               /* 0x30 */
    int rot_y;               /* 0x34 */
    int rot_z;               /* 0x38 */
    int field_3c;            /* 0x3C */
    int field_40;            /* 0x40 */
    int field_44;            /* 0x44 */
    int field_48;            /* 0x48 */
    int field_4c;            /* 0x4C */
    int life;                /* 0x50 */
    int field_54;            /* 0x54 */
    int field_58;            /* 0x58 */
    int field_5c;            /* 0x5C */
    int field_60;            /* 0x60 */
} SceneryParticle;

extern SceneryParticle g_SceneryParticles[200];

#endif
