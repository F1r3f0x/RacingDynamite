#ifndef IGNITION_CHUNK_INPUT_H
#define IGNITION_CHUNK_INPUT_H
#include <stddef.h>
#include <stdint.h>
#include "graphics_image_resource_views.h"
#include "graphics_primitive_descriptor.h"
#include "graphics_chunk_parser_views.h"
#pragma pack(push, 4)
typedef struct ChunkInputNode {
    uint32_t start;
    uint32_t length;
    struct ChunkInputNode *next;
} ChunkInputNode;
#pragma pack(pop)
extern uint32_t volatile g_chunkInputCursor;
extern ChunkInputNode * volatile g_chunkInputHead;
uint16_t __cdecl ChunkInput_Enter(void);
void __cdecl ChunkInput_Leave(void);
int32_t __cdecl ChunkInput_HasRemaining(void);
uint16_t __cdecl ChunkInput_ReadU16(void);
uint32_t __cdecl ChunkInput_ReadU32(void);
float __cdecl ChunkInput_ReadF32(void);
typedef char ChunkInputNode12[(sizeof(ChunkInputNode)==12 && offsetof(ChunkInputNode,start)==0 && offsetof(ChunkInputNode,length)==4 && offsetof(ChunkInputNode,next)==8)?1:-1];
typedef char ChunkInputScalarWidths[(sizeof(void*)==4 && sizeof(uint32_t)==4 && sizeof(uint16_t)==2 && sizeof(float)==4)?1:-1];
/* Texture nodes are allocated as calloc(36,1) by the native parser. */
typedef struct ChunkTextureNode {
    char *owned_name;
    uint32_t identifier, resource_id;
    float parameters[5];
    struct ChunkTextureNode *next;
} ChunkTextureNode;
extern ChunkTextureNode *volatile g_chunkTextureHead;
extern ChunkTextureNode *volatile *g_chunkTextureAppendLink;
void __cdecl ChunkInput_FreeTextures(void);
typedef char ChunkTextureNode36[(sizeof(ChunkTextureNode)==36 && offsetof(ChunkTextureNode,owned_name)==0 && offsetof(ChunkTextureNode,identifier)==4 && offsetof(ChunkTextureNode,resource_id)==8 && offsetof(ChunkTextureNode,parameters)==12 && offsetof(ChunkTextureNode,next)==32)?1:-1];
typedef struct ChunkResourceLink {
    uint32_t identifier, resource_id;
    struct ChunkResourceLink *next;
} ChunkResourceLink;
extern volatile GfxImageResourceListsView g_chunkResourceLists;
extern volatile GfxImageResourceCountsView g_chunkResourceCounts;
extern volatile uint32_t g_chunkOmitSecondary;
extern const char *volatile g_chunkResourcePrefix;
extern ChunkResourceLink *volatile g_chunkResourceLinks;
extern ChunkResourceLink *volatile *volatile g_chunkResourceAppendLink;
extern volatile GfxPrimitiveDescriptorView g_chunkPrimitiveScratch;
extern volatile GfxPrimitiveDescriptorView g_chunkPointScratch;
GfxImageResourceListsView __cdecl ChunkInput_LoadResources(uint32_t cursor,
    const char *prefix, int32_t option_a, int32_t option_b);
typedef char ChunkResourceLists20[(sizeof(GfxImageResourceListsView)==20 && offsetof(GfxImageResourceListsView,opaque0)==0 && offsetof(GfxImageResourceListsView,named_ids)==4 && offsetof(GfxImageResourceListsView,opaque8)==8 && offsetof(GfxImageResourceListsView,image_ids)==16)?1:-1];
typedef char ChunkResourceCounts20[(sizeof(GfxImageResourceCountsView)==20 && offsetof(GfxImageResourceCountsView,opaque0)==0 && offsetof(GfxImageResourceCountsView,named_count)==4 && offsetof(GfxImageResourceCountsView,opaque8)==8 && offsetof(GfxImageResourceCountsView,image_count)==16)?1:-1];
typedef char ChunkResourceLink12[(sizeof(ChunkResourceLink)==12 && offsetof(ChunkResourceLink,identifier)==0 && offsetof(ChunkResourceLink,resource_id)==4 && offsetof(ChunkResourceLink,next)==8)?1:-1];
typedef char ChunkResourceDescriptor60[(sizeof(GfxPrimitiveDescriptorView)==60 && offsetof(GfxPrimitiveDescriptorView,kind)==52 && offsetof(GfxPrimitiveDescriptorView,parameters)==56)?1:-1];
extern volatile GfxSecondaryDescriptor g_chunkSecondaryScratch;
extern const volatile float g_chunkPointChannelScale;
void __cdecl ChunkInput_ParseResourceEntries(void);
#endif
