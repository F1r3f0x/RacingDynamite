/**
 * @file color.c
 * @brief Authentic Windows Color & Palette Table Generation Subsystem
 */

#include "color.h"
#include <stddef.h>

/* Source storage has 601 DWORDs. The original center (VA 0x0063ACD0) and written
 * indices [-299,299] are authenticated; original allocation bounds are unknown. */
extern int32_t s_tableOfSquaresStorage[601];
#pragma data_seg(".MHEAD$E")
int32_t * volatile g_tableOfSquares = NULL; /* VA 0x0047C67C */
#pragma data_seg()

/*
 * @original Color_InitTableOfSquares (IGN_WIN.EXE @ 0x00402260, color.c)
 * @fidelity EXACT
 */
/* Register/read-publication and fault-state exception; see
 * windows_color_square_center_matching.md. Keep the authenticated NOP and the
 * original mirror read. The source center offset is not an allocation claim. */
__declspec(naked)
void Color_InitTableOfSquares(void) {
    __asm {
        push esi
        mov eax, offset s_tableOfSquaresStorage + 300 * 4
        cmp g_tableOfSquares, eax
        je square_done
        xor esi, esi
        mov g_tableOfSquares, eax
square_entry:
        lea edx, [esi * 4]
        mov eax, esi
        imul eax, esi
        mov ecx, g_tableOfSquares
        inc esi
        mov [ecx + edx], eax
        mov ecx, g_tableOfSquares
        mov eax, [ecx + edx]
        sub ecx, edx
        cmp esi, 300
        nop                         /* authenticated original pre-mirror instruction */
        mov [ecx], eax
        jl square_entry
square_done:
        pop esi
        ret
    }
}

/*
 * @original Color_AverageRGB (IGN_WIN.EXE @ 0x00402690, color.c)
 * @fidelity EXACT
 */
int32_t Color_AverageRGB(const uint8_t *rgb) {
    return ((int32_t)rgb[0] + (int32_t)rgb[1] + (int32_t)rgb[2]) / 3;
}

/*
 * @original Color_AverageRGBPair (IGN_WIN.EXE @ 0x00402810, color.c)
 * @fidelity EXACT
 */
/* Register/access and fault-state exception: windows_color_arithmetic_matching.md.
 * Load rgb2 before rgb1 for each component, then publish the signed DWORD.
 * Keep the native signed division and otherwise unreachable 265 clamp. */
