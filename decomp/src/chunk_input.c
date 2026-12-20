/* Native memory chunk input; original source filename unknown. */
#include "chunk_input.h"
#include <stdlib.h>

extern uint32_t volatile g_chunkInputCursor; /* VA0052560C, loader-zero DWORD. */
extern ChunkInputNode * volatile g_chunkInputHead; /* VA00525BEC, loader-zero pointer. */

/* @original ChunkInput_Enter (IGN_WIN.EXE @ 0x00468B50, original source unknown)
 * @fidelity EXACT
 */
uint16_t __cdecl ChunkInput_Enter(void)
{
    ChunkInputNode * volatile *link = &g_chunkInputHead;
    uint16_t id;
    if (g_chunkInputHead != 0) {
        do {
            link = (ChunkInputNode * volatile *)&((volatile ChunkInputNode *)*link)->next;
        } while (*link != 0);
    }
    *link = calloc(sizeof(ChunkInputNode), 1);
    ((volatile ChunkInputNode *)*link)->start = g_chunkInputCursor;
    ((volatile ChunkInputNode *)*link)->next = 0;
    id = ChunkInput_ReadU16();
    ((volatile ChunkInputNode *)*link)->length = ChunkInput_ReadU32();
    return id;
}

/* Preserve the live owning-link reload after publishing the wrapped end cursor,
 * then clear that captured link after free. See windows_chunk_leave_c_recovery.md.
 */
/* @original ChunkInput_Leave (IGN_WIN.EXE @ 0x00468BB0, original source unknown)
 * @fidelity EXACT
 */
void __cdecl ChunkInput_Leave(void)
{
    ChunkInputNode * volatile *link = &g_chunkInputHead;
    volatile ChunkInputNode *node, *next;
    uint32_t end;
    if (g_chunkInputHead != 0) {
        node = g_chunkInputHead;
        if (node->next != 0) {
            do {
                node = *link;
                next = node->next;
                link = (ChunkInputNode * volatile *)&node->next;
            } while (next->next != 0);
        }
        node = *link;
        end = node->length;
        end += node->start;
        g_chunkInputCursor = end;
        free(*link);
        *link = 0;
    }
}

/* @original ChunkInput_HasRemaining (IGN_WIN.EXE @ 0x00468C00, original source unknown) */
int32_t __cdecl ChunkInput_HasRemaining(void)
{
    ChunkInputNode * const volatile *link = &g_chunkInputHead;
    const volatile ChunkInputNode *node, *next;
    uint32_t end;

    if (g_chunkInputHead == 0)
        return 0;

    node = g_chunkInputHead;
    if (node->next != 0) {
        do {
            node = *link;
            next = node->next;
            link = &node->next;
        } while (next->next != 0);
    }
    /* Reload the tail through the link that owns it before comparing its end. */
    node = *link;
    end = node->length;
    end += node->start;
    return end > g_chunkInputCursor;
}

/* @original ChunkInput_ReadU16 (IGN_WIN.EXE @ 0x00468C40, original source unknown)
 * @fidelity EXACT
 */
uint16_t __cdecl ChunkInput_ReadU16(void)
{
    uint16_t value = *(const volatile uint16_t *)(uintptr_t)g_chunkInputCursor;
    g_chunkInputCursor += 2;
    return value;
}

/* @original ChunkInput_ReadU32 (IGN_WIN.EXE @ 0x00468C50, original source unknown)
 * @fidelity EXACT
 */
uint32_t __cdecl ChunkInput_ReadU32(void)
{
    uint32_t value = *(const volatile uint32_t *)(uintptr_t)g_chunkInputCursor;
    g_chunkInputCursor += 4;
    return value;
}

/* @original ChunkInput_ReadF32 (IGN_WIN.EXE @ 0x00468C60, original source unknown)
 * @fidelity EXACT
 */
float __cdecl ChunkInput_ReadF32(void)
{
    float value = *(const volatile float *)(uintptr_t)g_chunkInputCursor;
    g_chunkInputCursor += 4;
    return value;
}

