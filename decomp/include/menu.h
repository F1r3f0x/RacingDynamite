#ifndef IGNITION_MENU_H
#define IGNITION_MENU_H

#include <stdint.h>
#include "menu_runtime.h"
#include "menu_settings.h"
#include "raster_context.h"
#include "joystick.h"
#include "crt_random.h"
#include "color.h"
#include "network.h"
#include "crt_heap.h"

extern int32_t g_TrackSplineCount; /* VA 0x005287F8; initialized track spline section count */
#include <stdio.h>
#include <string.h>
#include "platform.h"
#include "audio.h"
#include "geputget.h"
#include "surface.h"
#include "lisa3d.h"
#include "file.h"
#include "input.h"
#include "mem.h"

typedef struct MenuBackgroundNode {
    int32_t x;          /* offset 0x00 */
    int32_t x_end;      /* offset 0x04: x + width */
    int32_t y;          /* offset 0x08 */
    int32_t field_c;    /* offset 0x0C */
    int32_t flags;      /* offset 0x10 */
    struct MenuBackgroundNode *next; /* offset 0x14 */
} MenuBackgroundNode;

typedef struct MenuItemGroup {
    int32_t count;          /* offset 0x00: number of sub-items */
    int32_t current_index;  /* offset 0x04 */
    int32_t prev_index;     /* offset 0x08 */
    void *coords;           /* offset 0x0C */
    void *layers;           /* offset 0x10 */
    void **items;           /* offset 0x14 */
} MenuItemGroup;

struct MenuBackgroundStorage {
    MenuBackgroundNode * volatile head;
    char filename[12];
};
extern MenuBackgroundNode ** volatile g_menuBackgroundNodeTail; /* VA 0x004BCD4C */
extern void * volatile g_menuBackgroundBuffer; /* VA 0x004BCD50 */
extern uint8_t g_menuCharRemapTable[256]; /* VA 0x004BCC48 */
extern volatile int32_t g_menuSpanRemapMode; /* VA 0x004BCD58 */
extern volatile int32_t g_menuGlyphRemapUpper; /* VA 0x004BCD54 */
extern volatile int32_t g_menuGlyphRemapLower; /* VA 0x004BCD48 */

extern uint8_t * volatile g_menuDrawSurface; /* VA 0x004BCC44 */
extern volatile int32_t g_menuDrawPitch; /* VA 0x004BCC40 */

extern MenuItemGroup ** volatile g_menuGroups; /* VA 0x0047C044 */
extern volatile int32_t g_menuGroupCount; /* VA 0x0047C048 */

typedef struct MenuModelEntry {
    int32_t field_0;
    const int32_t *msh_data; /* offset 0x04 */
    int32_t filter_tag;      /* offset 0x08 */
} MenuModelEntry;

typedef char MenuModelEntryLayout[(offsetof(MenuModelEntry, msh_data) == offsetof(LisaSpatialObject, mesh) &&
    offsetof(MenuModelEntry, filter_tag) == offsetof(LisaSpatialObject, auxiliary)) ? 1 : -1];

void Menu_InitBackground(void);
void Menu_ClearBackgroundNodes(void);
void Menu_FreeBackgroundNodes(MenuBackgroundNode *node);
void Menu_AddBackgroundNode(int32_t x, int32_t y, int32_t width, int32_t field_c, int32_t flags);
void Menu_FreeBackground(void);
void Menu_DrawBackground(uint8_t *dest, int32_t pitch);
void Menu_DrawBackgroundNode(MenuBackgroundNode *node);
void Menu_FillSpan(uint8_t *dst, int32_t count, uint8_t color);
void Menu_DrawGlyph(const uint8_t *src, int32_t width, int32_t height, uint8_t *dst, int32_t dst_pitch);
void Menu_ClearItemGroups(void);
void Menu_ClearItemGroupsAlt(void);
void Menu_AddItemGroup(const int32_t *msh_data, int32_t filter_tag);

int32_t Menu_CountGroupItems(const int32_t *msh_data);
int32_t Menu_TestPointInBounds(int32_t layer, volatile int32_t x, volatile int32_t y, int32_t target_layer, int32_t x_min, int32_t y_min, int32_t x_max, int32_t y_max);
int32_t Menu_TestTriangleInBounds(const int32_t *poly, int32_t target_layer, int32_t x_min, int32_t y_min, volatile int32_t x_max, volatile int32_t y_max);
int32_t Menu_CountMatchingTriangles(int32_t count, const int32_t *msh_data, int32_t target_layer, volatile int32_t x_min, volatile int32_t y_min, volatile int32_t x_max, volatile int32_t y_max);
const int32_t **Menu_CollectMatchingTriangles(const int32_t **out_ptrs, const int32_t *msh_data, int32_t target_layer, volatile int32_t x_min, volatile int32_t y_min, volatile int32_t x_max, volatile int32_t y_max);
void Menu_UpdateItemGroups(void);
extern volatile double g_menuLastTime; /* VA 0x004BF568 */

void Menu_Noop(int32_t arg);
void Menu_TickStub(void);
double Menu_GetDeltaTime(void);

extern SoundInitConfig g_menuSoundConfig;             /* VA 0x004BE808 */
extern volatile int32_t g_menuAudioInitialized;       /* VA 0x004BE5F0 */
extern volatile int32_t g_menuAudioEnabled;           /* VA 0x004BE874 */
extern volatile int32_t g_menuMasterVolume;           /* VA 0x004BE590 */

void Menu_InitAudio(void);
int32_t Menu_UpdateAudio(void);