__declspec(naked)
void Color_AverageRGBPair(const uint8_t *rgb1, const uint8_t *rgb2, int32_t *out_rgb) {
    __asm {
        push ebx
        xor ecx, ecx
        mov ebx, [esp + 16]       /* out_rgb after saved EBX */
        push esi
        mov esi, [esp + 12]       /* rgb1 after two saves */
        push edi
        mov edi, [esp + 20]       /* rgb2 after three saves */
pair_component:
        xor eax, eax
        xor edx, edx
        mov al, [ecx + edi]
        mov dl, [ecx + esi]
        add eax, edx
        cdq
        sub eax, edx
        sar eax, 1
        cmp eax, 265
        jle pair_publish
        mov eax, 265
pair_publish:
        mov [ebx + ecx * 4], eax
        inc ecx
        cmp ecx, 3
        jl pair_component
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/*
 * @original Color_InterpolateRGB (IGN_WIN.EXE @ 0x00402850, color.c)
 * @fidelity EXACT
 */
/* Keep alpha live in its caller slot and the wrapping inverse in ECX. The
 * counter advances before the signed division and output store. */
__declspec(naked)
void Color_InterpolateRGB(const uint8_t *rgb1, const uint8_t *rgb2, int32_t *out_rgb, int32_t alpha) {
    __asm {
        push ebx
        mov ecx, 256
        mov eax, [esp + 20]       /* alpha after saved EBX */
        push esi
        push edi
        xor esi, esi
        push ebp
        sub ecx, eax
        mov edi, [esp + 20]       /* rgb1 after four saves */
        mov ebx, [esp + 24]       /* rgb2 */
        mov ebp, [esp + 28]       /* out_rgb */
interpolate_component:
        xor eax, eax
        xor edx, edx
        mov al, [ebx + esi]
        mov dl, [edi + esi]
        imul eax, [esp + 32]      /* reload alpha, allowing output feedback */
        imul edx, ecx
        add eax, edx
        inc esi
        cdq
        and edx, 255
        add eax, edx
        sar eax, 8
        cmp esi, 3
        mov [ebp + esi * 4 - 4], eax
        jl interpolate_component
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

enum { COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_ENTRY_BYTES };
enum { COLOR_PALETTE_ENTRIES = 256, COLOR_INITIAL_DISTANCE = 0x7F000000 };

/*
 * @original Color_FindNearestColor (IGN_WIN.EXE @ 0x004028a0, color.c)
 * @fidelity EXACT
 */
int32_t Color_FindNearestColor(const int32_t *target_rgb, const uint8_t *palette,
                               uint32_t unused_word) {
    int32_t i, offset;
    volatile int32_t best_dist;
    int32_t red, best_index;
    int32_t threshold, dist;

    (void)unused_word;
    offset = 0;
    i = 0;
    best_dist = COLOR_INITIAL_DISTANCE;
    red = target_rgb[COLOR_RED];
    best_index = best_dist;

    for (; i < COLOR_PALETTE_ENTRIES; offset += COLOR_ENTRY_BYTES, i++) {
        int32_t dr = red - (int32_t)palette[offset + COLOR_RED];
        dist = g_tableOfSquares[dr];
        threshold = best_dist;
        if (threshold > dist) {
            int32_t dg = target_rgb[COLOR_GREEN] - (int32_t)palette[offset + COLOR_GREEN];
            dist += g_tableOfSquares[dg];
            threshold = best_dist;
            if (threshold > dist) {
                int32_t db = target_rgb[COLOR_BLUE] - (int32_t)palette[offset + COLOR_BLUE];
                dist += g_tableOfSquares[db];
                threshold = best_dist;
                if (threshold > dist) {
                    best_dist = dist;
                    best_index = i;
                }
            }
        }
    }

    return best_index;
}

/*
 * @original Color_GenerateTransparencyTable (IGN_WIN.EXE @ 0x00402940, color.c)
 * @fidelity EXACT
 */
/* Two ordered stores for every nonzero source. TEST must precede the first
 * store so a guarded destination retains the original fault-time flags. */
__declspec(naked)
void Color_GenerateTransparencyTable(uint8_t *table) {
    __asm {
        mov ecx, [esp + 4]
        push ebx
        xor ebx, ebx
transparency_destination:
        xor edx, edx
        lea eax, [ebx + ecx]
transparency_source:
        test edx, edx
        mov [eax], bl
        je transparency_next
        mov [eax], dl
transparency_next:
        add eax, 256
        inc edx
        cmp edx, 256
        jl transparency_source
        inc ebx
        cmp ebx, 256
        jl transparency_destination
        pop ebx
        ret
    }
}

extern int32_t g_paletteBands[4][256]; /* VA 0x004BCD60..0x004BDD60 */
extern int32_t g_paletteChromaticityGreen[256]; /* VA 0x004BDD60..0x004BE160 */
extern int32_t g_paletteChromaticityRed[256]; /* VA 0x004BE160..0x004BE560 */

/*
 * @original Color_ClassifyPaletteBands (IGN_WIN.EXE @ 0x004024E0, color.c)
 * @fidelity EXACT
 */
/* Borrowed native frame; no runtime allocation by this type. */
typedef struct ColorBandFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t count;
    void *return_address;
    const uint8_t *palette;
} ColorBandFrame;
enum {
    BAND_LOCAL_BYTES = 4,
    BAND_COUNT = offsetof(ColorBandFrame, count),
    BAND_PALETTE = offsetof(ColorBandFrame, palette),
    BAND_ROW_BYTES = sizeof(g_paletteBands[0]),
    BAND_COMPONENT_BYTES = sizeof(g_paletteChromaticityRed)
};
typedef char ColorBandFrameLayout[(sizeof(ColorBandFrame) == 28 &&
    sizeof(void *) == 4 && sizeof(int32_t) == 4 &&
    offsetof(ColorBandFrame, saved_ebp) == 0 && offsetof(ColorBandFrame, saved_edi) == 4 &&
    offsetof(ColorBandFrame, saved_esi) == 8 && offsetof(ColorBandFrame, saved_ebx) == 12 &&
    BAND_COUNT == 16 && offsetof(ColorBandFrame, return_address) == 20 &&
    BAND_PALETTE == 24 && BAND_ROW_BYTES == 1024 && BAND_COMPONENT_BYTES == 1024) ? 1 : -1];

/* Ordered input reload/publication, counter and fault-state exception; see
 * windows_color_classifier_matching.md. Keep native row-terminator spills and
 * the post-red-store green-channel reload/division, including divide faults. */
__declspec(naked)
void Color_ClassifyPaletteBands(const uint8_t *palette) {
    __asm {
        sub esp, BAND_LOCAL_BYTES
        push ebx
        push esi
        push edi
        mov ebx, offset g_paletteBands
        mov edi, [esp + BAND_PALETTE - 4]
        push ebp
        xor ebp, ebp
        mov esi, edi
        mov [esp + BAND_COUNT], ebp
band_dark:
        push esi
        call Color_AverageRGB
        add esp, 4
        cmp eax, 96
        jge band_dark_next
        mov [ebx], ebp
        add ebx, 4
        inc dword ptr [esp + BAND_COUNT]
band_dark_next:
        add esi, 3
        inc ebp
        cmp ebp, 256
        jl band_dark
        mov eax, [esp + BAND_COUNT]
        xor esi, esi
        mov ebx, offset g_paletteBands + BAND_ROW_BYTES
        mov ebp, edi
        mov dword ptr g_paletteBands[eax * 4], -1
        mov [esp + BAND_COUNT], esi
band_low:
        push ebp
        call Color_AverageRGB
        add esp, 4
        xor ecx, ecx
        cmp eax, 160
        setl cl
        xor edx, edx
        cmp eax, 32
        setg dl
        test ecx, edx
        je band_low_next
        mov [ebx], esi
        add ebx, 4
        inc dword ptr [esp + BAND_COUNT]
band_low_next:
        add ebp, 3
        inc esi
        cmp esi, 256
        jl band_low
        mov eax, [esp + BAND_COUNT]
        xor esi, esi
        mov ebx, offset g_paletteBands + 2 * BAND_ROW_BYTES
        mov ebp, edi
        mov dword ptr g_paletteBands[eax * 4 + BAND_ROW_BYTES], -1
        mov [esp + BAND_COUNT], esi
band_high:
        push ebp
        call Color_AverageRGB
        add esp, 4
        xor ecx, ecx
        cmp eax, 224
        setl cl
        xor edx, edx
        cmp eax, 96
        setg dl
        test ecx, edx
        je band_high_next
        mov [ebx], esi
        add ebx, 4
        inc dword ptr [esp + BAND_COUNT]
band_high_next:
        add ebp, 3
        inc esi
        cmp esi, 256
        jl band_high
        mov eax, [esp + BAND_COUNT]
        xor ebp, ebp
        mov ebx, offset g_paletteBands + 3 * BAND_ROW_BYTES
        mov esi, edi
        mov dword ptr g_paletteBands[eax * 4 + 2 * BAND_ROW_BYTES], -1
        mov [esp + BAND_COUNT], ebp
band_bright:
        push esi
        call Color_AverageRGB
        add esp, 4
        cmp eax, 160
        jle band_bright_next
        mov [ebx], ebp
        add ebx, 4
        inc dword ptr [esp + BAND_COUNT]
band_bright_next:
        add esi, 3
        inc ebp
        cmp ebp, 256
        jl band_bright
        mov eax, [esp + BAND_COUNT]
        xor esi, esi
        inc edi
        mov ebp, 85
        mov dword ptr g_paletteBands[eax * 4 + 3 * BAND_ROW_BYTES], -1
band_chromaticity:
        xor ecx, ecx
        xor eax, eax
        mov cl, [edi - 1]
        mov al, [edi + 1]
        xor edx, edx
        mov dl, [edi]
        add eax, edx
        lea ebx, [eax + ecx]
        test ebx, ebx
        jne band_chroma_nonzero
        mov g_paletteChromaticityRed[esi], ebp
        mov g_paletteChromaticityGreen[esi], ebp
        jmp band_chroma_next
band_chroma_nonzero:
        mov eax, ecx
        shl eax, 8
        sub eax, ecx
        xor ecx, ecx
        cdq
        idiv ebx
        mov cl, al
        xor edx, edx
        xor ebx, ebx
        mov g_paletteChromaticityRed[esi], ecx
        mov dl, [edi]
        xor ecx, ecx
        mov eax, edx
        mov cl, [edi + 1]
        shl eax, 8
        mov bl, [edi - 1]
        sub eax, edx
        add ecx, ebx
        add ecx, edx
        cdq
        idiv ecx
        xor ecx, ecx
        mov cl, al
        mov g_paletteChromaticityGreen[esi], ecx
band_chroma_next:
        add esi, 4
        add edi, 3
        cmp esi, BAND_COMPONENT_BYTES
        jl band_chromaticity
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, BAND_LOCAL_BYTES
        ret
    }
}

/*
 * @original Color_BuildBlendTable (IGN_WIN.EXE @ 0x00402450, color.c)
 * @fidelity EXACT
 */
/* Existing caller frame after locals and the four saves; no runtime object. */
typedef struct ColorBlendFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t row, remaining, out_rgb[3];
    void *return_address;
    const uint8_t *palette;
    uint8_t *table;
    int32_t alpha;
} ColorBlendFrame;
enum {
    BLEND_LOCAL_BYTES = 20,
    BLEND_ROW = offsetof(ColorBlendFrame, row),
    BLEND_REMAINING = offsetof(ColorBlendFrame, remaining),
    BLEND_RGB = offsetof(ColorBlendFrame, out_rgb),
    BLEND_PALETTE = offsetof(ColorBlendFrame, palette),
    BLEND_TABLE = offsetof(ColorBlendFrame, table),
    BLEND_ALPHA = offsetof(ColorBlendFrame, alpha)
};
typedef char ColorBlendFrameLayout[(sizeof(ColorBlendFrame) == 52 &&
    sizeof(void *) == 4 && sizeof(int32_t) == 4 &&
    offsetof(ColorBlendFrame, saved_ebp) == 0 && offsetof(ColorBlendFrame, saved_edi) == 4 &&
    offsetof(ColorBlendFrame, saved_esi) == 8 && offsetof(ColorBlendFrame, saved_ebx) == 12 &&
    BLEND_ROW == 16 && BLEND_REMAINING == 20 && BLEND_RGB == 24 &&
    sizeof(((ColorBlendFrame *)0)->out_rgb) == 12 &&
    offsetof(ColorBlendFrame, return_address) == 36 &&
    BLEND_PALETTE == 40 && BLEND_TABLE == 44 && BLEND_ALPHA == 48) ? 1 : -1];

/* Three-slot caller/register/frame exception; windows_color_blend_builder_matching.md.
 * Cache the palette before classification. The search observes two input slots;
 * this original caller also passes the palette word in a third, unused slot. */
__declspec(naked)
void Color_BuildBlendTable(const uint8_t *palette, uint8_t *table, int32_t alpha) {
    __asm {
        sub esp, BLEND_LOCAL_BYTES
        push ebx
        push esi
        push edi
        push ebp
        mov edi, [esp + BLEND_PALETTE]
        push edi
        mov esi, edi
        call Color_ClassifyPaletteBands
        add esp, 4
        call Color_InitTableOfSquares
        mov dword ptr [esp + BLEND_ROW], 0
blend_row:
        mov ebp, [esp + BLEND_TABLE]
        mov ebx, edi
        mov dword ptr [esp + BLEND_REMAINING], 256
        add ebp, [esp + BLEND_ROW]
blend_column:
        mov eax, [esp + BLEND_ALPHA]
        lea ecx, [esp + BLEND_RGB]
        push eax
        add ebp, 256
        push ecx
        push esi
        push ebx
        call Color_InterpolateRGB
        lea ecx, [esp + BLEND_RGB + 16]
        add esp, 16
        add ebx, 3
        nop                         /* original NOP at 004024A6, also emitted by the /G5 C candidate */
        push edi
        push edi
        push ecx
        call Color_FindNearestColor
        mov ecx, [esp + BLEND_REMAINING + 12]
        add esp, 12
        dec ecx
        mov [ebp - 256], al
        mov [esp + BLEND_REMAINING], ecx
        jnz blend_column
        add esi, 3
        mov eax, [esp + BLEND_ROW]
        inc eax
        mov [esp + BLEND_ROW], eax
        cmp eax, 256
        jl blend_row
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, BLEND_LOCAL_BYTES
        ret
    }
}

/*
 * @original Color_FindNearestColorBanded (IGN_WIN.EXE @ 0x004026C0, color.c)
 * @fidelity EXACT
 */
/* The original search frame includes the third word passed on fallback.
 * No object is allocated by this layout type. */
typedef struct ColorBandedSearchFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t best_distance, red, chroma_max, chroma_min, green, blue;
    void *return_address;
    const int32_t *target_rgb;
    const uint8_t *palette;
    uint32_t forwarded_word;
} ColorBandedSearchFrame;
enum {
    BSEARCH_LOCAL_BYTES = 24,
    BSEARCH_BEST = offsetof(ColorBandedSearchFrame, best_distance),
    BSEARCH_RED = offsetof(ColorBandedSearchFrame, red),
    BSEARCH_MAX = offsetof(ColorBandedSearchFrame, chroma_max),
    BSEARCH_MIN = offsetof(ColorBandedSearchFrame, chroma_min),
    BSEARCH_GREEN = offsetof(ColorBandedSearchFrame, green),
    BSEARCH_BLUE = offsetof(ColorBandedSearchFrame, blue),
    BSEARCH_TARGET = offsetof(ColorBandedSearchFrame, target_rgb),
    BSEARCH_PALETTE = offsetof(ColorBandedSearchFrame, palette),
    BSEARCH_FORWARDED = offsetof(ColorBandedSearchFrame, forwarded_word)
};
typedef char ColorBandedSearchFrameLayout[(sizeof(ColorBandedSearchFrame) == 56 &&
    sizeof(void *) == 4 && sizeof(int32_t) == 4 &&
    offsetof(ColorBandedSearchFrame, saved_ebp) == 0 && offsetof(ColorBandedSearchFrame, saved_edi) == 4 &&
    offsetof(ColorBandedSearchFrame, saved_esi) == 8 && offsetof(ColorBandedSearchFrame, saved_ebx) == 12 &&
    BSEARCH_BEST == 16 && BSEARCH_RED == 20 && BSEARCH_MAX == 24 && BSEARCH_MIN == 28 &&
    BSEARCH_GREEN == 32 && BSEARCH_BLUE == 36 &&
    offsetof(ColorBandedSearchFrame, return_address) == 40 &&
    BSEARCH_TARGET == 44 && BSEARCH_PALETTE == 48 && BSEARCH_FORWARDED == 52) ? 1 : -1];

/* Caller-word/register/frame and fault-state exception; see
 * windows_color_banded_search_matching.md. Preserve the upper-only band clamp,
 * strict distance/chroma tests and conditional third-slot read/forwarding. */
__declspec(naked)
int32_t Color_FindNearestColorBanded(const int32_t *target_rgb, const uint8_t *palette,
                                     uint32_t forwarded_word) {
    __asm {
        mov eax, [esp + BSEARCH_TARGET - BSEARCH_LOCAL_BYTES - 16]
        sub esp, BSEARCH_LOCAL_BYTES
        push ebx
        mov ecx, [eax + 4]
        push esi
        mov edx, [eax + 8]
        mov [esp + BSEARCH_GREEN - 8], ecx
        push edi
        push ebp
        mov ecx, [eax]
        mov eax, 85
        mov [esp + BSEARCH_BLUE], edx
        mov [esp + BSEARCH_RED], ecx
        mov ecx, [esp + BSEARCH_GREEN]
        add ecx, edx
        mov esi, [esp + BSEARCH_RED]
        add esi, ecx
        je bsearch_chroma_ready
        mov eax, [esp + BSEARCH_RED]
        mov ecx, [esp + BSEARCH_RED]
        shl eax, 8
        sub eax, ecx
        cdq
        idiv esi
bsearch_chroma_ready:
        lea ecx, [eax + 20]
        cmp eax, 20
        mov [esp + BSEARCH_MAX], ecx
        jge bsearch_min_nonzero
        mov dword ptr [esp + BSEARCH_MIN], 0
        jmp bsearch_band
bsearch_min_nonzero:
        sub eax, 20
        mov [esp + BSEARCH_MIN], eax
bsearch_band:
        sar esi, 1
        mov eax, esi
        sar eax, 1
        add esi, eax
        sar esi, 6
        cmp esi, 3
        jle bsearch_band_ready
        mov esi, 3
bsearch_band_ready:
        shl esi, 10
        add esi, offset g_paletteBands
        mov dword ptr [esp + BSEARCH_BEST], 0x7f000000
        cmp dword ptr [esi], -1
        mov eax, [esp + BSEARCH_MAX]
        jle bsearch_threshold
bsearch_candidate:
        mov edx, [esi]
        mov ebx, [esp + BSEARCH_MIN]
        mov ecx, g_paletteChromaticityRed[edx * 4]
        cmp ebx, ecx
        jge bsearch_next
        mov ebx, [esp + BSEARCH_MAX]
        cmp ebx, ecx
        jle bsearch_next
        lea edi, [edx + edx * 2]
        mov ebx, [esp + BSEARCH_RED]
        add edi, [esp + BSEARCH_PALETTE]
        xor ecx, ecx
        mov ebp, g_tableOfSquares
        mov cl, [edi]
        sub ebx, ecx
        mov ecx, [esp + BSEARCH_BEST]
        mov ebx, [ebp + ebx * 4]
        cmp ecx, ebx
        jle bsearch_next
        mov ebp, [esp + BSEARCH_GREEN]
        xor ecx, ecx
        mov cl, [edi + 1]
        sub ebp, ecx
        mov ecx, g_tableOfSquares
        add ebx, [ecx + ebp * 4]
        mov ecx, [esp + BSEARCH_BEST]
        cmp ecx, ebx
        jle bsearch_next
        mov ebp, [esp + BSEARCH_BLUE]
        xor ecx, ecx
        mov cl, [edi + 2]
        mov edi, g_tableOfSquares
        sub ebp, ecx
        mov ecx, [edi + ebp * 4]
        mov ebp, [esp + BSEARCH_BEST]
        add ebx, ecx
        cmp ebp, ebx
        jle bsearch_next
        mov eax, edx
        mov [esp + BSEARCH_BEST], ebx
bsearch_next:
        mov ecx, [esi + 4]
        add esi, 4
        cmp ecx, -1
        jg bsearch_candidate
bsearch_threshold:
        mov ecx, [esp + BSEARCH_BEST]
        cmp ecx, 2048
        jle bsearch_done
        mov eax, [esp + BSEARCH_FORWARDED]
        mov ecx, [esp + BSEARCH_PALETTE]
        mov edx, [esp + BSEARCH_TARGET]
        push eax
        push ecx
        push edx
        call Color_FindNearestColor
        add esp, 12
bsearch_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, BSEARCH_LOCAL_BYTES
        ret
    }
}

/*
 * @original Color_BuildShadingTableExact (IGN_WIN.EXE @ 0x00402320, color.c)
 * @fidelity EXACT
 */
/* Both shading builders forward their seventh argument to palette search. */
typedef struct ColorShadingFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t row, remaining, out_rgb[3];
    void *return_address;
    const uint8_t *palette1;
    int32_t count1;
    const uint8_t *palette2;
    int32_t count2;
    uint8_t *table;
    const uint8_t *target_palette;
    uint32_t forwarded_word;
} ColorShadingFrame;
enum {
    SHADE_LOCAL_BYTES = 20,
    SHADE_ROW = offsetof(ColorShadingFrame, row),
    SHADE_REMAINING = offsetof(ColorShadingFrame, remaining),
    SHADE_RGB = offsetof(ColorShadingFrame, out_rgb),
    SHADE_PALETTE1 = offsetof(ColorShadingFrame, palette1),
    SHADE_COUNT1 = offsetof(ColorShadingFrame, count1),
    SHADE_PALETTE2 = offsetof(ColorShadingFrame, palette2),
    SHADE_COUNT2 = offsetof(ColorShadingFrame, count2),
    SHADE_TABLE = offsetof(ColorShadingFrame, table),
    SHADE_TARGET = offsetof(ColorShadingFrame, target_palette),
    SHADE_FORWARDED = offsetof(ColorShadingFrame, forwarded_word)
};
typedef char ColorShadingFrameLayout[(sizeof(ColorShadingFrame) == 68 &&
    sizeof(void *) == 4 && sizeof(int32_t) == 4 && sizeof(uint32_t) == 4 &&
    offsetof(ColorShadingFrame, saved_ebp) == 0 && offsetof(ColorShadingFrame, saved_edi) == 4 &&
    offsetof(ColorShadingFrame, saved_esi) == 8 && offsetof(ColorShadingFrame, saved_ebx) == 12 &&
    SHADE_ROW == 16 && SHADE_REMAINING == 20 && SHADE_RGB == 24 &&
    sizeof(((ColorShadingFrame *)0)->out_rgb) == 12 &&
    offsetof(ColorShadingFrame, return_address) == 36 && SHADE_PALETTE1 == 40 &&
    SHADE_COUNT1 == 44 && SHADE_PALETTE2 == 48 && SHADE_COUNT2 == 52 &&
    SHADE_TABLE == 56 && SHADE_TARGET == 60 && SHADE_FORWARDED == 64) ? 1 : -1];

