#include "geputget.h"

void Gfx_InitSpriteWorkspaces(void);

int main(void)
{
    g_spriteWorkspaceAAllocated = 1u;
    g_spriteWorkspaceBAllocated = 1u;
    g_spriteWorkspaceACount = 7u;
    g_spriteWorkspaceBCount = 9u;
    Gfx_InitSpriteWorkspaces();
    if (g_spriteWorkspaceACount != 0u || g_spriteWorkspaceBCount != 0u)
        return 86;
    return 0;
}
