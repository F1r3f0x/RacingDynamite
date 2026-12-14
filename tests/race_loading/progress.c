/* Reuse the loading screen fixture with its real font, both shade passes
 * and the presentation callback. Keep all six stage-two sites in the link. */
#define main check_loading_screen
#include "../font_scan/width.c"
#undef main

static void (*volatile stage)(void) = Race_LoadStage2;

int main(void)
{
    if (stage != Race_LoadStage2)
        return 45;
    return check_loading_screen();
}
