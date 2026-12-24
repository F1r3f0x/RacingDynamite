"""Extract graphics resource records with file offsets and native list pointers."""
from pathlib import Path
import re
import sys
from textwrap import dedent, indent

FUNCTIONS = ('Gfx_InitSecondaryDefaultWords', 'Gfx_CopySecondaryResourceDescriptor',
             'Gfx_SecondaryResourceOpNative', 'Gfx_StoreSecondaryResourceDescriptor',
             'Gfx_LoadSecondaryResourceDescriptor', 'Gfx_TransformMeshSecondaryResources',
             'Gfx_ClearSecondarySlotNative',
             'Gfx_CopyParameterChainSlots', 'Gfx_CopyPrimitiveKind2Parameters',
             'Gfx_CopyPrimitiveKind3Parameters', 'Gfx_CopyPrimitiveKind4Parameters',
             'Gfx_InitPrimitiveLineControl', 'Gfx_CopyPrimitiveKind1Parameters', 'Gfx_PrimitiveResourceOpNative',
             'Gfx_InitPrimitiveKind1', 'Gfx_InitPrimitiveKind2', 'Gfx_InitPrimitiveKind3',
             'Gfx_InitPrimitiveKind4', 'Gfx_InitPrimitiveKind5', 'Gfx_InitPrimitiveKind1Capacity',
             'Gfx_CopyPrimitiveDescriptor', 'Gfx_FreePrimitiveCurrentFields', 'Gfx_FreePrimitiveOwnedFields',
             'Gfx_LoadLegacyBinaryMesh', 'Gfx_AllocBytes', 'Gfx_FreeBytes',
             'Gfx_ConvertRgb24To565', 'Gfx_InitResourceSquares', 'Gfx_FindNearestResourceColor',
             'Gfx_BuildResourceColorCube', 'Gfx_LoadFileBuffer', 'Gfx_LoadLegacyImageResource', 'Gfx_LoadTgaImageResource',
             'Gfx_HashResourceName', 'Gfx_InitResourceLists', 'Gfx_AppendResourceId',
             'Gfx_FreeResourceLists', 'Gfx_InitPairStorageControl', 'Gfx_InsertNamePair',
             'Gfx_GrowNamePairs', 'Gfx_ShrinkNamePairs', 'Gfx_RemoveNamePair',
             'Gfx_FindNamePair', 'Gfx_FindNamedResource', 'Gfx_GrowPointerTable', 'Gfx_NextOccupiedResourceId',
             'Gfx_NextSecondaryResourceId', 'Gfx_NextLineResourceId', 'Gfx_NextNamedResourceId',
             'Gfx_NextImageResourceId', 'Gfx_SpriteImageOpNative',
             'Gfx_InitSpriteHandles', 'Gfx_SpriteHandleOpNative', 'Gfx_InitDefaultSpriteDescriptor',
             'Gfx_CreateSpriteDescriptor', 'Gfx_CopySpriteDescriptor', 'Gfx_FreeSpriteDescriptor',
             'Gfx_InitSpritePackingState', 'Gfx_LinkSpritePackingNode', 'Gfx_FindSpritePackingGap',
             'Gfx_AllocAlignedBytes', 'Gfx_FreeAlignedBytes', 'Gfx_AddSpritePackingPage',
             'Gfx_AddSpritePackingBucket', 'Gfx_AssignSpritePackingStorage',
             'Gfx_ReleaseSpritePackingStorage', 'Gfx_CopySpriteDescriptorPixels',
             'Gfx_InitNamedPrimitiveDefault', 'Gfx_CopyAllocatedString', 'Gfx_CopyPrimitiveParameters',
             'Gfx_CopyNamedPrimitiveDefault', 'Gfx_CopyNamedPrimitiveDescriptor',
             'Gfx_FreeNamedPrimitiveDescriptor', 'Gfx_NamedPrimitiveOpNative')