/* Original initialized texture-list cells; allocation/append are in the parser. */
ChunkTextureNode *volatile g_chunkTextureHead = 0; /* VA004BAF14 */
ChunkTextureNode *volatile *g_chunkTextureAppendLink = &g_chunkTextureHead; /* VA004BAF18 */
/* @original ChunkInput_FreeTextures (IGN_WIN.EXE @ 0x004682D0, original source unknown)
 * @fidelity EXACT
 * Intentionally retains the original dangling head/append link after cleanup.
 */
void __cdecl ChunkInput_FreeTextures(void)
{
    ChunkTextureNode *current = g_chunkTextureHead;
    ChunkTextureNode *next;
    char *name;
    if (current != 0) {
        do {
            name = current->owned_name;
            if (name != 0) free(name);
            next = current->next;
            free(current);
            current = next;
        } while (next != 0);
    }
}

/* Complete loader-owned fixed records; original PE initializes each to zero. */
extern volatile GfxImageResourceListsView g_chunkResourceLists; /* VA005204E0 */
extern volatile GfxImageResourceCountsView g_chunkResourceCounts; /* VA005255A0 */
extern volatile uint32_t g_chunkOmitSecondary; /* VA00525BF0 */
extern const char *volatile g_chunkResourcePrefix; /* VA00525694 */
extern ChunkResourceLink *volatile g_chunkResourceLinks; /* VA0052556C */
extern ChunkResourceLink *volatile *volatile g_chunkResourceAppendLink; /* VA005255C8 */
extern volatile GfxPrimitiveDescriptorView g_chunkPrimitiveScratch; /* VA005256B8 */
extern volatile GfxPrimitiveDescriptorView g_chunkPointScratch; /* VA00525640 */

/* Real cdecl graphics dependencies; descriptor field declarations agree with their owner. */
void Gfx_CopyPrimitiveDescriptor(GfxPrimitiveDescriptorView *descriptor, int32_t id);
void Gfx_FreePrimitiveOwnedFields(GfxPrimitiveDescriptorView *descriptor);
void Gfx_AppendResourceId(uint32_t **records, int32_t *count, uint32_t id);
/* Complete parser68300 is defined below and uses the real shared state. */
void __cdecl ChunkInput_ParseResourceEntries(void);

/* Physical VC4.2 cdecl structure-return entry: hidden output precedes arguments. */
typedef struct ChunkResourceLoadEntry {
    void *return_address;
    GfxImageResourceListsView *output;
    uint32_t cursor;
    const char *prefix;
    int32_t option_a, option_b;
} ChunkResourceLoadEntry;
enum {
    ChunkLoadOutput = offsetof(ChunkResourceLoadEntry, output) + 2 * sizeof(uint32_t),
    ChunkLoadCursor = offsetof(ChunkResourceLoadEntry, cursor) + 2 * sizeof(uint32_t),
    ChunkLoadPrefix = offsetof(ChunkResourceLoadEntry, prefix) + 2 * sizeof(uint32_t),
    ChunkLoadOptionA = offsetof(ChunkResourceLoadEntry, option_a) + 2 * sizeof(uint32_t),
    ChunkLoadOptionB = offsetof(ChunkResourceLoadEntry, option_b) + 2 * sizeof(uint32_t),
    ChunkTextureIdentifier = offsetof(ChunkTextureNode, identifier),
    ChunkTextureNext = offsetof(ChunkTextureNode, next),
    ChunkResourceNext = offsetof(ChunkResourceLink, next),
    ChunkResourceSecondOpaqueByteOffset = sizeof(uint32_t),
    ChunkLoadResultWords = sizeof(GfxImageResourceListsView) / sizeof(uint32_t)
};
typedef char ChunkLoadEntry24[(sizeof(ChunkResourceLoadEntry)==24 && ChunkLoadOutput==12 && ChunkLoadCursor==16 && ChunkLoadPrefix==20 && ChunkLoadOptionA==24 && ChunkLoadOptionB==28 && ChunkLoadResultWords==5)?1:-1];

