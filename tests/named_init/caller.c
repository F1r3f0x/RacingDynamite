#include "geputget.h"
#include <stdlib.h>
#include <string.h>

static int check_default(uint32_t *packet, unsigned char poison)
{
    uint32_t prefix[8];
    int i;

    memcpy(prefix, (const void *)g_nativeNamedPrimitiveDefault, sizeof(prefix));
    if (prefix[0] != (uint32_t)g_nativeSpriteDefaultName || prefix[1] ||
        prefix[2] != poison * 0x01010101u || prefix[3] != 0x3f800000u ||
        prefix[4] != 0x3dcccccdu || prefix[5] != 0x3f000000u ||
        prefix[6] != 0x3ecccccdu || prefix[7] || g_nativeNamedPrimitiveDefault[32])
        return 40;
    for (i = 37; i < 77; ++i)
        if (g_nativeNamedPrimitiveDefault[i] != poison)
            return 41;
    if (!packet || packet[0] != 12 || packet[1] || packet[2] != 4095 || packet[3])
        return 42;
    if (g_nativeNamedControl.opaque_prefix[0] != 1 ||
        g_nativeNamedPairStorage.opaque_prefix[0] != 16 ||
        g_nativeNamedPairStorage.opaque_prefix[1] || g_nativeNamedPairStorage.limit != 15 ||
        !g_nativeNamedPairStorage.storage)
        return 43;
    for (i = 0; i < 32; ++i)
        if (g_nativeNamedPairStorage.storage[i])
            return 44;
    return 0;
}

int main(void)
{
    uint32_t *packet, *first_packet, *first_pairs;
    int result;

    memset((void *)g_nativeNamedPrimitiveDefault, 0xa5, 77);
    Gfx_InitPrimitiveState();
    memcpy(&first_packet, (const void *)(g_nativeNamedPrimitiveDefault + 33), 4);
    result = check_default(first_packet, 0xa5);
    if (result)
        return result;
    first_pairs = g_nativeNamedPairStorage.storage;
    first_pairs[1] = 0x1357;
    first_packet[1] = 0x2468;

    /* Reinitialization replaces both allocations without releasing either. */
    packet = Gfx_InitNamedPrimitiveDefault();
    if (packet == first_packet || g_nativeNamedPairStorage.storage == first_pairs ||
        memcmp(&packet, (const void *)(g_nativeNamedPrimitiveDefault + 33), 4) ||
        first_pairs[1] != 0x1357 || first_packet[1] != 0x2468)
        return 45;
    result = check_default(packet, 0xa5);
    free(first_pairs);
    free(first_packet);
    free(g_nativeNamedPairStorage.storage);
    free(packet);
    free(g_nativeGraphicsPairStorage.storage);
    return result;
}
