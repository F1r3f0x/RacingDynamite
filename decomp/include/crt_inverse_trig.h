#ifndef IGNITION_CRT_INVERSE_TRIG_H
#define IGNITION_CRT_INVERSE_TRIG_H
#include "crt_fmod.h"
#include "crt_inverse_trig_entry.h"
/* Complete original multi-entry assembly region; private EBP/x87/CL/CH ABI. */
void __cdecl Crt_InverseTrigRegion(void);
void __cdecl Crt_IntrinsicReturnTopDomain(void);
void __cdecl Crt_IntrinsicNanUnary(void);
void __cdecl Crt_IntrinsicChangeSign(void);
#pragma pack(push,2)
typedef struct CrtInverseTrigNumbers {CrtFmodExtended half_pi;double one;} CrtInverseTrigNumbers;
#pragma pack(pop)
typedef char CrtInverseTrigNumbersSize[(sizeof(CrtInverseTrigNumbers)==18)?1:-1];
typedef char CrtInverseTrigOneOffset[(offsetof(CrtInverseTrigNumbers,one)==10)?1:-1];
#endif