/* Caller-slot/count/publication and fault-state exception; see
 * windows_color_shading_builders_matching.md. Keep the original extra-slot read. */
__declspec(naked)
void Color_BuildShadingTableExact(const uint8_t *palette1, int32_t count1,
                                  const uint8_t *palette2, int32_t count2,
                                  uint8_t *table, const uint8_t *target_palette,
                                  uint32_t forwarded_word) {
    __asm {
        sub esp, SHADE_LOCAL_BYTES
        push ebx
        push esi
        push edi
        push ebp
        call Color_InitTableOfSquares
        mov dword ptr [esp + SHADE_ROW], 0
        mov ax, word ptr [esp + SHADE_COUNT2]
        test ax, ax
        jle shade_exact_done
        movsx edi, ax
        mov esi, [esp + SHADE_PALETTE2]
shade_exact_row:
        mov eax, [esp + SHADE_COUNT1]
        test eax, eax
        jle shade_exact_next_row
        mov ebx, [esp + SHADE_TABLE]
        mov ebp, [esp + SHADE_PALETTE1]
        add ebx, [esp + SHADE_ROW]
        mov [esp + SHADE_REMAINING], eax
shade_exact_cell:
        lea eax, [esp + SHADE_RGB]
        push eax
        push esi
        push ebp
        call Color_AverageRGBPair
        mov eax, [esp + SHADE_FORWARDED + 12]
        mov ecx, [esp + SHADE_TARGET + 12]
        lea edx, [esp + SHADE_RGB + 12]
        add esp, 12
        add ebp, 3
        nop                         /* authenticated original post-pair instruction */
        push eax
        push ecx
        push edx
        call Color_FindNearestColor
        mov ecx, [esp + SHADE_REMAINING + 12]
        add esp, 12
        mov [ebx], al
        add ebx, edi
        dec ecx
        mov [esp + SHADE_REMAINING], ecx
        jnz shade_exact_cell
shade_exact_next_row:
        add esi, 3
        mov eax, [esp + SHADE_ROW]
        inc eax
        mov [esp + SHADE_ROW], eax
        cmp eax, edi
        jl shade_exact_row
shade_exact_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, SHADE_LOCAL_BYTES
        ret
    }
}