extern volatile double g_menuDeltaTime;        /* VA 0x004BEB40 */
extern double g_menuNotificationTimeouts[10]; /* VA 0x0047E8D8 */
extern char g_menuNotificationTexts[10][256]; /* VA 0x004BEB50 */

void Menu_AddNotification(const char *text, double timeout);
void Menu_DrawNotifications(void);

typedef struct ScreenResolution {
    int32_t width;
    int32_t height;
} ScreenResolution;

extern int32_t g_menuResolutionMode;             /* VA 0x004BE730 */
extern uint8_t *g_menuFrameBuffer;                /* VA 0x004BE840 */
/* Original resolution overreads reach the filename table and load flag. */
typedef struct MenuStartupResourceFields {
    ScreenResolution resolutions[3];
    volatile int32_t flag_47dc48;
    volatile int32_t no_soundcard_acknowledged;
    const char * volatile intro_filenames[6];
    volatile int32_t load_settings;
    uint32_t unclassified_47dc6c;
} MenuStartupResourceFields;
typedef union MenuStartupTables {
    MenuStartupResourceFields resources;
    ScreenResolution resolution_slots[8];
} MenuStartupTables;
extern MenuStartupTables g_menuStartupTables; /* VA 0x0047DC30 */
#define g_screenResolutions (g_menuStartupTables.resolution_slots)
#define g_menuNoSoundcardAcknowledged (g_menuStartupTables.resources.no_soundcard_acknowledged)
#define g_menuIntroFilenames (g_menuStartupTables.resources.intro_filenames)
#define g_menuLoadSettingsFlag (g_menuStartupTables.resources.load_settings)
typedef char MenuStartupTransitionFlagOffset[(offsetof(MenuStartupResourceFields, flag_47dc48) == 24) ? 1 : -1];
typedef char MenuStartupFlagOffset[(offsetof(MenuStartupResourceFields, no_soundcard_acknowledged) == 28) ? 1 : -1];
typedef char MenuStartupSize[(sizeof(MenuStartupTables) == 64) ? 1 : -1];
typedef char MenuStartupFilesOffset[(offsetof(MenuStartupResourceFields, intro_filenames) == 32) ? 1 : -1];
typedef char MenuStartupLoadOffset[(offsetof(MenuStartupResourceFields, load_settings) == 56) ? 1 : -1];

void Menu_FlipScreen(void);
void Menu_DrawTransitionWave(double progress);

extern void * volatile g_menuModelObjects; /* VA 0x004BE570 */

void Menu_InitModelDataThunk(void);
void Menu_InitModelData(void);
int32_t Menu_InitRasterizer(int32_t width, int32_t height, int32_t mode);

typedef SoundRequest MenuSoundRequest;

extern MenuSoundRequest g_menuSoundRequest; /* VA 0x004BE638 */

int32_t Menu_PlaySound(int32_t sample_id, int32_t priority, int32_t volume_or_pan, int32_t frequency);
int32_t Audio_PlaySoundRequest(const MenuSoundRequest *request);

extern int32_t g_menuSkipInitPresentation;       /* VA 0x004BE65C */
extern LisaCamera * volatile g_menuCameraObject; /* VA 0x004BE818 */
extern uint8_t *g_menuPaletteData;               /* VA 0x004BEB38 */

void Menu_InitDisplayMode(void);

extern double g_menuTransitionTimerA;            /* VA 0x004BE8C0 */

/* Resource actions consume the low event byte in the existing DWORD slot. */
void Menu_SetViewDistanceA(void *item, uint8_t event);
void Menu_SetViewDistanceB(void *item, uint8_t event);
void Menu_ToggleScreenModeCallback(void *item, uint8_t event);
void Menu_ResetGhostsCallback(void *item, uint8_t event);

extern int32_t g_multiplayerMode;                      /* VA 0x0050F9E4 */
typedef struct MenuCarNetworkFields {
    int32_t indices[12];
    uint32_t network_state[4];
} MenuCarNetworkFields;
typedef union MenuCarNetworkState {
    MenuCarNetworkFields fields;
    volatile int32_t car_indices[16];
} MenuCarNetworkState;
extern MenuCarNetworkState g_menuCarNetworkState; /* VA 0x004BE6E0 */
#define g_carIndexMap (g_menuCarNetworkState.car_indices)
#define g_menuLobbyState (g_menuCarNetworkState.fields.network_state)
typedef char MenuCarNetworkSize[(sizeof(MenuCarNetworkState) == 64) ? 1 : -1];
typedef char MenuNetworkOffset[(offsetof(MenuCarNetworkFields, network_state) == 48) ? 1 : -1];
#define g_menuLobbyStage (*(volatile int32_t *)&g_menuLobbyState[2])
#define g_menuLobbyActivePeerCount (*(volatile int32_t *)&g_menuLobbyState[3])

int32_t Network_CloseSession(void);
int32_t Network_ResetSetupDialogState(void);
void Menu_ResetCarPreviewState(void *arg);

extern volatile uint32_t g_menuCarModelActiveSlots[23];    /* VA 0x0063A470 */
extern volatile int32_t g_menuNetworkLobbyTickCounter;               /* VA 0x0063A458 */
extern volatile int32_t g_menuNetworkReadyRetryTicks;               /* VA 0x0063A464 */
extern volatile int32_t g_menuNetworkHostPeerSlot;               /* VA 0x0063A3DC */
extern volatile int32_t g_menuSelectedCarPreviewIndex;     /* VA 0x0063A45C */


void Menu_InitDefaultSettings(void);
void Menu_RestoreSettingsCallback(void *item, uint8_t event);

