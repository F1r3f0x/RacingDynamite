#ifndef IGNITION_RACE_ASSET_PATHS_H
#define IGNITION_RACE_ASSET_PATHS_H

/* Writable directory records preceding the car names at VA 0x00494A70. */
extern char g_raceAssetDirectories[2][32];
extern char g_raceCarDirectories494A70[11][9];
#define g_raceCarAssetDirectory (g_raceAssetDirectories[0])
#define g_raceFontAssetDirectory (g_raceAssetDirectories[1])

extern char g_raceGeneralAssetDirectory[32];

#endif