def primitives(text, body):
    yield '#include <math.h>'
    yield 'void *rd_primitive_alloc(uint32_t size) {' + body('AllocBytes') + '\n}'
    yield 'void rd_primitive_free(void *pointer) {' + body('FreeBytes') + '\n}'
    for line in text.splitlines():
        if line.startswith(('const float g_primitiveProjection', 'const double g_primitiveProjection',
                            'extern const float g_binaryMesh')):
            yield 'static ' + line.removeprefix('extern ')
    yield from parameter_chains(body)
    def adapt(code):
        return (code.replace('GfxPrimitiveDescriptorView', 'RdPrimitive')
                .replace('GfxPrimitiveKind1Parameters', 'RdMeshParameters')
                .replace('GfxPrimitiveKind2Parameters', 'RdPrimitiveTwo')
                .replace('GfxPrimitiveKind4Parameters', 'RdPrimitiveFour')
                .replace('Gfx_AllocBytes', 'rd_primitive_alloc').replace('Gfx_FreeBytes', 'rd_primitive_free'))

    for selection, suffix in [('owned', 'OwnedFields'), ('current', 'CurrentFields')]:
        free = adapt(body('FreePrimitive' + suffix))
        free = free.replace('(void *)((volatile uint32_t *)view->parameters)[3]',
                            '((volatile RdPrimitiveFive *)view->parameters)->current')
        free = '\n    release_chain(&descriptor->chain);' + free
        yield f'void rd_primitive_free_{selection}(RdPrimitive *descriptor) {{' + free + '\n}'

    for kind in ('1', '2', '3', '4', '5', '1Capacity'):
        code = adapt(body('InitPrimitiveKind' + kind))
        if kind in ('1', '5'):
            # These routines zero every 32-bit slot including pointer fields.
            # Use typed zeroes for the widened structures.
            layout = 'RdMeshParameters' if kind == '1' else 'RdPrimitiveFive'
            code = code.replace('volatile uint32_t *parameters;', f'volatile {layout} *parameters;')
            code = code[:code.index('    parameters =')] + f"""
    parameters = rd_primitive_alloc(sizeof(*parameters));
    if (!parameters) return 0;
    *parameters = ({layout}){{0}};
""" + code[code.index('    name = view->name;'):]
            code = code.replace('(void *)((volatile uint32_t *)view->parameters)[4]', 'parameters->owned')
        else:
            alloc = next(line for line in code.splitlines() if 'parameters = ' in line and 'rd_primitive_alloc' in line)
            size = 'sizeof(RdPrimitiveThree)' if kind == '3' else 'sizeof(*parameters)'
            if kind == '3':
                code = code.replace('volatile uint32_t *parameters;', 'volatile RdPrimitiveThree *parameters;')
                code = code.replace('parameters[8] = 0;', 'parameters->links = NULL;')
                code = code.replace('parameters[', 'parameters->words[')
            code = code.replace(alloc, f'    parameters = rd_primitive_alloc({size});\n    if (!parameters) return 0;')
        if kind == '1Capacity':
            code = code.replace('    cursor = (volatile uint32_t *)parameters->storage16;', """
    parameters->vertex_capacity = parameters->count0;
    parameters->triangle_capacity = parameters->count12 * 2u / 3u;
    if (!parameters->storage4 || !parameters->storage8 || !parameters->storage16 ||
        !parameters->storage20 || !parameters->storage24 || !parameters->storage28) {
        view->parameters = (void *)parameters;
        rd_primitive_free_current(descriptor);
        view->parameters = NULL;
        return 0;
    }
    cursor = (volatile uint32_t *)parameters->storage16;""")
        extra = ', int32_t count' if kind == '1Capacity' else ''
        yield f'static int Gfx_InitPrimitiveKind{kind}(RdPrimitive *descriptor{extra}) {{' + code + '\n    return 1;\n}'

    copy = body('CopyPrimitiveDescriptor')
    default = copy[copy.index('        if (id == 0)'):copy.index('        return;')]
    yield """int rd_primitive_default(RdPrimitive *descriptor, int32_t id) {
    descriptor->chain = (RdParameterCopies){0};
    if (id < 0 || id > 7) id = 0;
""" + default.replace('Gfx_Init', 'return Gfx_Init') + '}'

    load = body('LoadLegacyBinaryMesh')
    select = load[load.index('        template_id ='):load.index('        Gfx_CopyPrimitiveDescriptor')]
    yield """int rd_mesh_template(RdPrimitive *descriptor, int32_t vertices, int32_t faces) {
    int32_t template_id;
    if (vertices < 0 || vertices >= 50000 || faces < 0) return 0;
""" + select + """
    // Each face needs six floats in storage20. Reject oversized records
    // before writing past the original preset allocation.
    if (!rd_primitive_default(descriptor, template_id)) return 0;
    RdMeshParameters *mesh = descriptor->parameters;
    if ((uint32_t)faces > mesh->triangle_capacity) {
        rd_primitive_free_owned(descriptor);
        return 0;
    }
    mesh->count0 = vertices;
    mesh->count12 = faces;
    return 1;
}"""
    vertex = load[load.index('            int32_t x = xyz'):load.index('            cursor += 20;')]
    vertex = vertex.replace('g_math3dUnitAndZero[0]', '1.0f').replace('uv[i][', 'uv[2*i+')
    # The x87 register retains the product through conversion to an integer.
    vertex = vertex.replace('texture[0] *', '(double)texture[0] *').replace('unit - texture[1]', '(double)unit - texture[1]')
    yield """int rd_mesh_vertex(RdMeshParameters *mesh, int32_t i, const int32_t xyz[3], const float texture[2],
                   int32_t *uv) {
    if (!(fabs((double)texture[0] * g_binaryMeshEncodeUv) < 2147483648.0) ||
        !(fabs((1.0 - texture[1]) * g_binaryMeshEncodeUv) < 2147483648.0)) return 0;
""" + vertex + """    return 1;
}"""
    face = load[load.index('            uint32_t index[3];'):load.index('            material = Gfx_FindNamedResource')]
    face = face.replace('            int32_t material;', '').replace('            cursor += 12;', '')
    face = face.replace('uv[index[corner]]', 'uv + 2u * index[corner]')
    yield """void rd_mesh_face(RdMeshParameters *mesh, int32_t i, const uint32_t indices[3], const int32_t *uv) {
""" + face + '}'


def parameter_chains(body):
    # Separate the original byte stream from its 32-bit next address. Use
    # native links for traversal, including a second copy of a copied chain.
    slots = body('CopyParameterChainSlots')
    slots = slots.replace('GfxChainNodePrefix', 'RdParameterNode')
    slots = slots.replace('Gfx_AllocBytes(length)', 'rd_primitive_alloc(length)')
    slots = slots.replace('((const volatile unsigned char *)node)[i]', 'node->data[i]')
    slots = slots.replace('        uint32_t length = node->bytes;', """
        if (slot_count < 3 || !node->bytes || node->bytes > 0x7fffffffu || !node->data) goto fail;
        slot_count -= 2;
        uint32_t length = node->bytes;""")
    slots = slots.replace('        *slot = (void *)copy;', '        if (!copy) goto fail;\n        *slot = (void *)copy;')
    yield """
void rd_free_parameter_slots(void **slots) {
    if (!slots) return;
    for (; *slots; slots += 2) rd_primitive_free(*slots);
}

int rd_copy_parameter_slots(const RdParameterNode *source, void **destination, size_t slot_count) {
    if (!destination || !slot_count) return 0;
""" + slots + """
    return 1;
fail:
    *slot = NULL;
    rd_free_parameter_slots(destination);
    *destination = NULL;
    return 0;
}

static void release_chain(RdParameterCopies *chain) {
    rd_free_parameter_slots(chain->slots);
    free(chain->slots);
    free(chain->nodes);
    *chain = (RdParameterCopies){0};
}

static int clone_chain(const RdParameterNode *source, RdParameterCopies *chain) {
    if (!source) return 1;
    const RdParameterNode *fast = source;
    size_t count = 0;
    for (const RdParameterNode *node = source; node; node = node->next) {
        ++count;
        fast = fast && fast->next ? fast->next->next : NULL;
        if (fast && fast == node->next) return 0;
    }
    if (count > ((size_t)-1 - 1) / 2) return 0;
    chain->nodes = calloc(count, sizeof(*chain->nodes));
    chain->slots = calloc(2*count + 1, sizeof(void *));
    if (!chain->nodes || !chain->slots ||
        !rd_copy_parameter_slots(source, chain->slots, 2*count + 1)) {
        release_chain(chain);
        return 0;
    }
    for (size_t i = 0; i < count; ++i, source = source->next) {
        chain->nodes[i] = (RdParameterNode){chain->slots[2*i], source->bytes,
                                           i+1 < count ? &chain->nodes[i+1] : NULL};
    }
    return 1;
}
"""
    layouts = [(2, 'RdPrimitiveTwo', 'links56', 60), (3, 'RdPrimitiveThree', 'links', 36),
               (4, 'RdPrimitiveFour', 'opaque41', 45)]
    for kind, layout, link, size in layouts:
        copy = body(f'CopyPrimitiveKind{kind}Parameters')
        # Only widen the record and move the sparse slots out of the fixed
        # parent allocation. Preserve the camera's scale and center updates.
        start = copy.index('        memcpy(allocation')
        end = copy.index('        Gfx_CopyParameterChainSlots' if kind == 2 else '        allocation = *output;')
        code = indent(dedent(copy[start:end]), '    ').replace(f'{size}u', 'sizeof(*input)')
        code = code.replace('parameters = *output;', 'volatile RdPrimitiveTwo *parameters = allocation;')
        yield f"""static void *clone_kind{kind}(const {layout} *input, RdParameterCopies *chain) {{
    if (!input) return NULL;
    {layout} *allocation = rd_primitive_alloc(sizeof(*input));
    if (!allocation) return NULL;
""" + ('    int32_t extent;\n    double tangent;\n' if kind == 2 else '') + code + f"""
    if (!clone_chain(input->{link}, chain)) {{
        free(allocation);
        return NULL;
    }}
    allocation->{link} = chain->nodes;
    return allocation;
}}"""