extern volatile int32_t g_menuSubState;                      /* VA 0x004BE600 */
extern uint8_t * volatile g_menuPalette;                     /* VA 0x004BE614 */
extern uint8_t * volatile g_menuActivePalette;               /* VA 0x004BE5B0 */
extern volatile int32_t g_menuLanguageIndex;                 /* VA 0x004BE60C */
extern uint8_t * volatile g_menuTabRawBuffer;                /* VA 0x004BE870 */
extern uint8_t * volatile g_menuTabBuffer;                   /* VA 0x004BE86C */
extern uint8_t * volatile g_menuShadeTablePtr;               /* VA 0x004BE610 */
#define g_menuActiveDrawBuffer (g_menuRasterContext.framebuffer)

int32_t Menu_InitMenuData(void);
int32_t Menu_InitAssets(void);
void *Menu_InitConfiguration(void);
void Menu_DrawTrackRecords(void);
void Menu_DrawPageFrame(void); /* VA 0x00409FB0 */
void Menu_DrawPageBackground(void);
int32_t Menu_NetworkLobbyTick(volatile uint32_t *state, volatile MenuPersistentSettings *settings);
struct MenuSettingsText;

extern volatile int32_t g_menuExitRequested;                 /* VA 0x004BE828 */
extern volatile int32_t g_menuPresentedFrameCount;                 /* VA 0x004BE72C */
typedef union MenuStoredDouble {
    double value;
    struct { uint32_t low, high; } words;
} MenuStoredDouble;
typedef char Menu_StoredDoubleSize[(sizeof(MenuStoredDouble) == 8) ? 1 : -1];
/* Four verified double cells used by MenuTick and initialized by Menu_InitAssets. */
extern volatile MenuStoredDouble g_menuTimer560; /* VA 0x004BE560 */
extern volatile MenuStoredDouble g_menuTimer598; /* VA 0x004BE598 */
extern volatile MenuStoredDouble g_menuTimer5a8; /* VA 0x004BE5A8 */
extern volatile MenuStoredDouble g_menuTimer850; /* VA 0x004BE850 */
#define g_menuCdpFrameTimerLow (g_menuTimer560.words.low)
#define g_menuCdpFrameTimerHigh (g_menuTimer560.words.high)
#define g_menuCreditsTimerLow (g_menuTimer598.words.low)
#define g_menuCreditsTimerHigh (g_menuTimer598.words.high)
#define g_menuWaveTimerLow (g_menuTimer5a8.words.low)
#define g_menuWaveTimerHigh (g_menuTimer5a8.words.high)
#define g_menuIntroTimerLow (g_menuTimer850.words.low)
#define g_menuIntroTimerHigh (g_menuTimer850.words.high)
extern volatile MenuStoredDouble g_menuStepDeltaTime; /* VA 0x004BE578 */
#define g_menuStepDeltaTimeLow (g_menuStepDeltaTime.words.low)
#define g_menuStepDeltaTimeHigh (g_menuStepDeltaTime.words.high)
extern void * volatile g_menuAudioVoiceHandle;                   /* VA 0x004BE584 */
extern volatile int32_t g_menuTickStepIndex;                 /* VA 0x004BE878 */
#define g_menuIntroCompletionPending (g_menuStartupTables.resources.flag_47dc48)
extern volatile int32_t g_menuNetworkSessionPlayerCount;                 /* VA 0x0063A3D8 */
extern volatile uint32_t g_menuNetworkPacketBuffer[256];     /* VA 0x004C0B50 */
extern volatile int32_t g_menuPendingMultiplayerSelection;                 /* VA 0x004BE634 */
extern volatile int32_t g_menuTickResult;                 /* VA 0x004BE5A0 */
extern uint8_t * volatile g_menuPaletteBufferPrimary;               /* VA 0x004BE580 */
extern uint8_t * volatile g_menuPaletteBufferSecondary;               /* VA 0x004BE720 */
extern uint8_t * volatile g_menuBackdropPixelBuffer;               /* VA 0x004BE81C */
extern uint8_t * volatile g_menuPageBackgroundBuffer;               /* VA 0x004BE8B8 */
extern uint8_t * volatile g_menuCarsPic;                     /* VA 0x004BE84C */
extern uint8_t * volatile g_menuTrackSprPic;                 /* VA 0x004BE820 */
extern uint8_t * volatile g_menuLogoPic;                     /* VA 0x004BEB48 */
extern uint8_t * volatile g_menuCarSelPic;                   /* VA 0x004BF560 */
extern uint8_t * volatile g_menuFlagsPic;                    /* VA 0x004BE8A8 */
extern volatile int32_t g_menuCdpClipIndex;                 /* VA 0x004BE56C */
extern volatile int32_t g_menuCdPollTimer;                 /* VA 0x004BE608 */
extern volatile int32_t g_menuAppliedCdTrackMode;                 /* VA 0x004BE62C */
extern volatile int32_t g_menuAppliedCdMusicLevel;                 /* VA 0x004BE8BC */
extern volatile int32_t g_menuIntroVoiceHandleA;                 /* VA 0x004BE8B0 */
extern volatile int32_t g_menuIntroVoiceHandleB;                 /* VA 0x004BE8B4 */
extern volatile int32_t g_menuKeyConflictTimer;                 /* VA 0x004BF564 */
extern volatile int32_t g_menuCarBannerSpriteHandle;                 /* VA 0x004BE848 */
extern volatile int32_t g_menuCarBannerDirty;                 /* VA 0x004BF554 */
extern volatile int32_t g_menuTrackPreviewSpriteHandle;                 /* VA 0x004BF55C */
extern volatile int32_t g_menuTrackPreviewDirty;                 /* VA 0x004BE728 */
extern volatile int32_t g_menuTrackPreviewAnimTimer;                 /* VA 0x004BE724 */
extern volatile SpriteDesc g_menuSpriteDesc;                 /* VA 0x004BE738 */
extern volatile int32_t g_menuPendingSceneInit;                 /* VA 0x004BF550 */
extern volatile int32_t g_menuSpriteHandleLogo;              /* VA 0x004BF558 */
extern volatile int32_t g_menuSpriteHandleSecondary;            /* VA 0x004BE824 */
extern volatile int32_t g_menuSpriteHandleTertiary;            /* VA 0x004BE844 */
extern volatile int32_t g_menuSpriteArray[12];         /* VA 0x004BE7D0 */
extern volatile int32_t g_menuSpriteHandlePrimary;            /* VA 0x004BE800 */
extern volatile int32_t g_menuLanguageFlagsDirty;                 /* VA 0x004BE6D8 */
extern volatile int32_t g_menuCarSelectAnimTimer;                 /* VA 0x004BE87C */
extern volatile int32_t g_menuCarSlideDirection;                 /* VA 0x004BE5FC */
extern volatile int32_t g_menuPageRedrawRequired;                 /* VA 0x004BE58C */
/* Previous axis state indexed by joystick. The scalar labels name player two. */
extern volatile int32_t g_menuJoystickPrevAxisX[2];                 /* VA 0x004BE5E0 */
extern volatile int32_t g_menuJoystick2PrevAxisX;                 /* VA 0x004BE5E4 */
extern volatile int32_t g_menuJoystickPrevAxisY[2];                 /* VA 0x004BE5E8 */
extern volatile int32_t g_menuJoystick2PrevAxisY;                 /* VA 0x004BE5EC */
extern volatile int32_t g_menuSinglePlayerPageTimer;                 /* VA 0x004BE594 */
extern volatile int32_t g_menuTwoPlayerPageTimer;                 /* VA 0x004BE588 */
/* Previous button state, with the same two-player layout. */
extern volatile int32_t g_menuJoystickPrevButtonA[2];                 /* VA 0x004BE830 */
extern volatile int32_t g_menuJoystick2PrevButtonA;                 /* VA 0x004BE834 */
extern volatile int32_t g_menuJoystickPrevButtonB[2];                 /* VA 0x004BE838 */
extern volatile int32_t g_menuJoystick2PrevButtonB;                 /* VA 0x004BE83C */

