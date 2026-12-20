#ifndef IGNITION_MENU_SETTINGS_H
#define IGNITION_MENU_SETTINGS_H

#include <stdint.h>
#include <stddef.h>

/* Sole persistent settings backing at Windows VA004BF580..004BFB16.
 * Unclassified gaps are retained; no original source filename is inferred. */
#pragma pack(push, 1)
typedef union MenuRecordTime {
    double seconds;
    struct { uint32_t low, high; } words;
} MenuRecordTime;
typedef struct MenuTrackRecord {
    char names[5][4];
    MenuRecordTime times[5];
} MenuTrackRecord;
typedef char MenuTrackRecordSize[(sizeof(MenuTrackRecord) == 60) ? 1 : -1];
typedef char MenuTrackRecordTimes[(offsetof(MenuTrackRecord, times) == 20) ? 1 : -1];

typedef struct MenuPersistentSettings {
    int32_t unknown_4bf580; /* +0x000, VA004BF580 */
    int32_t game_splitscreen; /* +0x004, VA004BF584 */
    int32_t game_difficulty; /* +0x008, VA004BF588 */
    int32_t unknown_4bf58c; /* +0x00C, VA004BF58C */
    int32_t unknown_4bf590; /* +0x010, VA004BF590 */
    int32_t unknown_4bf594; /* +0x014, VA004BF594 */
    int32_t unknown_4bf598; /* +0x018, VA004BF598 */
    int32_t player_car_ids[8]; /* +0x01C, VA004BF59C */
    int32_t unknown_4bf5bc; /* +0x03C; explicitly cleared at VA0040C870 */
    int32_t player_selected_car[2]; /* +0x040, VA004BF5C0 */
    int32_t unknown_4bf5c8; /* +0x048, VA004BF5C8 */
    int32_t player2_active; /* +0x04C, VA004BF5CC */
    int32_t player_active[6]; /* +0x050, VA004BF5D0 */
    int32_t player2_option; /* +0x068, VA004BF5E8 */
    char player1_custom_name[15]; /* +0x06C, VA004BF5EC */
    char driver_names[7][15]; /* +0x07B, VA004BF5FB */
    char player2_custom_name[15]; /* +0x0E4, VA004BF664 */
    int32_t unknown_4bf673; /* +0x0F3, VA004BF673 */
    int32_t unknown_4bf677; /* +0x0F7, VA004BF677 */
    int32_t unknown_4bf67b; /* +0x0FB, VA004BF67B */
    int32_t unknown_4bf67f; /* +0x0FF, VA004BF67F */
    int32_t menu_lap_count; /* +0x103, VA004BF683 */
    int32_t unknown_4bf687; /* +0x107, VA004BF687 */
    int32_t unknown_4bf68b; /* +0x10B, VA004BF68B */
    int32_t unknown_4bf68f; /* +0x10F, VA004BF68F */
    int32_t unknown_4bf693; /* +0x113, VA004BF693 */
    int32_t unknown_4bf697; /* +0x117, VA004BF697 */
    int32_t unknown_4bf69b; /* +0x11B, VA004BF69B */
    int32_t unknown_4bf69f; /* +0x11F, VA004BF69F */
    int32_t unknown_4bf6a3; /* +0x123, VA004BF6A3 */
    int32_t unknown_4bf6a7; /* +0x127, VA004BF6A7 */
    int32_t unknown_4bf6ab; /* +0x12B, VA004BF6AB */
    int32_t unknown_4bf6af; /* +0x12F, VA004BF6AF */
    int32_t unknown_4bf6b3[8]; /* +0x133, VA004BF6B3 */
    int32_t unknown_4bf6d3; /* +0x153, VA004BF6D3 */
    int32_t unknown_4bf6d7; /* +0x157, VA004BF6D7 */
    int32_t unknown_4bf6db; /* +0x15B, VA004BF6DB */
    int32_t unknown_4bf6df; /* +0x15F, VA004BF6DF */
    int32_t unknown_4bf6e3; /* +0x163, VA004BF6E3 */
    int32_t unknown_4bf6e7[6]; /* +0x167, VA004BF6E7 */
    uint8_t unknown_4bf6ff[16]; /* +0x17F, VA004BF6FF */
    int32_t unknown_4bf70f; /* +0x18F, VA004BF70F */
    int32_t unknown_4bf713; /* +0x193, VA004BF713 */
    int32_t unknown_4bf717; /* +0x197, VA004BF717 */
    char unknown_4bf71b[15]; /* +0x19B, VA004BF71B */
    char unknown_4bf72a[15]; /* +0x1AA, VA004BF72A */
    uint8_t unclassified_1b9[6];
    MenuTrackRecord track_records[7][2]; /* +0x1BF, VA004BF73F */
    int32_t menu_setting_choice[25]; /* +0x507, VA004BFA87 */
    uint8_t unclassified_56b[20];
    int32_t unknown_4bfaff; /* +0x57F, VA004BFAFF */
    int32_t unknown_4bfb03; /* +0x583, VA004BFB03 */
    uint32_t menu_setting_player_count; /* +0x587, VA004BFB07 */
    uint32_t menu_setting_player_mode; /* +0x58B, VA004BFB0B */
    int32_t unknown_4bfb0f; /* +0x58F, VA004BFB0F */
    uint32_t menu_setting_difficulty; /* +0x593, VA004BFB13 */
} MenuPersistentSettings;
#pragma pack(pop)