def instance_registry(body):
    # Keep the eleven payload words in order, with naturally aligned doubles
    # in the native record. The first 52 bytes are renderer workspace.
    def adapt(name):
        code = body(name)
        for old, new in [
            ('g_nativeSecondaryDefaultWords', 'registry->defaults'),
            ('g_nativeSecondaryControl', 'registry->table'),
            ('GfxPointerTable', 'RdResourceTable'),
            ('opaque_prefix[0]', 'cursor'), ('opaque_prefix[1]', 'high_water'),
            ('GfxSecondaryDescriptorTriple', 'uint32_t[3]'),
            ('GfxSecondaryDescriptor', 'RdInstance'), ('GfxSecondaryRecord', 'RdInstanceRecord'),
            ('descriptor.opaque_prefix', 'descriptor.position'), ('->opaque_prefix', '->position'),
            ('opaque24.words', 'rotation'), ('opaque24', 'rotation'),
            ('opaque36', 'primitive_id'), ('opaque40', 'flags'),
            ('Gfx_StoreSecondaryResourceDescriptor(', 'store_instance('),
            ('Gfx_LoadSecondaryResourceDescriptor(', 'load_instance('),
            ('Gfx_CopySecondaryResourceDescriptor(', 'rd_instance_copy(registry, '),
            ('Gfx_SecondaryResourceOpNative(', 'rd_instance_op(registry, '),
        ]:
            code = code.replace(old, new)
        return code

    init = adapt('InitSecondaryDefaultWords').replace('    return 0;', '')
    copy = adapt('CopySecondaryResourceDescriptor').replace(
        '((const RdInstanceRecord *volatile *)registry->table.records)[id]',
        '(const RdInstanceRecord *)registry->table.records[id]')
    op = adapt('SecondaryResourceOpNative').replace('volatile uint32_t *', 'volatile uintptr_t *')
    op = op.replace('Gfx_GrowPointerTable((RdResourceTable *)table);', 'if (!rd_table_grow(&registry->table)) return 0;')
    op = op.replace('(uint32_t)Gfx_AllocBytes(sizeof(RdInstanceRecord))', '(uintptr_t)calloc(1, sizeof(RdInstanceRecord))')
    op = op.replace('    store_instance(', """    if (!*slot) {
        if ((uint32_t)id < table->cursor) table->cursor = (uint32_t)id;
        return 0;
    }
    store_instance(""")
    clear = adapt('ClearSecondarySlotNative')
    # Windows increments capacity but drops the replacement pointer. Install
    # the expanded table so the selected slot and future IDs remain valid.
    start = clear.index('            uintptr_t allocation')
    end = clear.index('    offset =', start)
    clear = clear[:start] + """            if (!rd_table_grow(&registry->table)) return 0;
            table->high_water = (uint32_t)cursor;
        }
    }
    if (selected < 0 || selected >= table->capacity) return 0;
""" + clear[end:]
    clear = clear.replace('cursor = selected;', 'cursor = selected;\n        if (cursor < 0 || cursor > table->capacity) return 0;')
    clear = clear.replace('uint32_t offset;', 'uintptr_t offset;').replace('uint32_t value;', 'uintptr_t value;')
    clear = clear.replace('volatile uint32_t *', 'volatile uintptr_t *').replace('sizeof(uint32_t)', 'sizeof(uintptr_t)')
    clear = clear.replace('(uint32_t)selected *', '(uintptr_t)selected *')
    transform = adapt('TransformMeshSecondaryResources')
    transform = transform[transform.index('    const volatile uint32_t *delta'):]
    transform = transform.replace('        return;', '        return 1;')
    transform = transform.replace('    if (!existing)', '    if (!offset) return 0;\n    if (!existing)')
    transform = transform.replace('while (*source)', 'while (source_count && *source)').replace(
        'descriptor.primitive_id = *source++;', 'descriptor.primitive_id = *source++;\n                --source_count;')
    transform = transform.replace('while (*existing)', 'while (existing_count && *existing)').replace(
        '            rd_instance_copy(registry, &descriptor, (int32_t)*existing);',
        '            --existing_count;\n            rd_instance_copy(registry, &descriptor, (int32_t)*existing);')
    transform = transform.replace('Gfx_AppendResourceId(&lists->secondary_ids, &counts->secondary_count, (uint32_t)id);',
                                  """if (!id) return 0;
                if (!rd_resource_append(ids, count, (uint32_t)id)) {
                    rd_instance_op(registry, NULL, id);
                    return 0;
                }""")
    transform = transform.replace('Gfx_AppendResourceId(&lists->secondary_ids, &counts->secondary_count, 0);',
                                  'if (!rd_resource_append(ids, count, 0)) return 0;\n        --*count;')
    return f"""
typedef struct {{
    unsigned char workspace[52];
    struct {{
        uint32_t position[6], rotation[3], primitive_id, flags;
    }} descriptor;
}} RdInstanceRecord;
_Static_assert(sizeof(RdInstanceRecord) == 96, "stored instance layout");
_Static_assert(offsetof(RdInstance, flags) == 40, "instance payload layout");

void rd_instances_init(RdInstanceRegistry *registry) {{
    registry->table = (RdResourceTable){{0}};
{init}
}}
static void store_instance(RdInstanceRecord *record, const RdInstance *input) {{
{adapt('StoreSecondaryResourceDescriptor')}
}}
static void load_instance(RdInstance *output, const RdInstanceRecord *record) {{
{adapt('LoadSecondaryResourceDescriptor')}
}}
void rd_instance_copy(const RdInstanceRegistry *registry, RdInstance *output, int32_t id) {{
{copy}
}}
int32_t rd_instance_op(RdInstanceRegistry *registry, const RdInstance *descriptor, int32_t id) {{
{op}
}}
int rd_instance_clear(RdInstanceRegistry *registry, int32_t scan) {{
{clear}
    return 1;
}}
int rd_instances_transform(RdInstanceRegistry *registry, const uint32_t *source, size_t source_count,
                           const uint32_t *existing, size_t existing_count, const double *position,
                           const uint32_t *offset, void **ids, int32_t *count) {{
{transform}
    return 1;
}}
void rd_instances_destroy(RdInstanceRegistry *registry) {{
    RdResourceTable *table = &registry->table;
    for (int32_t id = rd_next_secondary(0, table); id > 0; id = rd_next_secondary(id, table))
        rd_instance_op(registry, NULL, id);
    free(table->records);
    rd_instances_init(registry);
}}
"""


