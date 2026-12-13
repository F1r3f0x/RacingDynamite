#ifndef IGNITION_CRT_CLASSIFIER_DATA_H
#define IGNITION_CRT_CLASSIFIER_DATA_H

#include "crt_inverse_trig.h"
#pragma pack(push,1)
typedef struct CrtClassifierData {
    CrtFmodExtended indefinite;
    CrtInverseTrigNumbers trig;
    unsigned char cpower; /* __cpower in i386/87disp.asm */
    unsigned char class_offsets[16];
} CrtClassifierData;
#pragma pack(pop)
enum { ClassTrigOffset=offsetof(CrtClassifierData,trig), ClassTagOffset=offsetof(CrtClassifierData,class_offsets) };
typedef char ClassifierDataLayout[(sizeof(CrtClassifierData)==45 && ClassTrigOffset==10 && offsetof(CrtClassifierData,cpower)==28 && ClassTagOffset==29)?1:-1];
extern CrtClassifierData g_crtClassifierData;

#endif
