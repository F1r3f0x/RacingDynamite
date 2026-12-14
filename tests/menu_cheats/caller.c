#include "menu.h"

typedef union NativeCharacterRing {
    unsigned char bytes[64];
    uint32_t words[16];
} NativeCharacterRing;

extern volatile NativeCharacterRing g_nativeCharacterQueue;
extern volatile unsigned char g_nativeCharacterQueueEnd;
static MenuItem items[3];
static int32_t limits[3][3];
static const char *codes[] = {
    "BANARNE", "SURMULE", "SLASKTRATT", "FILMJOLK", "SKUNK", "SVINPOLE", "STRINGS"
};

static void poll(const char *input)
{
    int i;
    for (i = 0; i < 64; ++i)
        g_nativeCharacterQueue.bytes[i] = 0xff;
    for (i = 0; input[i]; ++i)
        g_nativeCharacterQueue.bytes[i + 1] = input[i];
    g_menuTimer598.value = 1080.0;
    if (Menu_ProcessPageKey(0, 0) != 0x441 || g_menuTimer598.value != 0.0)
        ExitProcess(42);
    for (i = 0; i < 64; ++i)
        if (g_nativeCharacterQueue.bytes[i] != 0xff)
            ExitProcess(43);
}

int main(void)
{
    int i, j;

    g_menuAudioEnabled = 0;
    g_nativeCharacterQueueEnd = 0;
    g_menuItemPointers[4] = items;
    g_menuItemPointers[5] = items + 1;
    g_menuItemPointers[15] = items + 2;
    for (i = 0; i < 3; ++i)
        items[i].sub_data = limits[i];
    for (i = 0; i < 7; ++i) {
        poll(codes[i]);
        for (j = 0; j < 7; ++j)
            if (g_gameStateArray54F920[j] != (uint32_t)(j == i))
                ExitProcess(44);
        poll(codes[i]);
        if (g_gameStateArray54F920[i])
            ExitProcess(45);
    }
    if (g_menuAvailableCarCount != 11 || limits[0][2] != 10 || limits[1][2] != 10)
        ExitProcess(41);
    if (limits[2][2] != 3 || !g_menuUnknown4be728)
        ExitProcess(46);
    for (i = 0; i < 11; ++i)
        if (g_carIndexMap[i] != i)
            ExitProcess(47);
    poll("SLASKTRATT SURMULE");
    if (!g_gameStateArray54F920[1] || g_gameStateArray54F920[2])
        ExitProcess(48);
    return 0;
}
