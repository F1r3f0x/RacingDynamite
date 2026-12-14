/* Windows font system; original translation unit unknown. */
#include "geputget.h"
#include "crt_float_to_integer.h"

size_t strlen(const char *text);
int memcmp(const void *left, const void *right, size_t size);

/* The file and sprite dispatch owners provide these interfaces. */
extern void *File_LoadToMemory(const char *filename);

/* Global font table matching IGN_WIN.EXE @ 0x0063F2E0 */
extern FontSlot g_fonts[MAX_FONTS];

/* Global font system state */
struct FontSystemData {
    int initialized;
    char exit_context[11];
    unsigned char alignment_zero;
    char signature[4];
};
/* The last context bytes and the following zero participate in backward CMPSB. */
struct FontStrings {
    char exit_context[11];
    unsigned char alignment_zero;
    char signature[4];
};
#pragma data_seg(".data$KF")
char g_fontVersion[12] = "Font 1.00.2";
int g_fontSystemInitialized = 0;
struct FontStrings g_fontStrings = {"fontExit()", 0, "LFT"};
#pragma data_seg()
#define g_fontExitContext (g_fontStrings.exit_context)
#define g_fontFileSignature (g_fontStrings.signature)
enum {
    FONT_STATE_STRING_SIGNATURE = offsetof(struct FontStrings, signature),
    FONT_STATE_SIGNATURE = offsetof(struct FontSystemData, signature),
    FONT_STATE_SIGNATURE_BYTES = sizeof(g_fontFileSignature)
};
typedef char FontSystemDataCheck0[(sizeof(struct FontSystemData) == 20 && sizeof(int) == 4 && offsetof(struct FontSystemData, initialized) == 0 && offsetof(struct FontSystemData, exit_context) == 4) ? 1 : -1];
typedef char FontSystemDataCheck1[(sizeof(g_fontExitContext) == 11 && offsetof(struct FontSystemData, alignment_zero) == 15 && FONT_STATE_STRING_SIGNATURE == 12 && sizeof(struct FontStrings) == 16 && FONT_STATE_SIGNATURE == 16 && FONT_STATE_SIGNATURE_BYTES == 4) ? 1 : -1];
extern int g_fontSubsystemHandle;                        /* IGN_WIN.EXE @ 0x0050E680 */
int g_fileErrorLine = 0;                              /* IGN_WIN.EXE @ 0x004BAB34 */


/**
 * @original Font_Unload (IGN_WIN.EXE @ 0x00456470, geputget.c)
 * @fidelity EXACT
 */
/* The pinned compiler emits the native scan operand with this definition before
 * initialization. See windows_input_font_data.md. */
int Font_Unload(int font_id)
{
    int i;
    g_fonts[font_id].in_use = 0;
    for (i = 0; i < FONT_GLYPH_COUNT; ++i) {
        if (g_fonts[font_id].glyph_present[i] == 1) {
            Gfx_HandleOpDispatch(0, g_fonts[font_id].glyph_handles[i]);
        }
    }
    return 1;
}

/**
 * @original Font_InitSystem (IGN_WIN.EXE @ 0x00456180, geputget.c)
 * @fidelity EXACT
 * @notes IGN_WIN.EXE @ 0x00456180. Initializes font subsystem: allocates handle ID via
 *        Mem_NextHandleId, registers Font_Shutdown callback via Mem_RegisterHandle,
 *        and resets all 30 FontSlot entries in g_fonts.
 */
int Font_InitSystem(void) {
    int i;

    if (g_fontSystemInitialized == 1) {
        return 1010;
    }

    g_fontSystemInitialized = 1;
    g_fontSubsystemHandle = Mem_NextHandleId();
    g_memPendingContext = (unsigned int)(size_t)g_fontExitContext;
    g_memPendingCallback = (unsigned int)(size_t)Font_Shutdown;
    g_memPendingParameter = 0;
    Mem_RegisterHandle((unsigned int)g_fontSubsystemHandle);

    for (i = 0; i < MAX_FONTS; i++) {
        g_fonts[i].in_use = 0;
        g_fonts[i].alignment = 0;
        g_fonts[i].field_08 = 0;
        g_fonts[i].is_proportional = 0;
        g_fonts[i].extra_spacing = 1;
        g_fonts[i].field_14 = 1;
    }

    return 1;
}

