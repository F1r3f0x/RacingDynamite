#include "geputget.h"
#include "graphics_mesh_reader.h"
#include "graphics_chunk_parser_views.h"
#include "platform.h"
#include <string.h>

GfxImageResourceListsView __cdecl Gfx_LoadMeshByFormat(int32_t format,
    uint8_t *input, const double *position, const GfxSecondaryDescriptorTriple *offset,
    const char *prefix);

typedef struct GfxMeshSecondaryLists {
    uint32_t other[2];
    uint32_t *secondary_ids;
    uint32_t *source_ids;
} GfxMeshSecondaryLists;
typedef struct GfxMeshSecondaryCounts {
    int32_t other[2];
    int32_t secondary_count;
} GfxMeshSecondaryCounts;

void Gfx_TransformMeshSecondaryResources(GfxMeshSecondaryLists *, GfxMeshSecondaryCounts *,
    const double *, const GfxSecondaryDescriptorTriple *);
int32_t Gfx_SecondaryResourceOpNative(const GfxSecondaryDescriptor *, int32_t);

static uint32_t slots[6], lines[10];
static uint32_t mesh[] = {1, 1, 0, 0, 0, 0, 0, 0};
static uint8_t empty[6] = {0x4d, 0x4d, 6};
static const double position[] = {2.75, -1.5, 0.0625};
static const GfxSecondaryDescriptorTriple offset = {{0xffffffff, 11, 21}};

int main(void)
{
    GfxImageResourceListsView lists;
    GfxSecondaryDescriptor *descriptor;
    GfxMeshSecondaryLists update = {0};
    GfxMeshSecondaryCounts counts = {0};
    static const double doubled[] = {5.5, -3.0, 0.125};
    uint32_t *ids;
    g_nativeLineControl.records = lines;
    g_nativeLineControl.capacity = 10;
    g_nativeLineControl.opaque_prefix[0] = 8;
    g_nativeSecondaryControl.records = slots;
    g_nativeSecondaryControl.capacity = 6;
    g_nativeSecondaryControl.opaque_prefix[0] = 2;
    g_nativeSecondaryDefaultWords[10] = 0xfeedbeef;
    lists = Gfx_LoadMeshByFormat(3, (uint8_t *)mesh, position, &offset, "");
    ids = (uint32_t *)lists.opaque8[0];
    if (!ids || ids[0] != 2 || ids[1])
        ExitProcess(41);
    if (!slots[2] || g_nativeSecondaryControl.opaque_prefix[0] != 3)
        ExitProcess(43);
    descriptor = (GfxSecondaryDescriptor *)(slots[2] + 52);
    if (memcmp(&descriptor->opaque24, &offset, sizeof(offset)))
        ExitProcess(42);
    if (memcmp(descriptor->opaque_prefix, position, sizeof(position)) ||
        descriptor->opaque36 != 8 || descriptor->opaque40 != 0xfeedbeef)
        ExitProcess(44);
    update.secondary_ids = ids;
    Gfx_TransformMeshSecondaryResources(&update, &counts, position, &offset);
    if (counts.secondary_count || update.secondary_ids != ids ||
        memcmp(descriptor->opaque_prefix, doubled, sizeof(doubled)) ||
        descriptor->opaque24.words[0] != 0xfffffffe ||
        descriptor->opaque24.words[1] != 22 || descriptor->opaque24.words[2] != 42 ||
        descriptor->opaque36 != 8 || descriptor->opaque40 != 0xfeedbeef)
        ExitProcess(46);
    lists = Gfx_LoadMeshByFormat(4, empty, position, &offset, "");
    ids = (uint32_t *)lists.opaque8[0];
    if (!ids || ids[0] || g_nativeSecondaryControl.opaque_prefix[0] != 3)
        ExitProcess(45);
    if (Gfx_SecondaryResourceOpNative(0, 2) || slots[2] ||
        g_nativeSecondaryControl.opaque_prefix[0] != 2)
        ExitProcess(47);
    return 0;
}