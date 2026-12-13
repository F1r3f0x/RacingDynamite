#ifndef IGNITION_CRT_RANDOM_H
#define IGNITION_CRT_RANDOM_H

#include <stdint.h>

typedef uint32_t CrtRandomSeed;
void Crt_SeedRandom(CrtRandomSeed seed);
int32_t Crt_Random(void);

#endif
