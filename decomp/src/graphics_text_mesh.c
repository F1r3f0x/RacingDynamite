/* Native text-mesh resource loading; original source filename unknown. */
#include "graphics_text_mesh.h"
#include "graphics_chunk_parser_views.h"
#include <stdio.h>
#include <stddef.h>

/* Reuse the actual shared writable "%d" cell, already owned by player HUD. */
extern char g_hudPositionFormat[3];
GfxTextMeshFormatData g_gfxTextMeshFormats = {"%d %d %d %d", "%f %f %f", {0,0,0}}; /* VA004BAD10 */
const volatile float g_gfxTextMeshCoordinateScale = 1000.0f; /* VA0047AF6C */

void Gfx_InitResourceLists(void *lists, void *counts);
void Gfx_CopyPrimitiveDescriptor(GfxPrimitiveDescriptorView *descriptor, int32_t id);
void Gfx_FreePrimitiveOwnedFields(GfxPrimitiveDescriptorView *descriptor);
int32_t Gfx_PrimitiveResourceOpNative(const GfxPrimitiveDescriptorView *descriptor, int32_t id);
void Gfx_AppendResourceId(uint32_t **records, int32_t *count, uint32_t id);

typedef struct GfxTextMeshFrame {
    int32_t vertex_count;
    float coordinates[3];
    int32_t indices[3];
    GfxImageResourceListsView lists;
    int32_t ignored_face_count;
    GfxImageResourceCountsView counts;
    GfxPrimitiveDescriptorView primitive;
} GfxTextMeshFrame;
typedef struct GfxTextMeshVertex { float x,y,z; } GfxTextMeshVertex;
typedef struct GfxTextMeshTriangle { int32_t count,indices[3]; } GfxTextMeshTriangle;

/* @original Gfx_TextMeshNextLine (IGN_WIN.EXE @ 0x004620D0, original source unknown) */
const char *__cdecl Gfx_TextMeshNextLine(const char *text)
{
    uint32_t offset = 0xffffffffu;
    unsigned char character;
    do {
        character = *(const unsigned char *)((uint32_t)text + offset + 1u);
        ++offset;
    } while (character != 10 && character != 13);
    if (character == 0) return NULL;
    do {
        character = *(const unsigned char *)((uint32_t)text + offset + 1u);
        ++offset;
        if (character == 0) return NULL;
    } while (character == 10 || character == 13);
    return (const char *)((uint32_t)text + offset);
}

/* Original hidden-result ABI and native132-byte private frame. All offsets
 * derive from the checked public/private C views; no instruction bytes or
 * padding are supplied. Forty complete-TU C trials retain a different register
 * and initialization schedule. See windows_graphics_text_mesh_matching.md. */
enum {
    TM_WORD = sizeof(uint32_t),
    TM_SAVED = 4 * sizeof(uint32_t),
    TM_FRAME = sizeof(GfxTextMeshFrame),
    TM_COUNT = TM_SAVED + offsetof(GfxTextMeshFrame,vertex_count),
    TM_X = TM_SAVED + offsetof(GfxTextMeshFrame,coordinates),
    TM_Y = TM_X + TM_WORD,
    TM_Z = TM_Y + TM_WORD,
    TM_I0 = TM_SAVED + offsetof(GfxTextMeshFrame,indices),
    TM_I1 = TM_I0 + TM_WORD,
    TM_I2 = TM_I1 + TM_WORD,
    TM_LISTS = TM_SAVED + offsetof(GfxTextMeshFrame,lists),
    TM_IGNORED = TM_SAVED + offsetof(GfxTextMeshFrame,ignored_face_count),
    TM_COUNTS = TM_SAVED + offsetof(GfxTextMeshFrame,counts),
    TM_PRIMITIVE = TM_SAVED + offsetof(GfxTextMeshFrame,primitive),
    TM_PARAMETERS = offsetof(GfxPrimitiveDescriptorView,parameters),
    TM_VERTEX_STORAGE = offsetof(GfxPrimitiveKind1Parameters,storage4),
    TM_FACE_STORAGE = offsetof(GfxPrimitiveKind1Parameters,storage16),
    TM_FACE_COUNT = offsetof(GfxPrimitiveKind1Parameters,count12),
    TM_IDS = TM_LISTS + offsetof(GfxImageResourceListsView,opaque8) + TM_WORD,
    TM_ID_COUNT = TM_COUNTS + offsetof(GfxImageResourceCountsView,opaque8) + TM_WORD,
    TM_RESULT = TM_FRAME + TM_SAVED + TM_WORD,
    TM_TEXT = TM_RESULT + TM_WORD,
    TM_VERTEX_BYTES = sizeof(GfxTextMeshVertex),
    TM_FACE_BYTES = sizeof(GfxTextMeshTriangle),
    TM_RESULT_WORDS = sizeof(GfxImageResourceListsView) / TM_WORD,
    TM_VERTEX_FORMAT = offsetof(GfxTextMeshFormatData,vertices)
};

