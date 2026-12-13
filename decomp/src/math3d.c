/*
 * math3d.c - Recovered paletted lighting and lightmap operations
 * Target: IGN_WIN.EXE (Windows standard release, 1997)
 */

#include "math3d.h"
#include <math.h>

extern const volatile float g_math3dUnitAndZero[2];
/*
 * @original Math3d_ExpandPaletteToRGB (IGN_WIN.EXE @ 0x00465030, math3d.c)
 * @fidelity EXACT
 */
/* Borrowed native stack view, not allocated storage. Preserve the assertion
 * grouping documented in the palette evidence for VC4.2 allocation stability. */
typedef struct Math3dExpandFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t source_skip, destination_skip, rows;
    uint32_t return_address;
    const uint8_t *source;
    int32_t width, height, source_stride;
    uint8_t *destination;
    int32_t destination_stride;
    const uint8_t *palette;
} Math3dExpandFrame;
typedef char ExpandFrameSize[(sizeof(Math3dExpandFrame) == 60) ? 1 : -1];
typedef char ExpandFramePointer[(sizeof(uint8_t *) == 4) ? 1 : -1];
typedef char ExpandFrameWord[(sizeof(int32_t) == 4) ? 1 : -1];
typedef char ExpandFrameField0[(offsetof(Math3dExpandFrame, saved_ebp) == 0) ? 1 : -1];
typedef char ExpandFrameField1[(offsetof(Math3dExpandFrame, saved_edi) == 4) ? 1 : -1];
typedef char ExpandFrameField2[(offsetof(Math3dExpandFrame, saved_esi) == 8) ? 1 : -1];
typedef char ExpandFrameField3[(offsetof(Math3dExpandFrame, saved_ebx) == 12) ? 1 : -1];
typedef char ExpandFrameField4[(offsetof(Math3dExpandFrame, source_skip) == 16 &&
    offsetof(Math3dExpandFrame, destination_skip) == 20 &&
    offsetof(Math3dExpandFrame, rows) == 24 &&
    offsetof(Math3dExpandFrame, return_address) == 28 &&
    offsetof(Math3dExpandFrame, source) == 32 &&
    offsetof(Math3dExpandFrame, width) == 36 &&
    offsetof(Math3dExpandFrame, height) == 40 &&
    offsetof(Math3dExpandFrame, source_stride) == 44 &&
    offsetof(Math3dExpandFrame, destination) == 48 &&
    offsetof(Math3dExpandFrame, destination_stride) == 52 &&
    offsetof(Math3dExpandFrame, palette) == 56 && sizeof(uint32_t) == 4 &&
    sizeof(uint8_t) == 1) ? 1 : -1];

/* Register/read-lifetime exception: retain the native pointer/byte scratch
 * state at source and partial palette/store faults; see the palette evidence. */
__declspec(naked)
void Math3d_ExpandPaletteToRGB(const uint8_t *src, int32_t width, int32_t height,
                               int32_t src_stride, uint8_t *dst, int32_t dst_stride,
                               const uint8_t *palette)
{
    __asm {
        mov edx, dword ptr [esp + 12]
        sub esp, 12
        test edx, edx
        push ebx
        push esi
        push edi
        push ebp
        jle expand_done
        mov eax, dword ptr [esp + 44]
        mov ebp, dword ptr [esp + 36]
        sub eax, ebp
        mov dword ptr [esp + 24], edx
        lea ecx, [ebp + ebp * 2]
        mov dword ptr [esp + 16], eax
        mov eax, dword ptr [esp + 52]
        mov edx, dword ptr [esp + 56]
        sub eax, ecx
        mov ecx, dword ptr [esp + 48]
        mov dword ptr [esp + 20], eax
        mov eax, dword ptr [esp + 32]
    expand_row:
        test ebp, ebp
        jle expand_next_row
        mov esi, ebp
    expand_pixel:
        xor ebx, ebx
        add ecx, 3
        mov bl, byte ptr [eax]
        inc eax
        dec esi
        lea edi, [ebx + ebx * 2]
        mov bl, byte ptr [edx + edi]
        mov byte ptr [ecx - 3], bl
        mov bl, byte ptr [edx + edi + 1]
        mov byte ptr [ecx - 2], bl
        mov bl, byte ptr [edx + edi + 2]
        mov byte ptr [ecx - 1], bl
        jnz expand_pixel
    expand_next_row:
        add eax, dword ptr [esp + 16]
        add ecx, dword ptr [esp + 20]
        dec dword ptr [esp + 24]
        jnz expand_row
    expand_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 12
        ret
    }
}

/*
 * @original Math3d_ClearRGB (IGN_WIN.EXE @ 0x00464FF0, math3d.c)
 * @fidelity EXACT
 */
/* Borrowed stack view, not allocated storage. Keep these assertion groups:
 * regrouping changes unrelated VC4.2 allocation; see the complete-unit audit. */
typedef struct Math3dClearFrame {
    uint32_t saved_edi, saved_esi, saved_ebx, return_address;
    uint8_t *destination;
    int32_t width, height, stride;
} Math3dClearFrame;
typedef char ClearFrameSize[(sizeof(Math3dClearFrame) == 32) ? 1 : -1];
typedef char ClearFramePointer[(sizeof(uint8_t *) == 4) ? 1 : -1];
typedef char ClearFrameWord[(sizeof(int32_t) == 4) ? 1 : -1];
typedef char ClearFrameField0[(offsetof(Math3dClearFrame, saved_edi) == 0) ? 1 : -1];
typedef char ClearFrameField1[(offsetof(Math3dClearFrame, saved_esi) == 4) ? 1 : -1];
typedef char ClearFrameField2[(offsetof(Math3dClearFrame, saved_ebx) == 8) ? 1 : -1];
typedef char ClearFrameField3[(offsetof(Math3dClearFrame, return_address) == 12 &&
    offsetof(Math3dClearFrame, destination) == 16 &&
    offsetof(Math3dClearFrame, width) == 20 &&
    offsetof(Math3dClearFrame, height) == 24 &&
    offsetof(Math3dClearFrame, stride) == 28 && sizeof(uint32_t) == 4) ? 1 : -1];