typedef struct MenuItem {
    uint8_t unk00[0x10];
    int32_t *sub_data;      /* offset 0x10 */
    int32_t selected_index; /* offset 0x14 */
} MenuItem;

extern MenuItem * volatile g_menuItemPointers[25];        /* VA 0x004BE768 */
extern const char *g_defaultDriverNames[11];        /* VA 0x0047E560 */

void Menu_ApplySettings(void);

extern uint8_t * volatile g_menuScriptModelsBuffer;                 /* VA 0x004BE5F8 */
extern uint8_t * volatile g_menuLoadedFileBuffer;                 /* VA 0x004BE630 */
extern uint8_t * volatile g_menuTexturePagesRawBuffer;                 /* VA 0x004BE898 */
extern uint8_t * volatile g_menuSceneScratchBuffer;                 /* VA 0x004BE804 */
extern volatile MenuStoredDouble g_menuPreviewPhase; /* VA 0x004BF570; units unclassified */
extern volatile int32_t g_menuScriptModelByteSize; /* VA 0x004BE734 */
extern volatile int32_t g_menuCarPlacementByteSize; /* VA 0x004BE758 */
extern volatile int32_t g_menuCarMeshByteSize; /* VA 0x004BF578 */
extern volatile int32_t g_menuCarTextureByteSize; /* VA 0x004BE814 */
void Menu_InitSceneResources(void);
extern uint8_t * volatile g_menuCarPlacementsBuffer;                 /* VA 0x004BE604 */
extern uint8_t * volatile g_menuCarMeshBuffer;                 /* VA 0x004BE5F4 */
extern uint8_t * volatile g_menuCarTextureRawBuffer;                 /* VA 0x004BE658 */

extern volatile int32_t g_menuMemoryPool;                      /* VA 0x0063A300 */
extern volatile uint32_t g_menuVehicleSpriteTable[50][2];       /* VA 0x004C4CB0 */

int32_t Menu_DestroyVehicleSprites(void);
void Menu_DestroyPool(void);
int32_t Menu_Shutdown(void);
int32_t Menu_Tick(void);
void Menu_DrawSprite(GfxSpriteHandle *handle, int32_t x, int32_t y);
void Menu_DrawSpriteAlt(GfxSpriteHandle *handle, int32_t x, int32_t y);
void Menu_DrawSpriteTransformed(GfxSpriteHandle *handle, int32_t x, int32_t y, float scale, float angle_radians);
int32_t Menu_FilterCarIndex(int32_t val);
void Menu_SyncMultiplayerTransition(uint32_t *state, volatile MenuPersistentSettings *settings);
int32_t Menu_PollAudio(void);
extern volatile int32_t g_menuModelBufferSizeA;                /* VA 0x004C4CA8 */
void Menu_UpdateModelBufferSizeA(const void *chunk);
extern volatile int32_t g_menuModelBufferSizeB;                /* VA 0x004C4C54 */
void Menu_UpdateModelBufferSizeB(const void *chunk);
uint8_t Menu_ConsumeControlFlag(int16_t offset);
int32_t Menu_SignDouble(double val);