/* @original Gfx_TextMeshLoad (IGN_WIN.EXE @ 0x00461EA0, original source unknown)
 * Preserve unchecked conversions,negative counts,ignored face arity,one extra
 * final triangle,live storage reloads and each native cleanup/return path.
 */
__declspec(naked)
GfxImageResourceListsView __cdecl Gfx_TextMeshLoad(const char *text,
    const double *position, const struct GfxSecondaryDescriptorTriple *offset)
{
    __asm {
        sub esp, TM_FRAME
        lea eax, [esp+TM_COUNTS-TM_SAVED]
        push ebx
        lea ecx, [esp+TM_LISTS-TM_SAVED+TM_WORD]
        push esi
        push edi
        push ebp
        push eax
        push ecx
        call Gfx_InitResourceLists
        mov ecx, [esp+TM_TEXT+2*TM_WORD]
        add esp, 2*TM_WORD
        push ecx
        call Gfx_TextMeshNextLine
        lea ecx, [esp+TM_COUNT+TM_WORD]
        add esp, TM_WORD
        mov esi, eax
        push ecx
        push OFFSET g_hudPositionFormat
        push esi
        call sscanf
        add esp, 3*TM_WORD
        push esi
        call Gfx_TextMeshNextLine
        add esp, TM_WORD
        mov esi, eax
        cmp dword ptr [esp+TM_COUNT], 100
        jge tm_medium
        push 5
        jmp tm_construct
tm_medium:
        cmp dword ptr [esp+TM_COUNT], 10000
        jge tm_large
        push 6
        jmp tm_construct
tm_large:
        cmp dword ptr [esp+TM_COUNT], 100000
        jge tm_too_large
        push 7
tm_construct:
        lea eax, [esp+TM_PRIMITIVE+TM_WORD]
        xor ebp, ebp
        push eax
        call Gfx_CopyPrimitiveDescriptor
        mov ebx, [esp+TM_PRIMITIVE+TM_PARAMETERS+2*TM_WORD]
        add esp, 2*TM_WORD
        cmp [esp+TM_COUNT], ebp
        jle tm_vertices_done
        xor edi, edi
tm_vertex:
        test esi, esi
        je tm_vertex_eof
        lea eax, [esp+TM_Z]
        lea ecx, [esp+TM_Y]
        lea edx, [esp+TM_X]
        push eax
        push ecx
        add edi, TM_VERTEX_BYTES
        push edx
        inc ebp
        push OFFSET g_gfxTextMeshFormats+TM_VERTEX_FORMAT
        push esi
        call sscanf
        add esp, 5*TM_WORD
        push esi
        call Gfx_TextMeshNextLine
        fld dword ptr [esp+TM_X+TM_WORD]
        fmul dword ptr g_gfxTextMeshCoordinateScale
        add esp, TM_WORD
        mov esi, eax
        mov ecx, [ebx+TM_VERTEX_STORAGE]
        fstp dword ptr [ecx+edi-TM_VERTEX_BYTES]
        fld dword ptr [esp+TM_Y]
        fmul dword ptr g_gfxTextMeshCoordinateScale
        mov ecx, [ebx+TM_VERTEX_STORAGE]
        fstp dword ptr [ecx+edi-TM_VERTEX_BYTES+TM_WORD]
        fld dword ptr [esp+TM_Z]
        fmul dword ptr g_gfxTextMeshCoordinateScale
        mov ecx, [ebx+TM_VERTEX_STORAGE]
        fstp dword ptr [ecx+edi-TM_VERTEX_BYTES+2*TM_WORD]
        cmp ebp, [esp+TM_COUNT]
        jl tm_vertex
tm_vertices_done:
        mov eax, [esp+TM_COUNT]
        xor edi, edi
        xor ebp, ebp
        mov [ebx], eax
        test esi, esi
        je tm_faces_done
tm_face:
        lea eax, [esp+TM_I2]
        lea ecx, [esp+TM_I1]
        lea edx, [esp+TM_I0]
        push eax
        lea eax, [esp+TM_IGNORED+TM_WORD]
        push ecx
        push edx
        add edi, TM_FACE_BYTES
        push eax
        inc ebp
        push OFFSET g_gfxTextMeshFormats
        push esi
        call sscanf
        add esp, 6*TM_WORD
        push esi
        call Gfx_TextMeshNextLine
        add esp, TM_WORD
        mov esi, eax
        mov ecx, [ebx+TM_FACE_STORAGE]
        test esi, esi
        mov dword ptr [ecx+edi-TM_FACE_BYTES], 3
        mov eax, [esp+TM_I0]
        mov ecx, [ebx+TM_FACE_STORAGE]
        mov [ecx+edi-TM_FACE_BYTES+TM_WORD], eax
        mov ecx, [ebx+TM_FACE_STORAGE]
        mov edx, [esp+TM_I1]
        mov [ecx+edi-TM_FACE_BYTES+2*TM_WORD], edx
        mov edx, [esp+TM_I2]
        mov ecx, [ebx+TM_FACE_STORAGE]
        mov [ecx+edi-TM_FACE_BYTES+3*TM_WORD], edx
        jne tm_face
tm_faces_done:
        inc ebp
        push 0
        lea eax, [esp+TM_PRIMITIVE+TM_WORD]
        mov [ebx+TM_FACE_COUNT], ebp
        push eax
        call Gfx_PrimitiveResourceOpNative
        add esp, 2*TM_WORD
        test eax, eax
        je tm_terminate
        lea ecx, [esp+TM_IDS]
        push eax
        lea eax, [esp+TM_ID_COUNT+TM_WORD]
        push eax
        push ecx
        call Gfx_AppendResourceId
        add esp, 3*TM_WORD
tm_terminate:
        lea eax, [esp+TM_ID_COUNT]
        push 0
        lea ecx, [esp+TM_IDS+TM_WORD]
        push eax
        push ecx
        call Gfx_AppendResourceId
        lea ecx, [esp+TM_PRIMITIVE+3*TM_WORD]
        add esp, 3*TM_WORD
        push ecx
        call Gfx_FreePrimitiveOwnedFields
        lea esi, [esp+TM_LISTS+TM_WORD]
        mov eax, [esp+TM_RESULT+TM_WORD]
        add esp, TM_WORD
        mov edi, eax
        mov ecx, TM_RESULT_WORDS
        rep movsd
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, TM_FRAME
        ret
tm_vertex_eof:
        lea eax, [esp+TM_PRIMITIVE]
        push eax
        call Gfx_FreePrimitiveOwnedFields
        lea esi, [esp+TM_LISTS+TM_WORD]
        mov eax, [esp+TM_RESULT+TM_WORD]
        add esp, TM_WORD
        mov edi, eax
        mov ecx, TM_RESULT_WORDS
        rep movsd
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, TM_FRAME
        ret
tm_too_large:
        lea esi, [esp+TM_LISTS]
        mov eax, [esp+TM_RESULT]
        mov edi, eax
        mov ecx, TM_RESULT_WORDS
        rep movsd
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, TM_FRAME
        ret
    }
}