/* Scan-register exception: native cursor is ECX and width is EDI. The prior
 * C exchanges them, including at partial write faults. Keep complete byte stores
 * and register/frame state; see windows_math3d_clear.md for the evidence. */
__declspec(naked)
void Math3d_ClearRGB(uint8_t *dst, int32_t width, int32_t height, int32_t dst_stride)
{
    __asm {
        mov edx, dword ptr [esp + 12]
        push ebx
        push esi
        test edx, edx
        push edi
        jle clear_done
        mov esi, dword ptr [esp + 28]
        mov edi, dword ptr [esp + 20]
        mov ecx, dword ptr [esp + 16]
        lea eax, [edi + edi * 2]
        sub esi, eax
    clear_row:
        test edi, edi
        jle clear_next_row
        mov eax, edi
        mov ebx, 12
    clear_pixel:
        mov byte ptr [ecx], bl
        add ecx, 3
        dec eax
        mov byte ptr [ecx - 2], bl
        mov byte ptr [ecx - 1], bl
        jnz clear_pixel
    clear_next_row:
        add ecx, esi
        dec edx
        jnz clear_row
    clear_done:
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/*
 * @original Math3d_QuantizeRGBToPalette (IGN_WIN.EXE @ 0x00464B80, math3d.c)
 * @fidelity EXACT
 */
/* Borrowed native frame, not allocated storage. Keep the assertion grouping
 * documented in the quantizer evidence to preserve VC4.2 allocation elsewhere. */
typedef struct Math3dQuantizeFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t rows;
    uint32_t return_address;
    const uint8_t *source;
    int32_t width, height, source_stride;
    uint8_t *destination;
    int32_t destination_stride;
    const uint8_t *table;
} Math3dQuantizeFrame;
typedef char QuantizeFrameSize[(sizeof(Math3dQuantizeFrame) == 52) ? 1 : -1];
typedef char QuantizeFramePointer[(sizeof(uint8_t *) == 4) ? 1 : -1];
typedef char QuantizeFrameWord[(sizeof(int32_t) == 4) ? 1 : -1];
typedef char QuantizeFrameField0[(offsetof(Math3dQuantizeFrame, saved_ebp) == 0) ? 1 : -1];
typedef char QuantizeFrameField1[(offsetof(Math3dQuantizeFrame, saved_edi) == 4) ? 1 : -1];
typedef char QuantizeFrameField2[(offsetof(Math3dQuantizeFrame, saved_esi) == 8) ? 1 : -1];
typedef char QuantizeFrameField3[(offsetof(Math3dQuantizeFrame, saved_ebx) == 12) ? 1 : -1];
typedef char QuantizeFrameField4[(offsetof(Math3dQuantizeFrame, rows) == 16) ? 1 : -1];
typedef char QuantizeFrameField5[(offsetof(Math3dQuantizeFrame, return_address) == 20) ? 1 : -1];
typedef char QuantizeFrameField6[(offsetof(Math3dQuantizeFrame, source) == 24 &&
    offsetof(Math3dQuantizeFrame, width) == 28 &&
    offsetof(Math3dQuantizeFrame, height) == 32 &&
    offsetof(Math3dQuantizeFrame, source_stride) == 36 &&
    offsetof(Math3dQuantizeFrame, destination) == 40 &&
    offsetof(Math3dQuantizeFrame, destination_stride) == 44 &&
    offsetof(Math3dQuantizeFrame, table) == 48 && sizeof(uint32_t) == 4 &&
    sizeof(uint8_t) == 1) ? 1 : -1];

/* Native byte-scratch/register exception; the C candidate preserves input
 * order but changes processor state at partial read/write faults. */
__declspec(naked)
void Math3d_QuantizeRGBToPalette(const uint8_t *src, int32_t width, int32_t height,
                                 int32_t src_stride, uint8_t *dst, int32_t dst_stride,
                                 const uint8_t *table_32k)
{
    __asm {
        mov eax, dword ptr [esp + 12]
        sub esp, 4
        test eax, eax
        push ebx
        push esi
        push edi
        push ebp
        jle quantize_done
        mov ebp, dword ptr [esp + 48]
        mov dword ptr [esp + 16], eax
    quantize_row:
        mov esi, dword ptr [esp + 24]
        mov eax, dword ptr [esp + 40]
        cmp dword ptr [esp + 28], 0
        jle quantize_next_row
        mov edi, dword ptr [esp + 28]
    quantize_pixel:
        mov cl, byte ptr [esi + 1]
        xor edx, edx
        and cl, 0xf8
        xor ebx, ebx
        mov dl, cl
        inc eax
        mov cl, byte ptr [esi]
        add esi, 3
        and cl, 0xf8
        mov bl, cl
        mov cl, byte ptr [esi - 1]
        shl ebx, 5
        shr cl, 3
        add edx, ebx
        xor ebx, ebx
        dec edi
        mov bl, cl
        lea edx, [ebx + edx * 4]
        mov cl, byte ptr [edx + ebp]
        mov byte ptr [eax - 1], cl
        jnz quantize_pixel
    quantize_next_row:
        mov eax, dword ptr [esp + 36]
        mov ecx, dword ptr [esp + 44]
        add dword ptr [esp + 24], eax
        add dword ptr [esp + 40], ecx
        dec dword ptr [esp + 16]
        jnz quantize_row
    quantize_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 4
        ret
    }
}



#include "crt_float_to_integer.h"

extern const volatile float g_math3dLightmapScale;

/* Borrowed mixed-use stack view. These assertion groups also retain the
 * unedited setup code under the pinned compiler; see the modulation evidence. */
typedef union Math3dModulateWord {
    int32_t integer;
    uint32_t bits;
    float real;
    const uint8_t *pointer;
} Math3dModulateWord;

typedef struct Math3dModulateFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t texture_height_fixed, texture_width_fixed;
    Math3dModulateWord height_or_pixel;
    int32_t start_v, start_u, texture_pitch;
    int32_t step_u_x, step_v_x, step_u_y, step_v_y;
    Math3dModulateWord width_or_row;
    const uint8_t *light_pixel;
    int32_t light_u, light_v;
    const uint8_t *texture_pixels;
    int32_t step_light_x, columns, step_light_y, rows;
    uint32_t return_address;
    int32_t unused[6];
    const uint8_t *lightmap;
    int32_t lightmap_u0, lightmap_v0, lightmap_u1, lightmap_v1, lightmap_stride;
    uint8_t *destination;
    int32_t width, height, destination_stride;
    const TextureUVMatrix *matrix;
    const TextureSurface *texture;
} Math3dModulateFrame;