def line_registry(body):
    init = body('InitPrimitiveLineControl').replace('g_nativeLineControl.opaque_prefix[0]', 'table->cursor')
    op = body('PrimitiveResourceOpNative')
    op = op[op.index('    if (!descriptor)'):op.index('    current =', op.index('    if (id == 0)'))]
    op = (op.replace('GfxPrimitiveDescriptorView', 'RdPrimitive')
          .replace('Gfx_FreePrimitiveCurrentFields', 'rd_primitive_free_current')
          .replace('table->opaque_prefix[0]', 'table->cursor')
          .replace('const volatile uint32_t *records', 'const volatile uintptr_t *records')
          .replace('Gfx_GrowPointerTable((GfxPointerTable *)table);', 'if (!rd_table_grow(table)) return 0;'))

    # Keep the original packed walk and ID loops. Copy float arrays as bytes so
    # 32-bit integer loads cannot alias native floats.
    mesh = body('CopyPrimitiveKind1Parameters')
    packed = mesh[mesh.index('    records ='):mesh.index('        /* Pairs use')]
    packed = packed.replace('Gfx_AllocBytes(words * 4u);', 'rd_primitive_alloc(words * 4u);\n        if (words && !allocation) goto fail;')
    packed = packed.replace('            words += packed[words] + 1u;', '''        {
            if (packed[words] != 3) goto fail;
            words += packed[words] + 1u;
        }''')
    ids = mesh[mesh.index('    /* IDs use'):mesh.index('    Gfx_CopyParameterChainSlots')]
    ids = ids.replace('Gfx_AllocBytes(records * 4u);', 'rd_primitive_alloc(records * 4u);\n        if (records && !allocation) goto fail;')
    ownership = body('CopyPrimitiveDescriptor')
    ownership = ownership[ownership.index('        output->owned_parameters ='):ownership.index('        next_owned +=')]
    ownership = ownership.replace('volatile GfxPrimitiveKind1Parameters', 'RdMeshParameters')
    return f"""
void rd_line_init(RdResourceTable *table) {{
    memset(table, 0, sizeof(*table));
{init}
}}

static RdMeshParameters *copy_mesh(const RdMeshParameters *input) {{
    if (!input || input->count0 >= 50000 || input->count12 > 100000 ||
        input->count0 > input->vertex_capacity || input->count12 > input->triangle_capacity ||
        (input->count0 && !input->storage4) || (input->count12 && !input->storage16)) return NULL;
    RdMeshParameters *block = calloc(1, sizeof(*block));
    if (!block) return NULL;
    RdMeshParameters **output = &block;
    const volatile uint32_t *packed, *src;
    volatile uint32_t *dst;
    uint32_t i, words, records;
    void *allocation;
    block->vertex_capacity = block->count0 = input->count0;
    block->triangle_capacity = block->count12 = input->count12;
    if (input->count0) {{
        uint32_t bytes = input->count0 * 12u;
        block->storage4 = rd_primitive_alloc(bytes);
        if (!block->storage4) goto fail;
        memcpy(block->storage4, input->storage4, bytes);
    }}
{packed}
        if (input->storage20 && words > records) {{
            uint32_t bytes = (words - records) * 8u;
            block->storage20 = rd_primitive_alloc(bytes);
            if (!block->storage20) goto fail;
            memcpy(block->storage20, input->storage20, bytes);
        }}
    }}
{ids}
    return block;
fail:
    rd_primitive_free_current(&(RdPrimitive){{.kind = 1, .parameters = block}});
    return NULL;
}}

static int clone_primitive(RdPrimitive *output, const RdPrimitive *source) {{
    char *name;
    Gfx_CopyAllocatedString(source->name, &name);
    if (source->name && !name) return 0;
    *output = *source;
    output->chain = (RdParameterCopies){{0}};
    output->owned_name = output->name = name;
    switch (source->kind) {{
    case 1: {{
        const RdMeshParameters *input = source->parameters;
        RdMeshParameters *mesh = copy_mesh(input);
        if (!mesh) goto fail;
        output->parameters = mesh;
{ownership}
        if (!clone_chain(input->opaque32, &output->chain)) {{
            rd_primitive_free_owned(output);
            return 0;
        }}
        mesh->opaque32 = output->chain.nodes;
        return 1;
    }}
    case 2: output->parameters = clone_kind2(source->parameters, &output->chain); break;
    case 3: output->parameters = clone_kind3(source->parameters, &output->chain); break;
    case 4: output->parameters = clone_kind4(source->parameters, &output->chain); break;
    default: goto fail;
    }}
    if (source->parameters && !output->parameters) goto fail;
    output->owned_parameters = output->parameters;
    return 1;
fail:
    free(name);
    return 0;
}}

int rd_line_copy(const RdResourceTable *table, RdPrimitive *out, int32_t id) {{
    if (id <= 7 || id >= table->capacity) return rd_primitive_default(out, id);
    RdPrimitive *source = (RdPrimitive *)table->records[id];
    if (!source || source == out || !clone_primitive(out, source)) return 0;
    // The kind-3 caller publishes the new block back to the registry.
    if (source->kind == 3) {{
        void *original = source->parameters;
        RdParameterCopies chain = source->chain;
        source->parameters = source->owned_parameters = out->parameters;
        source->chain = out->chain;
        out->parameters = out->owned_parameters = original;
        out->chain = chain;
    }}
    return 1;
}}

int32_t rd_line_op(RdResourceTable *table, const RdPrimitive *descriptor, int32_t id) {{
    RdPrimitive *current;
    if (descriptor && id > 0 && id <= 7) return 0;
{op}
    // Finish all allocations before releasing a previous record.
    current = (RdPrimitive *)table->records[id];
    RdPrimitive *record = current ? current : malloc(sizeof(*record));
    RdPrimitive copy;
    if (!record || !clone_primitive(&copy, descriptor)) {{
        if (!current) {{
            free(record);
            if ((uint32_t)id < table->cursor) table->cursor = (uint32_t)id;
        }}
        return 0;
    }}
    if (current) rd_primitive_free_current(current);
    *record = copy;
    table->records[id] = (uintptr_t)record;
    return id;
}}

void rd_line_destroy(RdResourceTable *table) {{
    for (int32_t id = rd_next_line(7, table); id > 0; id = rd_next_line(id, table))
        rd_line_op(table, NULL, id);
    free(table->records);
    rd_line_init(table);
}}
"""


