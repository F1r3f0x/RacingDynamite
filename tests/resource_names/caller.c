#include "geputget.h"
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#pragma pack(push, 1)
typedef struct GfxNamedPrimitiveDescriptor {
    GfxNamedPrimitiveDefault prefix;
    void *owned_name;
    void *owned_parameters;
    unsigned char opaque_tail[32];
} GfxNamedPrimitiveDescriptor;
#pragma pack(pop)

void Gfx_ClearSecondarySlotNative(int32_t scan);
void Gfx_CopyNamedPrimitiveByStem(GfxNamedPrimitiveDescriptor *output, const char *name);
void Gfx_FormatPrimitiveNameList(char *output, int32_t id);
void Gfx_FreeNamedPrimitiveDescriptor(GfxNamedPrimitiveDescriptor *descriptor);

static uint32_t slots[4], primitive_slots[3], list[] = { 0, 1, 2, 0 };
static GfxNamedPrimitiveDescriptor descriptors[3];
static volatile int caller_returns;

void ProbeClear(void)
{
    Gfx_ClearSecondarySlotNative(1);
    caller_returns = 1;
}

void ProbeStem(GfxNamedPrimitiveDescriptor *output)
{
    Gfx_CopyNamedPrimitiveByStem(output, "A.bmp");
    caller_returns = 2;
}

void ProbeFormat(char *output, uint32_t gate)
{
    /* Seed the original four-byte scratch slot at callee entry ESP - 4. */
    __asm {
        mov eax, gate
        mov edx, output
        push 1
        push edx
        mov [esp-8], eax
        call Gfx_FormatPrimitiveNameList
        add esp, 8
    }
}

int main(void)
{
    static const char third[] = "ZZ\0QQYZ";
    char output[512];
    GfxNamedPrimitiveDescriptor copy;

    slots[1] = (uint32_t)malloc(16);
    if (!slots[1])
        ExitProcess(89);
    g_nativeSecondaryControl.records = slots;
    g_nativeSecondaryControl.opaque_prefix[1] = 1;
    g_nativeSecondaryControl.capacity = 4;
    ProbeClear();
    if (slots[1] || g_nativeSecondaryControl.records != slots ||
        g_nativeSecondaryControl.opaque_prefix[1] != 2 || g_nativeSecondaryControl.capacity != 4)
        ExitProcess(84);

    g_nativeNamedControl.records = slots;
    g_nativeNamedControl.capacity = 3;
    descriptors[0].prefix.name = "first";
    descriptors[1].prefix.name = "A";
    descriptors[1].opaque_tail[31] = 0x7e;
    descriptors[2].prefix.name = third;
    slots[0] = (uint32_t)&descriptors[0];
    slots[1] = (uint32_t)&descriptors[1];
    slots[2] = (uint32_t)&descriptors[2];
    memset(&copy, 0, sizeof(copy));
    ProbeStem(&copy);
    if (!copy.owned_name || copy.owned_name != copy.prefix.name ||
        copy.owned_name == descriptors[1].prefix.name || strcmp(copy.prefix.name, "A") ||
        copy.opaque_tail[31] != 0x7e)
        ExitProcess(85);
    Gfx_FreeNamedPrimitiveDescriptor(&copy);

    descriptors[0].prefix.name = "A";
    descriptors[1].prefix.name = "BXXX";
    primitive_slots[1] = (uint32_t)list;
    g_nativePrimitiveControl.records = primitive_slots;
    g_nativePrimitiveControl.capacity = 3;
    memset(output, 'Q', sizeof(output));
    ProbeFormat(output, 0);
    if (output[0] != 0 || output[1] != 'Q')
        ExitProcess(87);
    ProbeFormat(output, 0x80000000u);
    /* At cursor five, the third component's bytes are beyond its first NUL. */
    if (strcmp(output, "A.XX.YZ") || output[8] != 'Q')
        ExitProcess(86);
    return 0;
}