enum {
    MOD_LOCAL_BYTES = 76,
    MOD_TEX_H = offsetof(Math3dModulateFrame, texture_height_fixed),
    MOD_TEX_W = offsetof(Math3dModulateFrame, texture_width_fixed),
    MOD_HEIGHT_PIXEL = offsetof(Math3dModulateFrame, height_or_pixel),
    MOD_START_V = offsetof(Math3dModulateFrame, start_v),
    MOD_START_U = offsetof(Math3dModulateFrame, start_u),
    MOD_PITCH = offsetof(Math3dModulateFrame, texture_pitch),
    MOD_STEP_UX = offsetof(Math3dModulateFrame, step_u_x),
    MOD_STEP_VX = offsetof(Math3dModulateFrame, step_v_x),
    MOD_STEP_UY = offsetof(Math3dModulateFrame, step_u_y),
    MOD_STEP_VY = offsetof(Math3dModulateFrame, step_v_y),
    MOD_WIDTH_ROW = offsetof(Math3dModulateFrame, width_or_row),
    MOD_LIGHT_PIXEL = offsetof(Math3dModulateFrame, light_pixel),
    MOD_LIGHT_U = offsetof(Math3dModulateFrame, light_u),
    MOD_LIGHT_V = offsetof(Math3dModulateFrame, light_v),
    MOD_PIXELS = offsetof(Math3dModulateFrame, texture_pixels),
    MOD_STEP_LX = offsetof(Math3dModulateFrame, step_light_x),
    MOD_COLUMNS = offsetof(Math3dModulateFrame, columns),
    MOD_STEP_LY = offsetof(Math3dModulateFrame, step_light_y),
    MOD_ROWS = offsetof(Math3dModulateFrame, rows),
    MOD_RETURN = offsetof(Math3dModulateFrame, return_address),
    MOD_UNUSED = offsetof(Math3dModulateFrame, unused),
    MOD_LIGHTMAP = offsetof(Math3dModulateFrame, lightmap),
    MOD_LIGHT_U0 = offsetof(Math3dModulateFrame, lightmap_u0),
    MOD_LIGHT_V0 = offsetof(Math3dModulateFrame, lightmap_v0),
    MOD_LIGHT_U1 = offsetof(Math3dModulateFrame, lightmap_u1),
    MOD_LIGHT_V1 = offsetof(Math3dModulateFrame, lightmap_v1),
    MOD_LIGHT_STRIDE = offsetof(Math3dModulateFrame, lightmap_stride),
    MOD_DESTINATION = offsetof(Math3dModulateFrame, destination),
    MOD_WIDTH = offsetof(Math3dModulateFrame, width),
    MOD_HEIGHT = offsetof(Math3dModulateFrame, height),
    MOD_DEST_STRIDE = offsetof(Math3dModulateFrame, destination_stride),
    MOD_MATRIX = offsetof(Math3dModulateFrame, matrix),
    MOD_TEXTURE = offsetof(Math3dModulateFrame, texture)
};

