#include "menu.h"

/* Keep a public direct call site for the link check in all four profiles. */
int32_t StartMenu(void)
{
    int32_t result = Menu_InitMenuData();
    return result == 1;
}

static int32_t (*volatile start)(void) = StartMenu;
#define Menu_InitMenuData start
#include "../menu_setup/caller.c"
