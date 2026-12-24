#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
enum { RD_SPRITE_HANDLES = 2000 };
typedef struct {
    int32_t image_id, origin_x, origin_y;
} RdSpriteHandle;
typedef struct {
    uintptr_t words[16];
} RdSpriteWords;
typedef struct {
    RdSpriteHandle records[RD_SPRITE_HANDLES];
    uint32_t available[RD_SPRITE_HANDLES], cursor;
    RdSpriteWords scratch;
} RdSpritePool;
typedef int32_t (*RdImageOp)(void *, const RdSpriteWords *, int32_t);
uint32_t rd_sprite_handle_op(RdSpritePool *pool, const RdSpriteWords *descriptor,
                             uint32_t id, RdImageOp operation, void *context);

// The low 16 bits of a packed pixel address encode its row and column.
typedef struct RdPackingNode {
    uint32_t range_start, range_end;
    unsigned char *pixels;
    struct RdPackingNode *children, *previous, *next;
} RdPackingNode;
typedef struct RdPackingBucket {
    struct RdPackingBucket *next;
    RdPackingNode *node;
} RdPackingBucket;
typedef struct {
    RdPackingNode empty, *pages;
    RdPackingBucket *buckets[257];
} RdPacking;
typedef struct {
    int32_t width, height;
    uintptr_t pixels;
    int32_t stride;
} RdPackingImage;
int rd_packing_init(RdPacking *state);
int rd_packing_assign(RdPacking *state, RdPackingImage *descriptor);
void rd_packing_release(RdPacking *state, RdPackingImage *descriptor);
void rd_packing_dispose(RdPacking *state);
const RdPackingImage *rd_copy_sprite_pixels(const RdPackingImage *source, const RdPackingImage *destination);

// Preserve original node bytes separately from native traversal pointers.
typedef struct RdParameterNode {
    const uint8_t *data;
    uint32_t bytes;
    const struct RdParameterNode *next;
} RdParameterNode;
typedef struct {
    RdParameterNode *nodes;
    void **slots;
} RdParameterCopies;
// Fresh destination, two slots per node and one final null. Odd slots are untouched.
int rd_copy_parameter_slots(const RdParameterNode *source, void **slots, size_t slot_count);
void rd_free_parameter_slots(void **slots);

// Built-in primitive IDs 0..7. Keep owned fields separate from editable
// pointers so callers can release either the snapshot or the current fields.
typedef struct {
    void *name;
    uint32_t scalar_bits, flags;
    void *owned_name, *owned_parameters, *owned_auxiliary[6];
    uint32_t opaque44[2], kind;
    void *parameters;
    RdParameterCopies chain;
} RdPrimitive;
typedef struct {
    uint32_t count0;
    void *storage4, *storage8;
    uint32_t count12;
    void *storage16, *storage20, *storage24, *storage28;
    const RdParameterNode *opaque32;
    // Native bounds. Preset UV storage has room for fewer triangles than indices.
    uint32_t vertex_capacity, triangle_capacity;
} RdMeshParameters;
typedef struct {
    float angle0, angle4;
    uint32_t opaque8, opaque12, opaque16, width20, height24, opaque28, opaque32, opaque36;
    float scale40, scale44;
    int32_t center48, center52;
    const RdParameterNode *links56;
} RdPrimitiveTwo;
typedef struct {
    uint32_t words[8];
    const RdParameterNode *links;
} RdPrimitiveThree;
typedef struct {
    uint32_t words[9];
    uint8_t flag36;
    uint32_t opaque37;
    const RdParameterNode *opaque41;
} RdPrimitiveFour;
typedef struct {
    uint32_t words[3];
    void *current, *owned;
} RdPrimitiveFive;
void *rd_primitive_alloc(uint32_t size);
void rd_primitive_free(void *pointer);
int rd_primitive_default(RdPrimitive *descriptor, int32_t id);
void rd_primitive_free_owned(RdPrimitive *descriptor);
void rd_primitive_free_current(RdPrimitive *descriptor);
int rd_mesh_template(RdPrimitive *descriptor, int32_t vertices, int32_t faces);
// After rd_mesh_template, supply a validated vertex or face index,
// in-range triangle corners and a buffer of two UV words per vertex.
int rd_mesh_vertex(RdMeshParameters *mesh, int32_t i, const int32_t xyz[3], const float texture[2],
                   int32_t *uv);
void rd_mesh_face(RdMeshParameters *mesh, int32_t i, const uint32_t indices[3], const int32_t *uv);

// Zero-initialize in place. The center points into the owning span.
typedef struct {
    int32_t span[599];
    int32_t *center;
} RdResourceSquares;
void rd_resource_squares(RdResourceSquares *state);
// Requires initialized squares and three byte-range target components.
int32_t rd_resource_nearest(const RdResourceSquares *state, const int32_t target[3], const uint8_t *palette);
void rd_resource_cube(RdResourceSquares *state, const uint8_t *palette, uint8_t *output);
void rd_resource_rgb565(const uint8_t *source, int32_t width, int32_t height, int32_t source_pitch,
                        uint8_t *destination, int32_t destination_pitch);

// Keep the original signed capacity and 32-bit cursor, with full host addresses.
typedef struct RdResourceTable {
    uint32_t cursor, high_water;
    int32_t capacity;
    uintptr_t *records;
} RdResourceTable;