/* @original ChunkInput_LoadResources (IGN_WIN.EXE @ 0x00468170, original source unknown)
 * Behavioral review: tracking/behavior/0x68170.json
 * Keep texture snapshot, child order, cached free-next and live structure return.
 */
GfxImageResourceListsView __cdecl ChunkInput_LoadResources(uint32_t cursor,
    const char *prefix, int32_t option_a, int32_t option_b)
{
    ChunkTextureNode *volatile texture;
    ChunkResourceLink *link, *next;

    g_chunkOmitSecondary = 0;
    g_chunkResourceLists.opaque0 = 0;
    g_chunkResourceLists.named_ids = 0;
    g_chunkResourceLists.opaque8[0] = 0;
    g_chunkResourceLists.opaque8[1] = 0;
    g_chunkResourceLists.image_ids = 0;
    g_chunkResourceCounts.opaque0 = 0;
    g_chunkResourceCounts.named_count = 0;
    g_chunkResourceCounts.opaque8[0] = 0;
    g_chunkResourceCounts.opaque8[1] = 0;
    g_chunkResourceCounts.image_count = 0;
    g_chunkInputCursor = cursor;
    g_chunkResourcePrefix = prefix;
    if (option_a == 0 || option_b == 0) g_chunkOmitSecondary = 1;

    /* The original captures the texture head before resetting resource links. */
    texture = g_chunkTextureHead;
    g_chunkResourceLinks = 0;
    g_chunkResourceAppendLink = &g_chunkResourceLinks;
    while (texture != 0) {
        ((volatile ChunkTextureNode *)texture)->identifier = 0;
        texture = ((volatile ChunkTextureNode *)texture)->next;
    }
    Gfx_CopyPrimitiveDescriptor((GfxPrimitiveDescriptorView *)&g_chunkPrimitiveScratch, 7);
    Gfx_CopyPrimitiveDescriptor((GfxPrimitiveDescriptorView *)&g_chunkPointScratch, 2);
    ChunkInput_ParseResourceEntries();
    Gfx_FreePrimitiveOwnedFields((GfxPrimitiveDescriptorView *)&g_chunkPointScratch);
    Gfx_FreePrimitiveOwnedFields((GfxPrimitiveDescriptorView *)&g_chunkPrimitiveScratch);
    Gfx_AppendResourceId((uint32_t **)&g_chunkResourceLists.named_ids,
        (int32_t *)&g_chunkResourceCounts.named_count, 0);
    Gfx_AppendResourceId((uint32_t **)&g_chunkResourceLists.image_ids,
        (int32_t *)&g_chunkResourceCounts.image_count, 0);
    Gfx_AppendResourceId((uint32_t **)&g_chunkResourceLists.opaque8[1],
        (int32_t *)&g_chunkResourceCounts.opaque8[1], 0);
    Gfx_AppendResourceId((uint32_t **)&g_chunkResourceLists.opaque8[0],
        (int32_t *)&g_chunkResourceCounts.opaque8[0], 0);
    link = g_chunkResourceLinks;
    while (link != 0) {
        next = ((volatile ChunkResourceLink *)link)->next;
        free(link);
        link = next;
    }
    /* Preserve the native20-byte structure-return interface. */
    return g_chunkResourceLists;
}

/* Original secondary field record and actual255.0f conversion coefficient. */
extern volatile GfxSecondaryDescriptor g_chunkSecondaryScratch; /* VA00520450 */
const volatile float g_chunkPointChannelScale = 255.0f; /* VA0047AFDC */
void Gfx_CopySecondaryResourceDescriptor(GfxSecondaryDescriptor *output, int32_t id);
int32_t Gfx_SecondaryResourceOpNative(const GfxSecondaryDescriptor *descriptor, int32_t id);
int32_t Gfx_PrimitiveResourceOpNative(const GfxPrimitiveDescriptorView *descriptor, int32_t id);
void Gfx_CopyNamedPrimitiveDescriptor(GfxNamedPrimitiveDescriptor *descriptor, int32_t id);
int32_t Gfx_NamedPrimitiveOpNative(const GfxNamedPrimitiveDescriptor *descriptor, int32_t id);
int32_t Gfx_LoadTgaImageResource(const char *filename, const char *prefix, void *lists, void *counts);