typedef char MenuSettingsRecordsOffset[(offsetof(MenuPersistentSettings, track_records) == 0x1bf) ? 1 : -1];

extern volatile MenuPersistentSettings g_menuPersistentSettings;

typedef char Menu_PersistentSettings1431[(sizeof(MenuPersistentSettings) == 0x597) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf5bc[(offsetof(MenuPersistentSettings, unknown_4bf5bc) == 0x3c) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf580[(offsetof(MenuPersistentSettings, unknown_4bf580) == 0x0) ? 1 : -1];
typedef char Menu_SettingsOffset_game_splitscreen[(offsetof(MenuPersistentSettings, game_splitscreen) == 0x4) ? 1 : -1];
typedef char Menu_SettingsOffset_game_difficulty[(offsetof(MenuPersistentSettings, game_difficulty) == 0x8) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf58c[(offsetof(MenuPersistentSettings, unknown_4bf58c) == 0xc) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf590[(offsetof(MenuPersistentSettings, unknown_4bf590) == 0x10) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf594[(offsetof(MenuPersistentSettings, unknown_4bf594) == 0x14) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf598[(offsetof(MenuPersistentSettings, unknown_4bf598) == 0x18) ? 1 : -1];
typedef char Menu_SettingsOffset_player_car_ids[(offsetof(MenuPersistentSettings, player_car_ids) == 0x1c) ? 1 : -1];
typedef char Menu_SettingsOffset_player_selected_car[(offsetof(MenuPersistentSettings, player_selected_car) == 0x40) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf5c8[(offsetof(MenuPersistentSettings, unknown_4bf5c8) == 0x48) ? 1 : -1];
typedef char Menu_SettingsOffset_player2_active[(offsetof(MenuPersistentSettings, player2_active) == 0x4c) ? 1 : -1];
typedef char Menu_SettingsOffset_player_active[(offsetof(MenuPersistentSettings, player_active) == 0x50) ? 1 : -1];
typedef char Menu_SettingsOffset_player2_option[(offsetof(MenuPersistentSettings, player2_option) == 0x68) ? 1 : -1];
typedef char Menu_SettingsOffset_player1_custom_name[(offsetof(MenuPersistentSettings, player1_custom_name) == 0x6c) ? 1 : -1];
typedef char Menu_SettingsOffset_driver_names[(offsetof(MenuPersistentSettings, driver_names) == 0x7b) ? 1 : -1];
typedef char Menu_SettingsOffset_player2_custom_name[(offsetof(MenuPersistentSettings, player2_custom_name) == 0xe4) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf673[(offsetof(MenuPersistentSettings, unknown_4bf673) == 0xf3) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf677[(offsetof(MenuPersistentSettings, unknown_4bf677) == 0xf7) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf67b[(offsetof(MenuPersistentSettings, unknown_4bf67b) == 0xfb) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf67f[(offsetof(MenuPersistentSettings, unknown_4bf67f) == 0xff) ? 1 : -1];
typedef char Menu_SettingsOffset_menu_lap_count[(offsetof(MenuPersistentSettings, menu_lap_count) == 0x103) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf687[(offsetof(MenuPersistentSettings, unknown_4bf687) == 0x107) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf68b[(offsetof(MenuPersistentSettings, unknown_4bf68b) == 0x10b) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf68f[(offsetof(MenuPersistentSettings, unknown_4bf68f) == 0x10f) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf693[(offsetof(MenuPersistentSettings, unknown_4bf693) == 0x113) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf697[(offsetof(MenuPersistentSettings, unknown_4bf697) == 0x117) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf69b[(offsetof(MenuPersistentSettings, unknown_4bf69b) == 0x11b) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf69f[(offsetof(MenuPersistentSettings, unknown_4bf69f) == 0x11f) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf6a3[(offsetof(MenuPersistentSettings, unknown_4bf6a3) == 0x123) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf6a7[(offsetof(MenuPersistentSettings, unknown_4bf6a7) == 0x127) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf6ab[(offsetof(MenuPersistentSettings, unknown_4bf6ab) == 0x12b) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf6af[(offsetof(MenuPersistentSettings, unknown_4bf6af) == 0x12f) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf6b3[(offsetof(MenuPersistentSettings, unknown_4bf6b3) == 0x133) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf6d3[(offsetof(MenuPersistentSettings, unknown_4bf6d3) == 0x153) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf6d7[(offsetof(MenuPersistentSettings, unknown_4bf6d7) == 0x157) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf6db[(offsetof(MenuPersistentSettings, unknown_4bf6db) == 0x15b) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf6df[(offsetof(MenuPersistentSettings, unknown_4bf6df) == 0x15f) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf6e3[(offsetof(MenuPersistentSettings, unknown_4bf6e3) == 0x163) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf6e7[(offsetof(MenuPersistentSettings, unknown_4bf6e7) == 0x167) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf6ff[(offsetof(MenuPersistentSettings, unknown_4bf6ff) == 0x17f) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf70f[(offsetof(MenuPersistentSettings, unknown_4bf70f) == 0x18f) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf713[(offsetof(MenuPersistentSettings, unknown_4bf713) == 0x193) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf717[(offsetof(MenuPersistentSettings, unknown_4bf717) == 0x197) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf71b[(offsetof(MenuPersistentSettings, unknown_4bf71b) == 0x19b) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf72a[(offsetof(MenuPersistentSettings, unknown_4bf72a) == 0x1aa) ? 1 : -1];
typedef char Menu_SettingsOffset_menu_setting_choice[(offsetof(MenuPersistentSettings, menu_setting_choice) == 0x507) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bfaff[(offsetof(MenuPersistentSettings, unknown_4bfaff) == 0x57f) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bfb03[(offsetof(MenuPersistentSettings, unknown_4bfb03) == 0x583) ? 1 : -1];
typedef char Menu_SettingsOffset_menu_setting_player_count[(offsetof(MenuPersistentSettings, menu_setting_player_count) == 0x587) ? 1 : -1];
typedef char Menu_SettingsOffset_menu_setting_player_mode[(offsetof(MenuPersistentSettings, menu_setting_player_mode) == 0x58b) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bfb0f[(offsetof(MenuPersistentSettings, unknown_4bfb0f) == 0x58f) ? 1 : -1];
typedef char Menu_SettingsOffset_menu_setting_difficulty[(offsetof(MenuPersistentSettings, menu_setting_difficulty) == 0x593) ? 1 : -1];

/* Existing verified field identities address members of the same object. */
#define g_menuSettingSlot01 (g_menuPersistentSettings.unknown_4bf580)
#define g_gameSplitscreen (g_menuPersistentSettings.game_splitscreen)
#define g_gameDifficulty (g_menuPersistentSettings.game_difficulty)
#define g_menuSettingSlot02 (g_menuPersistentSettings.unknown_4bf58c)
#define g_menuSettingSlot03 (g_menuPersistentSettings.unknown_4bf590)
#define g_menuSettingSlot04 (g_menuPersistentSettings.unknown_4bf594)
#define g_menuSettingSlot05 (g_menuPersistentSettings.unknown_4bf598)
#define g_playerCarIds (g_menuPersistentSettings.player_car_ids)
#define g_playerSelectedCar (g_menuPersistentSettings.player_selected_car)
#define g_menuSettingSlot06 (g_menuPersistentSettings.unknown_4bf5c8)
#define g_player2Active (g_menuPersistentSettings.player2_active)
#define g_playerActive (g_menuPersistentSettings.player_active)
#define g_player2Option (g_menuPersistentSettings.player2_option)
#define g_player1CustomName (g_menuPersistentSettings.player1_custom_name)
#define g_driverNames (g_menuPersistentSettings.driver_names)
#define g_player2CustomName (g_menuPersistentSettings.player2_custom_name)
#define g_menuSettingSlot07 (g_menuPersistentSettings.unknown_4bf673)
#define g_menuSettingSlot08 (g_menuPersistentSettings.unknown_4bf677)
#define g_menuSettingSlot09 (g_menuPersistentSettings.unknown_4bf67b)
#define g_menuSettingSlot10 (g_menuPersistentSettings.unknown_4bf67f)
#define g_menuLapCount (g_menuPersistentSettings.menu_lap_count)
#define g_menuInverseLapCount (g_menuPersistentSettings.unknown_4bf687)
#define g_menuSettingSlot11 (g_menuPersistentSettings.unknown_4bf68b)
#define g_menuSettingSlot12 (g_menuPersistentSettings.unknown_4bf68f)
#define g_menuSettingSlot13 (g_menuPersistentSettings.unknown_4bf693)
#define g_menuSettingSlot14 (g_menuPersistentSettings.unknown_4bf697)
#define g_menuSettingSlot15 (g_menuPersistentSettings.unknown_4bf69b)
#define g_menuSettingSlot16 (g_menuPersistentSettings.unknown_4bf69f)
#define g_menuSettingSlot17 (g_menuPersistentSettings.unknown_4bf6a3)
#define g_menuSettingSlot18 (g_menuPersistentSettings.unknown_4bf6a7)
#define g_menuSettingSlot19 (g_menuPersistentSettings.unknown_4bf6ab)
#define g_menuSettingSlot20 (g_menuPersistentSettings.unknown_4bf6af)
#define g_menuDriverOrderTable (g_menuPersistentSettings.unknown_4bf6b3)
#define g_menuSettingSlot21 (g_menuPersistentSettings.unknown_4bf6d3)
#define g_menuSettingSlot22 (g_menuPersistentSettings.unknown_4bf6d7)
#define g_menuSettingSlot23 (g_menuPersistentSettings.unknown_4bf6db)
#define g_menuSettingSlot24 (g_menuPersistentSettings.unknown_4bf6df)
#define g_menuSettingSlot25 (g_menuPersistentSettings.unknown_4bf6e3)
#define g_menuSettingSlot26 (g_menuPersistentSettings.unknown_4bf6e7)
#define g_menuDefaultKeyBindings (g_menuPersistentSettings.unknown_4bf6ff)
#define g_menuSettingSlot27 (g_menuPersistentSettings.unknown_4bf70f)
#define g_menuSettingSlot28 (g_menuPersistentSettings.unknown_4bf713)
#define g_menuSettingSlot29 (g_menuPersistentSettings.unknown_4bf717)
#define g_menuSettingSlot30 (g_menuPersistentSettings.unknown_4bf71b)
#define g_menuSettingSlot31 (g_menuPersistentSettings.unknown_4bf72a)
#define g_menuSettingChoice (g_menuPersistentSettings.menu_setting_choice)
#define g_menuSettingSlot32 (g_menuPersistentSettings.unknown_4bfaff)
#define g_menuSettingSlot33 (g_menuPersistentSettings.unknown_4bfb03)
#define g_menuSettingPlayerCount (g_menuPersistentSettings.menu_setting_player_count)
#define g_menuSettingPlayerMode (g_menuPersistentSettings.menu_setting_player_mode)
#define g_menuSettingSlot34 (g_menuPersistentSettings.unknown_4bfb0f)
#define g_menuSettingDifficulty (g_menuPersistentSettings.menu_setting_difficulty)

#endif