/*
 * @original Color_BuildShadingTableBanded (IGN_WIN.EXE @ 0x004023B0, color.c)
 * @fidelity EXACT
 */
/* Caller-slot/count/publication and fault-state exception; see
 * windows_color_shading_builders_matching.md. Keep the original extra-slot read. */
__declspec(naked)
void Color_BuildShadingTableBanded(const uint8_t *palette1, int32_t count1,
                                   const uint8_t *palette2, int32_t count2,
                                   uint8_t *table, const uint8_t *target_palette,
                                   uint32_t forwarded_word) {
    __asm {
        mov eax, [esp + SHADE_TARGET - SHADE_LOCAL_BYTES - 16]
        sub esp, SHADE_LOCAL_BYTES
        push ebx
        push esi
        push edi
        push ebp
        push eax
        call Color_ClassifyPaletteBands
        add esp, 4
        call Color_InitTableOfSquares
        mov dword ptr [esp + SHADE_ROW], 0
        mov ax, word ptr [esp + SHADE_COUNT2]
        test ax, ax
        jle shade_banded_done
        movsx edi, ax
        mov esi, [esp + SHADE_PALETTE2]
shade_banded_row:
        mov eax, [esp + SHADE_COUNT1]
        test eax, eax
        jle shade_banded_next_row
        mov ebx, [esp + SHADE_TABLE]
        mov ebp, [esp + SHADE_PALETTE1]
        add ebx, [esp + SHADE_ROW]
        mov [esp + SHADE_REMAINING], eax
shade_banded_cell:
        lea eax, [esp + SHADE_RGB]
        push eax
        push esi
        push ebp
        call Color_AverageRGBPair
        mov eax, [esp + SHADE_FORWARDED + 12]
        mov ecx, [esp + SHADE_TARGET + 12]
        lea edx, [esp + SHADE_RGB + 12]
        add esp, 12
        add ebp, 3
        nop                         /* authenticated original post-pair instruction */
        push eax
        push ecx
        push edx
        call Color_FindNearestColorBanded
        mov ecx, [esp + SHADE_REMAINING + 12]
        add esp, 12
        mov [ebx], al
        add ebx, edi
        dec ecx
        mov [esp + SHADE_REMAINING], ecx
        jnz shade_banded_cell
shade_banded_next_row:
        add esi, 3
        mov eax, [esp + SHADE_ROW]
        inc eax
        mov [esp + SHADE_ROW], eax
        cmp eax, edi
        jl shade_banded_row
shade_banded_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, SHADE_LOCAL_BYTES
        ret
    }
}

