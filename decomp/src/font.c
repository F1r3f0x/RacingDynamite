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

/* Assembly exceptions: complete-unit C trials fold/reorder x87 spacing, remove
 * the discarded conversion or add volatile stack accesses, merge fixed paths
 * and retain a different shared-pass drawing schedule. The native scans use
 * typed fields, semantic numeric factors and real callees; see
 * windows_font_native_scan_schedules.md.
 *
 * The scans deliberately reread strlen, font fields and caller arguments.
 * Keep the original signed-byte addressing and 32-bit wrap, including invalid
 * slot indices and caller DF. The frame types describe borrowed native storage;
 * the integer/FILD scratch overlaps the later point, and drawing spaces reuse
 * the no-longer-needed origin. No extra C stack object is allocated.
 */
typedef struct {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t height_256, index;
    void *return_address;
    const char *text;
    int32_t font_id;
} FontWidthFrame;
typedef struct {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t index, origin_x;
    union { Point2D point; int32_t height_256; } position;
    uint32_t untouched;
    void *return_address;
    const char *text;
    int32_t font_id, x, y;
} FontDrawFrame;
enum {
    FONT_CHARACTER_BASE = 32,
    FONT_PRESENCE_BIAS = offsetof(FontSlot, glyph_present) - FONT_CHARACTER_BASE,
    FONT_WIDTH_BIAS = offsetof(FontSlot, widths) - FONT_CHARACTER_BASE * sizeof(uint16_t),
    FONT_HANDLE_BIAS = offsetof(FontSlot, glyph_handles) - FONT_CHARACTER_BASE * sizeof(void *),
    FONT_WIDTH_LOCALS = offsetof(FontWidthFrame, return_address) - 4 * sizeof(uint32_t),
    FONT_WIDTH_SCRATCH = offsetof(FontWidthFrame, height_256),
    FONT_WIDTH_INDEX = offsetof(FontWidthFrame, index),
    FONT_WIDTH_TEXT = offsetof(FontWidthFrame, text),
    FONT_WIDTH_ID = offsetof(FontWidthFrame, font_id),
    FONT_DRAW_LOCALS = offsetof(FontDrawFrame, return_address) - 4 * sizeof(uint32_t),
    FONT_DRAW_INDEX = offsetof(FontDrawFrame, index),
    FONT_DRAW_ORIGIN = offsetof(FontDrawFrame, origin_x),
    FONT_DRAW_POINT = offsetof(FontDrawFrame, position),
    FONT_DRAW_TEXT = offsetof(FontDrawFrame, text),
    FONT_DRAW_ID_EARLY = offsetof(FontDrawFrame, font_id) - sizeof(uint32_t),
    FONT_DRAW_X_EARLY = offsetof(FontDrawFrame, x) - 2 * sizeof(uint32_t),
    FONT_DRAW_Y_TWO_PUSHES = offsetof(FontDrawFrame, y) + 2 * sizeof(uint32_t)
};
typedef char FontWidthFrameCheck0[(sizeof(FontWidthFrame) == 36 && FONT_WIDTH_LOCALS == 8 && FONT_WIDTH_SCRATCH == 16 && FONT_WIDTH_INDEX == 20 && FONT_WIDTH_TEXT == 28 && FONT_WIDTH_ID == 32) ? 1 : -1];
typedef char FontDrawFrameCheck0[(sizeof(FontDrawFrame) == 56 && FONT_DRAW_LOCALS == 20 && FONT_DRAW_INDEX == 16 && FONT_DRAW_ORIGIN == 20 && FONT_DRAW_POINT == 24 && FONT_DRAW_TEXT == 40) ? 1 : -1];
typedef char FontDrawFrameCheck1[(FONT_DRAW_ID_EARLY == 40 && FONT_DRAW_X_EARLY == 40 && FONT_DRAW_Y_TWO_PUSHES == 60 && sizeof(Point2D) == 8 && offsetof(Point2D, y) == 4) ? 1 : -1];
typedef char FontScanFieldCheck0[(offsetof(FontSlot, in_use) == 0 && offsetof(FontSlot, alignment) == 4 && offsetof(FontSlot, field_08) == 8 && offsetof(FontSlot, is_proportional) == 12 && offsetof(FontSlot, extra_spacing) == 16 && offsetof(FontSlot, height) == 26) ? 1 : -1];
typedef char FontScanFieldCheck1[(FONT_PRESENCE_BIAS == -2 && FONT_WIDTH_BIAS == 1088 && FONT_HANDLE_BIAS == 128 && sizeof(FontSlot) == 1600 && FONT_GLYPH_COUNT == 224) ? 1 : -1];