/**
 * @original Font_Shutdown (IGN_WIN.EXE @ 0x00456210, geputget.c)
 * @fidelity EXACT
 * @notes IGN_WIN.EXE @ 0x00456210. Registered font subsystem cleanup callback; releases handle ID and unloads all active font slots.
 */
int Font_Shutdown(void) {
    int i;

    if (g_fontSystemInitialized == 0) {
        return 1020;
    }

    Mem_ReleaseHandleId(g_fontSubsystemHandle);
    g_fontSystemInitialized = 0;

    for (i = 0; i < MAX_FONTS; i++) {
        if (g_fonts[i].in_use == 1) {
            Font_Unload(i);
        }
    }

    return 1;
}

/* Only the consumed header fields and their authenticated intervening span are
 * described. No pixel allocation length or validation is inferred.
 */
typedef struct {
    char signature[4];
    int16_t version;
    uint16_t field_06, height, spacing;
    int32_t offsets[FONT_GLYPH_COUNT];
    uint8_t unknown_038c[768];
    uint16_t widths[FONT_GLYPH_COUNT];
} FontFileHeader;
typedef struct {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    uint32_t slot_offset;
    uint8_t *pixel_base;
    int32_t slot;
    SpriteDesc descriptor;
    void *return_address;
    FontFileHeader *buffer;
    int32_t unused;
} FontParseFrame;
enum {
    FONT_PARSE_LOCALS = offsetof(FontParseFrame, return_address) - 4 * sizeof(uint32_t),
    FONT_PARSE_SLOT_OFFSET = offsetof(FontParseFrame, slot_offset),
    FONT_PARSE_PIXELS = offsetof(FontParseFrame, pixel_base),
    FONT_PARSE_SLOT = offsetof(FontParseFrame, slot),
    FONT_PARSE_DESC = offsetof(FontParseFrame, descriptor),
    FONT_PARSE_BUFFER = offsetof(FontParseFrame, buffer),
    FONT_FILE_VERSION = offsetof(FontFileHeader, version),
    FONT_FILE_FIELD06 = offsetof(FontFileHeader, field_06),
    FONT_FILE_HEIGHT = offsetof(FontFileHeader, height),
    FONT_FILE_SPACING = offsetof(FontFileHeader, spacing),
    FONT_FILE_OFFSETS = offsetof(FontFileHeader, offsets),
    FONT_FILE_WIDTHS = offsetof(FontFileHeader, widths),
    FONT_FILE_PIXELS = sizeof(FontFileHeader),
    FONT_TABLE_BYTES = MAX_FONTS * sizeof(FontSlot),
    FONT_PARSE_HANDLES = offsetof(FontSlot, glyph_handles),
    FONT_PARSE_HANDLE_BYTES = sizeof(void *),
    FONT_DESCRIPTOR_WIDTH = offsetof(SpriteDesc, width),
    FONT_DESCRIPTOR_HEIGHT = offsetof(SpriteDesc, height),
    FONT_DESCRIPTOR_FIELD_0C = offsetof(SpriteDesc, field_0c),
    FONT_DESCRIPTOR_PIXELS = offsetof(SpriteDesc, pixels),
    FONT_DESCRIPTOR_STRIDE = offsetof(SpriteDesc, stride),
    FONT_DESCRIPTOR_FIELD_18 = offsetof(SpriteDesc, field_18),
    FONT_DESCRIPTOR_FIELD_1C = offsetof(SpriteDesc, field_1c)
};
typedef char FontFileHeaderCheck0[(sizeof(FontFileHeader) == 2124 && FONT_FILE_VERSION == 4 && FONT_FILE_FIELD06 == 6 && FONT_FILE_HEIGHT == 8 && FONT_FILE_SPACING == 10) ? 1 : -1];
typedef char FontFileHeaderCheck1[(FONT_FILE_OFFSETS == 12 && offsetof(FontFileHeader, unknown_038c) == 908 && FONT_FILE_WIDTHS == 1676 && FONT_FILE_PIXELS == 2124 && sizeof(g_fontFileSignature) == 4) ? 1 : -1];
typedef char FontParseFrameCheck0[(sizeof(FontParseFrame) == 72 && FONT_PARSE_LOCALS == 44 && FONT_PARSE_SLOT_OFFSET == 16 && FONT_PARSE_PIXELS == 20 && FONT_PARSE_SLOT == 24 && FONT_PARSE_DESC == 28 && FONT_PARSE_BUFFER == 64) ? 1 : -1];
typedef char FontParseDescriptorCheck0[(sizeof(SpriteDesc) == 32 && offsetof(SpriteDesc, unk00) == 0 && offsetof(SpriteDesc, width) == 4 && offsetof(SpriteDesc, height) == 8 && offsetof(SpriteDesc, field_0c) == 12 && offsetof(SpriteDesc, pixels) == 16 && offsetof(SpriteDesc, stride) == 20 && offsetof(SpriteDesc, field_18) == 24 && offsetof(SpriteDesc, field_1c) == 28) ? 1 : -1];
typedef char FontParseSlotCheck0[(sizeof(FontSlot) == 1600 && offsetof(FontSlot, field_18) == 24 && offsetof(FontSlot, height) == 26 && offsetof(FontSlot, spacing) == 28 && offsetof(FontSlot, glyph_present) == 30 && offsetof(FontSlot, glyph_handles) == 256 && offsetof(FontSlot, widths) == 1152 && FONT_TABLE_BYTES == 48000) ? 1 : -1];

