/* Exercise the linked format dispatcher, real scanner, sscanf and resource table. */
#include "geputget.h"
#include "graphics_text_mesh.h"
#include "graphics_chunk_parser_views.h"
#include "platform.h"
#include <stdio.h>
#include <string.h>

GfxImageResourceListsView __cdecl Gfx_LoadMeshByFormat(int32_t format,
    uint8_t *input, const double *position, const GfxSecondaryDescriptorTriple *offset,
    const char *prefix);

static uint32_t lines[16];
static unsigned profile;
static void check(int ok, int code)
{
    if (!ok) {
        printf("text mismatch %u %d\n", profile, code);
        fflush(stdout);
        ExitProcess(181);
    }
}

int main(void)
{
    static char *text[] = {
        "ignored\n3\n1 0 -2\n0 2.5 0\n0.5 1 -3\n9 1 0 2\n",
        "line\r\n\r\n1\r1 -2 0.25\r",
        "line\n2\n1 2 3\n4\n3 1 2 3\n4 5\n",
        "line\n2\n1 2 3\n4 X\n",
        "hidden\0line\n1\n1 2 3\n",
        "line\n4\n1 2 3\n", "line\n99\n", "line\n100\n", "line\n9999\n",
        "line\n10000\n", "line\n99999\n", "line\n100000\n"
    };
    static const unsigned vertices[] = {3, 1, 2, 2, 1};
    static const unsigned triangles[] = {2, 1, 3, 1, 1};
    static const float coordinates[][9] = {
        {1000, 0, -2000, 0, 2500, 0, 500, 1000, -3000},
        {1000, -2000, 250}, {1000, 2000, 3000, 4000, 3000, 1000},
        {1000, 2000, 3000, 4000, 2000, 3000}, {1000, 2000, 3000}
    };
    static const int32_t a[4] = {3,1,0,2};
    static const int32_t b[8] = {3,1,2,3,3,5,2,3};
    g_nativeLineControl.capacity = 16;
    g_nativeLineControl.opaque_prefix[0] = 8;
    g_nativeLineControl.records = lines;
    for (profile=0; profile<sizeof(text)/sizeof(*text); ++profile) {
        GfxImageResourceListsView r;
        GfxPrimitiveDescriptorView *p;
        GfxPrimitiveKind1Parameters *q;
        uint32_t *ids;
        r = Gfx_LoadMeshByFormat(1, (uint8_t *)text[profile], NULL, NULL, "");
        ids = (uint32_t *)r.opaque8[1];
        check(!r.opaque0 && !r.named_ids && !r.opaque8[0] && !r.image_ids, 1);
        if (profile >= 5) {
            check(!ids && g_nativeLineControl.opaque_prefix[0] == 13 && !lines[13], 2);
            continue;
        }
        check(ids && ids[0] == profile+8 && ids[1] == 0, 3);
        p = (GfxPrimitiveDescriptorView *)lines[profile+8];
        check(p && p->kind == 1 && p->parameters, 4);
        q = p->parameters;
        check(q->count0 == vertices[profile] && q->count12 == triangles[profile], 5);
        check(q->storage4 && !memcmp(q->storage4, coordinates[profile], 12*vertices[profile]), 6);
        if (!profile) check(q->storage16 && !memcmp(q->storage16, a, sizeof(a)), 7);
        if (profile==2) check(q->storage16 && !memcmp(q->storage16, b, sizeof(b)), 8);
    }
    puts("text scenarios 12");
    return 0;
}