typedef char ModulateFrameCheck0[(sizeof(Math3dModulateFrame) == 168) ? 1 : -1];
typedef char ModulateFrameCheck1[(sizeof(Math3dModulateWord) == 4) ? 1 : -1];
typedef char ModulateFrameCheck2[(sizeof(int32_t) == 4 && sizeof(uint32_t) == 4) ? 1 : -1];
typedef char ModulateFrameCheck3[(sizeof(uint8_t *) == 4 && sizeof(uint8_t) == 1) ? 1 : -1];
typedef char ModulateFrameCheck4[(offsetof(Math3dModulateFrame, saved_ebp) == 0) ? 1 : -1];
typedef char ModulateFrameCheck5[(offsetof(Math3dModulateFrame, saved_edi) == 4) ? 1 : -1];
typedef char ModulateFrameCheck6[(offsetof(Math3dModulateFrame, saved_esi) == 8) ? 1 : -1];
typedef char ModulateFrameCheck7[(offsetof(Math3dModulateFrame, saved_ebx) == 12) ? 1 : -1];
typedef char ModulateFrameCheck8[(offsetof(Math3dModulateFrame, texture_height_fixed) == 16) ? 1 : -1];
typedef char ModulateFrameCheck9[(offsetof(Math3dModulateFrame, texture_width_fixed) == 20) ? 1 : -1];
typedef char ModulateFrameCheck10[(offsetof(Math3dModulateFrame, height_or_pixel) == 24) ? 1 : -1];
typedef char ModulateFrameCheck11[(offsetof(Math3dModulateFrame, start_v) == 28) ? 1 : -1];
typedef char ModulateFrameCheck12[(offsetof(Math3dModulateFrame, start_u) == 32) ? 1 : -1];
typedef char ModulateFrameCheck13[(offsetof(Math3dModulateFrame, texture_pitch) == 36) ? 1 : -1];
typedef char ModulateFrameCheck14[(offsetof(Math3dModulateFrame, step_u_x) == 40) ? 1 : -1];
typedef char ModulateFrameCheck15[(offsetof(Math3dModulateFrame, step_v_x) == 44) ? 1 : -1];
typedef char ModulateFrameCheck16[(offsetof(Math3dModulateFrame, step_u_y) == 48) ? 1 : -1];
typedef char ModulateFrameCheck17[(offsetof(Math3dModulateFrame, step_v_y) == 52) ? 1 : -1];
typedef char ModulateFrameCheck18[(offsetof(Math3dModulateFrame, width_or_row) == 56) ? 1 : -1];
typedef char ModulateFrameCheck19[(offsetof(Math3dModulateFrame, light_pixel) == 60) ? 1 : -1];
typedef char ModulateFrameCheck20[(offsetof(Math3dModulateFrame, light_u) == 64) ? 1 : -1];
typedef char ModulateFrameCheck21[(offsetof(Math3dModulateFrame, light_v) == 68) ? 1 : -1];
typedef char ModulateFrameCheck22[(offsetof(Math3dModulateFrame, texture_pixels) == 72) ? 1 : -1];
typedef char ModulateFrameCheck23[(offsetof(Math3dModulateFrame, step_light_x) == 76) ? 1 : -1];
typedef char ModulateFrameCheck24[(offsetof(Math3dModulateFrame, columns) == 80) ? 1 : -1];
typedef char ModulateFrameCheck25[(offsetof(Math3dModulateFrame, step_light_y) == 84) ? 1 : -1];
typedef char ModulateFrameCheck26[(offsetof(Math3dModulateFrame, rows) == 88) ? 1 : -1];
typedef char ModulateFrameCheck27[(offsetof(Math3dModulateFrame, return_address) == 92) ? 1 : -1];
typedef char ModulateFrameCheck28[(offsetof(Math3dModulateFrame, unused) == 96) ? 1 : -1];
typedef char ModulateFrameCheck29[(offsetof(Math3dModulateFrame, lightmap) == 120) ? 1 : -1];
typedef char ModulateFrameCheck30[(offsetof(Math3dModulateFrame, lightmap_u0) == 124) ? 1 : -1];
typedef char ModulateFrameCheck31[(offsetof(Math3dModulateFrame, lightmap_v0) == 128) ? 1 : -1];
typedef char ModulateFrameCheck32[(offsetof(Math3dModulateFrame, lightmap_u1) == 132) ? 1 : -1];
typedef char ModulateFrameCheck33[(offsetof(Math3dModulateFrame, lightmap_v1) == 136) ? 1 : -1];
typedef char ModulateFrameCheck34[(offsetof(Math3dModulateFrame, lightmap_stride) == 140) ? 1 : -1];
typedef char ModulateFrameCheck35[(offsetof(Math3dModulateFrame, destination) == 144) ? 1 : -1];
typedef char ModulateFrameCheck36[(offsetof(Math3dModulateFrame, width) == 148) ? 1 : -1];
typedef char ModulateFrameCheck37[(offsetof(Math3dModulateFrame, height) == 152) ? 1 : -1];
typedef char ModulateFrameCheck38[(offsetof(Math3dModulateFrame, destination_stride) == 156) ? 1 : -1];
typedef char ModulateFrameCheck39[(offsetof(Math3dModulateFrame, matrix) == 160) ? 1 : -1];
typedef char ModulateFrameCheck40[(offsetof(Math3dModulateFrame, texture) == 164) ? 1 : -1];
typedef char ModulateFrameComplete[(sizeof(TextureSurface) == 24 && offsetof(TextureSurface, width) == 4 && offsetof(TextureSurface, height) == 8
    && offsetof(TextureSurface, pixels) == 16 && offsetof(TextureSurface, pitch) == 20
    && offsetof(TextureUVMatrix, u0) == 12 && offsetof(TextureUVMatrix, v0) == 16
    && offsetof(TextureUVMatrix, u1) == 32 && offsetof(TextureUVMatrix, v1) == 36
    && offsetof(TextureUVMatrix, u2) == 72 && offsetof(TextureUVMatrix, v2) == 76) ? 1 : -1];

/* @original Math3d_ModulateTextureLightmap (IGN_WIN.EXE @ 0x00464C00, math3d.c)
 * @fidelity EXACT
 * Live x87/private-FTOL and partial-publication exception. Preserve extended
 * denominators, mixed-use frame words, unchecked divisions and transient stores.
 */
