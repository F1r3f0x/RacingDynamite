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
    int32_t format_version; /* +0x000, VA004BF580 */
    int32_t game_splitscreen; /* +0x004, VA004BF584 */
    int32_t game_difficulty; /* +0x008, VA004BF588 */
    int32_t difficulty_tier; /* +0x00C, VA004BF58C */
    int32_t ghost_car_enabled; /* +0x010, VA004BF590 */
    int32_t obstacles_enabled; /* +0x014, VA004BF594 */
    int32_t unknown_4bf598; /* +0x018, VA004BF598 */
    int32_t player_car_ids[8]; /* +0x01C, VA004BF59C */
    int32_t unknown_4bf5bc; /* +0x03C; explicitly cleared at VA0040C870 */
    int32_t player_selected_car[2]; /* +0x040, VA004BF5C0 */
    int32_t player1_gearbox; /* +0x048, VA004BF5C8 */
    int32_t player2_active; /* +0x04C, VA004BF5CC */
    int32_t player_active[6]; /* +0x050, VA004BF5D0 */
    int32_t player2_option; /* +0x068, VA004BF5E8 */
    char player1_custom_name[15]; /* +0x06C, VA004BF5EC */
    char driver_names[7][15]; /* +0x07B, VA004BF5FB */
    char player2_custom_name[15]; /* +0x0E4, VA004BF664 */
    int32_t track_index; /* +0x0F3, VA004BF673 */
    int32_t cd_track_mode; /* +0x0F7, VA004BF677 */
    int32_t cd_music_enabled; /* +0x0FB, VA004BF67B */
    int32_t sfx_volume; /* +0x0FF, VA004BF67F */
    int32_t menu_lap_count; /* +0x103, VA004BF683 */
    int32_t screen_size; /* +0x107, VA004BF687 */
    int32_t resolution_mode; /* +0x10B, VA004BF68B */
    int32_t perspective_detail; /* +0x10F, VA004BF68F */
    int32_t skid_marks_enabled; /* +0x113, VA004BF693 */
    int32_t tire_smoke_enabled; /* +0x117, VA004BF697 */
    int32_t unknown_4bf69b; /* +0x11B, VA004BF69B */
    int32_t unknown_4bf69f; /* +0x11F, VA004BF69F */
    int32_t player1_control_device; /* +0x123, VA004BF6A3 */
    int32_t player2_control_device; /* +0x127, VA004BF6A7 */
    int32_t player1_auto_accelerate; /* +0x12B, VA004BF6AB */
    int32_t player2_auto_accelerate; /* +0x12F, VA004BF6AF */
    int32_t driver_order[8]; /* +0x133, VA004BF6B3 */
    int32_t num_racers; /* +0x153, VA004BF6D3 */
    int32_t unknown_4bf6d7; /* +0x157, VA004BF6D7 */
    int32_t mipmapping_enabled; /* +0x15B, VA004BF6DB */
    int32_t player1_driver_type; /* +0x15F, VA004BF6DF */
    int32_t player2_driver_type; /* +0x163, VA004BF6E3 */
    int32_t opponent_driver_types[6]; /* +0x167, VA004BF6E7 */
    uint8_t key_bindings[16]; /* +0x17F, VA004BF6FF */
    int32_t unknown_4bf70f; /* +0x18F, VA004BF70F */
    int32_t unknown_4bf713; /* +0x193, VA004BF713 */
    int32_t multiplayer_mode; /* +0x197, VA004BF717 */
    char unknown_4bf71b[15]; /* +0x19B, VA004BF71B */
    char unknown_4bf72a[15]; /* +0x1AA, VA004BF72A */
    uint8_t unclassified_1b9[6];
    MenuTrackRecord track_records[7][2]; /* +0x1BF, VA004BF73F */
    int32_t menu_setting_choice[25]; /* +0x507, VA004BFA87 */
    uint8_t unclassified_56b[20];
    int32_t best_times_track; /* +0x57F, VA004BFAFF */
    int32_t best_times_mode; /* +0x583, VA004BFB03 */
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
typedef char Menu_SettingsOffset_format_version[(offsetof(MenuPersistentSettings, format_version) == 0x0) ? 1 : -1];
typedef char Menu_SettingsOffset_game_splitscreen[(offsetof(MenuPersistentSettings, game_splitscreen) == 0x4) ? 1 : -1];
typedef char Menu_SettingsOffset_game_difficulty[(offsetof(MenuPersistentSettings, game_difficulty) == 0x8) ? 1 : -1];
typedef char Menu_SettingsOffset_difficulty_tier[(offsetof(MenuPersistentSettings, difficulty_tier) == 0xc) ? 1 : -1];
typedef char Menu_SettingsOffset_ghost_car_enabled[(offsetof(MenuPersistentSettings, ghost_car_enabled) == 0x10) ? 1 : -1];
typedef char Menu_SettingsOffset_obstacles_enabled[(offsetof(MenuPersistentSettings, obstacles_enabled) == 0x14) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf598[(offsetof(MenuPersistentSettings, unknown_4bf598) == 0x18) ? 1 : -1];
typedef char Menu_SettingsOffset_player_car_ids[(offsetof(MenuPersistentSettings, player_car_ids) == 0x1c) ? 1 : -1];
typedef char Menu_SettingsOffset_player_selected_car[(offsetof(MenuPersistentSettings, player_selected_car) == 0x40) ? 1 : -1];
typedef char Menu_SettingsOffset_player1_gearbox[(offsetof(MenuPersistentSettings, player1_gearbox) == 0x48) ? 1 : -1];
typedef char Menu_SettingsOffset_player2_active[(offsetof(MenuPersistentSettings, player2_active) == 0x4c) ? 1 : -1];
typedef char Menu_SettingsOffset_player_active[(offsetof(MenuPersistentSettings, player_active) == 0x50) ? 1 : -1];
typedef char Menu_SettingsOffset_player2_option[(offsetof(MenuPersistentSettings, player2_option) == 0x68) ? 1 : -1];
typedef char Menu_SettingsOffset_player1_custom_name[(offsetof(MenuPersistentSettings, player1_custom_name) == 0x6c) ? 1 : -1];
typedef char Menu_SettingsOffset_driver_names[(offsetof(MenuPersistentSettings, driver_names) == 0x7b) ? 1 : -1];
typedef char Menu_SettingsOffset_player2_custom_name[(offsetof(MenuPersistentSettings, player2_custom_name) == 0xe4) ? 1 : -1];
typedef char Menu_SettingsOffset_track_index[(offsetof(MenuPersistentSettings, track_index) == 0xf3) ? 1 : -1];
typedef char Menu_SettingsOffset_cd_track_mode[(offsetof(MenuPersistentSettings, cd_track_mode) == 0xf7) ? 1 : -1];
typedef char Menu_SettingsOffset_cd_music_enabled[(offsetof(MenuPersistentSettings, cd_music_enabled) == 0xfb) ? 1 : -1];
typedef char Menu_SettingsOffset_sfx_volume[(offsetof(MenuPersistentSettings, sfx_volume) == 0xff) ? 1 : -1];
typedef char Menu_SettingsOffset_menu_lap_count[(offsetof(MenuPersistentSettings, menu_lap_count) == 0x103) ? 1 : -1];
typedef char Menu_SettingsOffset_screen_size[(offsetof(MenuPersistentSettings, screen_size) == 0x107) ? 1 : -1];
typedef char Menu_SettingsOffset_resolution_mode[(offsetof(MenuPersistentSettings, resolution_mode) == 0x10b) ? 1 : -1];
typedef char Menu_SettingsOffset_perspective_detail[(offsetof(MenuPersistentSettings, perspective_detail) == 0x10f) ? 1 : -1];
typedef char Menu_SettingsOffset_skid_marks_enabled[(offsetof(MenuPersistentSettings, skid_marks_enabled) == 0x113) ? 1 : -1];
typedef char Menu_SettingsOffset_tire_smoke_enabled[(offsetof(MenuPersistentSettings, tire_smoke_enabled) == 0x117) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf69b[(offsetof(MenuPersistentSettings, unknown_4bf69b) == 0x11b) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf69f[(offsetof(MenuPersistentSettings, unknown_4bf69f) == 0x11f) ? 1 : -1];
typedef char Menu_SettingsOffset_player1_control_device[(offsetof(MenuPersistentSettings, player1_control_device) == 0x123) ? 1 : -1];
typedef char Menu_SettingsOffset_player2_control_device[(offsetof(MenuPersistentSettings, player2_control_device) == 0x127) ? 1 : -1];
typedef char Menu_SettingsOffset_player1_auto_accelerate[(offsetof(MenuPersistentSettings, player1_auto_accelerate) == 0x12b) ? 1 : -1];
typedef char Menu_SettingsOffset_player2_auto_accelerate[(offsetof(MenuPersistentSettings, player2_auto_accelerate) == 0x12f) ? 1 : -1];
typedef char Menu_SettingsOffset_driver_order[(offsetof(MenuPersistentSettings, driver_order) == 0x133) ? 1 : -1];
typedef char Menu_SettingsOffset_num_racers[(offsetof(MenuPersistentSettings, num_racers) == 0x153) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf6d7[(offsetof(MenuPersistentSettings, unknown_4bf6d7) == 0x157) ? 1 : -1];
typedef char Menu_SettingsOffset_mipmapping_enabled[(offsetof(MenuPersistentSettings, mipmapping_enabled) == 0x15b) ? 1 : -1];
typedef char Menu_SettingsOffset_player1_driver_type[(offsetof(MenuPersistentSettings, player1_driver_type) == 0x15f) ? 1 : -1];
typedef char Menu_SettingsOffset_player2_driver_type[(offsetof(MenuPersistentSettings, player2_driver_type) == 0x163) ? 1 : -1];
typedef char Menu_SettingsOffset_opponent_driver_types[(offsetof(MenuPersistentSettings, opponent_driver_types) == 0x167) ? 1 : -1];
typedef char Menu_SettingsOffset_key_bindings[(offsetof(MenuPersistentSettings, key_bindings) == 0x17f) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf70f[(offsetof(MenuPersistentSettings, unknown_4bf70f) == 0x18f) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf713[(offsetof(MenuPersistentSettings, unknown_4bf713) == 0x193) ? 1 : -1];
typedef char Menu_SettingsOffset_multiplayer_mode[(offsetof(MenuPersistentSettings, multiplayer_mode) == 0x197) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf71b[(offsetof(MenuPersistentSettings, unknown_4bf71b) == 0x19b) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bf72a[(offsetof(MenuPersistentSettings, unknown_4bf72a) == 0x1aa) ? 1 : -1];
typedef char Menu_SettingsOffset_menu_setting_choice[(offsetof(MenuPersistentSettings, menu_setting_choice) == 0x507) ? 1 : -1];
typedef char Menu_SettingsOffset_best_times_track[(offsetof(MenuPersistentSettings, best_times_track) == 0x57f) ? 1 : -1];
typedef char Menu_SettingsOffset_best_times_mode[(offsetof(MenuPersistentSettings, best_times_mode) == 0x583) ? 1 : -1];
typedef char Menu_SettingsOffset_menu_setting_player_count[(offsetof(MenuPersistentSettings, menu_setting_player_count) == 0x587) ? 1 : -1];
typedef char Menu_SettingsOffset_menu_setting_player_mode[(offsetof(MenuPersistentSettings, menu_setting_player_mode) == 0x58b) ? 1 : -1];
typedef char Menu_SettingsOffset_unknown_4bfb0f[(offsetof(MenuPersistentSettings, unknown_4bfb0f) == 0x58f) ? 1 : -1];
typedef char Menu_SettingsOffset_menu_setting_difficulty[(offsetof(MenuPersistentSettings, menu_setting_difficulty) == 0x593) ? 1 : -1];

/* Existing verified field identities address members of the same object. */
#define g_menuSettingsFormatVersion (g_menuPersistentSettings.format_version)
#define g_gameSplitscreen (g_menuPersistentSettings.game_splitscreen)
#define g_gameDifficulty (g_menuPersistentSettings.game_difficulty)
#define g_menuDifficultyTier (g_menuPersistentSettings.difficulty_tier)
#define g_menuGhostCarEnabled (g_menuPersistentSettings.ghost_car_enabled)
#define g_menuObstaclesEnabled (g_menuPersistentSettings.obstacles_enabled)
#define g_menuSettingSlot05 (g_menuPersistentSettings.unknown_4bf598)
#define g_playerCarIds (g_menuPersistentSettings.player_car_ids)
#define g_playerSelectedCar (g_menuPersistentSettings.player_selected_car)
#define g_player1Gearbox (g_menuPersistentSettings.player1_gearbox)
#define g_player2Active (g_menuPersistentSettings.player2_active)
#define g_playerActive (g_menuPersistentSettings.player_active)
#define g_player2Option (g_menuPersistentSettings.player2_option)
#define g_player1CustomName (g_menuPersistentSettings.player1_custom_name)
#define g_driverNames (g_menuPersistentSettings.driver_names)
#define g_player2CustomName (g_menuPersistentSettings.player2_custom_name)
#define g_menuTrackIndex (g_menuPersistentSettings.track_index)
#define g_menuCdTrackMode (g_menuPersistentSettings.cd_track_mode)
#define g_menuCdMusicEnabled (g_menuPersistentSettings.cd_music_enabled)
#define g_menuSfxVolume (g_menuPersistentSettings.sfx_volume)
#define g_menuLapCount (g_menuPersistentSettings.menu_lap_count)
#define g_menuInverseLapCount (g_menuPersistentSettings.screen_size)
#define g_menuSavedResolutionMode (g_menuPersistentSettings.resolution_mode)
#define g_menuPerspectiveDetail (g_menuPersistentSettings.perspective_detail)
#define g_menuSkidMarksEnabled (g_menuPersistentSettings.skid_marks_enabled)
#define g_menuTireSmokeEnabled (g_menuPersistentSettings.tire_smoke_enabled)
#define g_menuSettingSlot15 (g_menuPersistentSettings.unknown_4bf69b)
#define g_menuSettingSlot16 (g_menuPersistentSettings.unknown_4bf69f)
#define g_player1ControlDevice (g_menuPersistentSettings.player1_control_device)
#define g_player2ControlDevice (g_menuPersistentSettings.player2_control_device)
#define g_player1AutoAccelerate (g_menuPersistentSettings.player1_auto_accelerate)
#define g_player2AutoAccelerate (g_menuPersistentSettings.player2_auto_accelerate)
#define g_menuDriverOrderTable (g_menuPersistentSettings.driver_order)
#define g_menuNumRacers (g_menuPersistentSettings.num_racers)
#define g_menuSettingSlot22 (g_menuPersistentSettings.unknown_4bf6d7)
#define g_menuMipmappingEnabled (g_menuPersistentSettings.mipmapping_enabled)
#define g_player1DriverType (g_menuPersistentSettings.player1_driver_type)
#define g_player2DriverType (g_menuPersistentSettings.player2_driver_type)
#define g_opponentDriverTypes (g_menuPersistentSettings.opponent_driver_types)
#define g_menuDefaultKeyBindings (g_menuPersistentSettings.key_bindings)
#define g_menuSettingSlot27 (g_menuPersistentSettings.unknown_4bf70f)
#define g_menuSettingSlot28 (g_menuPersistentSettings.unknown_4bf713)
#define g_menuSavedMultiplayerMode (g_menuPersistentSettings.multiplayer_mode)
#define g_menuSettingSlot30 (g_menuPersistentSettings.unknown_4bf71b)
#define g_menuSettingSlot31 (g_menuPersistentSettings.unknown_4bf72a)
#define g_menuSettingChoice (g_menuPersistentSettings.menu_setting_choice)
#define g_menuBestTimesTrack (g_menuPersistentSettings.best_times_track)
#define g_menuBestTimesMode (g_menuPersistentSettings.best_times_mode)
#define g_menuSettingPlayerCount (g_menuPersistentSettings.menu_setting_player_count)
#define g_menuSettingPlayerMode (g_menuPersistentSettings.menu_setting_player_mode)
#define g_menuSettingSlot34 (g_menuPersistentSettings.unknown_4bfb0f)
#define g_menuSettingDifficulty (g_menuPersistentSettings.menu_setting_difficulty)

#endif