def color_resources(body):
    init = body('InitResourceSquares').replace('g_resourceSquareSpan', 'state->span')
    init = init.replace('g_resourceSquareTable', 'state->center')
    search = body('FindNearestResourceColor')
    # A valid squared byte distance is always less than the starting
    # threshold. Remove the x86 stack read used for a corrupt table.
    search = '    int32_t best_index = 0;\n' + search[search.index('    int32_t best_distance'):]
    search = search.replace('    /* Keep the last cursor in the fallback slot for a repeated call. */', '')
    search = search.replace('    (void)output_slot;', '').replace('g_resourceSquareTable', 'state->center')
    search = search.replace('Gfx_ResourceDistance(scan.table, scan.component, sample)',
                            '(uint32_t)scan.table[scan.component - sample]')
    cube = body('BuildResourceColorCube').replace('Gfx_InitResourceSquares()', 'rd_resource_squares(state)')
    cube = cube.replace('Gfx_FindNearestResourceColor(rgb, palette, output)', 'rd_resource_nearest(state, rgb, palette)')
    # Signed pitches can step backwards. Preserve x86 byte order on odd
    # addresses without using an unaligned uint16_t store.
    pack = body('ConvertRgb24To565')
    pack = pack.replace('volatile uint16_t *pixel = (volatile uint16_t *)destination;', 'uint8_t *pixel = destination;')
    pack = pack.replace('*pixel++ = (uint16_t)', 'uint16_t packed = (uint16_t)')
    pack = pack.replace('rgb += 3;', '*pixel++ = (uint8_t)packed;\n                *pixel++ = (uint8_t)(packed >> 8);\n                rgb += 3;')
    pack = pack.replace('(uint32_t)source_pitch', '(uintptr_t)(intptr_t)source_pitch')
    pack = pack.replace('(uint32_t)count', '(uintptr_t)(intptr_t)count')
    return f"""void rd_resource_squares(RdResourceSquares *state) {{
{init}
}}
int32_t rd_resource_nearest(const RdResourceSquares *state, const int32_t target_rgb[3], const uint8_t *palette) {{
{search}
}}
void rd_resource_cube(RdResourceSquares *state, const uint8_t *palette, uint8_t *output) {{
{cube}
}}
void rd_resource_rgb565(const uint8_t *source, int32_t width, int32_t height, int32_t source_pitch,
                        uint8_t *destination, int32_t destination_pitch) {{
{pack}
}}"""


