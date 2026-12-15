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

/* @original Color_BuildBlendTable (IGN_WIN.EXE @ 0x00402450, color.c) */
void Color_BuildBlendTable(const uint8_t *palette, uint8_t * volatile table, volatile int32_t alpha)
{
    unsigned row, column;
    const uint8_t *slow = palette;
    int32_t rgb[3];

    Color_ClassifyPaletteBands(palette);
    Color_InitTableOfSquares();
    /* Each pass walks a column of the row-major table. */
    for (row = 0; row < 256; ++row, slow += COLOR_ENTRY_BYTES) {
        const uint8_t *fast = palette;
        uint8_t *destination = table + row;
        for (column = 0; column < 256; ++column, fast += COLOR_ENTRY_BYTES, destination += 256) {
            Color_InterpolateRGB(fast, slow, rgb, alpha);
            *destination = (uint8_t)Color_FindNearestColor(rgb, palette, (uint32_t)(uintptr_t)palette);
        }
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

/* @original Color_BuildShadingTableExact (IGN_WIN.EXE @ 0x00402320, color.c) */
void Color_BuildShadingTableExact(const uint8_t * volatile palette1, volatile int32_t count1,
                                  const uint8_t * volatile palette2, int32_t count2,
                                  uint8_t * volatile table, const uint8_t * volatile target_palette,
                                  volatile uint32_t forwarded_word)
{
    int rows, row;
    const uint8_t *second;
    int32_t rgb[3];

    Color_InitTableOfSquares();
    /* Read only the low word of the x86 caller slot after initialization. */
    rows = *(const volatile int16_t *)&count2;
    if (rows <= 0)
        return;
    second = palette2;
    for (row = 0; row < rows; ++row, second += COLOR_ENTRY_BYTES) {
        volatile int32_t remaining = count1;
        if (remaining > 0) {
            uint8_t *destination = table + row;
            const uint8_t *first = palette1;
            int32_t left;
            do {
                uint32_t argument;
                uint8_t color;
                Color_AverageRGBPair(first, second, rgb);
                argument = forwarded_word;
                color = (uint8_t)Color_FindNearestColor(rgb, target_palette, argument);
                left = remaining;
                *destination = color;
                destination += rows;
                first += COLOR_ENTRY_BYTES;
                remaining = --left;
            } while (left);
        }
    }
}

/* @original Color_BuildShadingTableBanded (IGN_WIN.EXE @ 0x004023B0, color.c) */
void Color_BuildShadingTableBanded(const uint8_t * volatile palette1, volatile int32_t count1,
                                  const uint8_t * volatile palette2, int32_t count2,
                                  uint8_t * volatile table, const uint8_t * volatile target_palette,
                                  volatile uint32_t forwarded_word)
{
    int rows, row;
    const uint8_t *second;
    int32_t rgb[3];

    Color_ClassifyPaletteBands(target_palette);
    Color_InitTableOfSquares();
    /* Read only the low word of the x86 caller slot after initialization. */
    rows = *(const volatile int16_t *)&count2;
    if (rows <= 0)
        return;
    second = palette2;
    for (row = 0; row < rows; ++row, second += COLOR_ENTRY_BYTES) {
        volatile int32_t remaining = count1;
        if (remaining > 0) {
            uint8_t *destination = table + row;
            const uint8_t *first = palette1;
            int32_t left;
            do {
                uint32_t argument;
                uint8_t color;
                Color_AverageRGBPair(first, second, rgb);
                argument = forwarded_word;
                color = (uint8_t)Color_FindNearestColorBanded(rgb, target_palette, argument);
                left = remaining;
                *destination = color;
                destination += rows;
                first += COLOR_ENTRY_BYTES;
                remaining = --left;
            } while (left);
        }
    }
}

/* @original Color_ComputeScanlineSteps (IGN_WIN.EXE @ 0x004022B0, color.c) */
int32_t Color_ComputeScanlineSteps(int32_t unused, volatile int32_t start_stride, volatile int32_t divisor)
{
    volatile int32_t offset = 0;
    int32_t bank, remainder, lines;
    int32_t remaining = 240;

    (void)unused;
    /* Keep the original second-slot read and zero-divisor exception. */
    (void)start_stride;
    bank = offset / divisor;
    for (;;) {
        remainder = (int32_t)((uint32_t)offset - (uint32_t)bank * (uint32_t)divisor);
        lines = (int32_t)(65536u - (uint32_t)remainder) / 1280;
        if (remaining < lines)
            lines = remaining;
        remaining = (int32_t)((uint32_t)remaining - (uint32_t)lines);
        if (remaining <= 0)
            return lines;
        --remaining;
        offset = (int32_t)((uint32_t)offset + (uint32_t)lines * 1280u);
        bank = (int32_t)((uint32_t)(offset / divisor) + 1u);
        if (remaining <= 0)
            return bank;
        offset = (int32_t)((uint32_t)offset + 1280u);
    }
}

/* @original Color_StepPalette (IGN_WIN.EXE @ 0x00446480, color.c) */
void Color_StepPalette(const uint8_t *cur, const uint8_t * volatile target,
                       uint8_t *dst, volatile int32_t step)
{
    int i;
    volatile uint8_t * volatile destination = dst;
    const volatile uint8_t * volatile current = cur;

    /* Forward writes may overlap either input. Target and step stay live. */
    for (i = 0; i < 768; ++i) {
        int32_t current_value = current[i];
        int32_t target_value = ((const volatile uint8_t *)target)[i];
        int32_t change = target_value - current_value;
        int32_t distance = change < 0 ? -change : change;

        if (distance <= step)
            destination[i] = (uint8_t)target_value;
        else if (change < 0)
            destination[i] = (uint8_t)((uint32_t)current_value - (uint32_t)step);
        else
            destination[i] = (uint8_t)((uint32_t)current_value + (uint32_t)step);
    }
}

/* @original Color_BlendPalette (IGN_WIN.EXE @ 0x004464F0, color.c) */
void Color_BlendPalette(const uint8_t *src, const uint8_t *target, uint8_t *dst, int32_t factor)
{
    const volatile uint8_t *from = src, *to = target;
    volatile uint8_t *out = dst;
    int i;

    if (factor >= 256) {
        for (i = 0; i < 768; ++i)
            out[i] = to[i];
        return;
    }

    for (i = 0; i < 768; ++i) {
        int32_t delta = to[i];
        int32_t product;
        delta -= from[i];
        /* Use the signed low product and truncate toward zero. The
         * source is sampled again after computing the change. */
        product = (int32_t)((uint32_t)delta * (uint32_t)factor);
        out[i] = (uint8_t)(from[i] + product / 256);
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
