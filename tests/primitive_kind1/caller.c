#include "geputget.h"
#include <string.h>
#include <windows.h>

typedef struct GfxPrimitiveDescriptorView {
    void *name;
    uint32_t scalar_bits, flags;
    void *owned_name, *owned_parameters, *owned_auxiliary[6];
    uint32_t opaque44[2], kind;
    void *parameters;
} GfxPrimitiveDescriptorView;

typedef struct GfxPrimitiveKind1Parameters {
    uint32_t count0;
    void *storage4, *storage8;
    uint32_t count12;
    void *storage16, *storage20, *storage24, *storage28;
    uint32_t opaque32;
} GfxPrimitiveKind1Parameters;

void Gfx_CopyPrimitiveDescriptor(GfxPrimitiveDescriptorView *descriptor, int32_t id);
void Gfx_FreePrimitiveOwnedFields(GfxPrimitiveDescriptorView *descriptor);

static uint32_t vertices[] = { 1, 2, 3, 4, 5, 6 };
static uint32_t packed[] = { 2, 11, 12, 1, 13 };
static uint32_t pairs[] = { 10, 20, 30, 40, 50, 60 };
static uint32_t ids[] = { 27, 42 };
static GfxPrimitiveDescriptorView record;
static uint32_t slots[9];

static void check_copy(uint32_t *input_ids)
{
    GfxPrimitiveKind1Parameters input, *copy;
    GfxPrimitiveDescriptorView output;
    uint32_t *copied_ids;

    input.count0 = input.count12 = 2;
    input.storage4 = vertices;
    input.storage8 = input.storage24 = ids;
    input.storage16 = packed;
    input.storage20 = pairs;
    input.storage28 = input_ids;
    input.opaque32 = 0;
    record.kind = 1;
    record.parameters = &input;
    Gfx_CopyPrimitiveDescriptor(&output, 8);
    copy = (GfxPrimitiveKind1Parameters *)output.parameters;
    if (!copy || copy == &input || copy != output.owned_parameters || !copy->storage28)
        ExitProcess(41);
    copied_ids = (uint32_t *)copy->storage28;
    if (input_ids ? (copied_ids == ids || memcmp(copied_ids, ids, sizeof(ids))) :
        (copied_ids[0] || copied_ids[1]))
        ExitProcess(42);
    if (copy->storage8 || copy->storage24 || copy->opaque32 ||
        copy->storage4 == vertices || memcmp(copy->storage4, vertices, sizeof(vertices)) ||
        copy->storage16 == packed || memcmp(copy->storage16, packed, sizeof(packed)) ||
        copy->storage20 == pairs || memcmp(copy->storage20, pairs, sizeof(pairs)))
        ExitProcess(43);
    if (output.owned_auxiliary[0] != copy->storage4 || output.owned_auxiliary[1] ||
        output.owned_auxiliary[2] != copy->storage16 || output.owned_auxiliary[3] != copy->storage20 ||
        output.owned_auxiliary[4] || output.owned_auxiliary[5] != copy->storage28)
        ExitProcess(44);
    Gfx_FreePrimitiveOwnedFields(&output);
}

int main(void)
{
    slots[8] = (uint32_t)&record;
    g_nativeLineControl.records = slots;
    g_nativeLineControl.capacity = 9;
    check_copy(ids);
    check_copy(0);
    return 0;
}