/*
 * @original Color_ComputeScanlineSteps (IGN_WIN.EXE @ 0x004022B0, color.c)
 * @fidelity EXACT
 */
/* Observed caller slots after four register saves; no runtime object. */
typedef struct ColorScanlineFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    void *return_address;
    int32_t first_slot, second_stride, divisor;
} ColorScanlineFrame;
enum {
    SCAN_SECOND_STRIDE = offsetof(ColorScanlineFrame, second_stride),
    SCAN_DIVISOR = offsetof(ColorScanlineFrame, divisor)
};
typedef char ColorScanlineFrameLayout[(sizeof(ColorScanlineFrame) == 32 &&
    sizeof(void *) == 4 && sizeof(int32_t) == 4 &&
    offsetof(ColorScanlineFrame, saved_ebp) == 0 && offsetof(ColorScanlineFrame, saved_edi) == 4 &&
    offsetof(ColorScanlineFrame, saved_esi) == 8 && offsetof(ColorScanlineFrame, saved_ebx) == 12 &&
    offsetof(ColorScanlineFrame, return_address) == 16 &&
    offsetof(ColorScanlineFrame, first_slot) == 20 &&
    SCAN_SECOND_STRIDE == 24 && SCAN_DIVISOR == 28) ? 1 : -1];