/**
 * @original Font_GetTextWidth (IGN_WIN.EXE @ 0x004564D0, geputget.c)
 * @fidelity EXACT
 * @notes Complete native fixed/proportional scans; invalid fonts publish1040
 *        and continue. See windows_font_native_scan_schedules.md for C trials,
 *        original callers, frame/field evidence and assembly exception.
 */
__declspec(naked)
int Font_GetTextWidth(const char *text, int font_id)
{
    __asm {
        sub esp, FONT_WIDTH_LOCALS
        push ebx
        push esi
        push edi
        xor ebx, ebx
        push ebp
        mov ebp, [esp + FONT_WIDTH_ID]
        cmp ebp, MAX_FONTS
        jge width_invalid
        lea eax, [ebp + ebp * 4]
        lea eax, [eax + eax * 4]
        shl eax, 6
        cmp dword ptr g_fonts[eax].in_use, ebx
        jne width_check_mode
    width_invalid:
        mov g_fileErrorLine, 1040
    width_check_mode:
        lea esi, [ebp + ebp * 4]
        lea esi, [esi + esi * 4]
        shl esi, 6
        cmp dword ptr g_fonts[esi].field_08, 0
        je width_convert_discarded
        mov eax, 2
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, FONT_WIDTH_LOCALS
        ret
    width_convert_discarded:
        movsx eax, word ptr g_fonts[esi].height
        shl eax, 8
        mov [esp + FONT_WIDTH_SCRATCH], eax
        fild dword ptr [esp + FONT_WIDTH_SCRATCH]
        fmul qword ptr g_fontSpaceFactor
        call _ftol
        cmp dword ptr g_fonts[esi].is_proportional, 0
        jne width_proportional
        xor edx, edx
        mov edi, [esp + FONT_WIDTH_TEXT]
        mov ecx, -1
        sub eax, eax
        repne scasb
        not ecx
        dec ecx
        test ecx, ecx
        jle width_fixed_return
    width_fixed_character:
        mov ecx, [esp + FONT_WIDTH_TEXT]
        mov al, [ecx + edx]
        test al, al
        je width_fixed_return
        movsx ecx, al
        cmp byte ptr g_fonts[esi + ecx + FONT_PRESENCE_BIAS], 1
        jne width_fixed_missing
        mov ax, word ptr g_fonts[esi].height
        mov ecx, dword ptr g_fonts[esi].extra_spacing
        movsx eax, ax
        add ecx, eax
        add ebx, ecx
        jmp width_fixed_next
    width_fixed_missing:
        cmp al, FONT_CHARACTER_BASE
        jne width_fixed_next
        movsx ecx, word ptr g_fonts[esi].height
        mov eax, dword ptr g_fonts[esi].extra_spacing
        add eax, ecx
        add ebx, eax
    width_fixed_next:
        inc edx
        mov edi, [esp + FONT_WIDTH_TEXT]
        mov ecx, -1
        sub eax, eax
        repne scasb
        not ecx
        dec ecx
        cmp ecx, edx
        jg width_fixed_character
    width_fixed_return:
        mov eax, ebx
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, FONT_WIDTH_LOCALS
        ret
    width_proportional:
        mov edi, [esp + FONT_WIDTH_TEXT]
        mov ecx, -1
        mov dword ptr [esp + FONT_WIDTH_INDEX], 0
        sub eax, eax
        repne scasb
        not ecx
        dec ecx
        test ecx, ecx
        jle width_proportional_return
    width_proportional_character:
        mov ecx, [esp + FONT_WIDTH_TEXT]
        mov eax, [esp + FONT_WIDTH_INDEX]
        mov al, [ecx + eax]
        test al, al
        je width_proportional_return
        movsx ecx, al
        cmp byte ptr g_fonts[esi + ecx + FONT_PRESENCE_BIAS], 1
        jne width_proportional_missing
        lea eax, [ebp + ebp * 4]
        lea eax, [eax + eax * 4]
        shl eax, 5
        add eax, ecx
        movsx eax, word ptr g_fonts[eax * 2 + FONT_WIDTH_BIAS]
        add eax, dword ptr g_fonts[esi].extra_spacing
        jmp width_proportional_add
    width_proportional_missing:
        cmp al, FONT_CHARACTER_BASE
        jne width_proportional_next
        movsx eax, word ptr g_fonts[esi].height
        shl eax, 8
        mov [esp + FONT_WIDTH_SCRATCH], eax
        fild dword ptr [esp + FONT_WIDTH_SCRATCH]
        fmul qword ptr g_fontSpaceFactor
        fmul qword ptr g_fontPixelReciprocal
        call _ftol
    width_proportional_add:
        add ebx, eax
    width_proportional_next:
        mov edi, [esp + FONT_WIDTH_TEXT]
        mov ecx, -1
        inc dword ptr [esp + FONT_WIDTH_INDEX]
        sub eax, eax
        repne scasb
        not ecx
        dec ecx
        cmp ecx, [esp + FONT_WIDTH_INDEX]
        jg width_proportional_character
    width_proportional_return:
        mov eax, ebx
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, FONT_WIDTH_LOCALS
        ret
    }
}