typedef struct {
    double position[3];
    uint32_t rotation[3], primitive_id, flags;
} RdInstance;
typedef struct {
    RdResourceTable table;
    uint32_t defaults[11];
} RdInstanceRegistry;
void rd_instances_init(RdInstanceRegistry *registry);
void rd_instances_destroy(RdInstanceRegistry *registry);
int32_t rd_instance_op(RdInstanceRegistry *registry, const RdInstance *input, int32_t id);
void rd_instance_copy(const RdInstanceRegistry *registry, RdInstance *output, int32_t id);
int rd_instance_clear(RdInstanceRegistry *registry, int32_t scan);
// With existing IDs, update in place. Otherwise append new instance IDs
// for the supplied meshes. The logical count excludes the zero terminator.
int rd_instances_transform(RdInstanceRegistry *registry, const uint32_t *source, size_t source_count,
                           const uint32_t *existing, size_t existing_count, const double *position,
                           const uint32_t *offset, void **ids, int32_t *count);

// Fresh table, built-in IDs 0..7, registered kinds 1 through 4 from ID 8.
// Inputs own their buffers. Copies must be released with rd_primitive_free_owned.
void rd_line_init(RdResourceTable *table);
void rd_line_destroy(RdResourceTable *table);
int32_t rd_line_op(RdResourceTable *table, const RdPrimitive *descriptor, int32_t id);
// For kind 3 the caller receives the old block and the record retains the new copy.
int rd_line_copy(const RdResourceTable *table, RdPrimitive *out, int32_t id);

int rd_table_grow(RdResourceTable *control);
int32_t rd_next_occupied(int32_t current, const RdResourceTable *control);
int32_t rd_next_secondary(int32_t current, const RdResourceTable *control);
int32_t rd_next_line(int32_t current, const RdResourceTable *control);
int32_t rd_next_named(int32_t current, const RdResourceTable *control);
int32_t rd_next_image(int32_t current, const RdResourceTable *control);
int32_t rd_image_slot(RdResourceTable *table, int present, int32_t image_id);

typedef struct {
    RdResourceTable table;
    RdSpriteWords fallback;
    RdSpritePool pool;
    RdPacking packing;
} RdSpriteStore;

void rd_sprites_init(RdSpriteStore *store);
void rd_sprites_destroy(RdSpriteStore *store);
int32_t rd_sprite_image_native(void *context, const RdSpriteWords *descriptor, int32_t image_id);
// Create owns words 6 and 7, even if the caller replaces words 0 and 4.
// Copy borrows from the store until the source image is replaced or freed.
int rd_sprite_create(const RdSpriteStore *store, RdSpriteWords *descriptor, int image_id);
void rd_sprite_free(RdSpriteWords *descriptor);
int rd_sprite_copy(const RdSpriteStore *store, RdSpriteWords *descriptor, int image_id);

uint32_t rd_handle_dispatch(RdSpriteStore *store, const RdSpriteWords *descriptor, uint32_t handle);
int rd_image_dispatch(RdSpriteStore *store, const RdSpriteWords *descriptor, int image_id);
int rd_create_dispatch(const RdSpriteStore *store, RdSpriteWords *descriptor, int image_id);
int rd_copy_dispatch(const RdSpriteStore *store, RdSpriteWords *descriptor, int image_id);
int rd_free_dispatch(RdSpriteWords *descriptor);

typedef struct RdNamePairs {
    uint32_t opaque_prefix[2];
    uint32_t limit;
    uint32_t *storage;
    int failed;
} RdNamePairs;

uint32_t *rd_pairs_init(RdNamePairs *control);
void rd_pairs_insert(uint32_t key, int32_t id, RdNamePairs *control);
void rd_pairs_remove(uint32_t key, int32_t id, RdNamePairs *control);
void rd_pairs_shrink(RdNamePairs *control);
int32_t rd_pairs_find(uint32_t key, const RdNamePairs *control, uint32_t *index);
int32_t rd_pairs_named(const char *name, size_t size, const RdNamePairs *control);

// The Windows descriptor packs four pointers into 77 bytes. Use native
// alignment for the pointers and keep the scalar words and tail intact.
typedef struct RdNamedDescriptor {
    struct {
        const char *name;
        uint32_t opaque4, opaque8, scalar_bits[4], opaque28;
        uint8_t flag;
        uint32_t *parameters;
    } prefix;
    void *owned_name, *owned_parameters;
    uint8_t opaque_tail[32];
} RdNamedDescriptor;

typedef struct RdNamedRegistry {
    RdResourceTable table;
    RdNamePairs names;
    RdNamedDescriptor fallback;
} RdNamedRegistry;

int rd_named_init(RdNamedRegistry *registry);
void rd_named_destroy(RdNamedRegistry *registry);
const RdNamedDescriptor *rd_named_get(const RdNamedRegistry *registry, int32_t id);
int rd_named_copy(const RdNamedRegistry *registry, RdNamedDescriptor *out, int32_t id);
void rd_named_free(RdNamedDescriptor *descriptor);
// Pass NULL to delete. The descriptor borrows a terminated packet chain.
int32_t rd_named_op(RdNamedRegistry *registry, const RdNamedDescriptor *descriptor,
                    int32_t id, size_t parameter_bytes);

typedef struct RdImageLayout {
    int32_t width, height;
    uint32_t stride, offset;
} RdImageLayout;

int rd_resource_path(char path[256], const char *prefix, const char *filename);
int rd_legacy_layout(const uint8_t *file, size_t size, RdImageLayout *out);
int rd_tga_layout(const uint8_t *file, size_t size, RdImageLayout *out);
void rd_resource_packet(uint32_t *packet, uint32_t image_id);
uint32_t rd_resource_hash(const char *name, size_t size);
void rd_resource_init(void **lists, int32_t *counts);
void rd_resource_free(void **lists);
int rd_resource_append(void **list, int32_t *count, uint32_t id);
#ifdef __cplusplus
}
#endif