def named_registry(body):
    # Widen only addresses. Each image import owns its tables and default.
    init = body('InitNamedPrimitiveDefault')
    init = init[init.index('    volatile uint32_t *packet;'):]
    init = init.replace('Gfx_InitPairStorageControl((GfxPairStorageControl *)&g_nativeNamedPairStorage);',
                        'if (!rd_pairs_init(&registry->names)) return 0;')
    init = init.replace('g_nativeSpriteDefaultName', '"default"').replace('g_nativeNamedControl.opaque_prefix[0]', 'registry->table.cursor')
    init = init.replace('    /* Publish the unchecked allocation before writing the packet. */', '')
    init = init.replace('    record->parameters =',
                        '    if (!packet) { rd_named_destroy(registry); return 0; }\n    record->parameters =')
    init = init.replace('record->', 'registry->fallback.prefix.').replace('return (uint32_t *)packet;', 'return 1;')

    string = body('CopyAllocatedString').replace('return;', 'return 0;')
    string = string.replace('    for (i = 0;', '    if (!copy) return 0;\n    for (i = 0;')
    params = body('CopyPrimitiveParameters')
    params = params.replace('step = *(const volatile uint32_t *)(source + length);',
                            'memcpy(&step, (const void *)(source + length), sizeof(step));')
    params = params.replace('    for (i = 0;', '    if (!copy) return 0;\n    for (i = 0;')

    def adapt(code):
        return (code.replace('GfxNamedPrimitiveDescriptor', 'RdNamedDescriptor')
                .replace('g_nativeNamedControl', 'registry->table')
                .replace('g_nativeNamedPrimitiveDefault', '&registry->fallback')
                .replace('const volatile uint32_t *)registry->table.records', 'const volatile uintptr_t *)registry->table.records')
                .replace('Gfx_CopyNamedPrimitiveDefault(descriptor)', 'copy_default(registry, descriptor)')
                .replace('Gfx_CopyNamedRecordBytes', 'copy_record')
                .replace('Gfx_HashResourceName(record->prefix.name)', 'rd_resource_hash(record->prefix.name, strlen(record->prefix.name))')
                .replace('Gfx_RemoveNamePair', 'rd_pairs_remove'))

    op = adapt(body('NamedPrimitiveOpNative'))
    op = op[op.index('    volatile uint32_t *slot;'):]
    op = op.replace('volatile uint32_t *slot;', 'volatile uintptr_t *slot;')
    op = op.replace('table->opaque_prefix[0]', 'table->cursor')
    op = op.replace('Gfx_GrowPointerTable((GfxPointerTable *)table);', 'if (!rd_table_grow(table)) return 0;')
    op = op.replace('volatile uint32_t *records', 'volatile uintptr_t *records')
    op = op.replace('volatile uint32_t *)table->records', 'volatile uintptr_t *)table->records')
    op = op.replace('(uint32_t)Gfx_AllocBytes(sizeof(*record))', '(uintptr_t)Gfx_AllocBytes(sizeof(*record))')
    op = op.replace('    copy_record(record, descriptor);', '    if (!record) goto fail;\n    copy_record(record, descriptor);')
    op = op.replace('    hash = rd_resource_hash(record->prefix.name, strlen(record->prefix.name));\n    Gfx_InsertNamePair(hash, id, names);',
                    '    if (!record->prefix.name) goto fail;')
    op = op.replace('    return id;', """    if (descriptor->prefix.parameters && !record->prefix.parameters) {
        free((void *)record->prefix.name);
        goto fail;
    }
    record->owned_name = record->owned_parameters = NULL;
    hash = rd_resource_hash(record->prefix.name, strlen(record->prefix.name));
    Gfx_InsertNamePair(hash, id, names);
    if (names->failed) {
        rd_named_op(registry, NULL, id, 0);
        return 0;
    }
    return id;
fail:
    free((void *)*slot);
    *slot = 0;
    if (table->cursor > (uint32_t)id) table->cursor = (uint32_t)id;
    return 0;""")
    return f'''int rd_named_init(RdNamedRegistry *registry) {{
    memset(registry, 0, sizeof(*registry));
{init}
}}
static uint32_t Gfx_CopyAllocatedString(const char *source, char **destination) {{
{string}
}}
static uint32_t Gfx_CopyPrimitiveParameters(const uint32_t *parameters, uint32_t **destination) {{
{params}
}}
static void copy_record(volatile RdNamedDescriptor *to, const RdNamedDescriptor *from) {{
    *to = *from;
}}
static const char *copy_default(const RdNamedRegistry *registry, RdNamedDescriptor *descriptor) {{
{adapt(body('CopyNamedPrimitiveDefault'))}
}}
static void copy_named(const RdNamedRegistry *registry, RdNamedDescriptor *descriptor, int32_t id) {{
{adapt(body('CopyNamedPrimitiveDescriptor'))}
}}
void rd_named_free(RdNamedDescriptor *descriptor) {{
{adapt(body('FreeNamedPrimitiveDescriptor'))}
}}
const RdNamedDescriptor *rd_named_get(const RdNamedRegistry *registry, int32_t id) {{
    if (id <= 0 || id >= registry->table.capacity) return NULL;
    return (const RdNamedDescriptor *)registry->table.records[id];
}}
int rd_named_copy(const RdNamedRegistry *registry, RdNamedDescriptor *out, int32_t id) {{
    const RdNamedDescriptor *source = rd_named_get(registry, id);
    if (!source) source = &registry->fallback;
    copy_named(registry, out, id);
    if (out->prefix.name && (!source->prefix.parameters || out->prefix.parameters)) return 1;
    rd_named_free(out);
    return 0;
}}
// Packet offsets are byte counts and can be unaligned. Validate the borrowed
// chain once so all subsequent copies can follow the original terminator.
static int valid_chain(const uint32_t *data, size_t bytes) {{
    if (!data) return bytes == 0;
    if (bytes > 0x7fffffff) return 0;
    const unsigned char *p = (const unsigned char *)data;
    while (bytes >= 4) {{
        uint32_t step;
        memcpy(&step, p, sizeof(step));
        if (!step) return 1;
        if (step > 30 || step > bytes) return 0;
        p += step;
        bytes -= step;
    }}
    return 0;
}}
int32_t rd_named_op(RdNamedRegistry *registry, const RdNamedDescriptor *descriptor,
                    int32_t id, size_t parameter_bytes) {{
    RdResourceTable *table = &registry->table;
    RdNamePairs *names = &registry->names;
    if (descriptor) {{
        const RdNamedDescriptor *old = rd_named_get(registry, id);
        if (names->failed || !descriptor->prefix.name ||
            !valid_chain(descriptor->prefix.parameters, parameter_bytes)) return 0;
        if (old && (old->prefix.name == descriptor->prefix.name ||
            (old->prefix.parameters && old->prefix.parameters == descriptor->prefix.parameters))) return 0;
    }}
{op}
}}
void rd_named_destroy(RdNamedRegistry *registry) {{
    RdResourceTable *table = &registry->table;
    for (int32_t id = rd_next_named(0, table); id > 0; id = rd_next_named(id, table))
        rd_named_op(registry, NULL, id, 0);
    free(table->records);
    free(registry->fallback.prefix.parameters);
    free(registry->names.storage);
    memset(registry, 0, sizeof(*registry));
}}
'''