extern volatile uint32_t g_menuVehiclePrevIndex;                 /* VA 0x004C4E40 */
extern volatile uint32_t g_menuVehiclePrevSelection;                 /* VA 0x004C4E44 */
extern volatile uint16_t g_menuVehiclePreviewMode;                 /* VA 0x004C4E58 */

void Menu_SaveVehiclePreviewState(void);

double Menu_GetVehiclePreviewDeltaTime(void);

#ifndef _INT64_T_DEFINED
#define _INT64_T_DEFINED
#ifdef _MSC_VER
typedef __int64 int64_t;
typedef unsigned __int64 uint64_t;
#else
__extension__ typedef signed long long int64_t;
__extension__ typedef unsigned long long uint64_t;
#endif
#endif

int32_t Menu_Div16(int32_t num, int32_t denom);

#pragma pack(push, 1)
typedef struct {
    uint8_t *file_data;         /* +0x00 */
    uint8_t *pixel_buffer;      /* +0x04 */
    int16_t frame_count;        /* +0x08 */
    int16_t loop_flag;          /* +0x0A */
    int16_t width;              /* +0x0C */
    int16_t height;             /* +0x0E */
    uint8_t *palette;           /* +0x10 */
    int16_t current_frame;      /* +0x14 */
    int32_t is_open;            /* +0x16 */
    uint8_t *frame_data_start;  /* +0x1A */
    uint8_t *cur_frame_ptr;     /* +0x1E */
} MenuCdpStream;
#pragma pack(pop)

extern volatile MenuCdpStream g_menuCdpStream;           /* VA 0x004BE5B8 */
extern uint8_t * volatile g_menuCdpFileBuffers[6];       /* VA 0x004BE880 */

int32_t Menu_CdpOpenFile(MenuCdpStream *cdp);

#pragma pack(push, 4)
typedef struct MenuScriptFrame {
    const uint8_t *commands;
    const int16_t *coordinates;
    uint32_t coordinate_pairs;
} MenuScriptFrame;
typedef struct MenuScriptPoint {
    uint32_t x8_8;
    uint32_t y8_8;
} MenuScriptPoint;
typedef struct MenuScriptTextureRecord {
    LisaRasterTexCoord uv[3];
    uint8_t *texture_page;
} MenuScriptTextureRecord;
typedef struct MenuScriptQuadPacket {
    LisaRasterQuadCommand command;
    LisaRasterQuadMatrix matrix;
} MenuScriptQuadPacket;
#pragma pack(pop)
typedef char Menu_ScriptFrame12[(sizeof(MenuScriptFrame) == 12) ? 1 : -1];
typedef char Menu_ScriptPoint8[(sizeof(MenuScriptPoint) == 8) ? 1 : -1];
typedef char Menu_ScriptTexture28[(sizeof(MenuScriptTextureRecord) == 28) ? 1 : -1];
typedef char Menu_ScriptQuad36[(sizeof(MenuScriptQuadPacket) == 36) ? 1 : -1];
typedef char Menu_ScriptMatrix20[(offsetof(MenuScriptQuadPacket, matrix) == 20) ? 1 : -1];

extern volatile void *g_menuModelChunkTable;                       /* VA 0x004C4C50 */
void Menu_ParseModelChunks(const void *chunk);

extern void * volatile g_menuModelChunkLi02Table;                  /* VA 0x004C4C64 */
extern void * volatile g_menuModelChunkLi03Table;                  /* VA 0x004C4C58 */
extern void * volatile g_menuModelBufferPrimary;                    /* VA 0x004C4C5C */
extern void * volatile g_menuModelBufferAuxiliary;                    /* VA 0x004C4CAC */
extern void * volatile g_menuModelBufferSecondary;                    /* VA 0x004C4C60 */
extern volatile uint32_t g_menuModelSprites[16];                   /* VA 0x004C4C68 */

int32_t Menu_ParseModelChunkSingleTable(const void *chunk, const uint32_t *lookup_table);

int32_t Menu_ParseModelChunkDualTable(const void *chunk, const uint32_t *table_a, const uint32_t *table_b);

int32_t Menu_LoadModelChunks(const void *chunk_stream, const uint32_t *lookup_table, const uint32_t *sprite_list);

/* The decoder and its sole wrapper now use a private C call.
 * The metadata producer still needs the code address for the table. */
extern volatile MenuCdpStream * volatile g_menuCdpDecodeStream; /* VA 0x00499F95 */
#if defined(MENU_CDP_ADDRESS_VIEW)
extern const uint8_t Cdp_DecompressRLE[];
#else
int32_t Cdp_DecompressRLE(MenuCdpStream *cdp);
#endif
int32_t Menu_CdpDecodeFrame(MenuCdpStream *cdp);


extern uint8_t * volatile g_menuTexturePages[32];                  /* VA 0x004BE660 */
extern char g_menuTextureFilePaths[8][50];                   /* VA 0x004921A8 */
int32_t Menu_LoadTexturePages(void);

extern uint8_t * volatile g_menuShadeLookupPages[3];               /* VA 0x004BE860 */
int32_t Menu_LoadShadeTables(void);