/**
 * @original Font_Parse (IGN_WIN.EXE @ 0x00456270, geputget.c)
 * @fidelity EXACT
 * @notes Full LFT parser; lazy initialization precedes validation. Offset and
 *        header reloads, forward copies, partial publications and unchecked
 *        descriptor pointers are retained. See windows_font_parser_native_matching.md.
 */
/* Assembly exception: forty complete-unit C variants retain different register,
 * reload, pointer-walk and descriptor-store schedules. This symbolic parent uses
 * typed views, the semantic signature and real initialization/dispatch callees.
 * The descriptor's first word is deliberately left as borrowed stack contents.
 */
__declspec(naked)
int Font_Parse(void *buffer, int unused)
{
    __asm {
        sub esp, FONT_PARSE_LOCALS
        cmp dword ptr g_fontSystemInitialized, 0
        push ebx
        push esi
        push edi
        push ebp
        jne parse_signature
        call Font_InitSystem
    parse_signature:
        mov edi, offset g_fontStrings + FONT_STATE_STRING_SIGNATURE
        mov ecx, FONT_STATE_SIGNATURE_BYTES
        mov esi, [esp + FONT_PARSE_BUFFER]
        repe cmpsb
        je parse_version
        mov eax, -1
        pop ebp
        mov g_fileErrorLine, 1050
        pop edi
        pop esi
        pop ebx
        add esp, FONT_PARSE_LOCALS
        ret
    parse_version:
        mov eax, [esp + FONT_PARSE_BUFFER]
        cmp word ptr [eax + FONT_FILE_VERSION], 100
        je parse_find_slot
        mov eax, -1
        pop ebp
        mov g_fileErrorLine, 1060
        pop edi
        pop esi
        pop ebx
        add esp, FONT_PARSE_LOCALS
        ret
    parse_find_slot:
        xor ecx, ecx
        mov eax, offset g_fonts
    parse_scan_slot:
        cmp dword ptr [eax], 0
        je parse_slot_found
        add eax, size FontSlot
        inc ecx
        cmp eax, offset g_fonts + FONT_TABLE_BYTES
        jb parse_scan_slot
    parse_slot_found:
        cmp ecx, MAX_FONTS
        jne parse_header
        mov eax, -1
        pop ebp
        mov g_fileErrorLine, 1030
        pop edi
        pop esi
        pop ebx
        add esp, FONT_PARSE_LOCALS
        ret
    parse_header:
        lea eax, [ecx + ecx * 4]
        mov [esp + FONT_PARSE_SLOT], ecx
        mov ecx, [esp + FONT_PARSE_BUFFER]
        lea eax, [eax + eax * 4]
        shl eax, 6
        mov dx, [ecx + FONT_FILE_FIELD06]
        mov [esp + FONT_PARSE_SLOT_OFFSET], eax
        mov word ptr g_fonts[eax].field_18, dx
        lea edi, [ecx + FONT_FILE_WIDTHS]
        mov dx, [ecx + FONT_FILE_HEIGHT]
        mov esi, edi
        mov word ptr g_fonts[eax].height, dx
        mov dx, [ecx + FONT_FILE_SPACING]
        lea ecx, g_fonts[eax].widths
        mov word ptr g_fonts[eax].spacing, dx
        mov eax, FONT_GLYPH_COUNT
    parse_copy_widths:
        mov dx, [esi]
        add esi, size uint16_t
        mov [ecx], dx
        add ecx, size uint16_t
        dec eax
        jne parse_copy_widths
        mov eax, [esp + FONT_PARSE_BUFFER]
        xor esi, esi
        add eax, FONT_FILE_PIXELS
        mov ebp, [esp + FONT_PARSE_SLOT_OFFSET]
        add ebp, offset g_fonts + FONT_PARSE_HANDLES
        mov ebx, [esp + FONT_PARSE_BUFFER]
        add ebx, FONT_FILE_OFFSETS
        mov [esp + FONT_PARSE_PIXELS], eax
    parse_glyph:
        mov ecx, [esp + FONT_PARSE_SLOT_OFFSET]
        cmp dword ptr [ebx], -1
        jne parse_present
        mov byte ptr g_fonts[ecx + esi].glyph_present, 0
        mov dword ptr [ebp], 0
        jmp parse_next
    parse_present:
        mov edx, [esp + FONT_PARSE_BUFFER]
        push 0
        mov byte ptr g_fonts[ecx + esi].glyph_present, 1
        movsx eax, word ptr [edi]
        mov [esp + FONT_PARSE_DESC + FONT_DESCRIPTOR_WIDTH + 4], eax
        /* Descriptor height uses header.spacing, not the slot height field. */
        movsx ecx, word ptr [edx + FONT_FILE_SPACING]
        lea edx, [esp + FONT_PARSE_DESC + 4]
        mov [esp + FONT_PARSE_DESC + FONT_DESCRIPTOR_HEIGHT + 4], ecx
        mov dword ptr [esp + FONT_PARSE_DESC + FONT_DESCRIPTOR_FIELD_0C + 4], 0
        /* Publishing presence may have changed an overlapping input offset. */
        mov eax, [ebx]
        push edx
        add eax, [esp + FONT_PARSE_PIXELS + 8]
        mov [esp + FONT_PARSE_DESC + FONT_DESCRIPTOR_PIXELS + 8], eax
        movsx ecx, word ptr [edi]
        mov dword ptr [esp + FONT_PARSE_DESC + FONT_DESCRIPTOR_FIELD_18 + 8], 0
        mov dword ptr [esp + FONT_PARSE_DESC + FONT_DESCRIPTOR_FIELD_1C + 8], 0
        mov [esp + FONT_PARSE_DESC + FONT_DESCRIPTOR_STRIDE + 8], ecx
        call Gfx_HandleOpDispatch
        add esp, 8
        mov [ebp], eax
    parse_next:
        add edi, size uint16_t
        add ebp, FONT_PARSE_HANDLE_BYTES
        add ebx, size int32_t
        inc esi
        cmp esi, FONT_GLYPH_COUNT
        jl parse_glyph
        mov ecx, [esp + FONT_PARSE_SLOT_OFFSET]
        mov eax, [esp + FONT_PARSE_SLOT]
        pop ebp
        pop edi
        mov dword ptr g_fonts[ecx].in_use, 1
        pop esi
        pop ebx
        add esp, FONT_PARSE_LOCALS
        ret
    }
}