/* @original ChunkInput_ParseResourceEntries (IGN_WIN.EXE @ 0x00468300, original source unknown)
 * Behavioral review: tracking/behavior/0x68300.json
 * Preserve live string reads, unchecked tags/counts and carried resource values.
 */
void __cdecl ChunkInput_ParseResourceEntries(void)
{
    uint32_t group, item, tag, i, offset, word_offset, texture_id;
    volatile uint32_t carried_resource;
    uint32_t value, bits;
    int32_t result;
    uint8_t byte;
    float scalar;
    char *filename;
    volatile uint8_t *rewrite;
    ChunkTextureNode *texture, *found;
    ChunkResourceLink *link, *mapped;
    volatile GfxPrimitiveKind1Parameters *primitive;
    volatile uint32_t *polygon_count;
    volatile ChunkPointParameters *point;
    const volatile uint8_t *left, *right;
    GfxNamedPrimitiveDescriptor named;
    switch (ChunkInput_Enter())
    {
    case 0x1000:
        while (ChunkInput_HasRemaining())
        {
            group = ChunkInput_Enter();
            switch (group)
            {
            case 0x3000:
                while (ChunkInput_HasRemaining())
                {
                    if (ChunkInput_Enter() == 0x3100)
                    {
                        texture = calloc(sizeof(ChunkTextureNode), 1);
                        ((volatile ChunkTextureNode *)texture)->owned_name = 0;
                        ((volatile ChunkTextureNode *)texture)->identifier = 0;
                        ((volatile ChunkTextureNode *)texture)->resource_id = 0;
                        ((volatile ChunkTextureNode *)texture)->next = 0;
                        ((volatile uint32_t *)texture)[3] = 0x3f800000u;
                        ((volatile uint32_t *)texture)[4] = 0;
                        ((volatile uint32_t *)texture)[5] = 0;
                        ((volatile uint32_t *)texture)[6] = 0;
                        ((volatile uint32_t *)texture)[7] = 0;
                        filename = 0;
                        while (ChunkInput_HasRemaining())
                        {
                            tag = ChunkInput_Enter();
                            if (tag == 0x3110)
                            {
                                value = ChunkInput_ReadU32();
                                ((volatile ChunkTextureNode *)texture)->identifier = value;
                            }
                            else if (tag == 0x3130)
                            {
                                /* Only the first byte uses the captured filename. */
                                filename = (char *)(uintptr_t)g_chunkInputCursor;
                                i = 0;
                                byte = *(const volatile uint8_t *)filename;
                                while (byte != 0)
                                {
                                    ++i;
                                    byte = *(const volatile uint8_t *)(uintptr_t)(g_chunkInputCursor + i);
                                }
                                while (*(const volatile uint8_t *)(uintptr_t)(g_chunkInputCursor +
                                                                              i) != '.' &&
                                       (int32_t)i > 0)
                                    --i;
                                if (i != 0)
                                {
                                    rewrite =
                                        (volatile uint8_t *)(uintptr_t)(g_chunkInputCursor + i);
                                    rewrite[1] = 'T';
                                    rewrite[2] = 'G';
                                    rewrite[3] = 'A';
                                }
                            }
                            else if (tag == 0x3140)
                            {
                                scalar = ChunkInput_ReadF32();
                                ((volatile ChunkTextureNode *)texture)->parameters[0] = scalar;
                            }
                            else if (tag == 0x3150)
                            {
                                scalar = ChunkInput_ReadF32();
                                ((volatile ChunkTextureNode *)texture)->parameters[1] = scalar;
                                scalar = ChunkInput_ReadF32();
                                ((volatile ChunkTextureNode *)texture)->parameters[2] = scalar;
                                scalar = ChunkInput_ReadF32();
                                ((volatile ChunkTextureNode *)texture)->parameters[3] = scalar;
                                scalar = ChunkInput_ReadF32();
                                ((volatile ChunkTextureNode *)texture)->parameters[4] = scalar;
                            }
                            else if (tag == 0x8001)
                            {
                                i = 0;
                                while (*(const volatile uint8_t *)(uintptr_t)(g_chunkInputCursor +
                                                                              i) != 0)
                                    ++i;
                                ((volatile ChunkTextureNode *)texture)->owned_name =
                                    calloc(i + 1u, 1);
                                i = 0;
                                while (*(const volatile uint8_t *)(uintptr_t)(g_chunkInputCursor +
                                                                              i) != 0)
                                {
                                    right =
                                        (const volatile uint8_t *)(uintptr_t)(g_chunkInputCursor +
                                                                              i);
                                    rewrite =
                                        (volatile uint8_t
                                             *)((uint32_t)((volatile ChunkTextureNode *)texture)
                                                    ->owned_name +
                                                i);
                                    byte = *right;
                                    *rewrite = byte;
                                    ++i;
                                }
                                *(volatile uint8_t *)((uint32_t)((volatile ChunkTextureNode *)
                                                                     texture)
                                                          ->owned_name +
                                                      i) = 0;
                            }
                            ChunkInput_Leave();
                        }
                        found = g_chunkTextureHead;
                        while (found != 0)
                        {
                            left = (const volatile uint8_t *)((volatile ChunkTextureNode *)found)
                                       ->owned_name;
                            right = (const volatile uint8_t *)((volatile ChunkTextureNode *)texture)
                                        ->owned_name;
                            result = 0;
                            for (;;)
                            {
                                byte = *left;
                                if (byte != *right)
                                {
                                    result = 1;
                                    break;
                                }
                                if (byte == 0)
                                    break;
                                byte = left[1];
                                if (byte != right[1])
                                {
                                    result = 1;
                                    break;
                                }
                                left += 2;
                                right += 2;
                                if (byte == 0)
                                    break;
                            }
                            if (result == 0)
                            {
                                ((volatile ChunkTextureNode *)found)->identifier =
                                    ((volatile ChunkTextureNode *)texture)->identifier;
                                break;
                            }
                            found = ((volatile ChunkTextureNode *)found)->next;
                        }
                        if (found == 0 && filename != 0)
                        {
                            result = Gfx_LoadTgaImageResource(filename, g_chunkResourcePrefix,
                                                              (void *)&g_chunkResourceLists,
                                                              (void *)&g_chunkResourceCounts);
                            ((volatile ChunkTextureNode *)texture)->resource_id = (uint32_t)result;
                            if (result != 0)
                            {
                                Gfx_CopyNamedPrimitiveDescriptor(&named, result);
                                bits = ((volatile uint32_t *)texture)[3];
                                ((volatile uint32_t *)&named)[3] = bits;
                                bits = ((volatile uint32_t *)texture)[4];
                                ((volatile uint32_t *)&named)[4] = bits;
                                bits = ((volatile uint32_t *)texture)[5];
                                ((volatile uint32_t *)&named)[5] = bits;
                                bits = ((volatile uint32_t *)texture)[6];
                                ((volatile uint32_t *)&named)[6] = bits;
                                bits = ((volatile uint32_t *)texture)[7];
                                ((volatile uint32_t *)&named)[7] = bits;
                                Gfx_NamedPrimitiveOpNative(
                                    &named, ((volatile ChunkTextureNode *)texture)->resource_id);
                            }
                        }
                        if (((volatile ChunkTextureNode *)texture)->resource_id == 0)
                        {
                            filename = ((volatile ChunkTextureNode *)texture)->owned_name;
                            if (filename != 0)
                                free(filename);
                            free(texture);
                        }
                        else
                        {
                            *g_chunkTextureAppendLink = texture;
                            g_chunkTextureAppendLink = &texture->next;
                        }
                    }
                    ChunkInput_Leave();
                }
                break;
            case 0x4000:
                while (ChunkInput_HasRemaining())
                {
                    item = ChunkInput_Enter();
                    if (item == 0x4100)
                    {
                        link = calloc(sizeof(ChunkResourceLink), 1);
                        ((volatile ChunkResourceLink *)link)->identifier = 0;
                        ((volatile ChunkResourceLink *)link)->resource_id = 0;
                        ((volatile ChunkResourceLink *)link)->next = 0;
                        primitive = (volatile GfxPrimitiveKind1Parameters *)
                                        g_chunkPrimitiveScratch.parameters;
                        polygon_count = &primitive->count12;
                        g_chunkPrimitiveScratch.flags = 0;
                        g_chunkPrimitiveScratch.scalar_bits = 0;
                        *polygon_count = 0;
                        primitive->count0 = 0;
                        while (ChunkInput_HasRemaining())
                        {
                            tag = ChunkInput_Enter();
                            switch (tag)
                            {
                            case 0x4110:
                            {
                                value = ChunkInput_ReadU32();
                                ((volatile ChunkResourceLink *)link)->identifier = value;
                                break;
                            }
                            case 0x4120:
                            {
                                value = ChunkInput_ReadU32();
                                primitive->count0 = value;
                                i = 0;
                                offset = 0;
                                if ((int32_t)value > 0)
                                    do
                                    {
                                        offset += 12;
                                        scalar = ChunkInput_ReadF32();
                                        *(volatile float *)((uint32_t)primitive->storage4 + offset -
                                                            12u) = scalar;
                                        scalar = ChunkInput_ReadF32();
                                        *(volatile float *)((uint32_t)primitive->storage4 + offset -
                                                            8u) = scalar;
                                        scalar = ChunkInput_ReadF32();
                                        *(volatile float *)((uint32_t)primitive->storage4 + offset -
                                                            4u) = scalar;
                                        ++i;
                                    } while ((int32_t)i < (int32_t)primitive->count0);
                                break;
                            }
                            case 0x4140:
                            {
                                value = ChunkInput_ReadU32();
                                *polygon_count = value;
                                i = 0;
                                offset = 0;
                                word_offset = 0;
                                carried_resource = 0;
                                if ((int32_t)value > 0)
                                    do
                                    {
                                        texture_id = ChunkInput_ReadU32();
                                        if (texture_id != 0)
                                        {
                                            found = g_chunkTextureHead;
                                            while (found != 0)
                                            {
                                                if (((volatile ChunkTextureNode *)found)
                                                        ->identifier == texture_id)
                                                {
                                                    carried_resource =
                                                        ((volatile ChunkTextureNode *)found)
                                                            ->resource_id;
                                                    break;
                                                }
                                                found = ((volatile ChunkTextureNode *)found)->next;
                                            }
                                        }
                                        *(volatile uint32_t *)((uint32_t)primitive->storage28 +
                                                               offset) = carried_resource;
                                        *(volatile uint32_t *)((uint32_t)primitive->storage16 +
                                                               word_offset) = 3;
                                        value = ChunkInput_ReadU32();
                                        *(volatile uint32_t *)((uint32_t)primitive->storage16 +
                                                               word_offset + 4u) = value;
                                        value = ChunkInput_ReadU32();
                                        *(volatile uint32_t *)((uint32_t)primitive->storage16 +
                                                               word_offset + 8u) = value;
                                        value = ChunkInput_ReadU32();
                                        *(volatile uint32_t *)((uint32_t)primitive->storage16 +
                                                               word_offset + 12u) = value;
                                        offset += 4;
                                        word_offset += 16;
                                        ++i;
                                    } while ((int32_t)i < (int32_t)(*polygon_count));
                                break;
                            }
                            case 0x4150:
                            {
                                i = 0;
                                offset = 0;
                                if ((int32_t)(*polygon_count) > 0)
                                    do
                                    {
                                        offset += 24;
                                        scalar = ChunkInput_ReadF32();
                                        *(volatile float *)((uint32_t)primitive->storage20 +
                                                            offset - 24u) = scalar;
                                        scalar = ChunkInput_ReadF32();
                                        *(volatile float *)((uint32_t)primitive->storage20 +
                                                            offset - 20u) = scalar;
                                        scalar = ChunkInput_ReadF32();
                                        *(volatile float *)((uint32_t)primitive->storage20 +
                                                            offset - 16u) = scalar;
                                        scalar = ChunkInput_ReadF32();
                                        *(volatile float *)((uint32_t)primitive->storage20 +
                                                            offset - 12u) = scalar;
                                        scalar = ChunkInput_ReadF32();
                                        *(volatile float *)((uint32_t)primitive->storage20 +
                                                            offset - 8u) = scalar;
                                        scalar = ChunkInput_ReadF32();
                                        *(volatile float *)((uint32_t)primitive->storage20 +
                                                            offset - 4u) = scalar;
                                        ++i;
                                    } while ((int32_t)i < (int32_t)(*polygon_count));
                                break;
                            }
                            }
                            ChunkInput_Leave();
                        }
                        result = Gfx_PrimitiveResourceOpNative(
                            (const GfxPrimitiveDescriptorView *)&g_chunkPrimitiveScratch, 0);
                        ((volatile ChunkResourceLink *)link)->resource_id = (uint32_t)result;
                        if (result != 0)
                        {
                            Gfx_AppendResourceId((uint32_t **)&g_chunkResourceLists.opaque8[1],
                                                 (int32_t *)&g_chunkResourceCounts.opaque8[1],
                                                 (uint32_t)result);
                            *g_chunkResourceAppendLink = link;
                            g_chunkResourceAppendLink = &link->next;
                        }
                        else
                            free(link);
                    }
                    else if (item == 0x4200)
                    {
                        link = calloc(sizeof(ChunkResourceLink), 1);
                        ((volatile ChunkResourceLink *)link)->identifier = 0;
                        ((volatile ChunkResourceLink *)link)->resource_id = 0;
                        ((volatile ChunkResourceLink *)link)->next = 0;
                        point = (volatile ChunkPointParameters *)g_chunkPointScratch.parameters;
                        ((volatile uint32_t *)point)[5] = 0x7f7fffffu;
                        ((volatile uint32_t *)point)[6] = 0x7f7fffffu;
                        while (ChunkInput_HasRemaining())
                        {
                            tag = ChunkInput_Enter();
                            if (tag == 0x4210)
                            {
                                value = ChunkInput_ReadU32();
                                ((volatile ChunkResourceLink *)link)->identifier = value;
                            }
                            else if (tag == 0x4220)
                            {
                                scalar = ChunkInput_ReadF32();
                                point->value28 = scalar;
                            }
                            else if (tag == 0x4230)
                            {
                                scalar = ChunkInput_ReadF32();
                                point->bounds[0] = scalar;
                                scalar = ChunkInput_ReadF32();
                                point->bounds[1] = scalar;
                            }
                            else if (tag == 0x8002)
                            {
                                point->channels[0] = (int32_t)(__int64)(ChunkInput_ReadF32() *
                                                                        g_chunkPointChannelScale);
                                point->channels[1] = (int32_t)(__int64)(ChunkInput_ReadF32() *
                                                                        g_chunkPointChannelScale);
                                point->channels[2] = (int32_t)(__int64)(ChunkInput_ReadF32() *
                                                                        g_chunkPointChannelScale);
                            }
                            ChunkInput_Leave();
                        }
                        result = Gfx_PrimitiveResourceOpNative(
                            (const GfxPrimitiveDescriptorView *)&g_chunkPointScratch, 0);
                        ((volatile ChunkResourceLink *)link)->resource_id = (uint32_t)result;
                        if (result != 0)
                        {
                            Gfx_AppendResourceId((uint32_t **)&g_chunkResourceLists.opaque8[1],
                                                 (int32_t *)&g_chunkResourceCounts.opaque8[1],
                                                 (uint32_t)result);
                            *g_chunkResourceAppendLink = link;
                            g_chunkResourceAppendLink = &link->next;
                        }
                        else
                            free(link);
                    }
                    ChunkInput_Leave();
                }
                break;
            case 0x5000:
                if (g_chunkOmitSecondary != 1)
                {
                    while (ChunkInput_HasRemaining())
                    {
                        if (ChunkInput_Enter() == 0x5100)
                        {
                            Gfx_CopySecondaryResourceDescriptor(
                                (GfxSecondaryDescriptor *)&g_chunkSecondaryScratch, 0);
                            g_chunkSecondaryScratch.opaque36 = 0;
                            ((volatile uint32_t *)&g_chunkSecondaryScratch)[0] = 0;
                            ((volatile uint32_t *)&g_chunkSecondaryScratch)[2] = 0;
                            ((volatile uint32_t *)&g_chunkSecondaryScratch)[1] = 0;
                            ((volatile uint32_t *)&g_chunkSecondaryScratch)[3] = 0;
                            ((volatile uint32_t *)&g_chunkSecondaryScratch)[4] = 0;
                            ((volatile uint32_t *)&g_chunkSecondaryScratch)[6] = 0;
                            ((volatile uint32_t *)&g_chunkSecondaryScratch)[5] = 0;
                            ((volatile uint32_t *)&g_chunkSecondaryScratch)[7] = 0;
                            ((volatile uint32_t *)&g_chunkSecondaryScratch)[8] = 0;
                            while (ChunkInput_HasRemaining())
                            {
                                tag = ChunkInput_Enter();
                                switch (tag)
                                {
                                case 0x5110:
                                    value = ChunkInput_ReadU32();
                                    mapped = g_chunkResourceLinks;
                                    while (mapped != 0)
                                    {
                                        if (((volatile ChunkResourceLink *)mapped)->identifier ==
                                            value)
                                        {
                                            g_chunkSecondaryScratch.opaque36 =
                                                ((volatile ChunkResourceLink *)mapped)->resource_id;
                                            break;
                                        }
                                        mapped = ((volatile ChunkResourceLink *)mapped)->next;
                                    }
                                    break;
                                case 0x5120:
                                    scalar = ChunkInput_ReadF32();
                                    *(volatile double *)&g_chunkSecondaryScratch.opaque_prefix[0] =
                                        (double)scalar;
                                    scalar = ChunkInput_ReadF32();
                                    *(volatile double *)&g_chunkSecondaryScratch.opaque_prefix[2] =
                                        (double)scalar;
                                    scalar = ChunkInput_ReadF32();
                                    *(volatile double *)&g_chunkSecondaryScratch.opaque_prefix[4] =
                                        (double)scalar;
                                    break;
                                case 0x5130:
                                    g_chunkSecondaryScratch.opaque24.words[0] =
                                        (uint32_t)(__int64)ChunkInput_ReadF32();
                                    g_chunkSecondaryScratch.opaque24.words[1] =
                                        (uint32_t)(__int64)ChunkInput_ReadF32();
                                    g_chunkSecondaryScratch.opaque24.words[2] =
                                        (uint32_t)(__int64)ChunkInput_ReadF32();
                                    break;
                                }
                                ChunkInput_Leave();
                            }
                            result = Gfx_SecondaryResourceOpNative(
                                (const GfxSecondaryDescriptor *)&g_chunkSecondaryScratch, 0);
                            if (result != 0)
                                Gfx_AppendResourceId((uint32_t **)&g_chunkResourceLists.opaque8[0],
                                                     (int32_t *)&g_chunkResourceCounts.opaque8[0],
                                                     (uint32_t)result);
                        }
                        ChunkInput_Leave();
                    }
                }
                break;
            }
            ChunkInput_Leave();
        }
        break;
    }
    ChunkInput_Leave();
}