extern volatile int32_t g_menuVehiclePreviewFirstFrame;            /* VA 0x004C4E80 */
extern volatile int32_t g_viewDistance;                            /* VA 0x004C4E5C */
int32_t Menu_TransitionPage(int16_t direction);
int32_t Menu_DrawPageWidgets(void);
extern unsigned char g_menuKeyNameText[1732];
struct MenuKeyOptionLabels;
extern unsigned char * volatile g_menuKeyNames[256];
extern volatile uint32_t g_menuActiveKeys; /* VA 0x004C4E54 */
extern uint8_t g_menuDefaultKeys[256]; /* VA 0x004931C8 */
int32_t Menu_InitVehiclePreview(void);

extern char *g_menuCheatStrings[7];                   /* VA 0x0047DF88 */
extern volatile uint32_t g_gameStateArray[10];               /* VA 0x0054F920 */
extern volatile int32_t g_menuAvailableCarCount;                   /* VA 0x004BE858 */
char *Input_MatchCheatCode(char *code);                       /* VA 0x00456120 */
void Menu_UpdateCheatCodes(void);

extern volatile char g_menuFormattedTime[32];                      /* VA 0x004BFB30 */
char *Menu_FormatLapTime(double seconds);

extern volatile int32_t g_menuScriptSeqIndex;                      /* VA 0x004BE5DC */
extern volatile int32_t g_menuScriptFrameOffset;                   /* VA 0x004BE75C */
extern volatile int32_t g_menuScriptTableByteSize;                 /* VA 0x004BE760 */
#define g_menuRenderPacketWord0 (g_menuRasterContext.command_list)
#define g_menuRenderPacketWord1 (g_menuRasterContext.framebuffer)
#define g_menuRenderPacketWord2 (g_menuRasterContext.secondary_buffer)
#define g_menuRenderPacketWord3 (g_menuRasterContext.lookup)
#define g_menuRenderPacketWord4 (g_menuRasterContext.left)
#define g_menuRenderPacketWord5 (g_menuRasterContext.top)
#define g_menuRenderPacketWord6 (g_menuRasterContext.right)
#define g_menuRenderPacketWord7 (g_menuRasterContext.bottom)
#define g_menuRenderScale g_lisaRasterClipRightBound
int32_t Menu_BuildScriptFrameCommands(int32_t frame_index);
int32_t Menu_ExecuteRasterCommands(const volatile MenuRasterContext *context);
int32_t Menu_DrawCarModel(int32_t car_id, int32_t rotation_delta,
    double distance, int32_t center_x, int32_t center_y);
void Menu_RenderScriptPlayerFrame(void);

extern volatile double g_menuVehiclePreviewStepFraction;           /* VA 0x004C4E48 */
typedef struct MenuLocalizedPages {
    uint32_t items[6][25];
    uint32_t tables[6];
} MenuLocalizedPages;
extern volatile MenuLocalizedPages g_menuLocalizedPages; /* VA 0x004BE8C8 */
typedef char MenuLocalizedPagesSize[(sizeof(MenuLocalizedPages) == 624) ? 1 : -1];
int32_t Menu_ProcessPageKey(uint8_t scan, int8_t action);
void Menu_ProcessControls(void);
extern volatile uint8_t g_menuScanText[84]; /* VA 0x004932C8 */
int32_t Menu_UpdateVehiclePreview(void);

extern void * volatile g_menuSpatialGridBuffer;                    /* VA 0x004937BC */
extern int32_t * volatile g_menuSpatialGridPtrsA;                  /* VA 0x004C53A4 */
extern int32_t * volatile g_menuSpatialGridNodes;                  /* VA 0x004C53A8 */
extern int32_t * volatile g_menuSpatialGridNodesCur;               /* VA 0x004C53AC */
extern volatile int32_t g_menuSpatialGridRows;                     /* VA 0x004C53B0 */
extern volatile int32_t g_menuSpatialGridWidth;                    /* VA 0x004C53B4 */
extern volatile int32_t g_menuSpatialGridCellW;                    /* VA 0x004C53B8 */
extern int32_t * volatile g_menuSpatialGridPtrsACur;               /* VA 0x004C53BC */
extern int32_t * volatile g_menuSpatialGridPtrsB;                  /* VA 0x004C53C0 */
extern int32_t * volatile g_menuSpatialGridPtrsBCur;               /* VA 0x004C53C4 */
extern volatile int32_t g_menuSpatialGridCellH;                    /* VA 0x004C53C8 */
extern volatile int32_t g_menuSpatialGridCols;                    /* VA 0x004C53CC */
extern volatile int32_t g_menuSpatialGridHeight;                   /* VA 0x004C53D0 */
extern int32_t * volatile g_menuSpatialGridCells;                  /* VA 0x004C53D4 */

extern volatile int32_t g_menuDebugY;                              /* VA 0x0063A02C */

int32_t Menu_RefreshWidgetSprite(int32_t index, int32_t secondary, uint32_t selected); /* VA 0x00411B40 */
void Menu_DrawWidgetElement(const void *element, GfxSpriteHandle *sprite_handle);
void Menu_EmitSpatialTreeNodeTriangles(int32_t mesh_addr, int32_t offset_x, int32_t offset_y, int32_t offset_z, void *owner_node);
void Menu_PopulateSpatialGridCell(int32_t *cell, int32_t x, int32_t y);
int32_t Menu_SaveSpatialGrid(const char *filename, int32_t base_offset);
void Menu_FreeSpatialGrid(void);
void Menu_RegisterSpatialTreeNodes(void *node);
int32_t Menu_LoadSpatialGrid(const char *filename, int32_t base_offset);
int32_t Menu_BuildSpatialGrid(void **roots, int32_t grid_h, int32_t grid_w, int32_t tile_size, int32_t cell_w, int32_t cell_h);
int32_t Menu_ComputeSpatialTriangleHeight(const void *node_and_tri_pair);
void Menu_DrawHUDText(int x, int y, const char *text, uint8_t *framebuffer, int stride, const uint8_t *font_data, uint8_t color_offset);
#define Font_DrawHUDText Menu_DrawHUDText
void Menu_DrawDebugInt(const char *label, int32_t value);
void Menu_DrawDebugFloat(const char *label, double value);
void Menu_DrawDebugPointStub(int32_t x, int32_t y, int8_t color);
void Menu_DrawDebugTrackRadar(int32_t vehicle_index);
void Menu_DrawDebugRacerBars(void);
void Menu_DrawDebugCrosshair(double x_offset, int16_t y, uint8_t color);
int32_t Menu_FreeTrackSplineData(void);
void Menu_FindTrackSplineNode(int16_t section_idx, int16_t rail_idx, int16_t step_dir);
void Menu_DumpAISplineLists(int32_t count);
void Menu_ComputeTrackCentroid(void);

