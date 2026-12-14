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
 */
void Color_InitTableOfSquares(void)
{
    int32_t *center = &s_tableOfSquaresStorage[300];
    int32_t distance;

    if (g_tableOfSquares == center)
        return;
    g_tableOfSquares = center;
    for (distance = 0; distance < 300; ++distance) {
        volatile int32_t *positive = g_tableOfSquares;
        volatile int32_t *mirror;
        int32_t square;

        positive[distance] = distance * distance;
        /* Reload the pointer and the stored square before mirroring it. */
        mirror = g_tableOfSquares;
        square = mirror[distance];
        mirror[-distance] = square;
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
 */
void Color_AverageRGBPair(const uint8_t *rgb1, const uint8_t *rgb2, int32_t *out_rgb)
{
    const volatile uint8_t *first = rgb1;
    const volatile uint8_t *second = rgb2;
    volatile int32_t *output = out_rgb;
    int component;

    /* Read both bytes in game order before each store into possibly overlapping output.
     * The original clamp at 265 is unreachable for two unsigned byte inputs. */
    for (component = 0; component < 3; ++component) {
        int32_t second_channel = second[component];
        int32_t first_channel = first[component];

        output[component] = (first_channel + second_channel) / 2;
    }
}

/*
 * @original Color_InterpolateRGB (IGN_WIN.EXE @ 0x00402850, color.c)
 */
void Color_InterpolateRGB(const uint8_t *rgb1, const uint8_t *rgb2, int32_t *out_rgb,
                          volatile int32_t alpha)
{
    const volatile uint8_t *first = rgb1;
    const volatile uint8_t *second = rgb2;
    volatile int32_t *output = out_rgb;
    /* The inverse uses the initial alpha. An overlapping store may change the
     * caller's alpha slot before the next component loads it. */
    uint32_t inverse = 256u - (uint32_t)alpha;
    int component;

    for (component = 0; component < 3; ++component) {
        uint32_t second_channel = second[component];
        uint32_t first_channel = first[component];
        uint32_t sum = second_channel * (uint32_t)alpha + first_channel * inverse;

        /* The original discards overflow before signed division toward zero. */
        output[component] = (int32_t)sum / 256;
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
 * The archived assembly body matched exactly. The table is initialized in
 * destination-first order, including an intermediate write for nonzero sources.
 */
void Color_GenerateTransparencyTable(uint8_t *table)
{
    unsigned int destination, source;
    for (destination = 0; destination < 256u; ++destination) {
        for (source = 0; source < 256u; ++source) {
            volatile uint8_t *cell = table + destination + source * 256u;
            *cell = (uint8_t)destination;
            if (source != 0)
                *cell = (uint8_t)source;
        }
    }
}

extern int32_t g_paletteBands[4][256]; /* VA 0x004BCD60..0x004BDD60 */
extern int32_t g_paletteChromaticityGreen[256]; /* VA 0x004BDD60..0x004BE160 */
extern int32_t g_paletteChromaticityRed[256]; /* VA 0x004BE160..0x004BE560 */

/* @original Color_ClassifyPaletteBands (IGN_WIN.EXE @ 0x004024E0, color.c) */
void Color_ClassifyPaletteBands(const uint8_t *palette)
{
    volatile int32_t *red = g_paletteChromaticityRed;
    volatile int32_t *green = g_paletteChromaticityGreen;
    int band, i;

    /* Revisit every color for each band. Earlier stores can change the input. */
    for (band = 0; band < 4; ++band) {
        volatile int32_t *row = g_paletteBands[band];
        int count = 0;

        for (i = 0; i < COLOR_PALETTE_ENTRIES; ++i) {
            int brightness = Color_AverageRGB(palette + i * COLOR_ENTRY_BYTES);
            if ((band == 0 && brightness < 96) ||
                (band == 1 && brightness > 32 && brightness < 160) ||
                (band == 2 && brightness > 96 && brightness < 224) ||
                (band == 3 && brightness > 160))
                row[count++] = i;
        }
        /* A full row spills its terminator into the next row or green table. */
        if (count < COLOR_PALETTE_ENTRIES)
            row[count] = -1;
        else if (band < 3)
            *(volatile int32_t *)g_paletteBands[band + 1] = -1;
        else
            green[0] = -1;
    }

    for (i = 0; i < COLOR_PALETTE_ENTRIES; ++i) {
        const volatile uint8_t *rgb = palette + i * COLOR_ENTRY_BYTES;
        int r = rgb[COLOR_RED];
        int b = rgb[COLOR_BLUE];
        int g = rgb[COLOR_GREEN];
        int sum = r + g + b;

        if (sum == 0) {
            red[i] = 85;
            green[i] = 85;
        } else {
            red[i] = (r * 255) / sum;
            /* Reload after red, even when that store makes the divisor zero. */
            g = rgb[COLOR_GREEN];
            b = rgb[COLOR_BLUE];
            r = rgb[COLOR_RED];
            green[i] = (g * 255) / (r + g + b);
        }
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

/* @original Color_FindNearestColorBanded (IGN_WIN.EXE @ 0x004026C0, color.c) */
int32_t Color_FindNearestColorBanded(const int32_t *target_rgb, const uint8_t *palette,
                                     uint32_t forwarded_word)
{
    const volatile int32_t *target = target_rgb;
    int32_t green = target[COLOR_GREEN];
    int32_t blue = target[COLOR_BLUE];
    int32_t red = target[COLOR_RED];
    int32_t sum = (int32_t)((uint32_t)red + green + blue);
    int32_t chroma = sum ? (int32_t)(255u * red) / sum : 85;
    int32_t lower = chroma < 20 ? 0 : chroma - 20;
    int32_t upper = (int32_t)((uint32_t)chroma + 20);
    int32_t band = ((sum >> 1) + (sum >> 2)) >> 6;
    const volatile int32_t *entry;
    int32_t best = COLOR_INITIAL_DISTANCE;
    int32_t nearest = 0;

    /* The game caps only the upper end. A missing terminator continues
     * into adjacent storage, and any negative entry ends the search. */
    if (band > 3)
        band = 3;
    entry = (const volatile int32_t *)((uintptr_t)g_paletteBands +
                                      (uint32_t)band * sizeof(g_paletteBands[0]));
    for (; *entry >= 0; ++entry) {
        int32_t index = *entry;
        int32_t candidate_chroma = g_paletteChromaticityRed[index];
        const volatile uint8_t *rgb;
        const volatile int32_t * volatile squares;
        int32_t delta, distance;

        if (candidate_chroma <= lower || candidate_chroma >= upper)
            continue;
        rgb = palette + (uint32_t)index * COLOR_ENTRY_BYTES;
        /* Only red loads the square table pointer before its palette byte. */
        squares = g_tableOfSquares;
        delta = (int32_t)((uint32_t)red - rgb[COLOR_RED]);
        distance = squares[delta];
        if (distance >= best)
            continue;
        delta = (int32_t)((uint32_t)green - rgb[COLOR_GREEN]);
        squares = g_tableOfSquares;
        distance = (int32_t)((uint32_t)distance + squares[delta]);
        if (distance >= best)
            continue;
        delta = (int32_t)((uint32_t)blue - rgb[COLOR_BLUE]);
        squares = g_tableOfSquares;
        distance = (int32_t)((uint32_t)distance + squares[delta]);
        if (distance < best) {
            nearest = index;
            best = distance;
        }
    }
    if (best > 2048)
        return Color_FindNearestColor(target_rgb, palette,
                                      *(volatile uint32_t *)&forwarded_word);
    return nearest;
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
