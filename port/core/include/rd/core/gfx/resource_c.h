#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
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
