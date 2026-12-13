#ifndef IGNITION_WINDOWS_ZERO_FILL_H
#define IGNITION_WINDOWS_ZERO_FILL_H
/* Original image region, not the extent of any particular game/CRT buffer. */
#define IGNITION_ZERO_FILE_PREFIX_BYTES 160u
#define IGNITION_ZERO_TAIL_BYTES 1634688u
#define IGNITION_ZERO_REGION_BYTES (IGNITION_ZERO_FILE_PREFIX_BYTES + IGNITION_ZERO_TAIL_BYTES)
extern unsigned char Ignition_ZeroFillRegion[IGNITION_ZERO_REGION_BYTES];
extern unsigned char Ignition_ZeroFillTail[];
#endif
