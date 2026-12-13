#ifndef IGNITION_RACE_NETWORK_STATE_H
#define IGNITION_RACE_NETWORK_STATE_H
#include <stdint.h>
/* Original contiguous zero-initialized state VA00552F10..00552F1B.
 * Word1 remains unclassified. Menu readiness routines receive the mode
 * address and write phase through word2; both views must share storage. */
extern volatile int32_t g_raceNetworkState[3];
#define g_MultiplayerMode (g_raceNetworkState[0])
#define g_raceActivePhase552F18 (g_raceNetworkState[2])
#endif