typedef char GfxTextMeshFrame132[(sizeof(GfxTextMeshFrame)==132 && offsetof(GfxTextMeshFrame,vertex_count)==0 && offsetof(GfxTextMeshFrame,coordinates)==4 && offsetof(GfxTextMeshFrame,indices)==16 && offsetof(GfxTextMeshFrame,lists)==28 && offsetof(GfxTextMeshFrame,ignored_face_count)==48 && offsetof(GfxTextMeshFrame,counts)==52 && offsetof(GfxTextMeshFrame,primitive)==72)?1:-1];
typedef char GfxTextMeshLayouts[(sizeof(GfxTextMeshVertex)==12 && sizeof(GfxTextMeshTriangle)==16 && sizeof(GfxImageResourceListsView)==20 && sizeof(GfxImageResourceCountsView)==20 && sizeof(GfxPrimitiveDescriptorView)==60 && offsetof(GfxPrimitiveDescriptorView,parameters)==56 && sizeof(GfxPrimitiveKind1Parameters)==36 && offsetof(GfxPrimitiveKind1Parameters,storage4)==4 && offsetof(GfxPrimitiveKind1Parameters,count12)==12 && offsetof(GfxPrimitiveKind1Parameters,storage16)==16 && sizeof(void*)==4 && sizeof(float)==4 && sizeof(int32_t)==4)?1:-1];

typedef char GfxTextMeshFormats24[(sizeof(GfxTextMeshFormatData)==24 && offsetof(GfxTextMeshFormatData,faces)==0 && offsetof(GfxTextMeshFormatData,vertices)==12 && offsetof(GfxTextMeshFormatData,alignment)==21 && sizeof(g_gfxTextMeshCoordinateScale)==4)?1:-1];