/**
 * @original Font_Load (IGN_WIN.EXE @ 0x00456420, geputget.c)
 * @fidelity EXACT
 * @notes IGN_WIN.EXE @ 0x00456420. Loads a .LFT font from disk via File_LoadToMemory, parses glyphs via Font_Parse, frees temporary buffer via Mem_Free, and returns font slot ID.
 */
int Font_Load(const char *filename, int unused) {
    void *buffer;
    int result;
    int (*parse)(void *, int) = Font_Parse;

    buffer = File_LoadToMemory(filename);
    if (buffer == NULL) {
        g_fileErrorLine = 1000;
        return -1;
    }

    /* This ordinary pointer preserves both arguments and emits the original
     * direct call with the pinned compiler; a volatile pointer emits an indirect
     * call and local storage. The ordinary pointer leaves sibling bodies intact.
     */
    result = parse(buffer, unused);
    Mem_Free(0, buffer);
    return result;
}

#pragma data_seg(".rdata$L0")
/* Separate native binary64 factors: VA47AEC8 and VA47AED0. */
const double g_fontSpaceFactor = 0.35;
const double g_fontPixelReciprocal = 1.0 / 256.0;
#pragma data_seg()

enum {
    FONT_CHARACTER_BASE = 32,
    FONT_PRESENCE_BIAS = offsetof(FontSlot, glyph_present) - FONT_CHARACTER_BASE,
    FONT_WIDTH_BIAS = offsetof(FontSlot, widths) - FONT_CHARACTER_BASE * sizeof(uint16_t),
    FONT_HANDLE_BIAS = offsetof(FontSlot, glyph_handles) - FONT_CHARACTER_BASE * sizeof(void *)
};
typedef char FontScanFieldCheck0[(offsetof(FontSlot, in_use) == 0 && offsetof(FontSlot, alignment) == 4 && offsetof(FontSlot, field_08) == 8 && offsetof(FontSlot, is_proportional) == 12 && offsetof(FontSlot, extra_spacing) == 16 && offsetof(FontSlot, height) == 26) ? 1 : -1];
typedef char FontScanFieldCheck1[(FONT_PRESENCE_BIAS == -2 && FONT_WIDTH_BIAS == 1088 && FONT_HANDLE_BIAS == 128 && sizeof(FontSlot) == 1600 && FONT_GLYPH_COUNT == 224) ? 1 : -1];

