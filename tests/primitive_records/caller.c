#include "geputget.h"
#include "graphics_mesh_reader.h"
#include "graphics_chunk_parser_views.h"
#include "platform.h"

GfxImageResourceListsView __cdecl Gfx_LoadLegacyBinaryMesh(const uint8_t *cursor,
    uint32_t unused_a, uint32_t unused_b, const char *prefix);
int32_t Gfx_PrimitiveResourceOpNative(const GfxPrimitiveDescriptorView *, int32_t);
void Gfx_CopyPrimitiveDescriptor(GfxPrimitiveDescriptorView *, int32_t);
void Gfx_FreePrimitiveOwnedFields(GfxPrimitiveDescriptorView *);

static uint32_t lines[10];
static uint32_t mesh[] = {1, 1, 0, 17, 23, 42, 0, 0};

int main(void)
{
    GfxImageResourceListsView lists;
    GfxPrimitiveDescriptorView seed, copy, *stored;
    void *previous;
    GfxPrimitiveKind1Parameters *parameters;
    uint32_t *ids;

    g_nativeLineControl.records = lines;
    g_nativeLineControl.capacity = 10;
    g_nativeLineControl.opaque_prefix[0] = 8;
    lists = Gfx_LoadLegacyBinaryMesh((const uint8_t *)mesh, 0, 0, "");
    ids = (uint32_t *)lists.opaque8[1];
    if (!ids || ids[0] != 8 || ids[1] || !lines[8])
        ExitProcess(41);
    stored = (GfxPrimitiveDescriptorView *)lines[8];
    if (stored->kind != 1 || !stored->parameters || stored->owned_parameters == stored->parameters)
        ExitProcess(43);
    Gfx_CopyPrimitiveDescriptor(&copy, 8);
    if (!copy.owned_parameters || copy.owned_parameters != copy.parameters)
        ExitProcess(42);
    parameters = (GfxPrimitiveKind1Parameters *)copy.parameters;
    if (copy.kind != 1 || copy.parameters == stored->parameters ||
        parameters->count0 != 1 || parameters->count12 != 0 ||
        !parameters->storage4 || copy.owned_auxiliary[0] != parameters->storage4)
        ExitProcess(44);
    if (Gfx_PrimitiveResourceOpNative(0, 8) || lines[8] ||
        g_nativeLineControl.opaque_prefix[0] != 8)
        ExitProcess(45);
    Gfx_FreePrimitiveOwnedFields(&copy);

    /* Kind 3 moves the old parameters to the clone and refreshes the source. */
    Gfx_CopyPrimitiveDescriptor(&seed, 2);
    if (Gfx_PrimitiveResourceOpNative(&seed, 8) != 8)
        ExitProcess(46);
    stored = (GfxPrimitiveDescriptorView *)lines[8];
    previous = stored->parameters;
    if (!previous || previous == seed.parameters)
        ExitProcess(47);
    Gfx_CopyPrimitiveDescriptor(&copy, 8);
    if (copy.kind != 3 || copy.parameters != previous || copy.owned_parameters != previous ||
        !stored->parameters || stored->parameters == previous || stored->owned_parameters != seed.parameters)
        ExitProcess(48);
    Gfx_FreePrimitiveOwnedFields(&seed);
    Gfx_FreePrimitiveOwnedFields(&copy);
    if (Gfx_PrimitiveResourceOpNative(0, 8) || lines[8])
        ExitProcess(49);
    return 0;
}