/* Caller-slot/register/evaluation and divide-fault exception; see
 * windows_color_small_leaves_matching.md. The original reads the second slot,
 * despite its current public parameter name, and retains the initial 0/divisor. */
__declspec(naked)
int32_t Color_ComputeScanlineSteps(int32_t start_stride, int32_t unused, int32_t divisor) {
    __asm {
        push ebx
        xor ecx, ecx
        push esi
        xor eax, eax
        push edi
        mov esi, 240
        mov ebx, [esp + SCAN_SECOND_STRIDE - 4]
        push ebp
        cdq
        idiv dword ptr [esp + SCAN_DIVISOR]
scanline_chunk:
        mov edi, ecx
        mov ebp, 1280
        imul eax, [esp + SCAN_DIVISOR]
        sub edi, eax
        mov eax, 0xb0000
        add edi, 0xa0000
        sub eax, edi
        cdq
        idiv ebp
        cmp esi, eax
        jge scanline_chunk_ready
        mov eax, esi
scanline_chunk_ready:
        sub esi, eax
        test esi, esi
        jle scanline_done
        lea edx, [eax + eax * 4]
        dec esi
        shl edx, 8
        lea eax, [eax + eax * 4]
        shl eax, 6
        add ecx, edx
        add ebx, eax
        mov eax, ecx
        cdq
        idiv dword ptr [esp + SCAN_DIVISOR]
        inc eax
        test esi, esi
        jle scanline_done
        add ecx, 1280
        add ebx, 320
        jmp scanline_chunk
scanline_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/*
 * @original Color_StepPalette (IGN_WIN.EXE @ 0x00446480, color.c)
 * @fidelity EXACT
 */
/* Borrow the original locals/saves/arguments; the high three bytes of the
 * target slot remain untouched by its byte publication. */
typedef union ColorStepTargetSlot { uint32_t word; uint8_t byte; } ColorStepTargetSlot;
typedef struct ColorStepFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    ColorStepTargetSlot target_slot;
    int32_t current_value;
    void *return_address;
    const uint8_t *current, *target;
    uint8_t *destination;
    int32_t step;
} ColorStepFrame;
enum {
    STEP_TARGET_SLOT = offsetof(ColorStepFrame, target_slot),
    STEP_CURRENT_VALUE = offsetof(ColorStepFrame, current_value),
    STEP_CURRENT = offsetof(ColorStepFrame, current),
    STEP_TARGET = offsetof(ColorStepFrame, target),
    STEP_DESTINATION = offsetof(ColorStepFrame, destination),
    STEP_AMOUNT = offsetof(ColorStepFrame, step)
};
typedef char ColorStepFrameLayout[(sizeof(ColorStepFrame) == 44 &&
    sizeof(ColorStepTargetSlot) == 4 && sizeof(void *) == 4 && sizeof(int32_t) == 4 &&
    offsetof(ColorStepFrame, saved_ebp) == 0 && offsetof(ColorStepFrame, saved_edi) == 4 &&
    offsetof(ColorStepFrame, saved_esi) == 8 && offsetof(ColorStepFrame, saved_ebx) == 12 &&
    STEP_TARGET_SLOT == 16 && STEP_CURRENT_VALUE == 20 &&
    offsetof(ColorStepFrame, return_address) == 24 && STEP_CURRENT == 28 &&
    STEP_TARGET == 32 && STEP_DESTINATION == 36 && STEP_AMOUNT == 40) ? 1 : -1];

/* Live caller-slot, byte-publication and fault-state exception; see
 * windows_color_distance_matching.md. No clamps or overlap guards are added. */
__declspec(naked)
void Color_StepPalette(const uint8_t *cur, const uint8_t *target, uint8_t *dst, int32_t step) {
    __asm {
        sub esp, 8
        push ebx
        push esi
        push edi
        xor esi, esi
        mov edi, [esp + STEP_DESTINATION - 4]
        push ebp
        mov ebp, [esp + STEP_CURRENT]
step_component:
        mov cl, [ebp + esi]
        xor eax, eax
        mov al, cl
        mov edx, [esp + STEP_TARGET]
        mov [esp + STEP_CURRENT_VALUE], eax
        mov bl, [edx + esi]
        mov [esp + STEP_TARGET_SLOT], bl
        xor ebx, ebx
        mov bl, [esp + STEP_TARGET_SLOT]
        sub eax, ebx
        cdq
        xor eax, edx
        sub eax, edx
        mov edx, [esp + STEP_AMOUNT]
        cmp eax, edx
        jg step_advance
        mov [edi + esi], bl
        jmp step_next
step_advance:
        mov eax, [esp + STEP_CURRENT_VALUE]
        sub ebx, eax
        jns step_increase
        sub cl, [esp + STEP_AMOUNT]
        mov [edi + esi], cl
        jmp step_next
step_increase:
        mov eax, [esp + STEP_AMOUNT]
        add al, cl
        mov [edi + esi], al
step_next:
        inc esi
        cmp esi, 768
        jl step_component
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 8
        ret
    }
}

/*
 * @original Color_BlendPalette (IGN_WIN.EXE @ 0x004464F0, color.c)
 * @fidelity EXACT
 */
/* Borrowed palette-blend saves/arguments, with no private local allocation. */
typedef struct ColorPaletteBlendFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    void *return_address;
    const uint8_t *source, *target;
    uint8_t *destination;
    int32_t factor;
} ColorPaletteBlendFrame;
enum {
    PALBLEND_SOURCE = offsetof(ColorPaletteBlendFrame, source),
    PALBLEND_TARGET = offsetof(ColorPaletteBlendFrame, target),
    PALBLEND_DESTINATION = offsetof(ColorPaletteBlendFrame, destination),
    PALBLEND_FACTOR = offsetof(ColorPaletteBlendFrame, factor)
};
typedef char ColorPaletteBlendFrameLayout[(sizeof(ColorPaletteBlendFrame) == 36 &&
    sizeof(void *) == 4 && sizeof(int32_t) == 4 &&
    offsetof(ColorPaletteBlendFrame, saved_ebp) == 0 && offsetof(ColorPaletteBlendFrame, saved_edi) == 4 &&
    offsetof(ColorPaletteBlendFrame, saved_esi) == 8 && offsetof(ColorPaletteBlendFrame, saved_ebx) == 12 &&
    offsetof(ColorPaletteBlendFrame, return_address) == 16 && PALBLEND_SOURCE == 20 &&
    PALBLEND_TARGET == 24 && PALBLEND_DESTINATION == 28 && PALBLEND_FACTOR == 32) ? 1 : -1];

