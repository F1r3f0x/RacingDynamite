// Run the original draw routines with Windows font slots. Defer the ordered
// panel batches, glyphs, credits and final shade rectangle to the Linux renderer.
#include "pause_c.h"
#include <stdio.h>
#include <string.h>

typedef PauseIcon Point2D;
typedef struct { int alignment; } FontSlot;
static _Thread_local PauseInput *in;
static _Thread_local PauseLayout *out;
static _Thread_local uint8_t *g_pGameSurfaceBuffer;
static _Thread_local FontSlot g_fonts[5];
static _Thread_local const uint8_t *g_spriteRenderLookup;
static const int g_SystemFonts[] = {0, 1, 2, 3, 4};
#define g_FontId_Medium 1
#define g_gameWidth in->width
#define g_gameHeight in->height
#define g_gameLanguageId in->language
#define g_gameMode in->mode
#define g_MultiplayerMode in->network
#define g_TimeTrialActive in->trial
#define g_IsAttractDemoMode in->demo
#define g_PlayerCarChoice in->page
#define g_ChampionshipCredits in->credits
#define g_pauseMenuSelection in->selection
#define g_ConfirmationPromptType in->prompt
#define g_AudioCdTrackMode in->music
#define g_CurrentCdTrackNumber in->track
#define g_logStringFormat "%s"
#define g_hudPositionFormat "%d"
#define g_pGameColorLookup NULL
#define g_pShadeTable NULL
#define Gfx_ConfigureDispatch(...) ((void)0)
#define Font_GetTextWidth(s, font) in->measure(in->context, s, font)
#define Gfx_DrawDispatch(sprite, position, extra) (out->icons[out->icons_used++] = *(position))
#define Menu_DrawBackground(layer, pitch) ((void)0)
#define Menu_ClearBackgroundNodes() do { if (!out->first_batch) out->first_batch = out->panels_used; } while (0)
#define Race_ShadeBlit(src, l, t, r, b, dst, x, y, shade, pitch, stride) \
    do { out->left = (x); out->top = (y); out->rows = (b); (void)(shade); } while (0)

static void Menu_AddBackgroundNode(int x, int cell, int width, int offset, int alternate) {
    out->panels[out->panels_used++] = (PausePanel){x, cell, width, offset, alternate};
}
static void Font_DrawText(const char *text, int font, int x, int y) {
    PauseText *label = &out->labels[out->labels_used++];
    *label = (PauseText){x, y, font, g_fonts[font].alignment, {0}};
    snprintf(label->text, sizeof(label->text), "%s", text);
}

void Race_DrawPauseMenu(void);
void Race_DrawConfirmDialog(void);

int rd_pause_layout(PauseInput *input, PauseLayout *layout, uint8_t *scratch) {
    if ((unsigned)input->language >= 6 || (unsigned)input->prompt > 2 ||
        input->width < 320 || input->height < 100 || input->credits > 3) return 0;
    in = input;
    out = layout;
    *layout = (PauseLayout){0};
    g_pGameSurfaceBuffer = scratch;
    if (input->prompt) Race_DrawConfirmDialog();
    else Race_DrawPauseMenu();
    g_pGameSurfaceBuffer = NULL;
    in = NULL;
    out = NULL;
    return 1;
}