extern int32_t *g_FilteredTrianglesCursor;
extern int32_t g_FilteredTriangles[50];
extern int32_t g_NumFilteredTriangles;
extern const int32_t *g_pTrackModelHeader;
extern const void *g_pTrackTriangles;
extern int32_t *g_MatchedVerticesCursor;
extern int32_t g_MatchedVertices[50];
extern int32_t g_NumMatchedVertices;
extern const int32_t *g_pTrackVertexCoords;
extern const int32_t *g_pTrackWorldCoords;
extern int32_t g_AverageTrackPositionX;
extern int32_t g_AverageTrackPositionZ;

#pragma pack(push, 1)
typedef union MenuSyncFlag { uint32_t word; uint8_t byte; } MenuSyncFlag;
typedef struct MenuSyncRacerView {
    uint8_t unknown_0000[8];
    uint32_t field_0008;
    uint32_t field_000c;
    uint8_t unknown_0010[128];
    uint32_t field_0090;
    uint32_t field_0094;
    uint8_t unknown_0098[8];
    uint32_t field_00a0;
    uint32_t field_00a4;
    uint8_t unknown_00a8[16];
    uint32_t field_00b8;
    uint32_t field_00bc;
    uint32_t field_00c0;
    uint32_t field_00c4;
    uint8_t unknown_00c8[64];
    uint32_t field_0108;
    uint32_t field_010c;
    uint32_t field_0110;
    uint32_t field_0114;
    uint8_t unknown_0118[648];
    MenuSyncFlag field_03a0;
    uint32_t field_03a4;
    uint32_t field_03a8;
    uint8_t unknown_03ac[380];
    MenuSyncFlag field_0528;
    uint8_t unknown_052c[16];
    MenuSyncFlag field_053c;
    uint8_t unknown_0540[16];
    uint32_t field_0550;
    uint8_t unknown_0554[12];
    MenuSyncFlag field_0560;
    uint8_t unknown_0564[68];
    uint32_t field_05a8;
    uint8_t unknown_05ac[104];
    uint32_t field_0614;
    uint32_t field_0618;
    uint32_t field_061c;
    uint32_t field_0620;
    uint32_t field_0624;
    uint32_t field_0628;
    uint32_t field_062c;
    uint32_t field_0630;
    uint8_t unknown_0634[16912];
    uint32_t field_4844;
    uint32_t field_4848;
} MenuSyncRacerView;
typedef char MenuSyncRacerViewSize[(sizeof(MenuSyncRacerView) == 18508) ? 1 : -1];
typedef struct MenuSyncCameraView {
    uint8_t unknown_0000[40];
    uint32_t field_0028;
    uint32_t field_002c;
    uint32_t field_0030;
    uint32_t field_0034;
    uint32_t field_0038;
    uint32_t field_003c;
    uint32_t field_0040;
    uint32_t field_0044;
    uint8_t unknown_0048[8];
    uint32_t field_0050;
    uint32_t field_0054;
    uint32_t field_0058;
    uint32_t field_005c;
    uint8_t unknown_0060[8];
    uint32_t field_0068;
    uint32_t field_006c;
    uint32_t field_0070;
    uint32_t field_0074;
    uint32_t field_0078;
    uint32_t field_007c;
    uint32_t field_0080;
    uint32_t field_0084;
    uint8_t unknown_0088[16];
    uint32_t field_0098;
    uint32_t field_009c;
    uint32_t field_00a0;
    uint32_t field_00a4;
    MenuSyncFlag field_00a8;
    uint32_t field_00ac;
    uint32_t field_00b0;
    uint8_t unknown_00b4[16];
    uint32_t field_00c4;
    uint32_t field_00c8;
    uint8_t unknown_00cc[8];
    MenuSyncFlag field_00d4;
    uint32_t field_00d8;
    uint32_t field_00dc;
    uint8_t unknown_00e0[216];
    uint32_t field_01b8;
    uint32_t field_01bc;
    uint32_t field_01c0;
    uint32_t field_01c4;
    uint32_t field_01c8;
    uint32_t field_01cc;
} MenuSyncCameraView;
typedef char MenuSyncCameraViewSize[(sizeof(MenuSyncCameraView) == 464) ? 1 : -1];
typedef struct MenuRaceStatePacket {
    uint32_t type; /* +0x0 */
    uint16_t player_index; /* +0x4 */
    uint16_t command; /* +0x6 */
    uint16_t event; /* +0x8 */
    uint16_t event_player; /* +0xA */
    uint32_t racer_0008; /* +0xC */
    uint32_t racer_000c; /* +0x10 */
    uint32_t racer_0108; /* +0x14 */
    uint32_t racer_010c; /* +0x18 */
    uint32_t racer_0110; /* +0x1C */
    uint32_t racer_0114; /* +0x20 */
    uint32_t camera_0028; /* +0x24 */
    uint32_t camera_002c; /* +0x28 */
    uint32_t camera_0030; /* +0x2C */
    uint32_t camera_0034; /* +0x30 */
    uint32_t camera_0068; /* +0x34 */
    uint32_t camera_006c; /* +0x38 */
    uint32_t camera_0070; /* +0x3C */
    uint32_t camera_0074; /* +0x40 */
    uint32_t camera_0078; /* +0x44 */
    uint32_t camera_007c; /* +0x48 */
    uint32_t camera_0080; /* +0x4C */
    uint32_t camera_0084; /* +0x50 */
    uint32_t camera_0098; /* +0x54 */
    uint32_t camera_009c; /* +0x58 */
    uint32_t camera_00a0; /* +0x5C */
    uint32_t camera_00a4; /* +0x60 */
    uint32_t camera_00ac; /* +0x64 */
    uint32_t camera_00b0; /* +0x68 */
    uint32_t camera_00c4; /* +0x6C */
    uint32_t camera_00c8; /* +0x70 */
    uint32_t camera_00d8; /* +0x74 */
    uint32_t camera_00dc; /* +0x78 */
    uint32_t camera_01b8; /* +0x7C */
    uint32_t camera_01bc; /* +0x80 */
    uint32_t camera_01c0; /* +0x84 */
    uint32_t camera_01c4; /* +0x88 */
    uint32_t camera_01c8; /* +0x8C */
    uint32_t camera_01cc; /* +0x90 */
    uint32_t racer_0090; /* +0x94 */
    uint32_t racer_0094; /* +0x98 */
    uint32_t racer_00a0; /* +0x9C */
    uint32_t racer_00a4; /* +0xA0 */
    uint32_t racer_03a4; /* +0xA4 */
    uint32_t racer_03a8; /* +0xA8 */
    uint32_t racer_05a8; /* +0xAC */
    uint32_t racer_00b8; /* +0xB0 */
    uint32_t racer_00bc; /* +0xB4 */
    uint32_t racer_00c0; /* +0xB8 */
    uint32_t racer_00c4; /* +0xBC */
    uint8_t camera_00d4; /* +0xC0 */
    uint8_t racer_053c; /* +0xC1 */
    uint8_t racer_03a0; /* +0xC2 */
    uint8_t racer_0528; /* +0xC3 */
    uint8_t racer_0560; /* +0xC4 */
    uint8_t camera_00a8; /* +0xC5 */
} MenuRaceStatePacket;
typedef char MenuRaceStatePacketSize[(sizeof(MenuRaceStatePacket) == 198) ? 1 : -1];
typedef union MenuRaceReceiveBuffer {
    MenuRaceStatePacket packet;
    uint8_t bytes[1024];
} MenuRaceReceiveBuffer;
#pragma pack(pop)

