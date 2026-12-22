"""Extract graphics resource records with file offsets and native list pointers."""
from pathlib import Path
import sys

FUNCTIONS = ('Gfx_LoadFileBuffer', 'Gfx_LoadLegacyImageResource', 'Gfx_LoadTgaImageResource',
             'Gfx_HashResourceName', 'Gfx_InitResourceLists', 'Gfx_AppendResourceId',
             'Gfx_FreeResourceLists', 'Gfx_InitPairStorageControl', 'Gfx_InsertNamePair',
             'Gfx_GrowNamePairs', 'Gfx_ShrinkNamePairs', 'Gfx_RemoveNamePair',
             'Gfx_FindNamePair', 'Gfx_FindNamedResource', 'Gfx_GrowPointerTable', 'Gfx_NextOccupiedResourceId',
             'Gfx_NextSecondaryResourceId', 'Gfx_NextLineResourceId', 'Gfx_NextNamedResourceId',
             'Gfx_NextImageResourceId', 'Gfx_SpriteImageOpNative')


def generate(source, ids, walk):
    text = source.read_text() + "\n" + walk.read_text()

    def body(name):
        start = text.index('{', text.index('@original Gfx_' + name + ' ('))
        return text[start+1:text.index('\n}', start)]

    # Only pointer cells widen. Index arithmetic and the signed limit stay 32-bit.
    growth = body('GrowPointerTable').replace('GfxPointerTable', 'RdResourceTable')
    growth = growth.replace('uint32_t *', 'uintptr_t *').replace('sizeof(uint32_t)', 'sizeof(uintptr_t)')
    growth = growth.replace('volatile uint32_t value', 'volatile uintptr_t value')
    growth = growth.replace('    /* Publish first, even if malloc fails. Both loop bounds can then change. */',
                            '    if (capacity > 0x7fffffffu - INCREMENT || (size_t)capacity + INCREMENT > (size_t)-1 / sizeof(uintptr_t)) return 0;')
    growth = growth.replace('    for (index = 0;', '    if (!table->records) { table->records = old; return 0; }\n    for (index = 0;')
    traversal = body('NextOccupiedResourceId').replace('uint32_t *', 'uintptr_t *')
    forwards = []
    for kind in ('Secondary', 'Line', 'Named', 'Image'):
        forward = body('Next' + kind + 'ResourceId').replace('&g_native'+kind+'Control', 'control')
        forwards.append('int32_t rd_next_' + kind.lower() + '(int32_t current, const RdResourceTable *control) {' +
                        forward.replace('Gfx_NextOccupiedResourceId', 'rd_next_occupied') + '\n}')
    # Sprite strings and atlas leaves are owned by C++. Reuse the C slot selector.
    image = body('SpriteImageOpNative')
    select = image[image.index('    if (descriptor'):image.index('    slot =')]
    select += image[image.index('    if (!descriptor)'):image.index('        Gfx_FreeBytes(g_nativeImageRecords')]
    select = select.replace('descriptor', 'present').replace('g_nativeNextImageId', 'table->cursor')
    select = select.replace('g_nativeImageCapacity', 'table->capacity').replace('g_nativeImageRecords', 'table->records')
    select = select.replace('GfxSpriteDescriptor *volatile *records', 'const uintptr_t *records')
    select = select.replace('Gfx_GrowPointerTable((GfxPointerTable *)&g_nativeImageControl);',
                            'if (!rd_table_grow(table)) return 0;')

    def layout(name):
        code = body(name)
        code = code[code.index('    bytes = file;'):code.index('    image_id =')]
        for line in ['Gfx_FreeBytes(file);', 'Gfx_CopyNamedPrimitiveDescriptor(&primitive, 0);',
                     'Gfx_CreateSpriteDescriptor(&image, 0);', 'sprite->words[0] = (uint32_t)name;']:
            code = code.replace(line, '')
        # Preserve the 32-bit pixel offset without storing a truncated host pointer.
        code = code.replace('(uint32_t)file + ', '')
        for index, field in [(1, 'width'), (2, 'height'), (4, 'offset'), (5, 'stride')]:
            code = code.replace(f'sprite->words[{index}]', f'out->{field}')
        return code

    path = body('LoadFileBuffer')
    path = path[path.index('    strcpy'):path.index('    file = _open')]
    packet = body('LoadTgaImageResource')
    packet = packet[packet.index('    *(volatile uint32_t *)packet'):packet.index('    named_id =')]
    packet = packet.replace('named->prefix.parameters', 'packet')
    # A string_view need not have a terminator. Check before each unrolled read.
    hash_code = body('HashResourceName').replace('symbol = *cursor;', 'if (!size--) return hash;\n        symbol = *cursor;')
    append = ids.read_text().split('void Gfx_AppendResourceId(', 1)[1].split('{', 1)[1].split('\n}', 1)[0]
    append = append.replace('uint32_t * volatile *live_records', 'void * volatile *live_records')
    append = append.replace('new_records = destination;', 'if (!destination) return 0;\n        new_records = destination;')
    # The Windows shrink routine reuses a 32-bit ID cell for an address.
    # Keep that address native and keep the actual IDs at 32 bits.
    shrink = body('ShrinkNamePairs').replace('uint32_t old_storage;', 'uintptr_t old_storage;')
    shrink = shrink.replace('(uint32_t)view->storage', '(uintptr_t)view->storage')
    shrink = shrink.replace('id = (uint32_t)malloc', 'output = (uint32_t *)malloc')
    shrink = shrink.replace('view->storage = (uint32_t *)id;', 'if (!output) return;\n    view->storage = (uint32_t *)output;')
    shrink = shrink.replace('output = (volatile uint32_t *)id;', '')
    shrink = shrink.replace('entry += 2;', 'if (remaining > 1) entry += 2;')
    grow = body('GrowNamePairs').replace('    table->storage =', '    if (!output) return;\n    table->storage =')
    grow = grow.replace('malloc(capacity * 16u)', 'malloc((size_t)capacity * 16u)')
    grow = grow.replace('if (!output) return;', 'if (!output) { control->failed = 1; return; }')
    init = body('InitPairStorageControl').replace('    for (offset', '    if (!view->storage) return NULL;\n    for (offset')
    named = body('FindNamedResource').replace('Gfx_HashResourceName(name)', 'rd_resource_hash(name, size)')
    named = named.replace('(GfxPairStorageControl *)&g_nativeNamedPairStorage', 'control')
    return f'''#include <rd/core/gfx/resource_c.h>
#include <stdlib.h>
#include <string.h>

int rd_table_grow(RdResourceTable *control) {{
{growth}
    return 1;
}}
int32_t rd_next_occupied(int32_t current, const RdResourceTable *control) {{
{traversal}
}}
{chr(10).join(forwards)}
int32_t rd_image_slot(RdResourceTable *table, int present, int32_t image_id) {{
{select}
    }}
    return image_id;
}}

int rd_resource_path(char path[256], const char *prefix, const char *filename) {{
    size_t n = strlen(filename);
    if (strlen(prefix) + (n > 64 ? 64 : n) >= 256) return 0;
{path}
    return 1;
}}

int rd_legacy_layout(const uint8_t *file, size_t size, RdImageLayout *out) {{
    const volatile uint8_t *bytes;
    uint32_t stride;
    int32_t high, low;
    if (size < 10) return 0;
{layout('LoadLegacyImageResource')}
    return 1;
}}

int rd_tga_layout(const uint8_t *file, size_t size, RdImageLayout *out) {{
    const volatile uint8_t *bytes;
    uint32_t id_bytes, palette_bits, palette_length, high, low, stride, product;
    if (size < 18) return 0;
{layout('LoadTgaImageResource')}
    return 1;
}}

void rd_resource_packet(uint32_t *packet, uint32_t image_id) {{
{packet}
}}

uint32_t rd_resource_hash(const char *name, size_t size) {{
{hash_code}
}}

#define Gfx_AllocBytes malloc
#define Gfx_FreeBytes free
#define GfxPairStorageControl RdNamePairs
#define Gfx_InsertNamePair rd_pairs_insert
#define Gfx_ShrinkNamePairs rd_pairs_shrink
#define Gfx_FindNamePair rd_pairs_find
uint32_t *rd_pairs_init(RdNamePairs *control) {{
{init}
}}
static void Gfx_GrowNamePairs(RdNamePairs *control) {{
{grow}
}}
void rd_pairs_shrink(RdNamePairs *control) {{
{shrink}
}}
void rd_pairs_insert(uint32_t key, int32_t id, RdNamePairs *control) {{
    if (control->failed) return;
{body('InsertNamePair')}
}}
void rd_pairs_remove(uint32_t key, int32_t id, RdNamePairs *control) {{
{body('RemoveNamePair')}
}}
int32_t rd_pairs_find(uint32_t key, const RdNamePairs *control, uint32_t *found_index) {{
{body('FindNamePair')}
}}
int32_t rd_pairs_named(const char *name, size_t size, const RdNamePairs *control) {{
{named}
}}
void rd_resource_init(void **list_state, int32_t *count_state) {{
{body('InitResourceLists')}
}}
void rd_resource_free(void **list_state) {{
{body('FreeResourceLists')}
}}
int rd_resource_append(void **records, int32_t *count, uint32_t id) {{
    if (*count < 0 || *count > 0x7fffffff / 4 - 50) return 0;
{append}
    return 1;
}}
'''


if __name__ == '__main__':
    Path(sys.argv[4]).write_text(generate(*map(Path, sys.argv[1:4])))