def sprite_store(body):
    # All sixteen fields survive a lookup. Widen address-bearing words and
    # use the same native descriptor for the owning and borrowing paths.
    def adapt(name):
        return (body(name).replace('GfxSpriteDescriptor', 'RdSpriteWords')
                .replace('g_nativeImageCapacity', 'store->table.capacity')
                .replace('g_nativeImageRecords[image_id]', '((RdSpriteWords *)store->table.records[image_id])')
                .replace('g_nativeSpriteDefaultName', '"default"')
                .replace('g_nativeSpriteDefault', 'store->fallback')
                .replace('g_nativeNextImageId', 'store->table.cursor')
                .replace('volatile uint32_t *', 'volatile uintptr_t *'))

    init = adapt('InitDefaultSpriteDescriptor').replace('(uint32_t)"default"', '(uintptr_t)"default"')
    create = adapt('CreateSpriteDescriptor')
    # The invalid-ID stack read is discarded before the fallback lookup.
    create = create[:create.index('        /* The invalid path')] + create[create.index('        image_id = 0;'):]
    create = create.replace('uint32_t pixels, stride;', 'uintptr_t pixels, stride;')
    create = create.replace('Gfx_CopyAllocatedString((const char *)source->words[0], (char **)descriptor);',
                            'if (!sprite_name(descriptor)) { out[6] = out[7] = 0; return 0; }')
    create = create.replace('pixels = (uint32_t)Gfx_AllocBytes(height * out[1]);',
                            'pixels = (uintptr_t)sprite_buffer(out[1], height);')
    create = create.replace('    Gfx_CopySpriteDescriptorPixels((const RdSpriteWords *)source, descriptor);',
                            """    if (height && stride && !pixels) {
        free((void *)out[6]);
        out[6] = out[7] = 0;
        return 0;
    }
    RdPackingImage from = sprite_view((const RdSpriteWords *)source);
    RdPackingImage to = sprite_view(descriptor);
    if (from.pixels) rd_copy_sprite_pixels(&from, &to);
    else if (pixels) memset((void *)pixels, 0, stride * height);""")

    # Slot selection is already extracted in rd_image_slot. The record
    # retains the original descriptor fields alongside its packed address.
    image = adapt('SpriteImageOpNative')
    image = image[image.index('    if (!record)\n        *slot'):]
    image = image.replace('*slot = Gfx_AllocBytes(sizeof(*record));',
                          '*slot = (uintptr_t)Gfx_AllocBytes(sizeof(*record));\n    if (!*slot) goto fail;')
    image = image.replace('record = *slot;', 'record = (RdSpriteWords *)*slot;')
    image = image.replace('Gfx_CopyAllocatedString((const char *)record->words[0], (char **)&record->words[0]);',
                          'if (!sprite_name(record)) goto fail;')
    image = image.replace('Gfx_AssignSpritePackingStorage(record);',
                          'if (!sprite_pack(store, record)) { free((void *)record->words[0]); goto fail; }')

    return f"""
static int sprite_default(RdSpriteStore *store) {{
{init}
}}
void rd_sprites_init(RdSpriteStore *store) {{
    sprite_default(store);
    rd_packing_init(&store->packing);
    rd_sprite_handles_init(store);
}}
static RdPackingImage sprite_view(const RdSpriteWords *image) {{
    return (RdPackingImage){{(int32_t)image->words[1], (int32_t)image->words[2],
                            image->words[4], (int32_t)image->words[5]}};
}}
static int sprite_name(RdSpriteWords *record) {{
    char *copy = NULL;
    const char *name = (const char *)record->words[0];
    Gfx_CopyAllocatedString(name, &copy);
    record->words[0] = (uintptr_t)copy;
    return !name || copy != NULL;
}}
static void *sprite_buffer(uintptr_t width, uintptr_t height) {{
    if (!width || !height || width > 0x7fffffffu || height > 0x7fffffffu ||
        width > 0xffffffffu / height) return NULL;
    return rd_primitive_alloc((uint32_t)(width * height));
}}
int rd_sprite_create(const RdSpriteStore *store, RdSpriteWords *descriptor, int image_id) {{
{create}
    return 1;
}}
int rd_sprite_copy(const RdSpriteStore *store, RdSpriteWords *descriptor, int image_id) {{
{adapt('CopySpriteDescriptor')}
}}
void rd_sprite_free(RdSpriteWords *descriptor) {{
{adapt('FreeSpriteDescriptor')}
}}
static int sprite_pack(RdSpriteStore *store, RdSpriteWords *record) {{
    RdPackingImage view = sprite_view(record);
    if (view.width <= 0 || view.height <= 0) return 1;
    if (view.width > 256 || view.height > 256) {{
        // Retain large images after the caller releases its file buffer.
        if (!view.pixels) return 1;
        RdPackingImage source = view;
        view.pixels = (uintptr_t)sprite_buffer(view.width, view.height);
        if (!view.pixels) return 0;
        view.stride = view.width;
        rd_copy_sprite_pixels(&source, &view);
    }} else {{
        static const uint8_t blank[256] = {{0}};
        if (!view.pixels) {{ view.pixels = (uintptr_t)blank; view.stride = 0; }}
        if (!rd_packing_assign(&store->packing, &view)) return 0;
    }}
    record->words[4] = view.pixels;
    record->words[5] = view.stride;
    return 1;
}}
int32_t rd_sprite_image_native(void *context, const RdSpriteWords *descriptor, int32_t image_id) {{
    RdSpriteStore *store = context;
    RdResourceTable *table = &store->table;
    image_id = rd_image_slot(table, descriptor != NULL, image_id);
    if (!image_id) return 0;
    uintptr_t *slot = table->records + image_id;
    RdSpriteWords *record = (RdSpriteWords *)*slot;
    if (record) {{
        free((void *)record->words[0]);
        RdPackingImage view = sprite_view(record);
        if (view.width > 0 && view.height > 0 && (view.width > 256 || view.height > 256))
            free((void *)view.pixels);
        else rd_packing_release(&store->packing, &view);
    }}
    if (!descriptor) {{
        free(record);
        *slot = 0;
        return 0;
    }}
    uint32_t i;
{image}
fail:
    free((void *)*slot);
    *slot = 0;
    if (table->cursor > (uint32_t)image_id) table->cursor = image_id;
    return 0;
}}
void rd_sprites_destroy(RdSpriteStore *store) {{
    for (int id = rd_next_image(0, &store->table); id >= 0; id = rd_next_image(id, &store->table))
        rd_sprite_image_native(store, NULL, id);
    free(store->table.records);
    store->table = (RdResourceTable){{1, 0, 0, NULL}};
    rd_packing_dispose(&store->packing);
    store->pool.cursor = 0;
}}
"""


def sprite_handles(body):
    # The free stack stores 1-based pool slots in place of Windows addresses.
    init = body('InitSpriteHandles').replace('GFX_SPRITE_HANDLE_COUNT', 'RD_SPRITE_HANDLES')
    init = init.replace('g_nativeSpriteFreeCursor = g_nativeSpriteFreeList + ', 'pool->cursor = ')
    init = init.replace('(GfxSpriteHandle *)&g_nativeSpriteHandles[handle]', 'handle + 1')
    init = init.replace('g_nativeSpriteFreeList', 'pool->available').replace('g_nativeSpriteHandles', 'pool->records')
    init = init.replace('Gfx_CopySpriteDescriptor((GfxSpriteDescriptor *)&g_nativeSpriteScratch, 0);',
                        'rd_sprite_copy(store, &pool->scratch, 0);')
    op = body('SpriteHandleOpNative')
    op = op.replace('    uint32_t cursor;', '').replace('    selected = handle;',
         '    if (id > RD_SPRITE_HANDLES) return 0;\n    selected = id ? &pool->records[id - 1] : NULL;')
    op = op.replace('g_nativeSpriteFreeCursor == g_nativeSpriteFreeList', '!pool->cursor')
    op = op[:op.index('        --g_nativeSpriteFreeCursor;')] + """
        id = pool->available[--pool->cursor];
        selected = &pool->records[id - 1];
""" + op[op.index('        selected->image_id = 0;'):]
    a = op.index('            cursor = ')
    op = op[:a] + '            pool->available[pool->cursor++] = id;\n' + op[op.index('            return 0;', a):]
    op = op.replace('return (GfxSpriteHandle *)selected;', 'return id;')
    op = op.replace('GfxSpriteHandle', 'RdSpriteHandle').replace('GfxSpriteDescriptor', 'RdSpriteWords')
    op = op.replace('g_nativeSpriteScratch', 'pool->scratch').replace('Gfx_SpriteImageOpNative(', 'operation(context, ')
    return f"""
static int rd_sprite_handles_init(RdSpriteStore *store) {{
    RdSpritePool *pool = &store->pool;
{init}
}}
uint32_t rd_sprite_handle_op(RdSpritePool *pool, const RdSpriteWords *descriptor,
                             uint32_t id, RdImageOp operation, void *context) {{
{op}
}}
"""