/**
 * @original Font_DrawText (IGN_WIN.EXE @ 0x00456660, geputget.c)
 * @fidelity EXACT
 * @notes Four native scans, live post-render metrics and original x87 spacing.
 *        See windows_font_native_scan_schedules.md for the complete-body C
 *        limitations, borrowed frame and symbolic assembly exception.
 */
__declspec(naked)
int Font_DrawText(const char *text, int font_id, int x, int y)
{
    __asm {
        sub esp, FONT_DRAW_LOCALS
        push ebx
        push esi
        mov ebx, [esp + FONT_DRAW_X_EARLY]
        push edi
        mov esi, [esp + FONT_DRAW_ID_EARLY]
        push ebp
        mov [esp + FONT_DRAW_ORIGIN], ebx
        cmp esi, MAX_FONTS
        jge draw_invalid
        lea ebp, [esi + esi * 4]
        lea ebp, [ebp + ebp * 4]
        shl ebp, 6
        cmp dword ptr g_fonts[ebp].in_use, 0
        je draw_invalid
        cmp dword ptr g_fonts[ebp].field_08, 0
        je draw_convert_discarded
        mov eax, 2
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, FONT_DRAW_LOCALS
        ret
    draw_convert_discarded:
        movsx eax, word ptr g_fonts[ebp].height
        shl eax, 8
        mov [esp + FONT_DRAW_POINT], eax
        fild dword ptr [esp + FONT_DRAW_POINT]
        fmul qword ptr g_fontSpaceFactor
        call _ftol
        cmp dword ptr g_fonts[ebp].is_proportional, 0
        jne draw_proportional
        cmp dword ptr g_fonts[ebp].alignment, 0
        je draw_fixed_start
        xor edx, edx
        mov edi, [esp + FONT_DRAW_TEXT]
        mov ecx, -1
        sub eax, eax
        repne scasb
        not ecx
        dec ecx
        test ecx, ecx
        jle draw_fixed_align
    draw_fixed_measure_character:
        mov ecx, [esp + FONT_DRAW_TEXT]
        mov al, [ecx + edx]
        test al, al
        je draw_fixed_align
        movsx ecx, al
        cmp byte ptr g_fonts[ebp + ecx + FONT_PRESENCE_BIAS], 1
        jne draw_fixed_measure_missing
        mov ax, word ptr g_fonts[ebp].height
        mov ecx, dword ptr g_fonts[ebp].extra_spacing
        movsx eax, ax
        add ecx, eax
        add ebx, ecx
        jmp draw_fixed_measure_next
    draw_fixed_measure_missing:
        cmp al, FONT_CHARACTER_BASE
        jne draw_fixed_measure_next
        movsx ecx, word ptr g_fonts[ebp].height
        mov eax, dword ptr g_fonts[ebp].extra_spacing
        add eax, ecx
        add ebx, eax
    draw_fixed_measure_next:
        inc edx
        mov edi, [esp + FONT_DRAW_TEXT]
        mov ecx, -1
        sub eax, eax
        repne scasb
        not ecx
        dec ecx
        cmp ecx, edx
        jg draw_fixed_measure_character
    draw_fixed_align:
        mov eax, dword ptr g_fonts[ebp].alignment
        cmp eax, 1
        jne draw_fixed_align_right
        mov eax, [esp + FONT_DRAW_ORIGIN]
        sub eax, ebx
        mov ebx, [esp + FONT_DRAW_ORIGIN]
        cdq
        sub eax, edx
        sar eax, 1
        add ebx, eax
        jmp draw_fixed_start
    draw_fixed_align_right:
        cmp eax, 2
        jne draw_fixed_align_other
        mov eax, [esp + FONT_DRAW_ORIGIN]
        add eax, eax
        sub eax, ebx
        mov ebx, eax
        jmp draw_fixed_start
    draw_fixed_align_other:
        mov ebx, [esp + FONT_DRAW_ORIGIN]
    draw_fixed_start:
        mov edi, [esp + FONT_DRAW_TEXT]
        mov ecx, -1
        mov dword ptr [esp + FONT_DRAW_INDEX], 0
        sub eax, eax
        repne scasb
        not ecx
        dec ecx
        test ecx, ecx
        jle draw_return
    draw_fixed_character:
        mov eax, [esp + FONT_DRAW_INDEX]
        mov ecx, [esp + FONT_DRAW_TEXT]
        mov al, [ecx + eax]
        test al, al
        je draw_return
        movsx ecx, al
        cmp byte ptr g_fonts[ebp + ecx + FONT_PRESENCE_BIAS], 1
        jne draw_fixed_missing
        /* Only the point receives the inset; cursor advancement is live later. */
        lea edx, [esi + esi * 4]
        mov di, word ptr g_fonts[ebp].height
        xor eax, eax
        lea edx, [edx + edx * 4]
        shl edx, 5
        add edx, ecx
        mov dx, word ptr g_fonts[edx * 2 + FONT_WIDTH_BIAS]
        cmp dx, di
        je draw_fixed_point
        movsx eax, di
        movsx edx, dx
        sub eax, edx
        cdq
        sub eax, edx
        sar eax, 1
    draw_fixed_point:
        add eax, ebx
        push 0
        shl eax, 8
        lea edx, [esp + FONT_DRAW_POINT + 4]
        push edx
        lea edi, [esi + esi * 4]
        mov [esp + FONT_DRAW_POINT + 8], eax
        mov eax, [esp + FONT_DRAW_Y_TWO_PUSHES]
        shl eax, 8
        mov [esp + FONT_DRAW_POINT + 8 + 4], eax
        lea eax, [edi + edi * 4]
        shl eax, 4
        add eax, ecx
        mov ecx, dword ptr g_fonts[eax * 4 + FONT_HANDLE_BIAS]
        push ecx
        call Gfx_DrawDispatch
        add esp, 12
        jmp draw_fixed_advance
    draw_fixed_missing:
        cmp al, FONT_CHARACTER_BASE
        jne draw_fixed_next
    draw_fixed_advance:
        movsx ecx, word ptr g_fonts[ebp].height
        mov eax, dword ptr g_fonts[ebp].extra_spacing
        add eax, ecx
        add ebx, eax
    draw_fixed_next:
        mov edi, [esp + FONT_DRAW_TEXT]
        mov ecx, -1
        inc dword ptr [esp + FONT_DRAW_INDEX]
        sub eax, eax
        repne scasb
        not ecx
        dec ecx
        cmp ecx, [esp + FONT_DRAW_INDEX]
        jg draw_fixed_character
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, FONT_DRAW_LOCALS
        ret
    draw_proportional:
        cmp dword ptr g_fonts[ebp].alignment, 0
        je draw_proportional_start
        mov edi, [esp + FONT_DRAW_TEXT]
        mov ecx, -1
        mov dword ptr [esp + FONT_DRAW_INDEX], 0
        sub eax, eax
        repne scasb
        not ecx
        dec ecx
        test ecx, ecx
        jle draw_proportional_align
    draw_proportional_measure_character:
        mov eax, [esp + FONT_DRAW_INDEX]
        mov ecx, [esp + FONT_DRAW_TEXT]
        mov al, [ecx + eax]
        test al, al
        je draw_proportional_align
        movsx ecx, al
        cmp byte ptr g_fonts[ebp + ecx + FONT_PRESENCE_BIAS], 1
        jne draw_proportional_measure_missing
        lea eax, [esi + esi * 4]
        lea eax, [eax + eax * 4]
        shl eax, 5
        add eax, ecx
        movsx eax, word ptr g_fonts[eax * 2 + FONT_WIDTH_BIAS]
        add eax, dword ptr g_fonts[ebp].extra_spacing
        jmp draw_proportional_measure_add
    draw_proportional_measure_missing:
        cmp al, FONT_CHARACTER_BASE
        jne draw_proportional_measure_next
        movsx eax, word ptr g_fonts[ebp].height
        shl eax, 8
        mov [esp + FONT_DRAW_POINT], eax
        fild dword ptr [esp + FONT_DRAW_POINT]
        fmul qword ptr g_fontSpaceFactor
        fmul qword ptr g_fontPixelReciprocal
        call _ftol
    draw_proportional_measure_add:
        add ebx, eax
    draw_proportional_measure_next:
        mov edi, [esp + FONT_DRAW_TEXT]
        mov ecx, -1
        inc dword ptr [esp + FONT_DRAW_INDEX]
        sub eax, eax
        repne scasb
        not ecx
        dec ecx
        cmp ecx, [esp + FONT_DRAW_INDEX]
        jg draw_proportional_measure_character
    draw_proportional_align:
        mov eax, dword ptr g_fonts[ebp].alignment
        cmp eax, 1
        jne draw_proportional_align_right
        mov eax, [esp + FONT_DRAW_ORIGIN]
        sub eax, ebx
        mov ebx, [esp + FONT_DRAW_ORIGIN]
        cdq
        sub eax, edx
        sar eax, 1
        add ebx, eax
        jmp draw_proportional_start
    draw_proportional_align_right:
        cmp eax, 2
        jne draw_proportional_align_other
        mov eax, [esp + FONT_DRAW_ORIGIN]
        add eax, eax
        sub eax, ebx
        mov ebx, eax
        jmp draw_proportional_start
    draw_proportional_align_other:
        mov ebx, [esp + FONT_DRAW_ORIGIN]
    draw_proportional_start:
        mov edi, [esp + FONT_DRAW_TEXT]
        mov ecx, -1
        mov dword ptr [esp + FONT_DRAW_INDEX], 0
        sub eax, eax
        repne scasb
        not ecx
        dec ecx
        test ecx, ecx
        jle draw_return
    draw_proportional_character:
        mov eax, [esp + FONT_DRAW_INDEX]
        mov ecx, [esp + FONT_DRAW_TEXT]
        mov al, [ecx + eax]
        test al, al
        je draw_return
        movsx edi, al
        cmp byte ptr g_fonts[ebp + edi + FONT_PRESENCE_BIAS], 1
        jne draw_proportional_missing
        mov eax, ebx
        push 0
        shl eax, 8
        lea ecx, [esp + FONT_DRAW_POINT + 4]
        push ecx
        lea edx, [esi + esi * 4]
        mov [esp + FONT_DRAW_POINT + 8], eax
        mov eax, [esp + FONT_DRAW_Y_TWO_PUSHES]
        shl eax, 8
        mov [esp + FONT_DRAW_POINT + 8 + 4], eax
        lea eax, [edx + edx * 4]
        shl eax, 4
        add eax, edi
        mov ecx, dword ptr g_fonts[eax * 4 + FONT_HANDLE_BIAS]
        push ecx
        call Gfx_DrawDispatch
        add esp, 12
        /* EDI is the cached signed character; the renderer may change metrics. */
        lea ecx, [esi + esi * 4]
        lea eax, [ecx + ecx * 4]
        shl eax, 5
        add eax, edi
        movsx eax, word ptr g_fonts[eax * 2 + FONT_WIDTH_BIAS]
        add eax, dword ptr g_fonts[ebp].extra_spacing
        jmp draw_proportional_add
    draw_proportional_missing:
        cmp al, FONT_CHARACTER_BASE
        jne draw_proportional_next
        movsx eax, word ptr g_fonts[ebp].height
        shl eax, 8
        mov [esp + FONT_DRAW_ORIGIN], eax
        fild dword ptr [esp + FONT_DRAW_ORIGIN]
        fmul qword ptr g_fontSpaceFactor
        fmul qword ptr g_fontPixelReciprocal
        call _ftol
    draw_proportional_add:
        add ebx, eax
    draw_proportional_next:
        mov edi, [esp + FONT_DRAW_TEXT]
        mov ecx, -1
        inc dword ptr [esp + FONT_DRAW_INDEX]
        sub eax, eax
        repne scasb
        not ecx
        dec ecx
        cmp ecx, [esp + FONT_DRAW_INDEX]
        jg draw_proportional_character
    draw_return:
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, FONT_DRAW_LOCALS
        ret
    draw_invalid:
        mov eax, 1040
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, FONT_DRAW_LOCALS
        ret
    }
}


/* Consumed native layout for the symbolic glyph-release loop. */
typedef char Font_NativeSlotSize[(sizeof(FontSlot) == 1600) ? 1 : -1];
typedef char Font_NativeGlyphTagOffset[(offsetof(FontSlot, glyph_present) == 30) ? 1 : -1];
typedef char Font_NativeGlyphHandleOffset[(offsetof(FontSlot, glyph_handles) == 256) ? 1 : -1];
typedef char Font_NativeGlyphCount[(FONT_GLYPH_COUNT == 224) ? 1 : -1];
