#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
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

int rd_table_grow(RdResourceTable *control);
int32_t rd_next_occupied(int32_t current, const RdResourceTable *control);
int32_t rd_next_secondary(int32_t current, const RdResourceTable *control);
int32_t rd_next_line(int32_t current, const RdResourceTable *control);
int32_t rd_next_named(int32_t current, const RdResourceTable *control);
int32_t rd_next_image(int32_t current, const RdResourceTable *control);
int32_t rd_image_slot(RdResourceTable *table, int present, int32_t image_id);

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
