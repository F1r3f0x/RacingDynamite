#include <string.h>
#include "game_saved_settings.h"
#include "input.h"
#include "input_directinput.h"
#include "platform.h"
#include "race.h"
#include "surface.h"

extern LPDIRECTINPUTDEVICEA volatile g_nativeKeyboardDevice;
extern volatile unsigned char *volatile g_nativeCharacterQueueCursor;
typedef struct {
    char line1[50];
    char line2[50];
} CdPromptStringEntry;
extern CdPromptStringEntry g_cdPromptStrings[6];

static IDirectInputDeviceAVtbl keyboard_methods;
static IDirectInputDeviceA keyboard;
static unsigned glyphs;
static unsigned presents;
static unsigned polls;
static int escape;

static HRESULT __stdcall read_keys(LPDIRECTINPUTDEVICEA device, DWORD width,
    DIDEVICEOBJECTDATA *output, LPDWORD count, DWORD flags)
{
    if (device != &keyboard || width != sizeof(*output) || *count != 32 || flags != 0 ||
        glyphs != (escape ? 5u : 2u) || presents != (escape ? 3u : 1u))
        ExitProcess(40);
    if (escape) {
        memset(output, 0, sizeof(*output));
        output->dwOfs = 1;
        output->dwData = 0x80;
        *count = 1;
    } else {
        *count = 0;
    }
    ++polls;
    return 0;
}

static int draw(GfxSpriteHandle *handle, Point2D *position, const GfxSpriteTransform *transform)
{
    static const unsigned ids[] = {101, 102, 103, 101, 102};
    static const int y[] = {13, 17, 15, 13, 17};

    if (glyphs >= sizeof(ids) / sizeof(ids[0]) || (uintptr_t)handle != ids[glyphs] ||
        transform != 0 || position->x != 14 * 256 || g_fonts[0].alignment != 1 ||
        g_spriteRenderLookup != g_pGameColorLookup)
        ExitProcess(41);
    if (position->y != y[glyphs] * 256)
        ExitProcess(glyphs == 0 ? 53 : 42);
    ++glyphs;
    return 1;
}

static int present(const unsigned char *source, int pitch, int x, int y, int width,
    int height, GfxSurfaceRecord *destination, int dx, int dy)
{
    unsigned i;
    unsigned expected = presents == 1 ? 0 : 0xa5;

    if (presents > 2 || source != g_gameSurfaceBuffer563DB0 || pitch != 33 ||
        x != 0 || y != 0 || width != 33 || height != 31 ||
        destination != &g_nativePrimarySurface || dx != 0 || dy != 0 ||
        glyphs != (presents == 0 ? 2u : presents == 1 ? 3u : 5u) ||
        g_fonts[0].alignment != 0)
        ExitProcess(43);
    for (i = 0; i < 33 * 31; ++i)
        if (source[i] != expected)
            ExitProcess(44);
    if (source[33 * 31] != 0xa5)
        ExitProcess(45);
    ++presents;
    return 1;
}

static void glyph(unsigned ch, unsigned id)
{
    unsigned index = ch - 32;
    g_fonts[0].glyph_present[index] = 1;
    g_fonts[0].glyph_handles[index] = (GfxSpriteHandle *)(uintptr_t)id;
    g_fonts[0].widths[index] = 4;
}

int main(void)
{
    static unsigned char lookup;
    static unsigned char queue[64];

    keyboard_methods.GetDeviceData = read_keys;
    keyboard.lpVtbl = &keyboard_methods;
    g_nativeKeyboardDevice = &keyboard;
    g_nativeCharacterQueueCursor = queue;
    g_pGameColorLookup = &lookup;
    g_SystemFonts[6] = 0;
    g_fonts[0].in_use = 1;
    g_fonts[0].is_proportional = 1;
    g_fonts[0].height = 20;
    glyph('B', 101);
    glyph('C', 102);
    glyph('L', 103);
    strcpy(g_cdPromptStrings[0].line1, "B");
    strcpy(g_cdPromptStrings[0].line2, "C");
    g_gameLanguageId = 0;
    g_spriteDraw = draw;
    g_surfaceCopyPixels = present;
    g_raceViewportMode4949C4 = 1;
    g_gameWidth553000 = 33;
    g_gameHeight563C10 = 31;
    g_gameMainState = 2;
    g_nativeStage = 1;
    g_gameStateFlag5530DC = 1;
    memset(g_gameSurfaceBuffer563DB0, 0xA5, 33 * 31 + 1);
    Game_StateDispatcher();
    if (glyphs != 3 || presents != 2 || polls != 1 || g_gameMainState != 2 ||
        g_nativeStage != 1 || g_gameStateFlag5530DC != 1)
        return 46;

    escape = 1;
    memset(g_gameSurfaceBuffer563DB0, 0xA5, 33 * 31 + 1);
    Game_StateDispatcher();
    if (glyphs != 5 || presents != 3 || polls != 2 || g_gameMainState != 0 ||
        g_nativeStage != 2 || g_gameStateFlag5530DC != 0 || g_gameSurfaceBuffer563DB0[0] != 0xa5 ||
        g_nativeCharacterQueueCursor != queue + 1)
        return 47;
    return 0;
}
