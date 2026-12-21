#ifndef IGNITION_GAME_SAVED_SETTINGS_H
#define IGNITION_GAME_SAVED_SETTINGS_H

#include <stdint.h>
#include <stddef.h>
#include "menu_settings.h"

/* File-backed game copy VA006393A0..00639936. The menu's settings object at
 * VA004BF580 is a distinct copy of the same 1431-byte on-disk layout.
 * These existing views must share this backing after the race loader reads it.
 */
extern volatile MenuPersistentSettings g_gameSavedSettings;
#define g_AudioCdTrackMode (g_gameSavedSettings.cd_track_mode) /* VA00639497 */
#define g_savedCdAudioEnabled (g_gameSavedSettings.cd_music_enabled)  /* VA0063949B */
#define g_raceTrackResults ((volatile uint8_t *)(void *)&g_gameSavedSettings + 0x1bbu) /* VA0063955B */
#define g_gameLanguageId (*(volatile int32_t *)(void *)&g_gameSavedSettings.menu_setting_difficulty) /* VA00639933 */

typedef char GameSavedAudioOffset[(offsetof(MenuPersistentSettings, cd_track_mode) == 0xf7) ? 1 : -1];
typedef char GameSavedRaceOptionOffset[(offsetof(MenuPersistentSettings, cd_music_enabled) == 0xfb) ? 1 : -1];
typedef char GameSavedResultsOffset[(offsetof(MenuPersistentSettings, track_records) - 4 == 0x1bb) ? 1 : -1];
typedef char GameSavedLanguageOffset[(offsetof(MenuPersistentSettings, menu_setting_difficulty) == 0x593) ? 1 : -1];
#endif