/* @original Font_GetTextWidth (IGN_WIN.EXE @ 0x004564D0, geputget.c) */
int Font_GetTextWidth(const char *text, int font_id)
{
    uintptr_t base = (uintptr_t)g_fonts + (uint32_t)font_id * sizeof(FontSlot);
    const volatile FontSlot *font = (const volatile FontSlot *)base;
    uint32_t width = 0;
    int proportional, i;
    volatile int discarded;

    /* Invalid slots set a diagnostic but still supply the metrics. */
    if (font_id >= MAX_FONTS || !font->in_use)
        *(volatile int *)&g_fileErrorLine = 1040;
    if (font->field_08)
        return 2;

    /* The initial conversion runs even on empty text. Keep the two x87
     * factors separate in the proportional space path. */
    discarded = (int)((int16_t)font->height * 256 * *(const volatile double *)&g_fontSpaceFactor);
    proportional = font->is_proportional;
    for (i = 0; i < (int)strlen(text); ++i) {
        int ch = ((const volatile int8_t *)text)[i];
        uint8_t present;
        if (!ch)
            break;
        /* Signed characters can address bytes before the first glyph. */
        present = *(const volatile uint8_t *)(base + FONT_PRESENCE_BIAS + ch);
        if (present == 1) {
            int advance = proportional
                ? *(const volatile int16_t *)(base + FONT_WIDTH_BIAS + ch * 2)
                : (int16_t)font->height;
            width += (uint32_t)advance + font->extra_spacing;
        } else if (ch == FONT_CHARACTER_BASE) {
            int height = (int16_t)font->height;
            if (proportional) {
                double space = height * 256 * *(const volatile double *)&g_fontSpaceFactor;
                width += (int)(space * *(const volatile double *)&g_fontPixelReciprocal);
            } else
                width += (uint32_t)height + font->extra_spacing;
        }
    }
    return (int)width;
}