extern volatile MenuRaceReceiveBuffer g_menuIncomingRaceBuffer; /* VA004C3B50; observed receive extent1024 */
extern volatile MenuRaceStatePacket * volatile g_menuIncomingRacePacket; /* VA0063A460 */
extern volatile MenuRaceStatePacket g_menuOutgoingRacePacket; /* VA0063A310 */
extern volatile uint32_t g_menuLoadReadyPacket[256]; /* VA004C1B50 */
extern volatile uint32_t g_menuStartReadyPacket[256]; /* VA004C2B50 */
void Menu_WaitForLoadReady(int32_t *mode_state);
void Menu_WaitForStartReady(int32_t *mode_state);
void Menu_SendRaceState(int32_t *mode_state, uint8_t *racer_states, uint8_t *camera_states);
void Menu_ReceiveRaceState(int32_t *mode_state, uint8_t *racer_states, uint8_t *camera_states, double elapsed);

typedef struct MenuTextResources {
    const char *messages[6][50];
    const char *credit_names[18];
    int16_t credits[16][4];
} MenuTextResources;
typedef char MenuTextResourcesSize[sizeof(MenuTextResources) == 1400 ? 1 : -1];
typedef struct MenuTextLegacy {
    unsigned char prefix[184];
    const char *table[6][50];
    unsigned char tail[16];
} MenuTextLegacy;
typedef union MenuTextBacking {
    MenuTextResources data;
    uint16_t words[700];
    MenuTextLegacy legacy;
} MenuTextBacking;
typedef char TextBackingSize[sizeof(MenuTextBacking) == 1400 ? 1 : -1];
typedef char TextLegacyOffset[offsetof(MenuTextBacking, legacy) + offsetof(MenuTextLegacy, table) == 184 ? 1 : -1];
extern volatile MenuTextBacking g_menuTextResources;
#define g_menuLanguageStringTable (g_menuTextResources.legacy.table)

extern volatile MenuStoredDouble g_menuTransitionTimerStorageB;
#define g_menuTransitionTimerB (g_menuTransitionTimerStorageB.value)
extern volatile int32_t g_menuFlagHandles[5];
#define g_menuLanguageFlagHandle0 (g_menuFlagHandles[0])
#define g_menuLanguageFlagHandle1 (g_menuFlagHandles[1])
#define g_menuLanguageFlagHandle2 (g_menuFlagHandles[2])
#define g_menuLanguageFlagHandle3 (g_menuFlagHandles[3])
#define g_menuLanguageFlagHandle4 (g_menuFlagHandles[4])

#endif /* IGNITION_MENU_H */
