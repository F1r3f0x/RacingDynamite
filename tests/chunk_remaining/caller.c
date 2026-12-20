#include "chunk_input.h"
#include <windows.h>

static unsigned char nested_texture[] = {
    0x00, 0x10, 36, 0, 0, 0,  /* Root */
    0x00, 0x30, 30, 0, 0, 0,  /* Texture group */
    0x00, 0x31, 24, 0, 0, 0,  /* Texture */
    0x10, 0x31, 10, 0, 0, 0, 0x78, 0x56, 0x34, 0x12,  /* Identifier */
    0x01, 0x80, 8, 0, 0, 0, 'x', 0  /* Existing texture name */
};

int main(void)
{
    ChunkTextureNode seeded = {0};

    seeded.owned_name = "x";
    seeded.identifier = 7;
    seeded.resource_id = 403;
    g_chunkTextureHead = &seeded;
    g_chunkTextureAppendLink = &seeded.next;
    g_chunkInputHead = 0;
    g_chunkInputCursor = (uint32_t)nested_texture;
    ChunkInput_ParseResourceEntries();

    if (seeded.identifier != 0x12345678u || seeded.resource_id != 403
            || g_chunkTextureHead != &seeded || seeded.next != 0 || g_chunkInputHead != 0
            || g_chunkInputCursor != (uint32_t)(nested_texture + sizeof(nested_texture)))
        ExitProcess(42);
    return 0;
}