/* @original Font_DrawText (IGN_WIN.EXE @ 0x00456660, geputget.c) */
int Font_DrawText(const char *text, int font_id, int x, int y)
{
    uintptr_t base = (uintptr_t)g_fonts + (uint32_t)font_id * sizeof(FontSlot);
    const volatile FontSlot *font = (const volatile FontSlot *)base;
    uint32_t origin = x, cursor = x;
    int proportional, measure, i;
    volatile int discarded;
    Point2D position;
    const char * volatile *live_text = &text;
    volatile int *live_y = &y;

    if (font_id >= MAX_FONTS || !font->in_use)
        return 1040;
    if (font->field_08)
        return 2;
    discarded = (int)((int16_t)font->height * 256 * *(const volatile double *)&g_fontSpaceFactor);
    proportional = font->is_proportional;

    /* Measure aligned text once. On the drawing pass, callbacks may change
     * the current glyph's advance as well as the rest of the string. */
    measure = font->alignment != 0;
    for (;;) {
        for (i = 0; i < (int)strlen(*live_text); ++i) {
            int ch = ((const volatile int8_t *)*live_text)[i];
            uint8_t present;
            if (!ch)
                break;
            present = *(const volatile uint8_t *)(base + FONT_PRESENCE_BIAS + ch);
            if (present == 1) {
                if (!measure) {
                    int inset = 0;
                    GfxSpriteHandle *handle;
                    if (!proportional) {
                        int height = (int16_t)font->height;
                        int width = *(const volatile int16_t *)(base + FONT_WIDTH_BIAS + ch * 2);
                        inset = (height - width) / 2;
                    }
                    position.x = (int32_t)((cursor + inset) << 8);
                    position.y = (int32_t)((uint32_t)*live_y << 8);
                    handle = *(GfxSpriteHandle * volatile *)(base + FONT_HANDLE_BIAS + ch * 4);
                    Gfx_DrawDispatch(handle, &position, NULL);
                }
                if (proportional) {
                    int width = *(const volatile int16_t *)(base + FONT_WIDTH_BIAS + ch * 2);
                    cursor += (uint32_t)width + font->extra_spacing;
                } else {
                    int height = (int16_t)font->height;
                    cursor += (uint32_t)height + font->extra_spacing;
                }
            } else if (ch == FONT_CHARACTER_BASE) {
                int height = (int16_t)font->height;
                if (proportional) {
                    double space = height * 256 * *(const volatile double *)&g_fontSpaceFactor;
                    cursor += (int)(space * *(const volatile double *)&g_fontPixelReciprocal);
                } else
                    cursor += (uint32_t)height + font->extra_spacing;
            }
        }
        if (!measure)
            return 1;
        measure = 0;
        switch (font->alignment) {
        case 1:
            cursor = origin + (int32_t)(origin - cursor) / 2;
            break;
        case 2:
            cursor = origin * 2 - cursor;
            break;
        default:
            cursor = origin;
            break;
        }
    }
}

/* Consumed native layout for the symbolic glyph-release loop. */
typedef char Font_NativeSlotSize[(sizeof(FontSlot) == 1600) ? 1 : -1];
typedef char Font_NativeGlyphTagOffset[(offsetof(FontSlot, glyph_present) == 30) ? 1 : -1];
typedef char Font_NativeGlyphHandleOffset[(offsetof(FontSlot, glyph_handles) == 256) ? 1 : -1];
typedef char Font_NativeGlyphCount[(FONT_GLYPH_COUNT == 224) ? 1 : -1];
