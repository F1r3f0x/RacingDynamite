#ifndef IGNITION_CRT_FDIV_H
#define IGNITION_CRT_FDIV_H
#include "crt_fmod.h"
/* Writable storage shared by the division and remainder entries. */
#pragma pack(push,2)
typedef struct CrtFdivStorage {
    unsigned char division_risk[16];
    float division_scale,division_scale_near_min,denormal_scale;
    unsigned char remainder_risk[16];
    double remainder_fraction,scale_up,scale_down,one,half;
    CrtFmodExtended large;
    const unsigned char *dispatch[64];
    unsigned short trailing_alignment;
} CrtFdivStorage;
#pragma pack(pop)
extern CrtFdivStorage g_crtFdivStorage;
typedef char CrtFdivStorageSize[(sizeof(CrtFdivStorage)==352)?1:-1];
typedef char CrtFdivScales[(offsetof(CrtFdivStorage,division_scale)==16 && offsetof(CrtFdivStorage,division_scale_near_min)==20 && offsetof(CrtFdivStorage,denormal_scale)==24)?1:-1];
typedef char CrtFdivRemainderRisk[(offsetof(CrtFdivStorage,remainder_risk)==28)?1:-1];
typedef char CrtFdivRemainderNumbers[(offsetof(CrtFdivStorage,remainder_fraction)==44 && offsetof(CrtFdivStorage,scale_up)==52 && offsetof(CrtFdivStorage,scale_down)==60 && offsetof(CrtFdivStorage,one)==68 && offsetof(CrtFdivStorage,half)==76 && offsetof(CrtFdivStorage,large)==84)?1:-1];
typedef char CrtFdivDispatchOffset[(offsetof(CrtFdivStorage,dispatch)==94 && offsetof(CrtFdivStorage,trailing_alignment)==350)?1:-1];
#define g_crtFpremRisk g_crtFdivStorage.remainder_risk
#define g_crtFpremScaleUp g_crtFdivStorage.scale_up
#define g_crtFpremScaleDown g_crtFdivStorage.scale_down
#define g_crtFpremHalf g_crtFdivStorage.half
#define g_crtFpremLarge g_crtFdivStorage.large
#endif