__declspec(naked)
void Math3d_ModulateTextureLightmap(
    int32_t unused1, int32_t unused2, int32_t unused3,
    int32_t unused4, int32_t unused5, int32_t unused6,
    const uint8_t *lightmap_src,
    int32_t lightmap_u0, int32_t lightmap_v0,
    int32_t lightmap_u1, int32_t lightmap_v1,
    int32_t lightmap_stride,
    uint8_t *dst,
    int32_t width, int32_t height,
    int32_t dst_stride,
    const TextureUVMatrix *uv_matrix,
    const TextureSurface *texture)
{
    __asm {
        sub esp, MOD_LOCAL_BYTES
        push ebx
        push esi
        mov esi, dword ptr [esp + MOD_TEXTURE - 8]
        push edi
        mov edi, dword ptr [esp + MOD_MATRIX - 4]
        push ebp
        fild dword ptr [esi + 4]
        mov ebx, dword ptr [esi + 4]
        fstp dword ptr [esp + MOD_WIDTH_ROW]
        fild dword ptr [esp + MOD_WIDTH]
        fld dword ptr [edi + 32]
        fsub dword ptr [edi + 12]
        fmul dword ptr [esp + MOD_WIDTH_ROW]
        fdiv st(0), st(1)
        fmul g_math3dLightmapScale
        call _ftol
        fild dword ptr [esi + 8]
        mov ebp, dword ptr [esi + 8]
        mov dword ptr [esp + MOD_STEP_UX], eax
        fstp dword ptr [esp + MOD_HEIGHT_PIXEL]
        fild dword ptr [esp + MOD_HEIGHT]
        fld dword ptr [edi + 72]
        fsub dword ptr [edi + 12]
        fmul dword ptr [esp + MOD_HEIGHT_PIXEL]
        fdiv st(0), st(1)
        fmul g_math3dLightmapScale
        call _ftol
        mov dword ptr [esp + MOD_STEP_UY], eax
        fld dword ptr [edi + 36]
        fsub dword ptr [edi + 16]
        fmul dword ptr [esp + MOD_WIDTH_ROW]
        fdiv st(0), st(2)
        fmul g_math3dLightmapScale
        call _ftol
        mov dword ptr [esp + MOD_STEP_VX], eax
        fld dword ptr [edi + 76]
        fsub dword ptr [edi + 16]
        fmul dword ptr [esp + MOD_HEIGHT_PIXEL]
        fdivrp st(1), st(0)
        fmul g_math3dLightmapScale
        call _ftol
        mov dword ptr [esp + MOD_STEP_VY], eax
        mov eax, dword ptr [esp + MOD_LIGHT_U1]
        shl eax, 16
        sub eax, dword ptr [esp + MOD_LIGHT_U0]
        cdq
        idiv dword ptr [esp + MOD_WIDTH]
        mov dword ptr [esp + MOD_STEP_LX], eax
        mov eax, dword ptr [esp + MOD_LIGHT_V1]
        shl eax, 16
        shl ebx, 16
        sub eax, dword ptr [esp + MOD_LIGHT_V0]
        shl ebp, 16
        mov dword ptr [esp + MOD_TEX_W], ebx
        cdq
        fstp st(0)
        idiv dword ptr [esp + MOD_HEIGHT]
        mov dword ptr [esp + MOD_STEP_LY], eax
        mov dword ptr [esp + MOD_TEX_H], ebp
        mov eax, dword ptr [esi + 20]
        cmp dword ptr [esp + MOD_STEP_UX], ebx
        mov dword ptr [esp + MOD_PITCH], eax
        jle modulate_ux_nonnegative
    modulate_ux_reduce:
        mov eax, dword ptr [esp + MOD_TEX_W]
        sub dword ptr [esp + MOD_STEP_UX], eax
        cmp dword ptr [esp + MOD_STEP_UX], eax
        jg modulate_ux_reduce
    modulate_ux_nonnegative:
        cmp dword ptr [esp + MOD_STEP_UX], 0
        jge modulate_vx_bound
    modulate_ux_add:
        mov eax, dword ptr [esp + MOD_TEX_W]
        add dword ptr [esp + MOD_STEP_UX], eax
        js modulate_ux_add
    modulate_vx_bound:
        mov eax, dword ptr [esp + MOD_TEX_H]
        cmp dword ptr [esp + MOD_STEP_VX], eax
        jle modulate_vx_nonnegative
    modulate_vx_reduce:
        mov eax, dword ptr [esp + MOD_TEX_H]
        sub dword ptr [esp + MOD_STEP_VX], eax
        cmp dword ptr [esp + MOD_STEP_VX], eax
        jg modulate_vx_reduce
    modulate_vx_nonnegative:
        cmp dword ptr [esp + MOD_STEP_VX], 0
        jge modulate_uy_bound
    modulate_vx_add:
        mov eax, dword ptr [esp + MOD_TEX_H]
        add dword ptr [esp + MOD_STEP_VX], eax
        js modulate_vx_add
    modulate_uy_bound:
        mov eax, dword ptr [esp + MOD_TEX_W]
        cmp dword ptr [esp + MOD_STEP_UY], eax
        jle modulate_uy_nonnegative
    modulate_uy_reduce:
        mov eax, dword ptr [esp + MOD_TEX_W]
        sub dword ptr [esp + MOD_STEP_UY], eax
        cmp dword ptr [esp + MOD_STEP_UY], eax
        jg modulate_uy_reduce
    modulate_uy_nonnegative:
        cmp dword ptr [esp + MOD_STEP_UY], 0
        jge modulate_vy_bound
    modulate_uy_add:
        mov eax, dword ptr [esp + MOD_TEX_W]
        add dword ptr [esp + MOD_STEP_UY], eax
        js modulate_uy_add
    modulate_vy_bound:
        mov eax, dword ptr [esp + MOD_TEX_H]
        cmp dword ptr [esp + MOD_STEP_VY], eax
        jle modulate_vy_nonnegative
    modulate_vy_reduce:
        mov eax, dword ptr [esp + MOD_TEX_H]
        sub dword ptr [esp + MOD_STEP_VY], eax
        cmp dword ptr [esp + MOD_STEP_VY], eax
        jg modulate_vy_reduce
    modulate_vy_nonnegative:
        cmp dword ptr [esp + MOD_STEP_VY], 0
        jge modulate_initial_u
    modulate_vy_add:
        mov eax, dword ptr [esp + MOD_TEX_H]
        add dword ptr [esp + MOD_STEP_VY], eax
        js modulate_vy_add
    modulate_initial_u:
        fld dword ptr [edi + 12]
        fmul dword ptr [esp + MOD_WIDTH_ROW]
        fmul g_math3dLightmapScale
        call _ftol
        fld dword ptr [edi + 16]
        fmul dword ptr [esp + MOD_HEIGHT_PIXEL]
        mov dword ptr [esp + MOD_START_U], eax
        fmul g_math3dLightmapScale
        call _ftol
        mov dword ptr [esp + MOD_START_V], eax
        mov eax, dword ptr [esp + MOD_TEX_W]
        cmp dword ptr [esp + MOD_START_U], eax
        jle modulate_initial_u_nonnegative
    modulate_initial_u_reduce:
        mov eax, dword ptr [esp + MOD_START_U]
        cdq
        idiv dword ptr [esp + MOD_TEX_W]
        mov dword ptr [esp + MOD_START_U], edx
        cmp edx, dword ptr [esp + MOD_TEX_W]
        jg modulate_initial_u_reduce
    modulate_initial_u_nonnegative:
        cmp dword ptr [esp + MOD_START_U], 0
        jge modulate_initial_v_bound
    modulate_initial_u_add:
        mov eax, dword ptr [esp + MOD_TEX_W]
        add dword ptr [esp + MOD_START_U], eax
        js modulate_initial_u_add
    modulate_initial_v_bound:
        mov eax, dword ptr [esp + MOD_TEX_H]
        cmp dword ptr [esp + MOD_START_V], eax
        jle modulate_initial_v_nonnegative
    modulate_initial_v_reduce:
        mov eax, dword ptr [esp + MOD_START_V]
        cdq
        idiv dword ptr [esp + MOD_TEX_H]
        mov dword ptr [esp + MOD_START_V], edx
        cmp edx, dword ptr [esp + MOD_TEX_H]
        jg modulate_initial_v_reduce
    modulate_initial_v_nonnegative:
        cmp dword ptr [esp + MOD_START_V], 0
        jge modulate_raster_start
    modulate_initial_v_add:
        mov eax, dword ptr [esp + MOD_TEX_H]
        add dword ptr [esp + MOD_START_V], eax
        js modulate_initial_v_add
    modulate_raster_start:
        mov eax, dword ptr [esp + MOD_LIGHT_V0]
        mov ecx, dword ptr [esi + 16]
        mov dword ptr [esp + MOD_LIGHT_V], eax
        mov dword ptr [esp + MOD_PIXELS], ecx
        cmp dword ptr [esp + MOD_HEIGHT], 0
        jle modulate_done
        mov eax, dword ptr [esp + MOD_HEIGHT]
        mov dword ptr [esp + MOD_ROWS], eax
    modulate_row:
        mov eax, dword ptr [esp + MOD_LIGHT_U0]
        mov edi, dword ptr [esp + MOD_START_U]
        mov ebp, dword ptr [esp + MOD_START_V]
        mov esi, dword ptr [esp + MOD_DESTINATION]
        mov dword ptr [esp + MOD_LIGHT_U], eax
        mov eax, dword ptr [esp + MOD_LIGHT_V]
        cdq
        and edx, 0xffff
        add eax, edx
        sar eax, 16
        imul eax, dword ptr [esp + MOD_LIGHT_STRIDE]
        add eax, dword ptr [esp + MOD_LIGHTMAP]
        cmp dword ptr [esp + MOD_WIDTH], 0
        mov dword ptr [esp + MOD_WIDTH_ROW], eax
        jle modulate_next_row
        mov eax, dword ptr [esp + MOD_WIDTH]
        mov dword ptr [esp + MOD_COLUMNS], eax
    modulate_pixel:
        mov eax, dword ptr [esp + MOD_LIGHT_U]
        cdq
        and edx, 0xffff
        add eax, edx
        sar eax, 16
        lea eax, [eax + eax * 2]
        mov dword ptr [esp + MOD_HEIGHT_PIXEL], eax
        mov eax, ebp
        cdq
        and edx, 0xffff
        add eax, edx
        sar eax, 16
        mov ecx, eax
        mov eax, edi
        cdq
        imul ecx, dword ptr [esp + MOD_PITCH]
        and edx, 0xffff
        add eax, edx
        xor edx, edx
        sar eax, 16
        add ecx, eax
        mov eax, dword ptr [esp + MOD_HEIGHT_PIXEL]
        add eax, dword ptr [esp + MOD_WIDTH_ROW]
        lea ecx, [ecx + ecx * 2]
        add ecx, dword ptr [esp + MOD_PIXELS]
        mov dword ptr [esp + MOD_LIGHT_PIXEL], eax
        xor eax, eax
        mov ebx, dword ptr [esp + MOD_LIGHT_PIXEL]
        mov dword ptr [esp + MOD_HEIGHT_PIXEL], ecx
        mov al, byte ptr [ebx]
        xor ecx, ecx
        mov ebx, dword ptr [esp + MOD_HEIGHT_PIXEL]
        mov cl, byte ptr [ebx]
        mov ebx, dword ptr [esp + MOD_LIGHT_PIXEL]
        imul eax, ecx
        shr eax, 7
        xor ecx, ecx
        mov cl, byte ptr [ebx + 1]
        mov ebx, dword ptr [esp + MOD_HEIGHT_PIXEL]
        mov dl, byte ptr [ebx + 1]
        imul ecx, edx
        shr ecx, 7
        xor edx, edx
        mov dl, byte ptr [ebx + 2]
        mov ebx, dword ptr [esp + MOD_LIGHT_PIXEL]
        mov dword ptr [esp + MOD_HEIGHT_PIXEL], 0
        mov bl, byte ptr [ebx + 2]
        mov byte ptr [esp + MOD_HEIGHT_PIXEL], bl
        mov byte ptr [esi], al
        imul edx, dword ptr [esp + MOD_HEIGHT_PIXEL]
        shr edx, 7
        cmp eax, 256
        jl modulate_red_ready
        mov byte ptr [esi], 255
    modulate_red_ready:
        cmp ecx, 256
        mov byte ptr [esi + 1], cl
        jl modulate_green_ready
        mov byte ptr [esi + 1], 255
    modulate_green_ready:
        cmp edx, 256
        mov byte ptr [esi + 2], dl
        jl modulate_blue_ready
        mov byte ptr [esi + 2], 255
    modulate_blue_ready:
        add esi, 3
        mov eax, dword ptr [esp + MOD_STEP_LX]
        add edi, dword ptr [esp + MOD_STEP_UX]
        add ebp, dword ptr [esp + MOD_STEP_VX]
        add dword ptr [esp + MOD_LIGHT_U], eax
        cmp ebp, dword ptr [esp + MOD_TEX_H]
        jle modulate_pixel_v_ready
        sub ebp, dword ptr [esp + MOD_TEX_H]
    modulate_pixel_v_ready:
        cmp edi, dword ptr [esp + MOD_TEX_W]
        jle modulate_pixel_u_ready
        sub edi, dword ptr [esp + MOD_TEX_W]
    modulate_pixel_u_ready:
        dec dword ptr [esp + MOD_COLUMNS]
        jnz modulate_pixel
    modulate_next_row:
        mov eax, dword ptr [esp + MOD_STEP_LY]
        mov ecx, dword ptr [esp + MOD_STEP_UY]
        mov edx, dword ptr [esp + MOD_STEP_VY]
        add dword ptr [esp + MOD_LIGHT_V], eax
        mov eax, dword ptr [esp + MOD_TEX_H]
        add dword ptr [esp + MOD_START_U], ecx
        add dword ptr [esp + MOD_START_V], edx
        cmp dword ptr [esp + MOD_START_V], eax
        jle modulate_row_v_ready
        sub dword ptr [esp + MOD_START_V], eax
    modulate_row_v_ready:
        mov eax, dword ptr [esp + MOD_TEX_W]
        cmp dword ptr [esp + MOD_START_U], eax
        jle modulate_row_u_ready
        sub dword ptr [esp + MOD_START_U], eax
    modulate_row_u_ready:
        mov eax, dword ptr [esp + MOD_DEST_STRIDE]
        add dword ptr [esp + MOD_DESTINATION], eax
        dec dword ptr [esp + MOD_ROWS]
        jnz modulate_row
    modulate_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, MOD_LOCAL_BYTES
        ret
    }
}

