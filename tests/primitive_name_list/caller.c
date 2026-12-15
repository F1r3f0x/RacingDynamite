#include "geputget.h"
#include <stdlib.h>
#include <windows.h>

#pragma pack(push, 1)
typedef struct NamedDescriptor {
    GfxNamedPrimitiveDefault prefix;
    void *owned_name;
    void *owned_parameters;
    unsigned char opaque_tail[32];
} NamedDescriptor;
#pragma pack(pop)

int32_t Gfx_PrimitiveNameListOpNative(char *names, int32_t id);

int main(void)
{
    static NamedDescriptor a, b;
    static uint32_t names[5], lists[5];
    static char text[] = "ab.b";
    uint32_t *published;

    Gfx_InitPrimitiveState();
    a.prefix.name = "a";
    a.prefix.opaque4 = 11;
    b.prefix.name = "b";
    b.prefix.opaque4 = 23;
    names[1] = (uintptr_t)&a;
    names[2] = (uintptr_t)&b;
    g_nativeNamedControl.records = names;
    g_nativeNamedControl.capacity = 5;
    g_nativeNamedControl.opaque_prefix[0] = 3;
    g_nativePrimitiveControl.records = lists;
    g_nativePrimitiveControl.capacity = 5;
    g_nativePrimitiveControl.opaque_prefix[0] = 4;

    if (Gfx_PrimitiveNameListOpNative(text, 2) != 2)
        ExitProcess(114);
    published = (uint32_t *)(uintptr_t)lists[2];
    if (!published || published[0] != 1 || published[1] != 2 || published[2] != 0 ||
        a.prefix.opaque4 != 12 || b.prefix.opaque4 != 24 || text[2] != '.')
        ExitProcess(114);
    if (Gfx_PrimitiveNameListOpNative(NULL, 2) != 0 || lists[2] ||
        g_nativePrimitiveControl.opaque_prefix[0] != 2)
        ExitProcess(115);
    return 0;
}
