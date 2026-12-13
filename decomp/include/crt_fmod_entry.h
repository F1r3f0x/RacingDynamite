#ifndef IGNITION_CRT_FMOD_ENTRY_H
#define IGNITION_CRT_FMOD_ENTRY_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
double __cdecl fmod(double numerator,double divisor);
#ifdef __cplusplus
}
#endif
typedef void (__cdecl *CrtIntrinsicTarget)(void);
#pragma pack(push,4)
typedef struct CrtFmodDescriptor {
    unsigned char name_length;
    char name[12];
    unsigned char arity,operation,reserved;
    CrtIntrinsicTarget targets[16];
} CrtFmodDescriptor;
#pragma pack(pop)
typedef char CrtFmodTargetWidth[(sizeof(CrtIntrinsicTarget)==4)?1:-1];
typedef char CrtFmodDescriptorSize[(sizeof(CrtFmodDescriptor)==80)?1:-1];
typedef char CrtFmodDescriptorArity[(offsetof(CrtFmodDescriptor,arity)==13)?1:-1];
typedef char CrtFmodDescriptorOperation[(offsetof(CrtFmodDescriptor,operation)==14)?1:-1];
typedef char CrtFmodDescriptorTargets[(offsetof(CrtFmodDescriptor,targets)==16)?1:-1];
extern CrtFmodDescriptor g_crtFmodDescriptor;
#endif
