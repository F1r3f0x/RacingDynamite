#include "mem.h"
#include "menu.h"

int main(void)
{
    int i;
    MemPool *original;
    Mem_InitPools();
    original = g_memPools[0];
    g_menuMemoryPool = Mem_CreatePool("Menu");
    if (!original || g_menuMemoryPool != 1)
        ExitProcess(44);
    for (i = 0; i < 19; ++i)
        if (!Mem_Alloc(1, i + 1))
            ExitProcess(45);
    Menu_DestroyPool();
    if (g_memPools[1] || g_memPools[0] != original)
        ExitProcess(41);
    if (Mem_CreatePool("Reused") != 1)
        ExitProcess(46);
    return 0;
}
