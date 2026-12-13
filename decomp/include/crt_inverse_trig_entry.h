#ifndef IGNITION_CRT_INVERSE_TRIG_ENTRY_H
#define IGNITION_CRT_INVERSE_TRIG_ENTRY_H
#include "crt_fmod_entry.h"
#pragma pack(push,4)
typedef struct CrtUnaryDescriptor {
    unsigned char name_length;char name[12];
    unsigned char arity,operation,reserved;
    CrtIntrinsicTarget targets[4];
} CrtUnaryDescriptor;
#pragma pack(pop)
typedef char CrtUnaryDescriptorSize[(sizeof(CrtUnaryDescriptor)==32)?1:-1];
typedef char CrtUnaryDescriptorArity[(offsetof(CrtUnaryDescriptor,arity)==13)?1:-1];
typedef char CrtUnaryDescriptorOperation[(offsetof(CrtUnaryDescriptor,operation)==14)?1:-1];
typedef char CrtUnaryDescriptorTargets[(offsetof(CrtUnaryDescriptor,targets)==16)?1:-1];
extern CrtUnaryDescriptor g_crtAsinDescriptor,g_crtAcosDescriptor,g_crtAtanDescriptor;
extern CrtFmodDescriptor g_crtAtan2Descriptor;
#ifdef __cplusplus
extern "C" {
#endif
double __cdecl asin(double value);
double __cdecl acos(double value);
double __cdecl atan(double value);
double __cdecl atan2(double numerator,double denominator);
void __cdecl _CIasin(void);void __cdecl _CIacos(void);
void __cdecl _CIatan(void);void __cdecl _CIatan2(void);
#ifdef __cplusplus
}
#endif
#endif
