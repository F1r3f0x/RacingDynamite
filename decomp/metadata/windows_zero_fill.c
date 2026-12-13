/* Complete numeric data producer; see windows_zero_fill_layout.md.
 * The renderer and pinned default libraries jointly supply this full domain.
 * No game array capacity or instruction bytes are defined here. */
#include "windows_zero_fill.h"
#pragma data_seg(".ignzero")
unsigned char Ignition_ZeroFillRegion[IGNITION_ZERO_REGION_BYTES] = {0};
#pragma data_seg()
typedef char WindowsZeroRegionSize[(sizeof(Ignition_ZeroFillRegion) == 1634848u) ? 1 : -1];