typedef char Math3d_LightmapVertex20[(sizeof(LightmapVertex) == 20) ? 1 : -1];
typedef char Math3d_LightmapMesh24[(sizeof(LightmapMesh) == 24) ? 1 : -1];
typedef char Math3d_LightmapIndices16[(offsetof(LightmapMesh, indices) == 16) ? 1 : -1];
typedef char Math3d_LightmapUVs20[(offsetof(LightmapMesh, uvs) == 20) ? 1 : -1];

extern LightmapVertex g_lightmapTriangleVertices[3];
extern LightmapVertex g_lightmapQuadVertices[4];


/*
 * @original Math3d_ApplyLight (IGN_WIN.EXE @ 0x004655F0, math3d.c)
 * @fidelity EXACT
 * Complete native C instruction/precision and write-order reconstruction; see
 * windows_math3d_apply_light_matching.md. The nonpositive-height guard follows
 * edge setup and scale reads, and the signed channel results only clamp high.
 */
void Math3d_ApplyLight(int32_t width, int32_t height, uint8_t *dst,
                       const Vec3d *p0, const Vec3d *p1,
                       const Vec3d *p2, const Vec3d *p3,
                       const Vec3d *normal, const Vec3d *light_pos,
                       const LightSource *light, const LightingParams *context) {
    float dot;
    double dist;
    double atten;
    double light_val;
    Vec3d pt_curr;
    Vec3d pt_step;
    Vec3d left_curr;
    Vec3d left_step;
    Vec3d right_curr;
    Vec3d right_step;
    float scale_r;
    float scale_g;
    float scale_b;
    float width_scale;
    int32_t row;
    int32_t col;
    int32_t row_offset;

    dot = Vec3d_NormalizedDiffDot(normal, p0, light_pos);
    dist = Vec3d_Distance(p0, light_pos);
    atten = 300.0f / ((float)(dist * dist) + g_math3dUnitAndZero[0]);
    light_val = context->intensity_scale * dot;
    light_val *= *(const float *)((uint32_t)light + offsetof(LightSource, intensity));
    light_val *= atten;

    if (light_val < 0.005) {
        return;
    }

    left_curr = *p0;
    left_step = *p2;
    Vec3d_Subtract(&left_step, p0);
    Vec3d_ScaleDiv(&left_step, (float)height);

    right_curr = *p1;
    right_step = *p3;
    Vec3d_Subtract(&right_step, p1);
    Vec3d_ScaleDiv(&right_step, (float)height);

    scale_r = (float)light->color_r * context->intensity_scale * light->intensity;
    scale_g = (float)light->color_g * context->intensity_scale * light->intensity;
    scale_b = (float)light->color_b * context->intensity_scale * light->intensity;

    if (height <= 0) {
        return;
    }

    width_scale = (float)width;
    row_offset = 0;
    for (row = height; row != 0; --row) {
        pt_curr = left_curr;
        pt_step = right_curr;
        Vec3d_Subtract(&pt_step, &left_curr);
        Vec3d_ScaleDiv(&pt_step, width_scale);

        if (width > 0) {
            int32_t pixel_offset = row_offset;
            for (col = width; col != 0; --col) {
                dot = Vec3d_NormalizedDiffDot(normal, &pt_curr, light_pos);
                if (dot > g_math3dUnitAndZero[1]) {
                    double dist_sq = Vec3d_DistanceSquared(&pt_curr, light_pos);
                    double factor = (300.0f / ((float)dist_sq + g_math3dUnitAndZero[0])) * dot;
                    uint8_t *pix = dst + pixel_offset;
                    int32_t r = (int32_t)((int32_t)pix[0] + factor * scale_r);
                    int32_t g = (int32_t)((int32_t)pix[1] + factor * scale_g);
                    int32_t b = (int32_t)((int32_t)pix[2] + factor * scale_b);

                    if (r < 256) pix[0] = (uint8_t)r;
                    else pix[0] = 255;
                    if (g < 256) pix[1] = (uint8_t)g;
                    else pix[1] = 255;
                    if (b < 256) pix[2] = (uint8_t)b;
                    else pix[2] = 255;
                }
                Vec3d_Add(&pt_curr, &pt_step);
                pixel_offset += 3;
            }
        }

        Vec3d_Add(&left_curr, &left_step);
        Vec3d_Add(&right_curr, &right_step);
        row_offset += 0x300;
    }
}
/* @original Math3d_SetupTriangleLightmapQuad (IGN_WIN.EXE @ 0x004650B0, original Windows source unknown) */
/* @fidelity EXACT
 * Complete native C form; see windows_math3d_quad_matching.md. Base coordinates
 * stay cached while mesh/index/UV fields are reloaded after each publication.
 * The two work vectors and float scalar cells are reused across phases. */
