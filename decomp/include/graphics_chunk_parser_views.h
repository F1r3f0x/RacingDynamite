#ifndef IGNITION_GRAPHICS_CHUNK_PARSER_VIEWS_H
#define IGNITION_GRAPHICS_CHUNK_PARSER_VIEWS_H
#include "geputget.h"
#include "graphics_primitive_descriptor.h"
typedef struct GfxSecondaryDescriptorTriple {
    uint32_t words[3];
} GfxSecondaryDescriptorTriple;
typedef struct GfxSecondaryDescriptor {
    uint32_t opaque_prefix[6];
    GfxSecondaryDescriptorTriple opaque24;
    uint32_t opaque36;
    uint32_t opaque40;
} GfxSecondaryDescriptor;
typedef struct GfxPrimitiveKind1Parameters {
    uint32_t count0;
    void *storage4;
    void *storage8;
    uint32_t count12;
    void *storage16;
    void *storage20;
    void *storage24;
    void *storage28;
    uint32_t opaque32;
} GfxPrimitiveKind1Parameters;
#pragma pack(push, 1)
typedef struct GfxNamedPrimitiveDescriptor {
    GfxNamedPrimitiveDefault prefix;
    void *owned_name;
    void *owned_parameters;
    unsigned char opaque_tail[32];
} GfxNamedPrimitiveDescriptor;
#pragma pack(pop)
/* Borrowed36-byte kind3 block allocated by the real constructor. */
typedef struct ChunkPointParameters {
    uint32_t opaque0;
    int32_t channels[3];
    uint32_t opaque16;
    float bounds[2];
    float value28;
    uint32_t opaque32;
} ChunkPointParameters;
typedef char ChunkParserNamed77[(sizeof(GfxNamedPrimitiveDescriptor)==77 && offsetof(GfxNamedPrimitiveDescriptor,owned_name)==37 && offsetof(GfxNamedPrimitiveDescriptor,owned_parameters)==41)?1:-1];
typedef char ChunkParserSecondary44[(sizeof(GfxSecondaryDescriptor)==44 && offsetof(GfxSecondaryDescriptor,opaque24)==24 && offsetof(GfxSecondaryDescriptor,opaque36)==36 && offsetof(GfxSecondaryDescriptor,opaque40)==40)?1:-1];
typedef char ChunkParserPrimitive36[(sizeof(GfxPrimitiveKind1Parameters)==36 && offsetof(GfxPrimitiveKind1Parameters,count12)==12 && offsetof(GfxPrimitiveKind1Parameters,storage16)==16 && offsetof(GfxPrimitiveKind1Parameters,storage20)==20 && offsetof(GfxPrimitiveKind1Parameters,storage28)==28)?1:-1];
typedef char ChunkParserPoint36[(sizeof(ChunkPointParameters)==36 && offsetof(ChunkPointParameters,channels)==4 && offsetof(ChunkPointParameters,bounds)==20 && offsetof(ChunkPointParameters,value28)==28 && offsetof(ChunkPointParameters,opaque32)==32)?1:-1];
#endif