def packing(body):
    # Keep the original page alignment and low-bit coordinate masks. The
    # allocator header holds a native pointer and can be unaligned.
    alloc = body('AllocAlignedBytes').replace('uint32_t', 'uintptr_t').replace('4u', 'sizeof(uintptr_t)')
    alloc = alloc.replace('    /* Keep the unchecked division', '    if (!allocation) return NULL;\n    /* Keep the unchecked division')
    alloc = alloc.replace('*(volatile uintptr_t *)(header + alignment) = allocation;',
                          'memcpy((void *)(header + alignment), &allocation, sizeof(allocation));')
    release = body('FreeAlignedBytes').replace('uint32_t allocation;', 'uintptr_t allocation;')
    release = release.replace('allocation = *(const volatile uint32_t *)((uint32_t)pointer - 4u);',
                              'memcpy(&allocation, pointer - sizeof(allocation), sizeof(allocation));')

    def native(name):
        code = body(name).replace('GfxSpritePackingNode', 'RdPackingNode').replace('GfxSpritePackingBucket', 'RdPackingBucket')
        code = code.replace('GfxSpriteDescriptor', 'RdPackingImage').replace('GfxSpritePixelView', 'RdPackingImage')
        code = code.replace('g_spritePackingPages', 'state->pages').replace('g_spritePackingBuckets', 'state->buckets')
        code = code.replace('g_spritePackingTemplate', 'state->empty').replace('GFX_SPRITE_PACKING_BUCKET_COUNT', '257')
        code = code.replace('0xFFFFFFFFu', '(~(uintptr_t)0)').replace('0xffffffffu', '(~(uintptr_t)0)')
        for field in ('page', 'strip', 'node', 'leaf'):
            code = code.replace('(uint32_t)' + field + '->pixels', '(uintptr_t)' + field + '->pixels')
        return code.replace('    uint32_t gap;', '')

    page = native('AddSpritePackingPage').replace('Gfx_AllocBytes(24u);',
             'Gfx_AllocBytes(sizeof(*page));\n    if (!page) return NULL;')
    page = page.replace('    page->pixels = result;', '    if (!result) { free((void *)page); return NULL; }\n    page->pixels = result;')
    bucket = native('AddSpritePackingBucket').replace('volatile uint32_t offset;', 'volatile uintptr_t offset;')
    bucket = bucket.replace('Gfx_AddSpritePackingPage();', 'if (!Gfx_AddSpritePackingPage(state)) return NULL;')
    # Reserve the bucket before publishing its strip so a failed allocation
    # never leaves a linked strip with no corresponding height entry.
    reservation = '    bucket = Gfx_AllocBytes(sizeof(*bucket));'
    bucket = bucket.replace(reservation, '').replace('    memcpy((void *)node,',
        '    if (!node) return NULL;\n' + reservation +
        '\n    if (!bucket) { free((void *)node); return NULL; }\n    memcpy((void *)node,')
    copy = native('CopySpriteDescriptorPixels').replace('uint32_t from', 'uintptr_t from').replace('uint32_t to', 'uintptr_t to')
    assign = native('AssignSpritePackingStorage').replace('volatile uint32_t base;', 'volatile uintptr_t base;')
    assign = re.sub(r'Gfx_AddSpritePackingBucket\(([^;]+)\);', r'if (!Gfx_AddSpritePackingBucket(state, \1)) return 0;', assign)
    assign = assign.replace('        memcpy((void *)node,', '        if (!node) return 0;\n        memcpy((void *)node,')
    assign = assign.replace('Gfx_CopySpriteDescriptorPixels', 'rd_copy_sprite_pixels').replace('return;', 'return 1;')
    drop = native('ReleaseSpritePackingStorage').replace('uint32_t pixels;', 'uintptr_t pixels;')
    drop = drop.replace('0xffff0000u', '~(uintptr_t)0xffff').replace('0xffffff00u', '~(uintptr_t)0xff')
    return f"""
int rd_packing_init(RdPacking *state) {{
{native('InitSpritePackingState')}
}}
static unsigned char *Gfx_AllocAlignedBytes(uint32_t size, uint32_t alignment) {{
{alloc}
}}
static void Gfx_FreeAlignedBytes(unsigned char *pointer) {{
{release}
}}
static RdPackingNode *Gfx_LinkSpritePackingNode(RdPackingNode *previous, RdPackingNode *current, RdPackingNode *next) {{
{native('LinkSpritePackingNode')}
}}
static RdPackingNode *Gfx_FindSpritePackingGap(int32_t size, RdPackingNode *first) {{
{native('FindSpritePackingGap')}
}}
static void *Gfx_AddSpritePackingPage(RdPacking *state) {{
{page}
}}
static RdPackingBucket *Gfx_AddSpritePackingBucket(RdPacking *state, int32_t size, RdPackingNode *first_page) {{
{bucket}
}}
const RdPackingImage *rd_copy_sprite_pixels(const RdPackingImage *source, const RdPackingImage *destination) {{
{copy}
}}
int rd_packing_assign(RdPacking *state, RdPackingImage *descriptor) {{
{assign}
    return 1;
}}
void rd_packing_release(RdPacking *state, RdPackingImage *descriptor) {{
{drop}
}}
static void free_nodes(RdPackingNode *node, int page) {{
    while (node) {{
        RdPackingNode *next = node->next;
        free_nodes(node->children, 0);
        if (page) Gfx_FreeAlignedBytes(node->pixels);
        free(node);
        node = next;
    }}
}}
void rd_packing_dispose(RdPacking *state) {{
    free_nodes(state->pages, 1);
    for (int i = 0; i < 257; ++i) {{
        RdPackingBucket *bucket = state->buckets[i];
        while (bucket) {{
            RdPackingBucket *next = bucket->next;
            free(bucket);
            bucket = next;
        }}
    }}
    rd_packing_init(state);
}}
"""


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
    # Share slot selection and cursor rewind between the atlas and table replay.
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

{chr(10).join(primitives(text, body))}
{color_resources(body)}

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
{sprite_handles(body)}
{packing(body)}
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
{named_registry(body)}
{sprite_store(body)}
{line_registry(body)}
{instance_registry(body)}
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