void Math3d_SetupTriangleLightmapQuad(const Vec3d *base_pos, const LightmapMesh *mesh, int32_t triangle_index)
{
    Vec3d tri_pos[3];
    Vec3d edge_vec;
    Vec3d apex_vec;
    Vec3d corner2;
    Vec3d corner3;
    float len_apex;
    float len_edge;
    float t;
    double delta_u;
    double delta_v;
    int32_t longest_edge;
    int32_t v_start;
    int32_t v_apex;
    int32_t v_end;
    int i;
    double base_x, base_y, base_z;

    base_x = base_pos->x;
    base_y = base_pos->y;
    base_z = base_pos->z;

    g_lightmapTriangleVertices[0].x = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 1] * 3 + 0] + base_x);
    g_lightmapTriangleVertices[0].y = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 1] * 3 + 1] + base_y);
    g_lightmapTriangleVertices[0].z = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 1] * 3 + 2] + base_z);

    g_lightmapTriangleVertices[1].x = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 2] * 3 + 0] + base_x);
    g_lightmapTriangleVertices[1].y = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 2] * 3 + 1] + base_y);
    g_lightmapTriangleVertices[1].z = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 2] * 3 + 2] + base_z);

    g_lightmapTriangleVertices[2].x = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 3] * 3 + 0] + base_x);
    g_lightmapTriangleVertices[2].y = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 3] * 3 + 1] + base_y);
    g_lightmapTriangleVertices[2].z = (float)(mesh->vertices[mesh->indices[triangle_index * 4 + 3] * 3 + 2] + base_z);

    g_lightmapTriangleVertices[0].u = mesh->uvs[triangle_index * 6 + 0];
    g_lightmapTriangleVertices[0].v = mesh->uvs[triangle_index * 6 + 1];
    g_lightmapTriangleVertices[1].u = mesh->uvs[triangle_index * 6 + 2];
    g_lightmapTriangleVertices[1].v = mesh->uvs[triangle_index * 6 + 3];
    g_lightmapTriangleVertices[2].u = mesh->uvs[triangle_index * 6 + 4];
    g_lightmapTriangleVertices[2].v = mesh->uvs[triangle_index * 6 + 5];

    for (i = 0; i < 3; ++i) {
        tri_pos[i].x = (double)g_lightmapTriangleVertices[i].x;
        tri_pos[i].y = (double)g_lightmapTriangleVertices[i].y;
        tri_pos[i].z = (double)g_lightmapTriangleVertices[i].z;
    }

    edge_vec = tri_pos[0];
    apex_vec = tri_pos[1];
    /* len_apex/len_edge first hold the selected squared distance and candidate;
     * their later assignments reuse those native cells for the two lengths. */
    len_apex = (float)Vec3d_DistanceSquared(&edge_vec, &apex_vec);
    longest_edge = 0;

    {
        /* Original compares ST0 before publishing its rounded float. */
        edge_vec = tri_pos[1];
        apex_vec = tri_pos[2];
        len_edge = Vec3d_DistanceSquared(&edge_vec, &apex_vec);
        if (len_edge > len_apex) {
            longest_edge = 1;
            len_apex = (float)len_edge;
        }
    }

    {
        float dist2;
        edge_vec = tri_pos[2];
        apex_vec = tri_pos[0];
        dist2 = Vec3d_DistanceSquared(&edge_vec, &apex_vec);
        if (dist2 > len_apex) {
            longest_edge = 2;
        }
    }

    v_start = (longest_edge + 1) % 3;
    v_apex  = (longest_edge + 2) % 3;
    v_end   = (longest_edge + 3) % 3;

    edge_vec = tri_pos[v_end];
    Vec3d_Subtract(&edge_vec, &tri_pos[v_start]);

    apex_vec = tri_pos[v_apex];
    Vec3d_Subtract(&apex_vec, &tri_pos[v_start]);

    len_edge = (float)Vec3d_Length(&edge_vec);
    len_apex = (float)Vec3d_Length(&apex_vec);

    Vec3d_Normalize(&edge_vec);
    Vec3d_Normalize(&apex_vec);

    t = (float)((Vec3d_DotProduct(&apex_vec, &edge_vec) * (double)len_apex) / (double)len_edge);

    edge_vec = tri_pos[v_end];
    Vec3d_Subtract(&edge_vec, &tri_pos[v_start]);
    Vec3d_ScaleMul(&edge_vec, t);
    Vec3d_Add(&edge_vec, &tri_pos[v_start]);

    apex_vec = tri_pos[v_apex];
    Vec3d_Subtract(&apex_vec, &edge_vec);

    corner2 = tri_pos[v_start];
    Vec3d_Add(&corner2, &apex_vec);

    corner3 = tri_pos[v_end];
    Vec3d_Add(&corner3, &apex_vec);

    g_lightmapQuadVertices[0].x = (float)tri_pos[v_end].x;
    g_lightmapQuadVertices[0].y = (float)tri_pos[v_end].y;
    g_lightmapQuadVertices[0].z = (float)tri_pos[v_end].z;
    g_lightmapQuadVertices[0].u = g_lightmapTriangleVertices[v_end].u;
    g_lightmapQuadVertices[0].v = g_lightmapTriangleVertices[v_end].v;

    g_lightmapQuadVertices[1].x = (float)tri_pos[v_start].x;
    g_lightmapQuadVertices[1].y = (float)tri_pos[v_start].y;
    g_lightmapQuadVertices[1].z = (float)tri_pos[v_start].z;
    g_lightmapQuadVertices[1].u = g_lightmapTriangleVertices[v_start].u;
    g_lightmapQuadVertices[1].v = g_lightmapTriangleVertices[v_start].v;

    delta_u = g_lightmapTriangleVertices[v_apex].u -
              ((g_lightmapQuadVertices[0].u - g_lightmapQuadVertices[1].u) * t + g_lightmapQuadVertices[1].u);
    delta_v = g_lightmapTriangleVertices[v_apex].v -
              ((g_lightmapQuadVertices[0].v - g_lightmapQuadVertices[1].v) * t + g_lightmapQuadVertices[1].v);

    g_lightmapQuadVertices[2].x = (float)corner2.x;
    g_lightmapQuadVertices[2].y = (float)corner2.y;
    g_lightmapQuadVertices[2].z = (float)corner2.z;
    g_lightmapQuadVertices[2].u = g_lightmapQuadVertices[1].u + delta_u;
    g_lightmapQuadVertices[2].v = g_lightmapQuadVertices[1].v + delta_v;

    g_lightmapQuadVertices[3].x = (float)corner3.x;
    g_lightmapQuadVertices[3].y = (float)corner3.y;
    g_lightmapQuadVertices[3].z = (float)corner3.z;
    g_lightmapQuadVertices[3].u = g_lightmapQuadVertices[0].u + delta_u;
    g_lightmapQuadVertices[3].v = g_lightmapQuadVertices[0].v + delta_v;
}

/* Shared rotation, screen projection and lightmap constants at VA 0x0047AEF0. */
#pragma data_seg(".rdata$L3")
const volatile double g_resourceRotationScale = 1.0 / 2147483648.0; /* VA0047AEF0 */
const volatile float g_math3dLightmapScale = 65536.0f; /* VA0047AEF8 */
const volatile float g_resourceProjectCenterX = 40960.0f; /* VA0047AEFC */
const volatile float g_resourceProjectCenterY = 25600.0f; /* VA0047AF00 */
const volatile float g_resourceUvScale = 256.0f;
const volatile double g_resourceBakeZero = 0.0;
const volatile float g_math3dUnitAndZero[2] = {1.0f, 0.0f};
#pragma data_seg()