/* Native register/access and partial-fault exception; see
 * windows_color_small_leaves_matching.md. Keep the cached factor, source reread,
 * original copy-path NOP and pre-store count/flags for each path. */
__declspec(naked)
void Color_BlendPalette(const uint8_t *src, const uint8_t *target, uint8_t *dst, int32_t factor) {
    __asm {
        push ebx
        push esi
        push edi
        push ebp
        mov ebp, [esp + PALBLEND_FACTOR]
        cmp ebp, 256
        jl palette_blend_interpolate
        xor eax, eax
        mov edi, [esp + PALBLEND_TARGET]
        mov ebx, [esp + PALBLEND_DESTINATION]
palette_blend_copy:
        mov cl, [edi + eax]
        inc eax
        cmp eax, 768
        nop                         /* authenticated original copy-path instruction */
        mov [ebx + eax - 1], cl
        jl palette_blend_copy
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
palette_blend_interpolate:
        xor ecx, ecx
        mov esi, [esp + PALBLEND_SOURCE]
        mov edi, [esp + PALBLEND_TARGET]
        mov ebx, [esp + PALBLEND_DESTINATION]
palette_blend_component:
        xor eax, eax
        xor edx, edx
        mov al, [edi + ecx]
        mov dl, [esi + ecx]
        sub eax, edx
        inc ecx
        imul eax, ebp
        cdq
        and edx, 255
        add eax, edx
        mov dl, [esi + ecx - 1]
        add dl, ah
        cmp ecx, 768
        mov [ebx + ecx - 1], dl
        jl palette_blend_component
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* Five writable register tables preceding g_tableOfSquares in IGN_WIN.EXE. */
enum VgaPort {
    VGA_ATTRIBUTE = 0x3c0,
    VGA_MISC_OUTPUT = 0x3c2,
    VGA_SEQUENCER = 0x3c4,
    VGA_GRAPHICS = 0x3ce,
    VGA_CRTC = 0x3d4
};

typedef struct VgaRegisterWrite {
    uint32_t port, index, value;
} VgaRegisterWrite;

typedef struct VgaRegisterTable25 {
    VgaRegisterWrite writes[25];
    uint32_t trailing_zero;
} VgaRegisterTable25;

typedef struct VgaRegisterTables {
    VgaRegisterTable25 tables[4];
    VgaRegisterWrite final_writes[30];
    uint32_t trailing_zero;
} VgaRegisterTables;

typedef char VgaRegisterTableLayout[(sizeof(VgaRegisterWrite) == 12 &&
    sizeof(VgaRegisterTable25) == 0x130 &&
    offsetof(VgaRegisterTables, final_writes) == 0x4c0 &&
    sizeof(VgaRegisterTables) == 0x62c) ? 1 : -1];

#pragma data_seg(".MHEAD$D")
VgaRegisterTables g_vgaRegisterTables = {
    {
        {{
            { VGA_MISC_OUTPUT, 0x00, 0xe3 },
            { VGA_CRTC,       0x00, 0x5f },
            { VGA_CRTC,       0x01, 0x4f },
            { VGA_CRTC,       0x02, 0x50 },
            { VGA_CRTC,       0x03, 0x82 },
            { VGA_CRTC,       0x04, 0x54 },
            { VGA_CRTC,       0x05, 0x80 },
            { VGA_CRTC,       0x06, 0x0d },
            { VGA_CRTC,       0x07, 0x3e },
            { VGA_CRTC,       0x08, 0x00 },
            { VGA_CRTC,       0x09, 0x41 },
            { VGA_CRTC,       0x10, 0xea },
            { VGA_CRTC,       0x11, 0xac },
            { VGA_CRTC,       0x12, 0xdf },
            { VGA_CRTC,       0x13, 0x28 },
            { VGA_CRTC,       0x14, 0x00 },
            { VGA_CRTC,       0x15, 0xe7 },
            { VGA_CRTC,       0x16, 0x06 },
            { VGA_CRTC,       0x17, 0xe3 },
            { VGA_SEQUENCER,  0x01, 0x01 },
            { VGA_SEQUENCER,  0x04, 0x06 },
            { VGA_GRAPHICS,   0x05, 0x40 },
            { VGA_GRAPHICS,   0x06, 0x05 },
            { VGA_ATTRIBUTE,  0x10, 0x61 },
            { VGA_ATTRIBUTE,  0x13, 0x00 },
        }, 0},
        {{
            { VGA_MISC_OUTPUT, 0x00, 0x63 },
            { VGA_CRTC,       0x00, 0x5f },
            { VGA_CRTC,       0x01, 0x4f },
            { VGA_CRTC,       0x02, 0x50 },
            { VGA_CRTC,       0x03, 0x82 },
            { VGA_CRTC,       0x04, 0x54 },
            { VGA_CRTC,       0x05, 0x80 },
            { VGA_CRTC,       0x06, 0xbf },
            { VGA_CRTC,       0x07, 0x1f },
            { VGA_CRTC,       0x08, 0x00 },
            { VGA_CRTC,       0x09, 0x40 },
            { VGA_CRTC,       0x10, 0x9c },
            { VGA_CRTC,       0x11, 0x8e },
            { VGA_CRTC,       0x12, 0x8f },
            { VGA_CRTC,       0x13, 0x28 },
            { VGA_CRTC,       0x14, 0x00 },
            { VGA_CRTC,       0x15, 0x96 },
            { VGA_CRTC,       0x16, 0xb9 },
            { VGA_CRTC,       0x17, 0xe3 },
            { VGA_SEQUENCER,  0x01, 0x01 },
            { VGA_SEQUENCER,  0x04, 0x06 },
            { VGA_GRAPHICS,   0x05, 0x40 },
            { VGA_GRAPHICS,   0x06, 0x05 },
            { VGA_ATTRIBUTE,  0x10, 0x61 },
            { VGA_ATTRIBUTE,  0x13, 0x00 },
        }, 0},
        {{
            { VGA_MISC_OUTPUT, 0x00, 0xe7 },
            { VGA_CRTC,       0x00, 0x6b },
            { VGA_CRTC,       0x01, 0x59 },
            { VGA_CRTC,       0x02, 0x5a },
            { VGA_CRTC,       0x03, 0x8e },
            { VGA_CRTC,       0x04, 0x5e },
            { VGA_CRTC,       0x05, 0x8a },
            { VGA_CRTC,       0x06, 0x30 },
            { VGA_CRTC,       0x07, 0xf0 },
            { VGA_CRTC,       0x08, 0x00 },
            { VGA_CRTC,       0x09, 0x61 },
            { VGA_CRTC,       0x10, 0x20 },
            { VGA_CRTC,       0x11, 0xa9 },
            { VGA_CRTC,       0x12, 0x1b },
            { VGA_CRTC,       0x13, 0x2d },
            { VGA_CRTC,       0x14, 0x00 },
            { VGA_CRTC,       0x15, 0x1f },
            { VGA_CRTC,       0x16, 0x2f },
            { VGA_CRTC,       0x17, 0xe3 },
            { VGA_SEQUENCER,  0x01, 0x01 },
            { VGA_SEQUENCER,  0x04, 0x06 },
            { VGA_GRAPHICS,   0x05, 0x40 },
            { VGA_GRAPHICS,   0x06, 0x05 },
            { VGA_ATTRIBUTE,  0x10, 0x61 },
            { VGA_ATTRIBUTE,  0x13, 0x00 },
        }, 0},
        {{
            { VGA_MISC_OUTPUT, 0x00, 0x67 },
            { VGA_CRTC,       0x00, 0x6b },
            { VGA_CRTC,       0x01, 0x59 },
            { VGA_CRTC,       0x02, 0x5a },
            { VGA_CRTC,       0x03, 0x8e },
            { VGA_CRTC,       0x04, 0x5e },
            { VGA_CRTC,       0x05, 0x8a },
            { VGA_CRTC,       0x06, 0xbf },
            { VGA_CRTC,       0x07, 0x1f },
            { VGA_CRTC,       0x08, 0x00 },
            { VGA_CRTC,       0x09, 0x40 },
            { VGA_CRTC,       0x10, 0x88 },
            { VGA_CRTC,       0x11, 0x85 },
            { VGA_CRTC,       0x12, 0x67 },
            { VGA_CRTC,       0x13, 0x2d },
            { VGA_CRTC,       0x14, 0x00 },
            { VGA_CRTC,       0x15, 0x6d },
            { VGA_CRTC,       0x16, 0xba },
            { VGA_CRTC,       0x17, 0xe3 },
            { VGA_SEQUENCER,  0x01, 0x01 },
            { VGA_SEQUENCER,  0x04, 0x06 },
            { VGA_GRAPHICS,   0x05, 0x40 },
            { VGA_GRAPHICS,   0x06, 0x05 },
            { VGA_ATTRIBUTE,  0x10, 0x61 },
            { VGA_ATTRIBUTE,  0x13, 0x00 },
        }, 0},
    },
    {
        { VGA_MISC_OUTPUT, 0x00, 0xa7 },
        { VGA_CRTC,       0x00, 0x71 },
        { VGA_CRTC,       0x01, 0x63 },
        { VGA_CRTC,       0x02, 0x64 },
        { VGA_CRTC,       0x03, 0x92 },
        { VGA_CRTC,       0x04, 0x65 },
        { VGA_CRTC,       0x05, 0x82 },
        { VGA_CRTC,       0x06, 0x46 },
        { VGA_CRTC,       0x07, 0x1f },
        { VGA_CRTC,       0x08, 0x00 },
        { VGA_CRTC,       0x09, 0x40 },
        { VGA_CRTC,       0x10, 0x31 },
        { VGA_CRTC,       0x11, 0x80 },
        { VGA_CRTC,       0x12, 0x2b },
        { VGA_CRTC,       0x13, 0x32 },
        { VGA_CRTC,       0x14, 0x00 },
        { VGA_CRTC,       0x15, 0x2f },
        { VGA_CRTC,       0x16, 0x44 },
        { VGA_CRTC,       0x17, 0xe3 },
        { VGA_SEQUENCER,  0x01, 0x01 },
        { VGA_SEQUENCER,  0x02, 0x0f },
        { VGA_SEQUENCER,  0x03, 0x00 },
        { VGA_SEQUENCER,  0x04, 0x06 },
        { VGA_GRAPHICS,   0x05, 0x40 },
        { VGA_GRAPHICS,   0x06, 0x05 },
        { VGA_ATTRIBUTE,  0x10, 0x61 },
        { VGA_ATTRIBUTE,  0x11, 0x00 },
        { VGA_ATTRIBUTE,  0x12, 0x0f },
        { VGA_ATTRIBUTE,  0x13, 0x00 },
        { VGA_ATTRIBUTE,  0x14, 0x00 },
    }, 0
};
#pragma data_seg()
