#include "renderer.h"
#include "geputget.h" /* Verified workspaceB storage remains owned by graphics_legacy. */
#include <stdint.h>

typedef char GfxSpanWordMustBe32Bits[((sizeof(unsigned int) == 4) && (sizeof(void *) == 4)) ? 1 : -1];
typedef char GfxSpanEdgeMustBe12Bytes[(sizeof(GfxTriangleSpanEdgeRecord) == 12) ? 1 : -1];

extern volatile unsigned int g_triangleSpanByteStepStorage;
extern volatile unsigned int g_triangleSpanPackedStep;
extern volatile unsigned int g_triangleSpanTextureWord;
extern volatile unsigned int g_triangleSpanLookupWord;
extern volatile unsigned int g_triangleSpanLeftSampleStorage;

extern volatile GfxTriangleEdgeStepState g_triangleEdgeSteps;
extern volatile unsigned int g_triangleEdgeUCorrections[8];
extern volatile unsigned int g_triangleEdgeVCorrections[8];
typedef char GfxEdgeStepsMustBe32Bytes[(sizeof(GfxTriangleEdgeStepState) == 32) ? 1 : -1];
typedef char GfxEdgeEmissionMustBe20Bytes[(sizeof(GfxTriangleEdgeEmission) == 20) ? 1 : -1];
extern volatile GfxTriangleTextureGradients g_triangleTextureGradients;
extern volatile GfxTriangleViewportState g_triangleViewportState;
extern volatile GfxTriangleEdgeSplitState g_triangleEdgeSplit;
typedef char GfxViewportMustBe36Bytes[(sizeof(GfxTriangleViewportState) == 36) ? 1 : -1];
typedef char GfxSplitMustBe20Bytes[(sizeof(GfxTriangleEdgeSplitState) == 20) ? 1 : -1];
extern volatile GfxTriangleEdgeContinuationState g_triangleEdgeContinuation;
typedef char GfxEdgeHeaderMustBe8Bytes[(sizeof(GfxTriangleEdgeBufferHeader) == 8) ? 1 : -1];
typedef char GfxEdgeContinuationMustBe16Bytes[(sizeof(GfxTriangleEdgeContinuationState) == 16) ? 1 : -1];
typedef char GfxEdgePacketMustBe32Bytes[(sizeof(GfxTriangleEdgePacket) == 32) ? 1 : -1];
typedef char GfxTextureGradientsMustBe8Bytes[(sizeof(GfxTriangleTextureGradients) == 8) ? 1 : -1];

extern volatile GfxTriangleVertexState g_triangleVertices;
extern volatile GfxTriangleGradientScratch g_triangleGradientScratch;
typedef char GfxTriangleVerticesMustBe48Bytes[(sizeof(GfxTriangleVertexState) == 48) ? 1 : -1];
typedef char GfxTriangleGradientScratchMustBe32Bytes[(sizeof(GfxTriangleGradientScratch) == 32) ? 1 : -1];

volatile unsigned char *volatile g_spritePixels = 0;
extern volatile int g_spriteClipLeftFixed;
extern volatile int g_spriteStride;
extern volatile int g_spriteClipRightFixed;
extern volatile int g_spriteClipTopFixed;
extern volatile int g_spriteClipBottomFixed;
extern volatile int g_spriteClipLeft;
extern volatile int g_spriteClipTop;
extern volatile int g_spriteClipRight;
extern volatile int g_spriteWidth;
extern volatile int g_spriteClipBottom;
extern volatile unsigned int g_spriteConfigOption;
extern volatile int g_spriteHeight;
extern volatile int g_triangleViewportHeight;
extern volatile unsigned char *volatile g_triangleViewportFramebuffer;

typedef char GfxSpriteStateMustBe40Bytes[(sizeof(GfxSpriteState) == 40) ? 1 : -1];

extern volatile GfxTriangleEdgePacket g_triangleOrdinaryPacket;
extern volatile GfxTriangleEdgePacket g_triangleClippedPacket;
extern unsigned char *volatile g_triangleRasterTexture;
extern volatile unsigned int g_triangleRasterCursor;
extern volatile int g_triangleRasterMinimumX;
extern volatile int g_triangleRasterMaximumX;

/* Deliberately wrapped addresses from the verified 32-bit Windows ABI. */
#define GFX_SPAN_BYTE(address) (*(volatile unsigned char *)(uintptr_t)(address))
#define GFX_EDGE_SAR(value, shift) (((value) >> (shift)) | ((0u - ((value) >> 31)) << (32 - (shift))))
/* Signed 32x32 product bits 16..47, expressed in C89 unsigned halfwords.
 * Inputs are captured local words; sign corrections subtract multiples of 2^32.
 */
#define GFX_EDGE_MUL16(a, b) \
    (((((a) & 0xffffu) * ((b) & 0xffffu)) >> 16) \
    + ((a) & 0xffffu) * ((b) >> 16) \
    + ((a) >> 16) * ((b) & 0xffffu) \
    + ((((a) >> 16) * ((b) >> 16)) << 16) \
    - (((0u - ((a) >> 31)) & (b)) << 16) \
    - (((0u - ((b) >> 31)) & (a)) << 16))

/* Signed paired-word numerator / signed word, returning a signed-word bit pattern.
 * Restoring division avoids a missing wide runtime. Invalid quotients deliberately
 * reach an actual i386 IDIV fault under the verified provisional compiler.
 */
#define GFX_EDGE_IDIV_WORDS(result, numerator_high, numerator_low, divisor_word) \
    do { \
        unsigned int divide_high = (numerator_high); \
        unsigned int divide_low = (numerator_low); \
        unsigned int divide_denominator = (divisor_word); \
        unsigned int numerator_negative = divide_high >> 31; \
        unsigned int quotient_negative = numerator_negative ^ (divide_denominator >> 31); \
        unsigned int divide_invalid; \
        unsigned int divide_remainder; \
        unsigned int divide_quotient = 0; \
        unsigned int divide_carry; \
        unsigned int divide_bit; \
        volatile int fault_numerator; \
        volatile int fault_denominator; \
        if (numerator_negative != 0) { \
            divide_high = 0u - divide_high - (divide_low != 0); \
            divide_low = 0u - divide_low; \
        } \
        if ((divide_denominator & 0x80000000u) != 0) { \
            divide_denominator = 0u - divide_denominator; \
        } \
        divide_invalid = divide_denominator == 0 || divide_high >= divide_denominator; \
        divide_remainder = divide_high; \
        if (divide_invalid == 0) { \
            for (divide_bit = 0; divide_bit < 32; divide_bit++) { \
                divide_carry = divide_remainder >> 31; \
                divide_remainder = (divide_remainder << 1) | (divide_low >> 31); \
                divide_low <<= 1; \
                divide_quotient <<= 1; \
                if (divide_carry != 0 || divide_remainder >= divide_denominator) { \
                    divide_remainder -= divide_denominator; \
                    divide_quotient |= 1u; \
                } \
            } \
            divide_invalid = divide_quotient > \
                (quotient_negative != 0 ? 0x80000000u : 0x7fffffffu); \
        } \
        if (divide_invalid != 0) { \
            fault_numerator = (int)divide_high; \
            fault_denominator = 0; \
            (result) = (unsigned int)(fault_numerator / fault_denominator); \
        } else { \
            (result) = quotient_negative != 0 ? 0u - divide_quotient : divide_quotient; \
        } \
    } while (0)

#define GFX_EDGE_UDIV_WORDS(result, numerator_high, numerator_low, divisor_word) \
    do { \
        unsigned int unsigned_high = (numerator_high); \
        unsigned int unsigned_low = (numerator_low); \
        unsigned int unsigned_denominator = (divisor_word); \
        unsigned int unsigned_quotient = 0; \
        unsigned int unsigned_carry; \
        unsigned int unsigned_bit; \
        volatile unsigned int fault_numerator; \
        volatile unsigned int fault_denominator; \
        if (unsigned_denominator == 0 || unsigned_high >= unsigned_denominator) { \
            fault_numerator = unsigned_high; \
            fault_denominator = 0; \
            (result) = fault_numerator / fault_denominator; \
        } else { \
            for (unsigned_bit = 0; unsigned_bit < 32; unsigned_bit++) { \
                unsigned_carry = unsigned_high >> 31; \
                unsigned_high = (unsigned_high << 1) | (unsigned_low >> 31); \
                unsigned_low <<= 1; \
                unsigned_quotient <<= 1; \
                if (unsigned_carry != 0 || unsigned_high >= unsigned_denominator) { \
                    unsigned_high -= unsigned_denominator; \
                    unsigned_quotient |= 1u; \
                } \
            } \
            (result) = unsigned_quotient; \
        } \
    } while (0)

#define GFX_EDGE_PRODUCT_HIGH(result, product_a, product_b) \
    do { \
        unsigned int a_word = (product_a); \
        unsigned int b_word = (product_b); \
        unsigned int a_low = a_word & 65535u; \
        unsigned int a_high = a_word >> 16; \
        unsigned int b_low = b_word & 65535u; \
        unsigned int b_high = b_word >> 16; \
        unsigned int low_product = a_low * b_low; \
        unsigned int cross_a = a_low * b_high; \
        unsigned int cross_b = a_high * b_low; \
        unsigned int product_carry = (low_product >> 16) \
            + (cross_a & 65535u) + (cross_b & 65535u); \
        (result) = a_high * b_high + (cross_a >> 16) + (cross_b >> 16) \
            + (product_carry >> 16) - ((0u - (a_word >> 31)) & b_word) \
            - ((0u - (b_word >> 31)) & a_word); \
    } while (0)

/* Inputs are volatile fields: capture end, start, then reread the destination. */
#define GFX_EDGE_INTERPOLATE(destination, start, end, ratio, subtract) \
    do { \
        volatile unsigned int interpolation_delta = (unsigned int)(end); \
        unsigned int interpolation_high; \
        volatile unsigned int interpolation_old; \
        interpolation_delta -= (unsigned int)(start); \
        GFX_EDGE_PRODUCT_HIGH(interpolation_high, interpolation_delta << 1, (ratio)); \
        interpolation_old = (unsigned int)(destination); \
        (destination) = (subtract) ? interpolation_old - interpolation_high \
            : interpolation_old + interpolation_high; \
    } while (0)

/* Original register-ABI span kernels and ordinary cdecl adapters. EAX/EBX/ECX/
 * EDX supply setup; EDI/ESI/ECX/EBX/EAX supply pixels. Symbolic assembly retains
 * live ADD/ADC flags, byte register merges, exact read order and BSWAP/DWORD
 * grouped stores. These private cores are reached through the public adapters;
 * their formal declarations and old unused locals preserve C2 symbol context.
 * See windows_renderer_span_native_matching.md. No instruction data or padding.
 */
/* @original Gfx_SetTriangleSpanCore (IGN_WIN.EXE @ 0x00467F1C, unknown original source)
 * @fidelity EXACT
 */
__declspec(naked)
void Gfx_SetTriangleSpanCore(unsigned int gradient_v, unsigned int gradient_u,
        unsigned int texture_word, unsigned int lookup_word)
{
    unsigned int negative_v;
    unsigned int negative_u;
    unsigned int rotated_u;
    __asm {
        mov g_triangleSpanLookupWord, edx
        neg eax
        neg ebx
        shr eax, 8
        mov g_triangleSpanTextureWord, ecx
        ror ebx, 16
        mov byte ptr g_triangleSpanByteStepStorage, bl
        mov bx, ax
        mov g_triangleSpanPackedStep, ebx
        ret
    }
}

/* @original Gfx_SetTriangleSpanState (IGN_WIN.EXE @ 0x0045C990, unknown original source)
 * @fidelity EXACT
 */
void Gfx_SetTriangleSpanState(unsigned int gradient_v, unsigned int gradient_u,
        unsigned int texture_word, unsigned int lookup_word)
{
    __asm {
        mov eax, gradient_v
        mov ebx, gradient_u
        mov ecx, texture_word
        mov edx, lookup_word
        call Gfx_SetTriangleSpanCore
    }
}

/* @original Gfx_DrawTriangleSpanCore (IGN_WIN.EXE @ 0x00467F42, unknown original source)
 * @fidelity EXACT
 */
__declspec(naked)
void Gfx_DrawTriangleSpanCore(unsigned char *destination, int count,
        unsigned int packed_uv, unsigned int integer_u,
        const GfxTriangleSpanEdgeRecord *left)
{
    unsigned int texture;
    unsigned int lookup;
    unsigned int byte_step;
    unsigned int packed_step;
    unsigned int remaining;
    unsigned int previous_uv;
    unsigned int carry;
    unsigned int address;
    unsigned char source_byte;
    unsigned char destination_byte;
    unsigned char result;
    __asm {
        push ebp
        mov ebp, ebx
        mov ebx, g_triangleSpanTextureWord
        mov bl, byte ptr [eax + 4]
        mov bh, byte ptr [eax]
        mov dh, byte ptr [ebx]
        mov byte ptr g_triangleSpanLeftSampleStorage, dh
        mov bx, bp
        mov dl, byte ptr g_triangleSpanByteStepStorage
        mov ebp, g_triangleSpanPackedStep
        mov eax, g_triangleSpanLookupWord
        dec esi
        js short span_lookup_left
span_lookup_pixel:
        add ecx, ebp
        mov bh, ch
        adc bl, dl
        mov al, byte ptr [edi + esi]
        mov ah, byte ptr [ebx]
        mov dh, byte ptr [eax]
        mov byte ptr [edi + esi], dh
        dec esi
        jns short span_lookup_pixel
span_lookup_left:
        cmp esi, -1
        js short span_lookup_done
        mov ah, byte ptr g_triangleSpanLeftSampleStorage
        mov al, byte ptr [edi + esi]
        mov dh, byte ptr [eax]
        mov byte ptr [edi + esi], dh
span_lookup_done:
        pop ebp
        ret
    }
}

/* @original Gfx_DrawTriangleSpan (IGN_WIN.EXE @ 0x0045C9B0, unknown original source)
 * @fidelity EXACT
 */
void Gfx_DrawTriangleSpan(unsigned char *destination, int count,
        unsigned int packed_uv, unsigned int integer_u,
        const GfxTriangleSpanEdgeRecord *left)
{
    __asm {
        mov edi, destination
        mov esi, count
        mov ecx, packed_uv
        mov ebx, integer_u
        mov eax, left
        call Gfx_DrawTriangleSpanCore
    }
}

/* @original Gfx_DrawClippedTriangleSpanCore (IGN_WIN.EXE @ 0x00467F97, unknown original source)
 * @fidelity EXACT
 */
__declspec(naked)
void Gfx_DrawClippedTriangleSpanCore(unsigned char *destination, int count,
        unsigned int packed_uv, unsigned int integer_u)
{
    unsigned int texture;
    unsigned int lookup;
    unsigned int byte_step;
    unsigned int packed_step;
    unsigned int remaining;
    unsigned int previous_uv;
    unsigned int carry;
    unsigned int address;
    unsigned char source_byte;
    unsigned char destination_byte;
    unsigned char result;
    __asm {
        push ebp
        mov ebp, ebx
        mov ebx, g_triangleSpanTextureWord
        mov bx, bp
        mov dl, byte ptr g_triangleSpanByteStepStorage
        mov ebp, g_triangleSpanPackedStep
        mov eax, g_triangleSpanLookupWord
        dec esi
        js short span_clipped_done
span_clipped_pixel:
        add ecx, ebp
        mov bh, ch
        adc bl, dl
        mov ah, byte ptr [ebx]
        mov al, byte ptr [edi + esi]
        mov dh, byte ptr [eax]
        mov byte ptr [edi + esi], dh
        dec esi
        jns short span_clipped_pixel
span_clipped_done:
        pop ebp
        ret
    }
}

/* @original Gfx_DrawClippedTriangleSpan (IGN_WIN.EXE @ 0x0045C9D0, unknown original source)
 * @fidelity EXACT
 */
void Gfx_DrawClippedTriangleSpan(unsigned char *destination, int count,
        unsigned int packed_uv, unsigned int integer_u)
{
    __asm {
        mov edi, destination
        mov esi, count
        mov ecx, packed_uv
        mov ebx, integer_u
        call Gfx_DrawClippedTriangleSpanCore
    }
}

#pragma code_seg(".raster")
/* @original Gfx_EmitRawTriangleEdgeRecords (IGN_WIN.EXE @ 0x0064F1E0, unknown original source)
 * @fidelity EXACT
 * Assembly exception: original EAX/ESI/EDX/EBX/ECX inputs and live output
 * registers/DEC flags are the native interface. Native edge builders supply
 * these registers directly. See windows_renderer_emitter_native_matching.md.
 */
__declspec(naked)
void Gfx_EmitRawTriangleEdgeRecords(GfxTriangleEdgeEmission *emission)
{
    unsigned int texture_v;
    unsigned int texture_u;
    unsigned int x;
    unsigned int count;
    unsigned int previous_low_count;
    unsigned int x_step;
    volatile GfxTriangleSpanEdgeRecord *output;
    __asm {
edge_emit_raw:
        mov ebp, esi
        sar ebp, 16
        mov dword ptr [ebx + 4], ebp
        add esi, g_triangleEdgeSteps.texture_u_step
        mov ebp, eax
        sar ebp, 16
        mov dword ptr [ebx], ebp
        add eax, g_triangleEdgeSteps.texture_v_step
        mov edi, edx
        sar edi, 16
        mov ebp, g_triangleEdgeSteps.x_step
        mov dword ptr [ebx + 8], edi
        add edx, ebp
        add ebx, 12
        dec cx
        jg short edge_emit_raw
        ret
    }
}

/* @original Gfx_EmitCorrectedTriangleEdgeRecords (IGN_WIN.EXE @ 0x0064F220, unknown original source)
 * @fidelity EXACT
 * Assembly exception: original EAX/ESI/EDX/EBX/ECX inputs and live output
 * registers/DEC flags are the native interface. Native edge builders supply
 * these registers directly. See windows_renderer_emitter_native_matching.md.
 */
__declspec(naked)
void Gfx_EmitCorrectedTriangleEdgeRecords(GfxTriangleEdgeEmission *emission)
{
    unsigned int texture_v;
    unsigned int texture_u;
    unsigned int x;
    unsigned int count;
    unsigned int previous_count;
    unsigned int bucket;
    unsigned int corrected;
    unsigned int x_step;
    volatile GfxTriangleSpanEdgeRecord *output;
    __asm {
edge_emit_corrected:
        mov edi, edx
        shr edi, 11
        and edi, 28
        mov ebp, dword ptr [g_triangleEdgeUCorrections + edi]
        add ebp, esi
        sar ebp, 8
        mov dword ptr [ebx + 4], ebp
        add esi, g_triangleEdgeSteps.texture_u_step
        mov ebp, dword ptr [g_triangleEdgeVCorrections + edi]
        add ebp, eax
        sar ebp, 8
        mov dword ptr [ebx], ebp
        add eax, g_triangleEdgeSteps.texture_v_step
        mov edi, edx
        sar edi, 16
        mov ebp, g_triangleEdgeSteps.x_step
        mov dword ptr [ebx + 8], edi
        add edx, ebp
        add ebx, 12
        dec ecx
        jg short edge_emit_corrected
        ret
    }
}
#pragma code_seg()

/* @original Gfx_ComputeTriangleEdgeSlope (IGN_WIN.EXE @ 0x0045D7A0, unknown original source)
 * @fidelity EXACT
 */
/* Assembly exception: pinned C2 reverses the first CMP despite equivalent C
 * predicates. Preserve the complete symbolic native schedule and real IDIV.
 * Retain the existing C local declarations for C2's complete-unit symbol context;
 * neither allocates storage in this naked body. See
 * windows_renderer_slope_native_matching.md for the C/assembly trials.
 */
__declspec(naked)
int Gfx_ComputeTriangleEdgeSlope(int x0, int y0, int x1, int y1)
{
    unsigned int numerator_word;
    unsigned int denominator_word;
    __asm {
        mov edx, [esp + 16]
        push esi
        mov esi, [esp + 12]
        cmp edx, esi
        jne slope_divide
        mov ecx, [esp + 16]
        mov eax, 80010000h
        cmp ecx, [esp + 8]
        jl slope_done
        pop esi
        mov eax, 7fff0000h
        ret
    slope_divide:
        mov eax, [esp + 8]
        sub esi, edx
        sub eax, [esp + 16]
        shl eax, 8
        cdq
        idiv esi
    slope_done:
        pop esi
        ret
    }
}

#pragma code_seg(".raster")
/* @original Gfx_ClampTriangleEdgeRightEndpoint (IGN_WIN.EXE @ 0x0064F489, unknown original source)
 * @fidelity EXACT
 * Assembly exception: original register ABI, DIV/IMUL flags and partial-fault
 * schedule. Formal C arguments are address-only. See
 * windows_renderer_clipped_native_matching.md.
 */
__declspec(naked)
void Gfx_ClampTriangleEdgeRightEndpoint(volatile GfxTriangleEdgePacket *edge)
{
    volatile int endpoint_x;
    volatile int clip_right;
    unsigned int distance;
    unsigned int gradient_word;
    unsigned int correction;
    unsigned int endpoint_texture;
    __asm {
        mov eax, dword ptr [esi + 8]
        cmp g_triangleViewportState.clip_right_fixed, eax
        jge short edge_clamp_done
        mov ecx, dword ptr [esi + 8]
        sub ecx, g_triangleViewportState.clip_right_fixed
        mov eax, ecx
        imul g_triangleTextureGradients.texture_u
        mov ax, dx
        ror eax, 16
        sub dword ptr [esi + 24], eax
        mov eax, ecx
        imul g_triangleTextureGradients.texture_v
        mov ax, dx
        ror eax, 16
        sub dword ptr [esi + 28], eax
        mov eax, g_triangleViewportState.clip_right_fixed
        mov dword ptr [esi + 8], eax
edge_clamp_done:
        ret
    }
}


/* @original Gfx_InitializeTriangleEdgeSteps (IGN_WIN.EXE @ 0x0064F4D0, unknown original source)
 * @fidelity EXACT
 * Assembly exception: original register inputs, live outputs and IDIV/fault
 * state; formal C parameters are address-only. Native callers supply ESI
 * directly. See windows_renderer_edge_native_matching.md.
 */
__declspec(naked)
void Gfx_InitializeTriangleEdgeSteps(const volatile GfxTriangleEdgePacket *edge)
{
    volatile unsigned int denominator;
    volatile unsigned int delta;
    unsigned int magnitude;
    unsigned int numerator_high;
    unsigned int numerator_low;
    unsigned int quotient;
    unsigned int fraction;
    volatile unsigned int coordinate;
    unsigned int step;
    unsigned int adjustment;
    __asm {
        mov ecx, dword ptr [esi + 12]
        sub ecx, dword ptr [esi + 4]
        cmp ecx, 64
        ja short edge_steps_divide
        mov eax, dword ptr [esi + 8]
        sub eax, dword ptr [esi]
        cmp eax, 0
        jg short edge_steps_abs_ready
        neg eax
edge_steps_abs_ready:
        cmp eax, 65536
        ja short edge_steps_small_height
        mov ecx, 65
        jmp short edge_steps_divide
edge_steps_small_height:
        cmp ecx, 3
        ja short edge_steps_divide
        mov ecx, 3
edge_steps_divide:
        mov eax, dword ptr [esi + 28]
        sub eax, dword ptr [esi + 20]
        mov edx, eax
        sar edx, 31
        shl eax, 16
        idiv ecx
        mov g_triangleEdgeSteps.texture_v_step, eax
        mov eax, dword ptr [esi + 24]
        sub eax, dword ptr [esi + 16]
        mov edx, eax
        sar edx, 31
        shl eax, 16
        idiv ecx
        mov g_triangleEdgeSteps.texture_u_step, eax
        mov eax, dword ptr [esi + 8]
        sub eax, dword ptr [esi]
        mov edx, eax
        sar edx, 16
        shl eax, 16
        idiv ecx
        mov g_triangleEdgeSteps.x_step, eax
        mov eax, dword ptr [esi + 4]
        and eax, 255
        mov edx, 256
        sub edx, eax
        mov ecx, dword ptr [esi + 16]
        shl ecx, 8
        mov eax, edx
        imul eax, g_triangleEdgeSteps.texture_u_step
        sar eax, 8
        add eax, ecx
        mov g_triangleEdgeSteps.initial_texture_u, eax
        mov ecx, dword ptr [esi + 20]
        shl ecx, 8
        mov eax, edx
        imul eax, g_triangleEdgeSteps.texture_v_step
        sar eax, 8
        add eax, ecx
        mov g_triangleEdgeSteps.initial_texture_v, eax
        mov ecx, dword ptr [esi]
        shl ecx, 8
        mov eax, g_triangleEdgeSteps.x_step
        sar eax, 8
        imul edx, eax
        add edx, ecx
        mov g_triangleEdgeSteps.initial_x, edx
        ret
    }
}

/* @original Gfx_ClipAndSplitTriangleEdge (IGN_WIN.EXE @ 0x0064F270, unknown original source)
 * @fidelity EXACT
 * Assembly exception: original register ABI, DIV/IMUL flags and partial-fault
 * schedule. Formal C arguments are address-only. See
 * windows_renderer_clipped_native_matching.md.
 */
__declspec(naked)
void Gfx_ClipAndSplitTriangleEdge(volatile GfxTriangleEdgePacket *edge)
{
    volatile int coordinate;
    volatile int bound;
    volatile unsigned int denominator;
    volatile unsigned int distance;
    unsigned int ratio;
    unsigned int correction;
    unsigned int gradient_word;
    volatile unsigned int old_texture;
    __asm {
        mov eax, dword ptr [esi + 4]
        cmp g_triangleViewportState.clip_top_fixed, eax
        jle short edge_split_top_done
        mov ecx, dword ptr [esi + 12]
        sub ecx, eax
        mov edx, g_triangleViewportState.clip_top_fixed
        sub edx, eax
        xor eax, eax
        div ecx
        shr eax, 1
        mov ecx, eax
        mov eax, dword ptr [esi + 28]
        sub eax, dword ptr [esi + 20]
        shl eax, 1
        imul ecx
        add dword ptr [esi + 20], edx
        mov eax, dword ptr [esi + 24]
        sub eax, dword ptr [esi + 16]
        shl eax, 1
        imul ecx
        add dword ptr [esi + 16], edx
        mov eax, dword ptr [esi + 8]
        sub eax, dword ptr [esi]
        shl eax, 1
        imul ecx
        add dword ptr [esi], edx
        mov edx, g_triangleViewportState.clip_top_fixed
        mov dword ptr [esi + 4], edx
edge_split_top_done:
        mov edx, dword ptr [esi + 12]
        cmp g_triangleViewportState.clip_bottom_fixed, edx
        jge short edge_split_bottom_done
        mov ecx, edx
        sub ecx, dword ptr [esi + 4]
        sub edx, g_triangleViewportState.clip_bottom_fixed
        xor eax, eax
        div ecx
        shr eax, 1
        mov ecx, eax
        mov eax, dword ptr [esi + 28]
        sub eax, dword ptr [esi + 20]
        shl eax, 1
        imul ecx
        sub dword ptr [esi + 28], edx
        mov eax, dword ptr [esi + 24]
        sub eax, dword ptr [esi + 16]
        shl eax, 1
        imul ecx
        sub dword ptr [esi + 24], edx
        mov eax, dword ptr [esi + 8]
        sub eax, dword ptr [esi]
        shl eax, 1
        imul ecx
        sub dword ptr [esi + 8], edx
        mov edx, g_triangleViewportState.clip_bottom_fixed
        mov dword ptr [esi + 12], edx
edge_split_bottom_done:
        mov g_triangleEdgeSplit.active, 0
        mov edx, dword ptr [esi]
        cmp g_triangleViewportState.clip_right_fixed, edx
        jge edge_split_recheck
        mov edx, dword ptr [esi + 8]
        cmp g_triangleViewportState.clip_right_fixed, edx
        jg short edge_split_outside_inside
        mov ecx, dword ptr [esi + 8]
        sub ecx, g_triangleViewportState.clip_right_fixed
        mov eax, ecx
        imul g_triangleTextureGradients.texture_u
        mov ax, dx
        ror eax, 16
        sub dword ptr [esi + 24], eax
        mov eax, ecx
        imul g_triangleTextureGradients.texture_v
        mov ax, dx
        ror eax, 16
        sub dword ptr [esi + 28], eax
        mov eax, g_triangleViewportState.clip_right_fixed
        mov dword ptr [esi + 8], eax
        jmp short edge_split_clamp_start
edge_split_outside_inside:
        mov g_triangleEdgeSplit.active, 1
        mov eax, dword ptr [esi + 8]
        mov g_triangleEdgeSplit.saved_x1, eax
        mov eax, dword ptr [esi + 12]
        mov g_triangleEdgeSplit.saved_y1, eax
        mov eax, dword ptr [esi + 24]
        mov g_triangleEdgeSplit.saved_texture_u1, eax
        mov eax, dword ptr [esi + 28]
        mov g_triangleEdgeSplit.saved_texture_v1, eax
        mov ecx, dword ptr [esi]
        mov edx, g_triangleViewportState.clip_right_fixed
        mov eax, dword ptr [esi + 8]
        sub ecx, eax
        sub edx, eax
        xor eax, eax
        div ecx
        shr eax, 1
        mov ecx, eax
        mov eax, dword ptr [esi + 24]
        sub eax, dword ptr [esi + 16]
        shl eax, 1
        imul ecx
        sub dword ptr [esi + 24], edx
        mov eax, dword ptr [esi + 28]
        sub eax, dword ptr [esi + 20]
        shl eax, 1
        imul ecx
        sub dword ptr [esi + 28], edx
        mov eax, dword ptr [esi + 12]
        sub eax, dword ptr [esi + 4]
        shl eax, 1
        imul ecx
        sub dword ptr [esi + 12], edx
        mov eax, g_triangleViewportState.clip_right_fixed
        mov dword ptr [esi + 8], eax
edge_split_clamp_start:
        mov ecx, dword ptr [esi]
        sub ecx, g_triangleViewportState.clip_right_fixed
        mov eax, ecx
        imul g_triangleTextureGradients.texture_u
        mov ax, dx
        ror eax, 16
        sub dword ptr [esi + 16], eax
        mov eax, ecx
        imul g_triangleTextureGradients.texture_v
        mov ax, dx
        ror eax, 16
        sub dword ptr [esi + 20], eax
        mov eax, g_triangleViewportState.clip_right_fixed
        mov dword ptr [esi], eax
edge_split_recheck:
        mov edx, dword ptr [esi + 8]
        cmp g_triangleViewportState.clip_right_fixed, edx
        jge short edge_split_done
        mov g_triangleEdgeSplit.active, 1
        mov eax, dword ptr [esi + 8]
        mov g_triangleEdgeSplit.saved_x1, eax
        mov eax, dword ptr [esi + 12]
        mov g_triangleEdgeSplit.saved_y1, eax
        mov eax, dword ptr [esi + 24]
        mov g_triangleEdgeSplit.saved_texture_u1, eax
        mov eax, dword ptr [esi + 28]
        mov g_triangleEdgeSplit.saved_texture_v1, eax
        mov edx, dword ptr [esi + 8]
        mov ecx, edx
        sub edx, g_triangleViewportState.clip_right_fixed
        sub ecx, dword ptr [esi]
        xor eax, eax
        cmp edx, ecx
        jne short edge_split_divide_last
        mov eax, -1
        jmp short edge_split_ratio_last
edge_split_divide_last:
        div ecx
edge_split_ratio_last:
        shr eax, 1
        mov ecx, eax
        mov eax, dword ptr [esi + 24]
        sub eax, dword ptr [esi + 16]
        shl eax, 1
        imul ecx
        sub dword ptr [esi + 24], edx
        mov eax, dword ptr [esi + 28]
        sub eax, dword ptr [esi + 20]
        shl eax, 1
        imul ecx
        sub dword ptr [esi + 28], edx
        mov eax, dword ptr [esi + 12]
        sub eax, dword ptr [esi + 4]
        shl eax, 1
        imul ecx
        sub dword ptr [esi + 12], edx
        mov eax, g_triangleViewportState.clip_right_fixed
        mov dword ptr [esi + 8], eax
edge_split_done:
        ret
    }
}


/* @original Gfx_BuildClippedCorrectedTriangleEdge (IGN_WIN.EXE @ 0x0064EFA0, unknown original source)
 * @fidelity EXACT
 * Assembly exception: original register ABI, DIV/IMUL flags and partial-fault
 * schedule. Formal C arguments are address-only. See
 * windows_renderer_clipped_native_matching.md.
 */
__declspec(naked)
void Gfx_BuildClippedCorrectedTriangleEdge(volatile GfxTriangleEdgePacket *edge,
        volatile GfxTriangleEdgeBufferHeader *output)
{
    volatile int endpoint_y;
    volatile int bound;
    unsigned int start_y;
    unsigned int end_y;
    volatile unsigned int count;
    volatile unsigned int texture;
    volatile int coordinate;
    GfxTriangleEdgeEmission emission;
    __asm {
        push ebp
        mov eax, dword ptr [esi + 12]
        cmp g_triangleViewportState.clip_top_fixed, eax
        jl short edge_clipped_corrected_check_bottom
        mov dword ptr [ebx + 4], 0
        mov eax, g_triangleViewportState.clip_top_integer
        mov dword ptr [ebx], eax
        jmp edge_clipped_corrected_done
edge_clipped_corrected_check_bottom:
        mov eax, dword ptr [esi + 4]
        cmp g_triangleViewportState.clip_bottom_fixed, eax
        jg short edge_clipped_corrected_accepted
        mov dword ptr [ebx + 4], 0
        mov eax, g_triangleViewportState.clip_bottom_integer
        mov dword ptr [ebx], eax
        jmp edge_clipped_corrected_done
edge_clipped_corrected_accepted:
        call Gfx_ClipAndSplitTriangleEdge
        mov eax, ebx
        add eax, 8
        mov g_triangleEdgeSteps.advanced_corrected_output, eax
        push ebx
        mov edx, dword ptr [esi + 4]
        sar edx, 8
        mov dword ptr [ebx], edx
        mov eax, dword ptr [esi + 12]
        sar eax, 8
        sub eax, edx
        mov dword ptr [ebx + 4], eax
        test eax, eax
        jz short edge_clipped_corrected_first_done
        push esi
        call Gfx_InitializeTriangleEdgeSteps
        mov ecx, dword ptr [ebx + 4]
        mov eax, g_triangleEdgeSteps.initial_texture_v
        mov edx, g_triangleEdgeSteps.initial_x
        mov esi, g_triangleEdgeSteps.initial_texture_u
        add ebx, 8
        call Gfx_EmitCorrectedTriangleEdgeRecords
        pop esi
        mov g_triangleEdgeSteps.advanced_corrected_output, ebx
edge_clipped_corrected_first_done:
        pop ebx
        cmp g_triangleEdgeSplit.active, 1
        /* Original split-flag JNE:131 bytes from start to POP EBP.
         * Keep the near instruction; full-kernel matching guards this layout. */
edge_clipped_corrected_dispatch:
        jne $+131
        mov eax, dword ptr [esi + 8]
        mov dword ptr [esi], eax
        mov eax, dword ptr [esi + 12]
        mov dword ptr [esi + 4], eax
        mov eax, dword ptr [esi + 24]
        mov dword ptr [esi + 16], eax
        mov eax, dword ptr [esi + 28]
        mov dword ptr [esi + 20], eax
        mov eax, g_triangleEdgeSplit.saved_x1
        mov dword ptr [esi + 8], eax
        mov eax, g_triangleEdgeSplit.saved_y1
        mov dword ptr [esi + 12], eax
        mov eax, g_triangleEdgeSplit.saved_texture_u1
        mov dword ptr [esi + 24], eax
        mov eax, g_triangleEdgeSplit.saved_texture_v1
        mov dword ptr [esi + 28], eax
        call Gfx_ClampTriangleEdgeRightEndpoint
        mov eax, dword ptr [esi + 12]
        mov edx, dword ptr [esi + 4]
        sar eax, 8
        sar edx, 8
        sub eax, edx
        mov g_triangleEdgeContinuation.corrected_count, eax
        test eax, eax
        jz short edge_clipped_corrected_done
        add dword ptr [ebx + 4], eax
        call Gfx_InitializeTriangleEdgeSteps
        mov ecx, g_triangleEdgeContinuation.corrected_count
        mov eax, g_triangleEdgeSteps.initial_texture_v
        mov edx, g_triangleEdgeSteps.initial_x
        mov esi, g_triangleEdgeSteps.initial_texture_u
        mov ebx, g_triangleEdgeSteps.advanced_corrected_output
        call Gfx_EmitCorrectedTriangleEdgeRecords
edge_clipped_corrected_done:
        pop ebp
        ret
    }
}


/* @original Gfx_BuildClippedRawTriangleEdge (IGN_WIN.EXE @ 0x0064F0C0, unknown original source)
 * @fidelity EXACT
 * Assembly exception: original register ABI, DIV/IMUL flags and partial-fault
 * schedule. Formal C arguments are address-only. See
 * windows_renderer_clipped_native_matching.md.
 */
__declspec(naked)
void Gfx_BuildClippedRawTriangleEdge(volatile GfxTriangleEdgePacket *edge,
        volatile GfxTriangleEdgeBufferHeader *output)
{
    volatile int endpoint_y;
    volatile int bound;
    unsigned int start_y;
    unsigned int end_y;
    volatile unsigned int count;
    volatile unsigned int texture;
    volatile int coordinate;
    GfxTriangleEdgeEmission emission;
    __asm {
        push ebp
        mov eax, dword ptr [esi + 12]
        cmp g_triangleViewportState.clip_top_fixed, eax
        jl short edge_clipped_raw_check_bottom
        mov dword ptr [ebx + 4], 0
        mov eax, g_triangleViewportState.clip_top_integer
        mov dword ptr [ebx], eax
        jmp edge_clipped_raw_done
edge_clipped_raw_check_bottom:
        mov eax, dword ptr [esi + 4]
        cmp g_triangleViewportState.clip_bottom_fixed, eax
        jg short edge_clipped_raw_accepted
        mov dword ptr [ebx + 4], 0
        mov eax, g_triangleViewportState.clip_bottom_integer
        mov dword ptr [ebx], eax
        jmp edge_clipped_raw_done
edge_clipped_raw_accepted:
        call Gfx_ClipAndSplitTriangleEdge
        mov eax, ebx
        add eax, 8
        mov g_triangleEdgeContinuation.raw_advanced_output, eax
        push ebx
        mov edx, dword ptr [esi + 4]
        sar edx, 8
        mov dword ptr [ebx], edx
        mov eax, dword ptr [esi + 12]
        sar eax, 8
        sub eax, edx
        mov dword ptr [ebx + 4], eax
        test eax, eax
        jz short edge_clipped_raw_first_done
        push esi
        call Gfx_InitializeTriangleEdgeSteps
        mov ecx, dword ptr [ebx + 4]
        mov eax, g_triangleEdgeSteps.initial_texture_v
        mov edx, g_triangleEdgeSteps.initial_x
        mov esi, g_triangleEdgeSteps.initial_texture_u
        add ebx, 8
        call Gfx_EmitRawTriangleEdgeRecords
        pop esi
        mov g_triangleEdgeContinuation.raw_advanced_output, ebx
edge_clipped_raw_first_done:
        pop ebx
        cmp g_triangleEdgeSplit.active, 1
        /* Original split-flag JNE:131 bytes from start to POP EBP.
         * Keep the near instruction; full-kernel matching guards this layout. */
edge_clipped_raw_dispatch:
        jne $+131
        mov eax, dword ptr [esi + 8]
        mov dword ptr [esi], eax
        mov eax, dword ptr [esi + 12]
        mov dword ptr [esi + 4], eax
        mov eax, dword ptr [esi + 24]
        mov dword ptr [esi + 16], eax
        mov eax, dword ptr [esi + 28]
        mov dword ptr [esi + 20], eax
        mov eax, g_triangleEdgeSplit.saved_x1
        mov dword ptr [esi + 8], eax
        mov eax, g_triangleEdgeSplit.saved_y1
        mov dword ptr [esi + 12], eax
        mov eax, g_triangleEdgeSplit.saved_texture_u1
        mov dword ptr [esi + 24], eax
        mov eax, g_triangleEdgeSplit.saved_texture_v1
        mov dword ptr [esi + 28], eax
        call Gfx_ClampTriangleEdgeRightEndpoint
        mov eax, dword ptr [esi + 12]
        mov edx, dword ptr [esi + 4]
        sar eax, 8
        sar edx, 8
        sub eax, edx
        mov g_triangleEdgeContinuation.raw_count, eax
        test eax, eax
        jz short edge_clipped_raw_done
        add dword ptr [ebx + 4], eax
        call Gfx_InitializeTriangleEdgeSteps
        mov ecx, g_triangleEdgeContinuation.raw_count
        mov eax, g_triangleEdgeSteps.initial_texture_v
        mov edx, g_triangleEdgeSteps.initial_x
        mov esi, g_triangleEdgeSteps.initial_texture_u
        mov ebx, g_triangleEdgeContinuation.raw_advanced_output
        call Gfx_EmitRawTriangleEdgeRecords
edge_clipped_raw_done:
        pop ebp
        ret
    }
}


/* @original Gfx_BuildCorrectedTriangleEdge (IGN_WIN.EXE @ 0x0064EC00, unknown original source)
 * @fidelity EXACT
 * Assembly exception: original register inputs, live outputs and IDIV/fault
 * state; formal C parameters are address-only. Native callers supply ESI/EBX
 * directly. See windows_renderer_edge_native_matching.md.
 */
__declspec(naked)
void Gfx_BuildCorrectedTriangleEdge(volatile GfxTriangleEdgePacket *edge,
        volatile GfxTriangleEdgeBufferHeader *output)
{
    unsigned int start_y;
    unsigned int end_y;
    unsigned int count;
    GfxTriangleEdgeEmission emission;
    __asm {
        push ebp
        mov edx, dword ptr [esi + 4]
        sar edx, 8
        mov dword ptr [ebx], edx
        mov eax, dword ptr [esi + 12]
        sar eax, 8
        sub eax, edx
        mov dword ptr [ebx + 4], eax
        test eax, eax
        jz short edge_build_corrected_done
        call Gfx_InitializeTriangleEdgeSteps
        mov ecx, dword ptr [ebx + 4]
        mov eax, g_triangleEdgeSteps.initial_texture_v
        mov edx, g_triangleEdgeSteps.initial_x
        mov esi, g_triangleEdgeSteps.initial_texture_u
        add ebx, 8
        call Gfx_EmitCorrectedTriangleEdgeRecords
edge_build_corrected_done:
        pop ebp
        ret
    }
}


/* @original Gfx_BuildRawTriangleEdge (IGN_WIN.EXE @ 0x0064EC40, unknown original source)
 * @fidelity EXACT
 * Assembly exception: original register inputs, live outputs and IDIV/fault
 * state; formal C parameters are address-only. Native callers supply ESI/EBX
 * directly. See windows_renderer_edge_native_matching.md.
 */
__declspec(naked)
void Gfx_BuildRawTriangleEdge(volatile GfxTriangleEdgePacket *edge,
        volatile GfxTriangleEdgeBufferHeader *output)
{
    unsigned int start_y;
    unsigned int end_y;
    unsigned int count;
    GfxTriangleEdgeEmission emission;
    __asm {
        push ebp
        mov edx, dword ptr [esi + 4]
        sar edx, 8
        mov dword ptr [ebx], edx
        mov eax, dword ptr [esi + 12]
        sar eax, 8
        sub eax, edx
        mov dword ptr [ebx + 4], eax
        test eax, eax
        jz short edge_build_raw_done
        call Gfx_InitializeTriangleEdgeSteps
        mov ecx, dword ptr [ebx + 4]
        mov eax, g_triangleEdgeSteps.initial_texture_v
        mov edx, g_triangleEdgeSteps.initial_x
        mov esi, g_triangleEdgeSteps.initial_texture_u
        add ebx, 8
        call Gfx_EmitRawTriangleEdgeRecords
edge_build_raw_done:
        pop ebp
        ret
    }
}


/* @original Gfx_ComputeTriangleGradients (IGN_WIN.EXE @ 0x0064EA80, unknown original source)
 * @fidelity EXACT
 * Assembly exception: original EBX clobber, live scratch/DIV/IDIV flags and
 * partial-fault stores. Native parents retain the original EBX result. See
 * windows_renderer_gradients_native_matching.md.
 */
__declspec(naked)
void Gfx_ComputeTriangleGradients(void)
{
    unsigned int value;
    unsigned int height;
    unsigned int original_height;
    unsigned int denominator;
    unsigned int ratio;
    unsigned int high;
    unsigned int step;
    unsigned int table_word;
    unsigned int i;
    __asm {
        mov ebx, offset g_triangleVertices
        mov eax, dword ptr [ebx + 12]
        sub eax, dword ptr [ebx + 4]
        mov g_triangleGradientScratch.height01, eax
        mov eax, dword ptr [ebx + 20]
        sub eax, dword ptr [ebx + 4]
        mov g_triangleGradientScratch.height02, eax
        test eax, eax
        jnz short gradient_height_ready
        mov g_triangleGradientScratch.height02, 1
gradient_height_ready:
        mov edx, g_triangleGradientScratch.height01
        cmp eax, edx
        jne short gradient_ratio_divide
        mov eax, 7fffffffh
        jmp short gradient_ratio_ready
gradient_ratio_divide:
        xor eax, eax
        div g_triangleGradientScratch.height02
        shr eax, 1
gradient_ratio_ready:
        mov g_triangleGradientScratch.ratio, eax
        mov eax, dword ptr [ebx + 8]
        sub eax, dword ptr [ebx]
        mov g_triangleGradientScratch.delta_x01, eax
        mov eax, dword ptr [ebx + 16]
        sub eax, dword ptr [ebx]
        add eax, eax
        imul g_triangleGradientScratch.ratio
        mov g_triangleGradientScratch.interpolated_x, edx
        mov eax, dword ptr [ebx + 40]
        sub eax, dword ptr [ebx + 24]
        add eax, eax
        imul g_triangleGradientScratch.ratio
        mov g_triangleGradientScratch.interpolated_u, edx
        mov eax, dword ptr [ebx + 44]
        sub eax, dword ptr [ebx + 28]
        add eax, eax
        imul g_triangleGradientScratch.ratio
        mov g_triangleGradientScratch.interpolated_v, edx
        mov eax, g_triangleGradientScratch.interpolated_x
        sub eax, g_triangleGradientScratch.delta_x01
        cmp eax, -2
        jl short gradient_denominator_ready
        cmp eax, 2
        jg short gradient_denominator_ready
        sar eax, 2
        or eax, 1
        shl eax, 2
gradient_denominator_ready:
        mov g_triangleGradientScratch.denominator, eax
        mov eax, g_triangleGradientScratch.interpolated_u
        sub eax, dword ptr [ebx + 32]
        add eax, dword ptr [ebx + 24]
        mov edx, eax
        sar edx, 16
        shl eax, 16
        idiv g_triangleGradientScratch.denominator
        mov g_triangleTextureGradients.texture_u, eax
        neg eax
        sar eax, 3
        mov edx, eax
        mov dword ptr [g_triangleEdgeUCorrections], 0
        mov dword ptr [g_triangleEdgeUCorrections + 4], edx
        add edx, eax
        mov dword ptr [g_triangleEdgeUCorrections + 8], edx
        add edx, eax
        mov dword ptr [g_triangleEdgeUCorrections + 12], edx
        add edx, eax
        mov dword ptr [g_triangleEdgeUCorrections + 16], edx
        add edx, eax
        mov dword ptr [g_triangleEdgeUCorrections + 20], edx
        add edx, eax
        mov dword ptr [g_triangleEdgeUCorrections + 24], edx
        add edx, eax
        mov dword ptr [g_triangleEdgeUCorrections + 28], edx
        mov eax, g_triangleGradientScratch.interpolated_v
        sub eax, dword ptr [ebx + 36]
        add eax, dword ptr [ebx + 28]
        mov edx, eax
        sar edx, 16
        shl eax, 16
        idiv g_triangleGradientScratch.denominator
        mov g_triangleTextureGradients.texture_v, eax
        neg eax
        sar eax, 3
        mov edx, eax
        mov dword ptr [g_triangleEdgeVCorrections], 0
        mov dword ptr [g_triangleEdgeVCorrections + 4], edx
        add edx, eax
        mov dword ptr [g_triangleEdgeVCorrections + 8], edx
        add edx, eax
        mov dword ptr [g_triangleEdgeVCorrections + 12], edx
        add edx, eax
        mov dword ptr [g_triangleEdgeVCorrections + 16], edx
        add edx, eax
        mov dword ptr [g_triangleEdgeVCorrections + 20], edx
        add edx, eax
        mov dword ptr [g_triangleEdgeVCorrections + 24], edx
        add edx, eax
        mov dword ptr [g_triangleEdgeVCorrections + 28], edx
        ret
    }
}
#pragma code_seg()

/*
 * @original Gfx_SpriteCloseNative (IGN_WIN.EXE @ 0x00456F40, unknown original source)
 * @fidelity EXACT
 */
int Gfx_SpriteCloseNative(void) {
    return 1;
}

/*
 * @original Gfx_SpriteOptionNative (IGN_WIN.EXE @ 0x00456F50, unknown original source)
 * @fidelity EXACT
 */
int Gfx_SpriteOptionNative(unsigned int option) {
    (void)option;
    return 0;
}

/* Compile-time views of the two native cdecl entries, including return slots. */
typedef struct GfxSpriteConfigureEntry {
    void *return_address;
    unsigned char *pixels;
    int stride, width, height;
    unsigned int option;
} GfxSpriteConfigureEntry;
typedef struct GfxSpriteClipEntry {
    void *return_address;
    int left, top, right, bottom;
} GfxSpriteClipEntry;
enum {
    SpriteConfigurePixels = offsetof(GfxSpriteConfigureEntry, pixels),
    SpriteConfigureStrideAfterTwoSaves = offsetof(GfxSpriteConfigureEntry, stride) + 2 * sizeof(int),
    SpriteConfigureWidthAfterThreeSaves = offsetof(GfxSpriteConfigureEntry, width) + 3 * sizeof(int),
    SpriteConfigureHeightAfterFourSaves = offsetof(GfxSpriteConfigureEntry, height) + 4 * sizeof(int),
    SpriteConfigureOptionAfterFourSaves = offsetof(GfxSpriteConfigureEntry, option) + 4 * sizeof(int),
    SpriteClipLeftAfterTwoSaves = offsetof(GfxSpriteClipEntry, left) + 2 * sizeof(int),
    SpriteClipTopAfterFourSaves = offsetof(GfxSpriteClipEntry, top) + 4 * sizeof(int),
    SpriteClipRightAfterFourSaves = offsetof(GfxSpriteClipEntry, right) + 4 * sizeof(int),
    SpriteClipBottomAfterFourSaves = offsetof(GfxSpriteClipEntry, bottom) + 4 * sizeof(int)
};
typedef char GfxConfigureNativeEntryLayout[(sizeof(GfxSpriteConfigureEntry) == 24 && SpriteConfigurePixels == 4 && SpriteConfigureStrideAfterTwoSaves == 16 && SpriteConfigureWidthAfterThreeSaves == 24 && SpriteConfigureHeightAfterFourSaves == 32 && SpriteConfigureOptionAfterFourSaves == 36) ? 1 : -1];
typedef char GfxClipNativeEntryLayout[(sizeof(GfxSpriteClipEntry) == 20 && SpriteClipLeftAfterTwoSaves == 12 && SpriteClipTopAfterFourSaves == 24 && SpriteClipRightAfterFourSaves == 28 && SpriteClipBottomAfterFourSaves == 32) ? 1 : -1];

/* @original Gfx_SpriteConfigureNative (IGN_WIN.EXE @ 0x00456F60, unknown original source)
 * @fidelity EXACT
 * Native save/load/store schedule; see windows_viewport_setters.md follow-up.
 */
__declspec(naked)
int Gfx_SpriteConfigureNative(unsigned char *pixels, int stride, int width, int height, unsigned int option)
{
    __asm {
        mov edx, [esp + SpriteConfigurePixels]
        push ebx
        push esi
        mov g_spritePixels, edx
        mov esi, [esp + SpriteConfigureStrideAfterTwoSaves]
        push edi
        mov edi, [esp + SpriteConfigureWidthAfterThreeSaves]
        push ebp
        mov ebx, [esp + SpriteConfigureHeightAfterFourSaves]
        mov eax, [esp + SpriteConfigureOptionAfterFourSaves]
        xor ebp, ebp
        mov g_spriteStride, esi
        mov g_spriteWidth, edi
        mov g_spriteHeight, ebx
        mov g_spriteConfigOption, eax
        mov g_spriteClipLeft, ebp
        mov eax, edi
        mov g_spriteClipLeftFixed, ebp
        shl eax, 8
        mov g_spriteClipTop, ebp
        mov ecx, ebx
        mov g_spriteClipTopFixed, ebp
        shl ecx, 8
        mov g_spriteClipRight, edi
        mov g_spriteClipRightFixed, eax
        mov g_spriteClipBottom, ebx
        mov g_spriteClipBottomFixed, ecx
        mov g_triangleViewportState.clip_left_integer, ebp
        mov g_triangleViewportState.clip_top_integer, ebp
        mov g_triangleViewportState.clip_right_integer, edi
        mov g_triangleViewportState.clip_bottom_integer, ebx
        mov g_triangleViewportState.clip_left_fixed, ebp
        mov g_triangleViewportState.clip_top_fixed, ebp
        mov g_triangleViewportState.clip_right_fixed, eax
        mov eax, 1
        mov g_triangleViewportState.clip_bottom_fixed, ecx
        pop ebp
        mov g_triangleViewportFramebuffer, edx
        pop edi
        mov g_triangleViewportState.row_stride, esi
        pop esi
        mov g_triangleViewportHeight, ebx
        pop ebx
        ret
    }
}

/* @original Gfx_SpriteSetClipNative (IGN_WIN.EXE @ 0x00457020, unknown original source)
 * @fidelity EXACT
 * Native validation, repeated argument reads and publication schedule.
 */
__declspec(naked)
int Gfx_SpriteSetClipNative(int left, int top, int right, int bottom)
{
    __asm {
        push ebx
        push esi
        mov esi, [esp + SpriteClipLeftAfterTwoSaves]
        push edi
        push ebp
        test esi, esi
        jl sprite_clip_reject
        mov edi, [esp + SpriteClipTopAfterFourSaves]
        test edi, edi
        jl sprite_clip_reject
        cmp [esp + SpriteClipRightAfterFourSaves], esi
        jle sprite_clip_reject
        cmp [esp + SpriteClipBottomAfterFourSaves], edi
        jle sprite_clip_reject
        mov eax, g_spriteWidth
        cmp [esp + SpriteClipRightAfterFourSaves], eax
        jg sprite_clip_reject
        mov eax, g_spriteHeight
        cmp [esp + SpriteClipBottomAfterFourSaves], eax
        jg sprite_clip_reject
        mov eax, esi
        mov ecx, edi
        shl eax, 8
        mov edx, [esp + SpriteClipRightAfterFourSaves]
        shl ecx, 8
        mov g_spriteClipLeft, esi
        mov ebx, edx
        mov g_spriteClipLeftFixed, eax
        shl ebx, 8
        mov g_spriteClipTop, edi
        mov g_spriteClipTopFixed, ecx
        mov g_spriteClipRight, edx
        mov edx, [esp + SpriteClipBottomAfterFourSaves]
        mov g_spriteClipRightFixed, ebx
        mov ebp, edx
        mov g_spriteClipBottom, edx
        shl ebp, 8
        mov edx, [esp + SpriteClipRightAfterFourSaves]
        mov g_spriteClipBottomFixed, ebp
        mov g_triangleViewportState.clip_left_integer, esi
        mov esi, [esp + SpriteClipBottomAfterFourSaves]
        mov g_triangleViewportState.clip_top_integer, edi
        mov g_triangleViewportState.clip_right_integer, edx
        mov g_triangleViewportState.clip_bottom_integer, esi
        mov g_triangleViewportState.clip_left_fixed, eax
        mov g_triangleViewportState.clip_top_fixed, ecx
        mov eax, 1
        mov g_triangleViewportState.clip_right_fixed, ebx
        mov g_triangleViewportState.clip_bottom_fixed, ebp
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    sprite_clip_reject:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}


/*
 * @original Gfx_SpriteGetStateNative (IGN_WIN.EXE @ 0x00457110, unknown original source)
 * @fidelity EXACT
 */
/* /G5 preserves the native one-bit splitter forms; this local size preference
 * preserves the already matched getter C schedule. Statements stay unchanged. */
#pragma optimize("s",on)
int Gfx_SpriteGetStateNative(GfxSpriteState *state) {
    volatile GfxSpriteState *output = state;
    int stride;
    output->width = g_spriteWidth;
    output->height = g_spriteHeight;
    output->option = g_spriteConfigOption;
    stride = g_spriteStride;
    output->format = 3;
    output->stride = stride;
    output->pixels = (unsigned char *)g_spritePixels;
    output->clip_left = g_spriteClipLeft;
    output->clip_top = g_spriteClipTop;
    output->clip_right = g_spriteClipRight;
    output->clip_bottom = g_spriteClipBottom;
    return 1;
}
#pragma optimize("",on)

/*
 * @original Gfx_SpriteSetStateNative (IGN_WIN.EXE @ 0x00457170, unknown original source)
 * @fidelity EXACT
 */
int Gfx_SpriteSetStateNative(const GfxSpriteState *state) {
    const GfxSpriteState *input = state;
    unsigned int option;
    int height;
    int width;
    int stride;
    unsigned char *pixels;
    int bottom;
    int right;
    int top;
    int left;
    option = input->option;
    height = input->height;
    width = input->width;
    stride = input->stride;
    pixels = input->pixels;
    Gfx_SpriteConfigureNative(pixels, stride, width, height, option);
    bottom = input->clip_bottom;
    right = input->clip_right;
    top = input->clip_top;
    left = input->clip_left;
    Gfx_SpriteSetClipNative(left, top, right, bottom);
    return 1;
}

/* @original Gfx_RasterizeTexturedTriangle (IGN_WIN.EXE @ 0x0045CA50, unknown original source)
 * @fidelity EXACT
 * Assembly exception: native helper registers, flags, stack/slot borrowing
 * and live shared-state/row publication; windows_renderer_triangle_native_matching.md.
 */
__declspec(naked)
void Gfx_RasterizeTexturedTriangle(const GfxTexturedTrianglePacket *packet)
{
    const volatile GfxTexturedTrianglePacket *input;
    int x_start;
    int y_start;
    int x_end;
    int y_end;
    volatile int comparison;
    volatile int bound;
    unsigned int u_start;
    unsigned int v_start;
    unsigned int u_end;
    unsigned int v_end;
    unsigned int texture_word;
    unsigned int lookup_word;
    unsigned int gradient_u;
    unsigned int gradient_v;
    unsigned int frame_word;
    int long_slope;
    int short_slope;
    volatile GfxTriangleEdgeBufferHeader *output;
    volatile GfxTriangleSpanEdgeRecord *left_record;
    volatile GfxTriangleSpanEdgeRecord *right_record;
    unsigned int left_base;
    unsigned int right_base;
    unsigned int left_offset;
    unsigned int right_offset;
    unsigned int processed_rows;
    int count;
    int left_x;
    int right_x;
    unsigned int texture_u;
    unsigned int texture_v;
    unsigned int integer_u;
    unsigned int packed_uv;
    unsigned int span_count;
    unsigned int destination;
    unsigned int stride;
    __asm {
        push ebx
        push esi
        mov esi, dword ptr [esp + 0ch]
        push edi
        push ebp
        mov eax, dword ptr [esi + 4]
        mov dword ptr [g_triangleVertices], eax
        mov ecx, dword ptr [esi + 8]
        mov dword ptr [g_triangleVertices + 4], ecx
        mov edx, dword ptr [esi + 0ch]
        mov dword ptr [g_triangleVertices + 8], edx
        mov eax, dword ptr [esi + 10h]
        mov dword ptr [g_triangleVertices + 12], eax
        mov ecx, dword ptr [esi + 14h]
        mov dword ptr [g_triangleVertices + 16], ecx
        mov edx, dword ptr [esi + 18h]
        mov dword ptr [g_triangleVertices + 20], edx
        mov eax, dword ptr [esi + 1ch]
        mov dword ptr [g_triangleVertices + 24], eax
        mov ecx, dword ptr [esi + 20h]
        mov dword ptr [g_triangleVertices + 28], ecx
        mov edx, dword ptr [esi + 24h]
        mov dword ptr [g_triangleVertices + 32], edx
        mov eax, dword ptr [esi + 28h]
        mov dword ptr [g_triangleVertices + 36], eax
        mov ecx, dword ptr [esi + 2ch]
        mov dword ptr [g_triangleVertices + 40], ecx
        mov ecx, dword ptr [g_triangleViewportFramebuffer]
        mov edx, dword ptr [esi + 30h]
        mov dword ptr [g_triangleVertices + 44], edx
        mov edx, dword ptr [g_triangleVertices + 8]
        mov eax, dword ptr [esi + 34h]
        cmp dword ptr [g_triangleVertices], edx
        mov dword ptr [g_triangleRasterTexture], eax
        mov dword ptr [g_triangleRasterCursor], ecx
        jle short Gfx_RasterizeTexturedTriangle_branch_a4
        mov eax, dword ptr [g_triangleVertices]
        mov dword ptr [g_triangleRasterMinimumX], edx
        mov dword ptr [g_triangleRasterMaximumX], eax
        jmp short Gfx_RasterizeTexturedTriangle_branch_ba
    }
Gfx_RasterizeTexturedTriangle_branch_a4:
    __asm {
        mov eax, dword ptr [g_triangleVertices + 8]
        mov ecx, dword ptr [g_triangleVertices]
        mov dword ptr [g_triangleRasterMaximumX], eax
        mov dword ptr [g_triangleRasterMinimumX], ecx
    }
Gfx_RasterizeTexturedTriangle_branch_ba:
    __asm {
        mov eax, dword ptr [g_triangleRasterMaximumX]
        cmp dword ptr [g_triangleVertices + 16], eax
        mov eax, dword ptr [g_triangleVertices + 16]
        jle short Gfx_RasterizeTexturedTriangle_branch_d3
        mov dword ptr [g_triangleRasterMaximumX], eax
        jmp short Gfx_RasterizeTexturedTriangle_branch_e0
    }
Gfx_RasterizeTexturedTriangle_branch_d3:
    __asm {
        cmp dword ptr [g_triangleRasterMinimumX], eax
        jle short Gfx_RasterizeTexturedTriangle_branch_e0
        mov dword ptr [g_triangleRasterMinimumX], eax
    }
Gfx_RasterizeTexturedTriangle_branch_e0:
    __asm {
        mov eax, dword ptr [g_triangleVertices + 20]
        cmp dword ptr [g_triangleVertices + 4], eax
        jle short Gfx_RasterizeTexturedTriangle_branch_142
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 44]
        mov ebx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleVertices + 20], ecx
        mov ecx, dword ptr [g_triangleVertices]
        mov dword ptr [g_triangleVertices + 4], eax
        mov eax, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleVertices + 16], ecx
        mov dword ptr [g_triangleVertices + 44], eax
        mov dword ptr [g_triangleVertices + 28], edx
        mov eax, dword ptr [g_triangleVertices + 40]
        mov edx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleVertices], ebx
        mov dword ptr [g_triangleVertices + 40], edx
        mov dword ptr [g_triangleVertices + 24], eax
    }
Gfx_RasterizeTexturedTriangle_branch_142:
    __asm {
        mov eax, dword ptr [g_triangleVertices + 12]
        cmp dword ptr [g_triangleVertices + 4], eax
        jle short Gfx_RasterizeTexturedTriangle_branch_1a6
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 36]
        mov ebx, dword ptr [g_triangleVertices + 8]
        mov dword ptr [g_triangleVertices + 12], ecx
        mov ecx, dword ptr [g_triangleVertices]
        mov dword ptr [g_triangleVertices + 4], eax
        mov eax, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleVertices + 8], ecx
        mov dword ptr [g_triangleVertices + 36], eax
        mov dword ptr [g_triangleVertices + 28], edx
        mov eax, dword ptr [g_triangleVertices + 32]
        mov edx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleVertices], ebx
        mov dword ptr [g_triangleVertices + 32], edx
        mov dword ptr [g_triangleVertices + 24], eax
        jmp short Gfx_RasterizeTexturedTriangle_branch_208
    }
Gfx_RasterizeTexturedTriangle_branch_1a6:
    __asm {
        mov eax, dword ptr [g_triangleVertices + 12]
        cmp dword ptr [g_triangleVertices + 20], eax
        jge short Gfx_RasterizeTexturedTriangle_branch_208
        mov ecx, dword ptr [g_triangleVertices + 20]
        mov edx, dword ptr [g_triangleVertices + 36]
        mov ebx, dword ptr [g_triangleVertices + 8]
        mov dword ptr [g_triangleVertices + 12], ecx
        mov ecx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleVertices + 20], eax
        mov eax, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleVertices + 8], ecx
        mov dword ptr [g_triangleVertices + 36], eax
        mov dword ptr [g_triangleVertices + 44], edx
        mov eax, dword ptr [g_triangleVertices + 32]
        mov edx, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleVertices + 16], ebx
        mov dword ptr [g_triangleVertices + 32], edx
        mov dword ptr [g_triangleVertices + 40], eax
    }
Gfx_RasterizeTexturedTriangle_branch_208:
    __asm {
        mov eax, dword ptr [g_triangleViewportState]
        cmp dword ptr [g_triangleVertices + 4], eax
        jge short Gfx_RasterizeTexturedTriangle_branch_223
        push esi
        call Gfx_RasterizeClippedTriangle
        add esp, 4
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
Gfx_RasterizeTexturedTriangle_branch_223:
    __asm {
        mov eax, dword ptr [g_triangleViewportState + 20]
        cmp dword ptr [g_triangleVertices + 20], eax
        jle short Gfx_RasterizeTexturedTriangle_branch_23e
        push esi
        call Gfx_RasterizeClippedTriangle
        add esp, 4
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
Gfx_RasterizeTexturedTriangle_branch_23e:
    __asm {
        mov eax, dword ptr [g_triangleViewportState + 32]
        cmp dword ptr [g_triangleRasterMaximumX], eax
        jle short Gfx_RasterizeTexturedTriangle_branch_259
        push esi
        call Gfx_RasterizeClippedTriangle
        add esp, 4
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
Gfx_RasterizeTexturedTriangle_branch_259:
    __asm {
        mov eax, dword ptr [g_triangleViewportState + 28]
        cmp dword ptr [g_triangleRasterMinimumX], eax
        jge short Gfx_RasterizeTexturedTriangle_branch_274
        push esi
        call Gfx_RasterizeClippedTriangle
        add esp, 4
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
Gfx_RasterizeTexturedTriangle_branch_274:
    __asm {
        call Gfx_ComputeTriangleGradients
        mov eax, dword ptr [esi + 38h]
        mov ecx, dword ptr [g_triangleRasterTexture]
        push eax
        mov edx, dword ptr [g_triangleTextureGradients]
        push ecx
        mov eax, dword ptr [g_triangleTextureGradients + 4]
        push edx
        push eax
        call Gfx_SetTriangleSpanState
        add esp, 10h
        mov ecx, dword ptr [g_triangleVertices + 20]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov eax, dword ptr [g_triangleVertices + 4]
        push ecx
        push edx
        push eax
        mov ecx, dword ptr [g_triangleVertices]
        push ecx
        call Gfx_ComputeTriangleEdgeSlope
        add esp, 10h
        mov esi, eax
        mov ecx, dword ptr [g_triangleVertices + 12]
        mov eax, dword ptr [g_triangleVertices + 8]
        push ecx
        mov edx, dword ptr [g_triangleVertices + 4]
        push eax
        mov ecx, dword ptr [g_triangleVertices]
        push edx
        push ecx
        call Gfx_ComputeTriangleEdgeSlope
        add esp, 10h
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 8]
        cmp esi, eax
        mov eax, dword ptr [g_triangleVertices]
        mov dword ptr [g_triangleOrdinaryPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleOrdinaryPacket], eax
        mov eax, dword ptr [g_triangleVertices + 12]
        mov dword ptr [g_triangleOrdinaryPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleOrdinaryPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 32]
        mov dword ptr [g_triangleOrdinaryPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 36]
        mov dword ptr [g_triangleOrdinaryPacket + 20], edx
        mov dword ptr [g_triangleOrdinaryPacket + 24], eax
        mov dword ptr [g_triangleOrdinaryPacket + 28], ecx
        jle Gfx_RasterizeTexturedTriangle_branch_52e
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer0]
        mov esi, offset g_triangleOrdinaryPacket
        call Gfx_BuildRawTriangleEdge
        mov eax, dword ptr [g_triangleVertices]
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleOrdinaryPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleOrdinaryPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleOrdinaryPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleOrdinaryPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleOrdinaryPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleOrdinaryPacket + 20], edx
        mov dword ptr [g_triangleOrdinaryPacket + 24], eax
        mov dword ptr [g_triangleOrdinaryPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer1]
        mov esi, offset g_triangleOrdinaryPacket
        call Gfx_BuildCorrectedTriangleEdge
        mov eax, dword ptr [g_triangleVertices + 8]
        mov ecx, dword ptr [g_triangleVertices + 12]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleOrdinaryPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleOrdinaryPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 32]
        mov dword ptr [g_triangleOrdinaryPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 36]
        mov dword ptr [g_triangleOrdinaryPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleOrdinaryPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleOrdinaryPacket + 20], edx
        mov dword ptr [g_triangleOrdinaryPacket + 24], eax
        mov dword ptr [g_triangleOrdinaryPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer2]
        mov esi, offset g_triangleOrdinaryPacket
        call Gfx_BuildRawTriangleEdge
        mov eax, dword ptr [g_spriteWorkspaceBBuffer0]
        xor esi, esi
        mov eax, dword ptr [eax]
        imul eax, dword ptr [g_triangleViewportState + 24]
        add dword ptr [g_triangleRasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceBBuffer0]
        cmp dword ptr [eax + 4], esi
        jle short Gfx_RasterizeTexturedTriangle_branch_4a9
        xor edi, edi
    }
Gfx_RasterizeTexturedTriangle_branch_449:
    __asm {
        mov ebp, dword ptr [g_spriteWorkspaceBBuffer0]
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer1]
        add ebp, edi
        add ebx, edi
        add ebp, 8
        add edi, 0ch
        mov edx, dword ptr [ebx + 0ch]
        push ebp
        mov ecx, dword ptr [ebp + 8]
        mov eax, edx
        sar eax, 8
        inc esi
        shl edx, 18h
        push eax
        mov eax, dword ptr [ebx + 8]
        and eax, 0ffffh
        add eax, edx
        push eax
        mov eax, dword ptr [ebx + 10h]
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleRasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawTriangleSpan
        add esp, 14h
        mov ecx, dword ptr [g_triangleViewportState + 24]
        mov eax, dword ptr [g_spriteWorkspaceBBuffer0]
        add dword ptr [g_triangleRasterCursor], ecx
        cmp dword ptr [eax + 4], esi
        jg short Gfx_RasterizeTexturedTriangle_branch_449
    }
Gfx_RasterizeTexturedTriangle_branch_4a9:
    __asm {
        xor edi, edi
        mov eax, dword ptr [g_spriteWorkspaceBBuffer2]
        cmp dword ptr [eax + 4], edi
        jle Gfx_RasterizeTexturedTriangle_branch_710
        lea eax, [esi + esi*2]
        xor esi, esi
        lea ebx, [eax*4]
    }
Gfx_RasterizeTexturedTriangle_branch_4c5:
    __asm {
        mov edx, dword ptr [g_spriteWorkspaceBBuffer2]
        mov ebp, dword ptr [g_spriteWorkspaceBBuffer1]
        add edx, esi
        add ebp, ebx
        add edx, 8
        add ebx, 0ch
        mov eax, dword ptr [ebp + 0ch]
        push edx
        mov ecx, dword ptr [edx + 8]
        add esi, 0ch
        mov edx, eax
        inc edi
        sar edx, 8
        shl eax, 18h
        push edx
        mov edx, dword ptr [ebp + 8]
        and edx, 0ffffh
        add edx, eax
        mov eax, dword ptr [ebp + 10h]
        push edx
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleRasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawTriangleSpan
        add esp, 14h
        mov ecx, dword ptr [g_triangleViewportState + 24]
        mov eax, dword ptr [g_spriteWorkspaceBBuffer2]
        add dword ptr [g_triangleRasterCursor], ecx
        cmp dword ptr [eax + 4], edi
        jg short Gfx_RasterizeTexturedTriangle_branch_4c5
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
Gfx_RasterizeTexturedTriangle_branch_52e:
    __asm {
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer0]
        mov esi, offset g_triangleOrdinaryPacket
        call Gfx_BuildCorrectedTriangleEdge
        mov eax, dword ptr [g_triangleVertices]
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleOrdinaryPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleOrdinaryPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleOrdinaryPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleOrdinaryPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleOrdinaryPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleOrdinaryPacket + 20], edx
        mov dword ptr [g_triangleOrdinaryPacket + 24], eax
        mov dword ptr [g_triangleOrdinaryPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer1]
        mov esi, offset g_triangleOrdinaryPacket
        call Gfx_BuildRawTriangleEdge
        mov eax, dword ptr [g_triangleVertices + 8]
        mov ecx, dword ptr [g_triangleVertices + 12]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleOrdinaryPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleOrdinaryPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 32]
        mov dword ptr [g_triangleOrdinaryPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 36]
        mov dword ptr [g_triangleOrdinaryPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleOrdinaryPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleOrdinaryPacket + 20], edx
        mov dword ptr [g_triangleOrdinaryPacket + 24], eax
        mov dword ptr [g_triangleOrdinaryPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer2]
        mov esi, offset g_triangleOrdinaryPacket
        call Gfx_BuildCorrectedTriangleEdge
        mov eax, dword ptr [g_spriteWorkspaceBBuffer1]
        xor esi, esi
        xor edi, edi
        mov eax, dword ptr [eax]
        imul eax, dword ptr [g_triangleViewportState + 24]
        add dword ptr [g_triangleRasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceBBuffer0]
        cmp dword ptr [eax + 4], esi
        jle short Gfx_RasterizeTexturedTriangle_branch_694
    }
Gfx_RasterizeTexturedTriangle_branch_634:
    __asm {
        mov ebp, dword ptr [g_spriteWorkspaceBBuffer1]
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer0]
        add ebp, esi
        add ebx, esi
        add ebp, 8
        add esi, 0ch
        mov edx, dword ptr [ebx + 0ch]
        push ebp
        mov ecx, dword ptr [ebp + 8]
        mov eax, edx
        sar eax, 8
        inc edi
        shl edx, 18h
        push eax
        mov eax, dword ptr [ebx + 8]
        and eax, 0ffffh
        add eax, edx
        push eax
        mov eax, dword ptr [ebx + 10h]
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleRasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawTriangleSpan
        add esp, 14h
        mov ecx, dword ptr [g_triangleViewportState + 24]
        mov eax, dword ptr [g_spriteWorkspaceBBuffer0]
        add dword ptr [g_triangleRasterCursor], ecx
        cmp dword ptr [eax + 4], edi
        jg short Gfx_RasterizeTexturedTriangle_branch_634
    }
Gfx_RasterizeTexturedTriangle_branch_694:
    __asm {
        mov eax, dword ptr [g_spriteWorkspaceBBuffer2]
        xor esi, esi
        xor ebx, ebx
        cmp dword ptr [eax + 4], esi
        jle short Gfx_RasterizeTexturedTriangle_branch_710
        lea eax, [edi + edi*2]
        lea edi, [eax*4]
    }
Gfx_RasterizeTexturedTriangle_branch_6ac:
    __asm {
        mov edx, dword ptr [g_spriteWorkspaceBBuffer1]
        mov ebp, dword ptr [g_spriteWorkspaceBBuffer2]
        add edx, edi
        add ebp, esi
        add edx, 8
        add edi, 0ch
        mov eax, dword ptr [ebp + 0ch]
        push edx
        mov ecx, dword ptr [edx + 8]
        add esi, 0ch
        mov edx, eax
        inc ebx
        sar edx, 8
        shl eax, 18h
        push edx
        mov edx, dword ptr [ebp + 8]
        and edx, 0ffffh
        add edx, eax
        mov eax, dword ptr [ebp + 10h]
        push edx
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleRasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawTriangleSpan
        add esp, 14h
        mov ecx, dword ptr [g_triangleViewportState + 24]
        mov eax, dword ptr [g_spriteWorkspaceBBuffer2]
        add dword ptr [g_triangleRasterCursor], ecx
        cmp dword ptr [eax + 4], ebx
        jg short Gfx_RasterizeTexturedTriangle_branch_6ac
    }
Gfx_RasterizeTexturedTriangle_branch_710:
    __asm {
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* @original Gfx_RasterizeClippedTriangle (IGN_WIN.EXE @ 0x0045D170, unknown original source)
 * @fidelity EXACT
 * Assembly exception: native helper registers, flags, stack/slot borrowing
 * and live shared-state/row publication; windows_renderer_triangle_native_matching.md.
 */
__declspec(naked)
void Gfx_RasterizeClippedTriangle(const GfxTexturedTrianglePacket *packet)
{
    const volatile GfxTexturedTrianglePacket *input;
    int x_start;
    int y_start;
    int x_end;
    int y_end;
    volatile int comparison;
    volatile int bound;
    unsigned int u_start;
    unsigned int v_start;
    unsigned int u_end;
    unsigned int v_end;
    unsigned int texture_word;
    unsigned int lookup_word;
    unsigned int gradient_u;
    unsigned int gradient_v;
    int long_slope;
    int short_slope;
    volatile GfxTriangleEdgeBufferHeader *output;
    volatile GfxTriangleSpanEdgeRecord *left_record;
    volatile GfxTriangleSpanEdgeRecord *right_record;
    unsigned int left_base;
    unsigned int right_base;
    unsigned int left_offset;
    unsigned int right_offset;
    unsigned int processed_rows;
    int count;
    int left_x;
    int right_x;
    unsigned int texture_u;
    unsigned int texture_v;
    unsigned int integer_u;
    unsigned int packed_uv;
    unsigned int span_count;
    unsigned int destination;
    unsigned int stride;
    int clip_left;
    __asm {
        push ebx
        mov eax, dword ptr [g_triangleViewportState]
        push esi
        cmp dword ptr [g_triangleVertices + 20], eax
        push edi
        push ebp
        jl Gfx_RasterizeClippedTriangle_branch_61c
        mov eax, dword ptr [g_triangleViewportState + 20]
        cmp dword ptr [g_triangleVertices + 4], eax
        jg Gfx_RasterizeClippedTriangle_branch_61c
        mov eax, dword ptr [g_triangleViewportState + 32]
        cmp dword ptr [g_triangleRasterMinimumX], eax
        jg Gfx_RasterizeClippedTriangle_branch_61c
        mov eax, dword ptr [g_triangleViewportState + 28]
        cmp dword ptr [g_triangleRasterMaximumX], eax
        jl Gfx_RasterizeClippedTriangle_branch_61c
        call Gfx_ComputeTriangleGradients
        mov eax, dword ptr [esp + 14h]
        mov edx, dword ptr [g_triangleRasterTexture]
        mov ecx, dword ptr [eax + 38h]
        mov eax, dword ptr [g_triangleTextureGradients]
        push ecx
        push edx
        push eax
        mov ecx, dword ptr [g_triangleTextureGradients + 4]
        push ecx
        call Gfx_SetTriangleSpanState
        add esp, 10h
        mov ecx, dword ptr [g_triangleVertices + 20]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov eax, dword ptr [g_triangleVertices + 12]
        push ecx
        push edx
        push eax
        mov ecx, dword ptr [g_triangleVertices + 8]
        push ecx
        call Gfx_ComputeTriangleEdgeSlope
        add esp, 10h
        mov esi, eax
        mov ecx, dword ptr [g_triangleVertices + 12]
        mov eax, dword ptr [g_triangleVertices + 8]
        push ecx
        mov edx, dword ptr [g_triangleVertices + 4]
        push eax
        mov ecx, dword ptr [g_triangleVertices]
        push edx
        push ecx
        call Gfx_ComputeTriangleEdgeSlope
        add esp, 10h
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 8]
        cmp esi, eax
        mov eax, dword ptr [g_triangleVertices]
        mov dword ptr [g_triangleClippedPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleClippedPacket], eax
        mov eax, dword ptr [g_triangleVertices + 12]
        mov dword ptr [g_triangleClippedPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleClippedPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 32]
        mov dword ptr [g_triangleClippedPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 36]
        mov dword ptr [g_triangleClippedPacket + 20], edx
        mov dword ptr [g_triangleClippedPacket + 24], eax
        mov dword ptr [g_triangleClippedPacket + 28], ecx
        jle Gfx_RasterizeClippedTriangle_branch_39e
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer0]
        mov esi, offset g_triangleClippedPacket
        call Gfx_BuildClippedRawTriangleEdge
        mov eax, dword ptr [g_triangleVertices]
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleClippedPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleClippedPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleClippedPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleClippedPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleClippedPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleClippedPacket + 20], edx
        mov dword ptr [g_triangleClippedPacket + 24], eax
        mov dword ptr [g_triangleClippedPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer1]
        mov esi, offset g_triangleClippedPacket
        call Gfx_BuildClippedCorrectedTriangleEdge
        mov eax, dword ptr [g_triangleVertices + 8]
        mov ecx, dword ptr [g_triangleVertices + 12]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleClippedPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleClippedPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 32]
        mov dword ptr [g_triangleClippedPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 36]
        mov dword ptr [g_triangleClippedPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleClippedPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleClippedPacket + 20], edx
        mov dword ptr [g_triangleClippedPacket + 24], eax
        mov dword ptr [g_triangleClippedPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer2]
        mov esi, offset g_triangleClippedPacket
        call Gfx_BuildClippedRawTriangleEdge
        mov eax, dword ptr [g_spriteWorkspaceBBuffer0]
        xor esi, esi
        mov eax, dword ptr [eax]
        imul eax, dword ptr [g_triangleViewportState + 24]
        add dword ptr [g_triangleRasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceBBuffer0]
        cmp dword ptr [eax + 4], esi
        jle Gfx_RasterizeClippedTriangle_branch_2cf
        xor edi, edi
    }
Gfx_RasterizeClippedTriangle_branch_225:
    __asm {
        mov ebp, dword ptr [g_spriteWorkspaceBBuffer0]
        add ebp, edi
        mov ecx, dword ptr [ebp + 10h]
        cmp dword ptr [g_triangleViewportState + 16], ecx
        jle short Gfx_RasterizeClippedTriangle_branch_277
        mov edx, dword ptr [g_spriteWorkspaceBBuffer1]
        add edx, edi
        mov ecx, dword ptr [edx + 0ch]
        mov eax, ecx
        sar eax, 8
        shl ecx, 18h
        push eax
        mov eax, dword ptr [edx + 8]
        and eax, 0ffffh
        add eax, ecx
        push eax
        mov eax, dword ptr [edx + 10h]
        sub eax, dword ptr [g_triangleViewportState + 16]
        push eax
        mov eax, dword ptr [g_triangleViewportState + 16]
        add eax, dword ptr [g_triangleRasterCursor]
        push eax
        call Gfx_DrawClippedTriangleSpan
        add esp, 10h
        jmp short Gfx_RasterizeClippedTriangle_branch_2b2
    }
Gfx_RasterizeClippedTriangle_branch_277:
    __asm {
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer1]
        add ebp, 8
        add ebx, edi
        push ebp
        mov edx, dword ptr [ebx + 0ch]
        mov eax, edx
        sar eax, 8
        shl edx, 18h
        push eax
        mov eax, dword ptr [ebx + 8]
        and eax, 0ffffh
        add eax, edx
        push eax
        mov eax, dword ptr [ebx + 10h]
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleRasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawTriangleSpan
        add esp, 14h
    }
Gfx_RasterizeClippedTriangle_branch_2b2:
    __asm {
        mov eax, dword ptr [g_triangleViewportState + 24]
        add edi, 0ch
        inc esi
        add dword ptr [g_triangleRasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceBBuffer0]
        cmp dword ptr [eax + 4], esi
        jg Gfx_RasterizeClippedTriangle_branch_225
    }
Gfx_RasterizeClippedTriangle_branch_2cf:
    __asm {
        xor edi, edi
        mov eax, dword ptr [g_spriteWorkspaceBBuffer2]
        cmp dword ptr [eax + 4], edi
        jle Gfx_RasterizeClippedTriangle_branch_61c
        lea eax, [esi + esi*2]
        xor esi, esi
        lea ebx, [eax*4]
    }
Gfx_RasterizeClippedTriangle_branch_2eb:
    __asm {
        mov edx, dword ptr [g_spriteWorkspaceBBuffer2]
        add edx, esi
        mov ecx, dword ptr [edx + 10h]
        cmp dword ptr [g_triangleViewportState + 16], ecx
        jle short Gfx_RasterizeClippedTriangle_branch_33d
        mov edx, dword ptr [g_spriteWorkspaceBBuffer1]
        add edx, ebx
        mov ecx, dword ptr [edx + 0ch]
        mov eax, ecx
        sar eax, 8
        shl ecx, 18h
        push eax
        mov eax, dword ptr [edx + 8]
        and eax, 0ffffh
        add eax, ecx
        push eax
        mov eax, dword ptr [edx + 10h]
        sub eax, dword ptr [g_triangleViewportState + 16]
        push eax
        mov eax, dword ptr [g_triangleViewportState + 16]
        add eax, dword ptr [g_triangleRasterCursor]
        push eax
        call Gfx_DrawClippedTriangleSpan
        add esp, 10h
        jmp short Gfx_RasterizeClippedTriangle_branch_379
    }
Gfx_RasterizeClippedTriangle_branch_33d:
    __asm {
        mov ebp, dword ptr [g_spriteWorkspaceBBuffer1]
        add edx, 8
        add ebp, ebx
        push edx
        mov eax, dword ptr [ebp + 0ch]
        mov edx, eax
        sar edx, 8
        shl eax, 18h
        push edx
        mov edx, dword ptr [ebp + 8]
        and edx, 0ffffh
        add edx, eax
        mov eax, dword ptr [ebp + 10h]
        push edx
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleRasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawTriangleSpan
        add esp, 14h
    }
Gfx_RasterizeClippedTriangle_branch_379:
    __asm {
        mov eax, dword ptr [g_triangleViewportState + 24]
        add ebx, 0ch
        add dword ptr [g_triangleRasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceBBuffer2]
        add esi, 0ch
        inc edi
        cmp dword ptr [eax + 4], edi
        jg Gfx_RasterizeClippedTriangle_branch_2eb
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
Gfx_RasterizeClippedTriangle_branch_39e:
    __asm {
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer0]
        mov esi, offset g_triangleClippedPacket
        call Gfx_BuildClippedCorrectedTriangleEdge
        mov eax, dword ptr [g_triangleVertices]
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleClippedPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleClippedPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleClippedPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleClippedPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleClippedPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleClippedPacket + 20], edx
        mov dword ptr [g_triangleClippedPacket + 24], eax
        mov dword ptr [g_triangleClippedPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer1]
        mov esi, offset g_triangleClippedPacket
        call Gfx_BuildClippedRawTriangleEdge
        mov eax, dword ptr [g_triangleVertices + 8]
        mov ecx, dword ptr [g_triangleVertices + 12]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleClippedPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleClippedPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 32]
        mov dword ptr [g_triangleClippedPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 36]
        mov dword ptr [g_triangleClippedPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleClippedPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleClippedPacket + 20], edx
        mov dword ptr [g_triangleClippedPacket + 24], eax
        mov dword ptr [g_triangleClippedPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer2]
        mov esi, offset g_triangleClippedPacket
        call Gfx_BuildClippedCorrectedTriangleEdge
        mov eax, dword ptr [g_spriteWorkspaceBBuffer1]
        xor esi, esi
        xor edi, edi
        mov eax, dword ptr [eax]
        imul eax, dword ptr [g_triangleViewportState + 24]
        add dword ptr [g_triangleRasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceBBuffer0]
        cmp dword ptr [eax + 4], esi
        jle Gfx_RasterizeClippedTriangle_branch_552
    }
Gfx_RasterizeClippedTriangle_branch_4a8:
    __asm {
        mov ebp, dword ptr [g_spriteWorkspaceBBuffer1]
        add ebp, esi
        mov ecx, dword ptr [ebp + 10h]
        cmp dword ptr [g_triangleViewportState + 16], ecx
        jle short Gfx_RasterizeClippedTriangle_branch_4fa
        mov edx, dword ptr [g_spriteWorkspaceBBuffer0]
        add edx, esi
        mov ecx, dword ptr [edx + 0ch]
        mov eax, ecx
        sar eax, 8
        shl ecx, 18h
        push eax
        mov eax, dword ptr [edx + 8]
        and eax, 0ffffh
        add eax, ecx
        push eax
        mov eax, dword ptr [edx + 10h]
        sub eax, dword ptr [g_triangleViewportState + 16]
        push eax
        mov eax, dword ptr [g_triangleViewportState + 16]
        add eax, dword ptr [g_triangleRasterCursor]
        push eax
        call Gfx_DrawClippedTriangleSpan
        add esp, 10h
        jmp short Gfx_RasterizeClippedTriangle_branch_535
    }
Gfx_RasterizeClippedTriangle_branch_4fa:
    __asm {
        mov ebx, dword ptr [g_spriteWorkspaceBBuffer0]
        add ebp, 8
        add ebx, esi
        push ebp
        mov edx, dword ptr [ebx + 0ch]
        mov eax, edx
        sar eax, 8
        shl edx, 18h
        push eax
        mov eax, dword ptr [ebx + 8]
        and eax, 0ffffh
        add eax, edx
        push eax
        mov eax, dword ptr [ebx + 10h]
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleRasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawTriangleSpan
        add esp, 14h
    }
Gfx_RasterizeClippedTriangle_branch_535:
    __asm {
        mov eax, dword ptr [g_triangleViewportState + 24]
        add esi, 0ch
        inc edi
        add dword ptr [g_triangleRasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceBBuffer0]
        cmp dword ptr [eax + 4], edi
        jg Gfx_RasterizeClippedTriangle_branch_4a8
    }
Gfx_RasterizeClippedTriangle_branch_552:
    __asm {
        mov eax, dword ptr [g_spriteWorkspaceBBuffer2]
        xor esi, esi
        xor ebx, ebx
        cmp dword ptr [eax + 4], esi
        jle Gfx_RasterizeClippedTriangle_branch_61c
        lea eax, [edi + edi*2]
        lea edi, [eax*4]
    }
Gfx_RasterizeClippedTriangle_branch_56e:
    __asm {
        mov edx, dword ptr [g_spriteWorkspaceBBuffer1]
        add edx, edi
        mov ecx, dword ptr [edx + 10h]
        cmp dword ptr [g_triangleViewportState + 16], ecx
        jle short Gfx_RasterizeClippedTriangle_branch_5c0
        mov edx, dword ptr [g_spriteWorkspaceBBuffer2]
        add edx, esi
        mov ecx, dword ptr [edx + 0ch]
        mov eax, ecx
        sar eax, 8
        shl ecx, 18h
        push eax
        mov eax, dword ptr [edx + 8]
        and eax, 0ffffh
        add eax, ecx
        push eax
        mov eax, dword ptr [edx + 10h]
        sub eax, dword ptr [g_triangleViewportState + 16]
        push eax
        mov eax, dword ptr [g_triangleViewportState + 16]
        add eax, dword ptr [g_triangleRasterCursor]
        push eax
        call Gfx_DrawClippedTriangleSpan
        add esp, 10h
        jmp short Gfx_RasterizeClippedTriangle_branch_5fc
    }
Gfx_RasterizeClippedTriangle_branch_5c0:
    __asm {
        mov ebp, dword ptr [g_spriteWorkspaceBBuffer2]
        add edx, 8
        add ebp, esi
        push edx
        mov eax, dword ptr [ebp + 0ch]
        mov edx, eax
        sar edx, 8
        shl eax, 18h
        push edx
        mov edx, dword ptr [ebp + 8]
        and edx, 0ffffh
        add edx, eax
        mov eax, dword ptr [ebp + 10h]
        push edx
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleRasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawTriangleSpan
        add esp, 14h
    }
Gfx_RasterizeClippedTriangle_branch_5fc:
    __asm {
        mov eax, dword ptr [g_triangleViewportState + 24]
        add edi, 0ch
        add dword ptr [g_triangleRasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceBBuffer2]
        add esi, 0ch
        inc ebx
        cmp dword ptr [eax + 4], ebx
        jg Gfx_RasterizeClippedTriangle_branch_56e
    }
Gfx_RasterizeClippedTriangle_branch_61c:
    __asm {
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

extern volatile GfxTransformedSpriteScratch g_transformedSpriteScratch; /* VA 0x004BAF1C */

/*
 * @original Gfx_PrepareTransformedSprite (IGN_WIN.EXE @ 0x00468C70, unknown original source)
 * @fidelity EXACT
 * Assembly exception: native ESI interfaces, PUSHAD/partial-register arithmetic
 * and ordered live publication/faults. See windows_renderer_sprite_native_matching.md.
 */
__declspec(naked)
void Gfx_PrepareTransformedSprite(const GfxTransformedSpriteInput *input)
{
    const unsigned int *prepared;
    const int *coefficients;
    int position_x;
    int position_y;
    int ox;
    int oy;
    int c0;
    int c1;
    int c2;
    int c3;
    int dx_span;
    int dy_span;
    int corner0_x;
    int corner0_y;
    int dx_rot_x;
    int dx_rot_y;
    int dy_rot_x;
    int dy_rot_y;

    __asm {
        push edi
        mov ebp, dword ptr [esi + 4]
        mov eax, dword ptr [ebp + 0ch]
        mov dword ptr [g_transformedSpriteScratch + 32], eax
        mov eax, dword ptr [ebp + 14h]
        sub eax, 10h
        mov dword ptr [g_transformedSpriteScratch + 36], eax
        mov eax, dword ptr [ebp + 8]
        mov dword ptr [g_transformedSpriteScratch + 40], eax
        mov eax, dword ptr [ebp + 10h]
        sub eax, 10h
        mov dword ptr [g_transformedSpriteScratch + 44], eax
        mov eax, dword ptr [ebp + 1ch]
        mov dword ptr [g_transformedSpriteScratch + 48], eax
        mov eax, dword ptr [ebp + 18h]
        mov dword ptr [g_transformedSpriteScratch + 52], eax
        mov ecx, dword ptr [esi + 8]
        mov eax, dword ptr [ebp]
        neg eax
        mov ebx, dword ptr [ecx]
        imul ebx
        mov ax, dx
        rol eax, 10h
        mov dword ptr [g_transformedSpriteScratch], eax
        mov eax, dword ptr [ebp + 4]
        neg eax
        mov ebx, dword ptr [ecx + 8]
        imul ebx
        mov ax, dx
        rol eax, 10h
        add dword ptr [g_transformedSpriteScratch], eax
        mov eax, dword ptr [ebp]
        neg eax
        mov ebx, dword ptr [ecx + 4]
        imul ebx
        mov ax, dx
        rol eax, 10h
        mov dword ptr [g_transformedSpriteScratch + 4], eax
        mov eax, dword ptr [ebp + 4]
        neg eax
        mov ebx, dword ptr [ecx + 0ch]
        imul ebx
        mov ax, dx
        rol eax, 10h
        add dword ptr [g_transformedSpriteScratch + 4], eax
        mov ebx, dword ptr [ebp + 10h]
        sub ebx, 10h
        sub ebx, dword ptr [ebp + 8]
        mov eax, dword ptr [ecx + 4]
        imul ebx
        mov ax, dx
        rol eax, 10h
        mov dword ptr [g_transformedSpriteScratch + 12], eax
        mov eax, dword ptr [ecx]
        imul ebx
        mov ax, dx
        rol eax, 10h
        mov dword ptr [g_transformedSpriteScratch + 8], eax
        mov ebx, dword ptr [ebp + 14h]
        sub ebx, 10h
        sub ebx, dword ptr [ebp + 0ch]
        mov eax, dword ptr [ecx + 0ch]
        imul ebx
        mov ax, dx
        rol eax, 10h
        add eax, dword ptr [g_transformedSpriteScratch + 4]
        mov dword ptr [g_transformedSpriteScratch + 20], eax
        add eax, dword ptr [g_transformedSpriteScratch + 12]
        mov dword ptr [g_transformedSpriteScratch + 28], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 12]
        add eax, dword ptr [g_transformedSpriteScratch + 4]
        mov dword ptr [g_transformedSpriteScratch + 12], eax
        mov eax, dword ptr [ecx + 8]
        imul ebx
        mov ax, dx
        rol eax, 10h
        add eax, dword ptr [g_transformedSpriteScratch]
        mov dword ptr [g_transformedSpriteScratch + 16], eax
        add eax, dword ptr [g_transformedSpriteScratch + 8]
        mov dword ptr [g_transformedSpriteScratch + 24], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 8]
        add eax, dword ptr [g_transformedSpriteScratch]
        mov dword ptr [g_transformedSpriteScratch + 8], eax
        mov eax, dword ptr [g_transformedSpriteScratch]
        add eax, dword ptr [esi + 0ch]
        mov dword ptr [g_transformedSpriteScratch], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 4]
        add eax, dword ptr [esi + 10h]
        mov dword ptr [g_transformedSpriteScratch + 4], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 8]
        add eax, dword ptr [esi + 0ch]
        mov dword ptr [g_transformedSpriteScratch + 8], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 12]
        add eax, dword ptr [esi + 10h]
        mov dword ptr [g_transformedSpriteScratch + 12], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 16]
        add eax, dword ptr [esi + 0ch]
        mov dword ptr [g_transformedSpriteScratch + 16], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 20]
        add eax, dword ptr [esi + 10h]
        mov dword ptr [g_transformedSpriteScratch + 20], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 24]
        add eax, dword ptr [esi + 0ch]
        mov dword ptr [g_transformedSpriteScratch + 24], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 28]
        add eax, dword ptr [esi + 10h]
        mov dword ptr [g_transformedSpriteScratch + 28], eax
        mov esi, offset g_transformedSpriteScratch + 56
        mov eax, dword ptr [g_transformedSpriteScratch]
        mov dword ptr [esi + 4], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 4]
        mov dword ptr [esi + 8], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 8]
        mov dword ptr [esi + 0ch], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 12]
        mov dword ptr [esi + 10h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 16]
        mov dword ptr [esi + 14h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 20]
        mov dword ptr [esi + 18h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 32]
        mov dword ptr [esi + 20h], eax
        mov dword ptr [esi + 28h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 36]
        mov dword ptr [esi + 30h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 40]
        mov dword ptr [esi + 1ch], eax
        mov dword ptr [esi + 2ch], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 44]
        mov dword ptr [esi + 24h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 52]
        mov dword ptr [esi + 34h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 48]
        mov dword ptr [esi + 38h], eax
        mov eax, esi
        push eax
        call Gfx_RasterizeTexturedTriangle
        pop eax
        mov esi, offset g_transformedSpriteScratch + 56
        mov eax, dword ptr [g_transformedSpriteScratch + 8]
        mov dword ptr [esi + 4], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 12]
        mov dword ptr [esi + 8], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 16]
        mov dword ptr [esi + 0ch], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 20]
        mov dword ptr [esi + 10h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 24]
        mov dword ptr [esi + 14h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 28]
        mov dword ptr [esi + 18h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 32]
        mov dword ptr [esi + 20h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 36]
        mov dword ptr [esi + 28h], eax
        mov dword ptr [esi + 30h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 44]
        mov dword ptr [esi + 1ch], eax
        mov dword ptr [esi + 2ch], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 40]
        mov dword ptr [esi + 24h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 52]
        mov dword ptr [esi + 34h], eax
        mov eax, dword ptr [g_transformedSpriteScratch + 48]
        mov dword ptr [esi + 38h], eax
        mov eax, esi
        push eax
        call Gfx_RasterizeTexturedTriangle
        pop eax
        pop edi
        ret
    }
}

volatile unsigned int g_spriteBlitSource = 0; /* VA 0x004BAD28 */
volatile int g_spriteBlitWidth = 0; /* VA 0x004BAD2C */
volatile int g_spriteBlitHeight = 0; /* VA 0x004BAD30 */
volatile GfxTransformedSpriteInput g_transformedSpriteInput = {0, 0, 0, 0, 0}; /* VA 0x004BAD34 */

/*
 * @original Gfx_RasterizeSpritePacket (IGN_WIN.EXE @ 0x00465BB5, unknown original source)
 * @fidelity EXACT
 * Assembly exception: native ESI interfaces, PUSHAD/partial-register arithmetic
 * and ordered live publication/faults. See windows_renderer_sprite_native_matching.md.
 */
__declspec(naked)
void Gfx_RasterizeSpritePacket(const GfxSpriteRasterPacket *packet)
{
    const volatile GfxSpriteRasterPacket *live_packet;
    const volatile unsigned int *prepared;
    const volatile GfxPoint2D *position;
    unsigned int screen_x, screen_y, delta, previous;
    unsigned int source, destination, rows, remaining;
    unsigned int lookup_a, lookup_b, colors;

    __asm {
        pushad
        cmp dword ptr [esi + 0ch], 0
        je short Gfx_RasterizeSpritePacket_branch_35
        mov ebx, dword ptr [esi + 4]
        mov eax, dword ptr [ebx]
        mov dword ptr [g_transformedSpriteInput + 12], eax
        mov eax, dword ptr [ebx + 4]
        mov dword ptr [g_transformedSpriteInput + 16], eax
        mov eax, dword ptr [esi + 8]
        mov dword ptr [g_transformedSpriteInput + 4], eax
        mov eax, dword ptr [esi + 0ch]
        mov dword ptr [g_transformedSpriteInput + 8], eax
        mov esi, offset g_transformedSpriteInput
        call Gfx_PrepareTransformedSprite
        popad
        ret
    }
Gfx_RasterizeSpritePacket_branch_35:
    __asm {
        mov eax, dword ptr [esi + 8]
        mov ebx, dword ptr [eax + 0ch]
        mov bl, byte ptr [eax + 9]
        add ebx, dword ptr [eax + 18h]
        mov dword ptr [g_spriteBlitSource], ebx
        mov ebx, dword ptr [eax + 10h]
        sar ebx, 8
        mov ecx, dword ptr [eax + 8]
        sar ecx, 8
        sub ebx, ecx
        mov dword ptr [g_spriteBlitWidth], ebx
        mov ebx, dword ptr [eax + 14h]
        sar ebx, 8
        mov ecx, dword ptr [eax + 0ch]
        sar ecx, 8
        sub ebx, ecx
        mov dword ptr [g_spriteBlitHeight], ebx
        mov edx, dword ptr [esi + 4]
        mov ebx, dword ptr [edx]
        mov ecx, dword ptr [edx + 4]
        sub ebx, dword ptr [eax]
        sub ecx, dword ptr [eax + 4]
        sar ebx, 8
        sar ecx, 8
        cmp ecx, dword ptr [g_triangleViewportState.clip_top_integer]
        jge short Gfx_RasterizeSpritePacket_branch_ad
        neg ecx
        add ecx, dword ptr [g_triangleViewportState.clip_top_integer]
        sub dword ptr [g_spriteBlitHeight], ecx
        jle Gfx_RasterizeSpritePacket_branch_1b3
        shl ecx, 8
        add dword ptr [g_spriteBlitSource], ecx
        mov ecx, dword ptr [g_triangleViewportState.clip_top_integer]
    }
Gfx_RasterizeSpritePacket_branch_ad:
    __asm {
        mov edx, ecx
        add edx, dword ptr [g_spriteBlitHeight]
        sub edx, dword ptr [g_triangleViewportState.clip_bottom_integer]
        jle short Gfx_RasterizeSpritePacket_branch_c9
        sub dword ptr [g_spriteBlitHeight], edx
        jle Gfx_RasterizeSpritePacket_branch_1b3
    }
Gfx_RasterizeSpritePacket_branch_c9:
    __asm {
        cmp ebx, dword ptr [g_triangleViewportState.clip_left_integer]
        jge short Gfx_RasterizeSpritePacket_branch_f1
        neg ebx
        add ebx, dword ptr [g_triangleViewportState.clip_left_integer]
        sub dword ptr [g_spriteBlitWidth], ebx
        jle Gfx_RasterizeSpritePacket_branch_1b3
        add dword ptr [g_spriteBlitSource], ebx
        mov ebx, dword ptr [g_triangleViewportState.clip_left_integer]
    }
Gfx_RasterizeSpritePacket_branch_f1:
    __asm {
        mov edx, ebx
        add edx, dword ptr [g_spriteBlitWidth]
        sub edx, dword ptr [g_triangleViewportState.clip_right_integer]
        jle short Gfx_RasterizeSpritePacket_branch_10d
        sub dword ptr [g_spriteBlitWidth], edx
        jle Gfx_RasterizeSpritePacket_branch_1b3
    }
Gfx_RasterizeSpritePacket_branch_10d:
    __asm {
        imul ecx, dword ptr [g_triangleViewportState.row_stride]
        mov eax, dword ptr [esi + 8]
        add ebx, ecx
        add ebx, dword ptr [g_triangleViewportFramebuffer]
        mov edi, ebx
        mov ebx, dword ptr [eax + 1ch]
        mov ebp, dword ptr [g_spriteBlitHeight]
        mov esi, dword ptr [g_spriteBlitSource]
        mov ecx, dword ptr [g_spriteBlitWidth]
        mov edx, ebx
    }
Gfx_RasterizeSpritePacket_branch_138:
    __asm {
        sub ecx, 6
        jl short Gfx_RasterizeSpritePacket_branch_1b5
        mov bl, byte ptr [edi + ecx + 5]
        mov dh, byte ptr [esi + ecx + 4]
        mov bh, byte ptr [esi + ecx + 5]
        mov dl, byte ptr [edi + ecx + 4]
        mov ah, byte ptr [ebx]
    }
Gfx_RasterizeSpritePacket_branch_14f:
    __asm {
        mov bl, byte ptr [edi + ecx + 3]
        mov al, byte ptr [edx]
        mov bh, byte ptr [esi + ecx + 3]
        mov dl, byte ptr [edi + ecx + 2]
        shl eax, 10h
        mov dh, byte ptr [esi + ecx + 2]
        mov ah, byte ptr [ebx]
        mov bl, byte ptr [edi + ecx + 1]
        mov al, byte ptr [edx]
        mov dl, byte ptr [edi + ecx]
        mov bh, byte ptr [esi + ecx + 1]
        mov dword ptr [edi + ecx + 2], eax
        mov dh, byte ptr [esi + ecx]
        sub ecx, 4
        mov ah, byte ptr [ebx]
        jns short Gfx_RasterizeSpritePacket_branch_14f
    }
Gfx_RasterizeSpritePacket_branch_181:
    __asm {
        mov byte ptr [edi + ecx + 5], ah
        add ecx, 3
        mov ah, byte ptr [edx]
        js short Gfx_RasterizeSpritePacket_branch_19b
    }
Gfx_RasterizeSpritePacket_branch_18c:
    __asm {
        mov dh, byte ptr [esi + ecx]
        mov byte ptr [edi + ecx + 1], ah
        mov dl, byte ptr [edi + ecx]
        dec ecx
        mov ah, byte ptr [edx]
        jns short Gfx_RasterizeSpritePacket_branch_18c
    }
Gfx_RasterizeSpritePacket_branch_19b:
    __asm {
        mov byte ptr [edi], ah
    }
Gfx_RasterizeSpritePacket_branch_19d:
    __asm {
        mov eax, dword ptr [g_triangleViewportState.row_stride]
        add esi, 100h
        add edi, eax
        dec ebp
        mov ecx, dword ptr [g_spriteBlitWidth]
        jne short Gfx_RasterizeSpritePacket_branch_138
    }
Gfx_RasterizeSpritePacket_branch_1b3:
    __asm {
        popad
        ret
    }
Gfx_RasterizeSpritePacket_branch_1b5:
    __asm {
        add ecx, 4
        js short Gfx_RasterizeSpritePacket_branch_1cf
        mov bl, byte ptr [edi + ecx + 1]
        mov dh, byte ptr [esi + ecx]
        mov bh, byte ptr [esi + ecx + 1]
        mov dl, byte ptr [edi + ecx]
        sub ecx, 4
        mov ah, byte ptr [ebx]
        jmp short Gfx_RasterizeSpritePacket_branch_181
    }
Gfx_RasterizeSpritePacket_branch_1cf:
    __asm {
        inc ecx
        js short Gfx_RasterizeSpritePacket_branch_19d
        mov dl, byte ptr [edi]
        mov dh, byte ptr [esi]
        mov ah, byte ptr [edx]
        jmp short Gfx_RasterizeSpritePacket_branch_19b
    }
}

volatile unsigned int g_spritePreparedStorage[8] = {0, 0, 0, 0, 0, 0, 0, 0}; /* VA 0x004BA758 */
volatile GfxSpriteRasterPacket g_spriteRasterPacket = {
    4u,
    (const GfxPoint2D *)0,
    (const unsigned int *)g_spritePreparedStorage,
    (const int *)0
}; /* VA 0x004BA778 */
extern const unsigned char *volatile g_spriteRenderLookup; /* VA 0x0063F2D8; shared PE zero region */

/*
 * @original Gfx_SubmitSpriteRequest (IGN_WIN.EXE @ 0x00457370, unknown original source)
 * @fidelity EXACT
 * Assembly exception: native ESI interfaces, PUSHAD/partial-register arithmetic
 * and ordered live publication/faults. See windows_renderer_sprite_native_matching.md.
 */
__declspec(naked)
void Gfx_SubmitSpriteRequest(void)
{
    GfxSpriteDescriptor local_descriptor;
    volatile GfxSpriteRequest *request;
    GfxSpriteHandle *handle;
    unsigned int word4;

    __asm {
        sub esp, 40h
        mov eax, dword ptr [g_activeSpriteRequest]
        push esi
        mov ecx, dword ptr [eax]
        mov dword ptr [g_spriteRasterPacket + 4], ecx
        mov edx, dword ptr [eax + 8]
        mov dword ptr [g_spriteRasterPacket + 12], edx
        mov esi, dword ptr [eax + 4]
        lea eax, [esp + 4]
        mov ecx, dword ptr [esi]
        push ecx
        push eax
        call Gfx_CopySpriteDescriptor
        add esp, 8
        mov ecx, dword ptr [esi + 4]
        mov dword ptr [g_spritePreparedStorage], ecx
        mov ecx, dword ptr [esp + 14h]
        mov edx, dword ptr [esi + 8]
        mov eax, ecx
        and eax, 0ffh
        mov dword ptr [g_spritePreparedStorage + 4], edx
        shl eax, 8
        mov dword ptr [g_spritePreparedStorage + 8], eax
        mov eax, ecx
        and eax, 0ff00h
        mov dword ptr [g_spritePreparedStorage + 12], eax
        mov eax, dword ptr [esp + 8]
        shl eax, 8
        and ecx, 0ffff0000h
        add eax, dword ptr [g_spritePreparedStorage + 8]
        mov dword ptr [g_spritePreparedStorage + 24], ecx
        mov dword ptr [g_spritePreparedStorage + 16], eax
        mov eax, dword ptr [esp + 0ch]
        shl eax, 8
        add eax, dword ptr [g_spritePreparedStorage + 12]
        mov dword ptr [g_spritePreparedStorage + 20], eax
        mov eax, dword ptr [g_spriteRenderLookup]
        mov dword ptr [g_spritePreparedStorage + 28], eax
        mov esi, offset g_spriteRasterPacket
        call Gfx_RasterizeSpritePacket
        pop esi
        add esp, 40h
        ret
    }
}

volatile unsigned int g_triangleDrawListStride = 4; /* VA 0x004BA704 */
volatile unsigned int g_triangleWorkspacePacket[14] = {18, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}; /* VA 0x004BA718 */

/*
 * @original Gfx_SpriteDrawListCallback (IGN_WIN.EXE @ 0x004572B0, unknown original source)
 * @fidelity EXACT
 */
void Gfx_SpriteDrawListCallback(unsigned int header)
{
    unsigned int local_header = header;
    (void)local_header;
}

/*
 * @original Gfx_SubmitDrawListTriangleRequest (IGN_WIN.EXE @ 0x004572C0, unknown original source)
 * @fidelity EXACT
 */
/* Assembly exception: live pointer rereads, alias/partial-fault publication
 * and native call/register schedule; windows_renderer_draw_list_native_matching.md. */
__declspec(naked)
void Gfx_SubmitDrawListTriangleRequest(void)
{
    const unsigned int *const *request;
    const unsigned int *vertex0;
    const unsigned int *vertex1;
    const unsigned int *vertex2;
    const unsigned int *attrs;
    __asm {
        mov eax, g_activeSpriteRequest
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [ecx]
        mov dword ptr [g_triangleWorkspacePacket + 4], edx
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [ecx + 4]
        lea ecx, [eax + 4]
        mov dword ptr [g_triangleWorkspacePacket + 8], edx
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [edx]
        mov dword ptr [g_triangleWorkspacePacket + 12], eax
        mov edx, dword ptr [ecx]
        mov ecx, dword ptr [edx + 4]
        mov dword ptr [g_triangleWorkspacePacket + 16], ecx
        mov ecx, g_activeSpriteRequest
        mov edx, dword ptr [ecx + 8]
        add ecx, 8
        mov eax, dword ptr [edx]
        mov dword ptr [g_triangleWorkspacePacket + 20], eax
        mov edx, dword ptr [ecx]
        mov ecx, dword ptr [edx + 4]
        mov dword ptr [g_triangleWorkspacePacket + 24], ecx
        mov ecx, g_activeSpriteRequest
        mov edx, dword ptr [ecx + 12]
        add ecx, 12
        mov eax, dword ptr [edx + 8]
        mov dword ptr [g_triangleWorkspacePacket + 28], eax
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [edx + 12]
        mov dword ptr [g_triangleWorkspacePacket + 32], eax
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [edx + 16]
        mov dword ptr [g_triangleWorkspacePacket + 36], eax
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [edx + 20]
        mov dword ptr [g_triangleWorkspacePacket + 40], eax
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [edx + 24]
        mov dword ptr [g_triangleWorkspacePacket + 44], eax
        push offset g_triangleWorkspacePacket
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [edx + 28]
        mov dword ptr [g_triangleWorkspacePacket + 48], eax
        mov edx, dword ptr [ecx]
        mov ecx, dword ptr [edx]
        mov dword ptr [g_triangleWorkspacePacket + 52], ecx
        call Gfx_RasterizeWorkspaceATriangle
        add esp, 4
        ret
    }
}

/*
 * @original Gfx_SpriteDrawListNative (IGN_WIN.EXE @ 0x00457250, unknown original source)
 * @fidelity EXACT
 */
/* Assembly exception: live pointer rereads, alias/partial-fault publication
 * and native call/register schedule; windows_renderer_draw_list_native_matching.md. */
__declspec(naked)
int Gfx_SpriteDrawListNative(const unsigned int *list)
{
    unsigned int header;
    const unsigned int *batch;
    __asm {
        push esi
        mov esi, dword ptr [esp + 8]
        cmp dword ptr [esi], 0
        je short draw_list_done
draw_list_group:
        mov ecx, dword ptr [esi]
        mov eax, esi
        add esi, 4
        push ecx
        call Gfx_SpriteDrawListCallback
        add esp, 4
        cmp dword ptr [esi], 0
        je short draw_list_next
draw_list_batch:
        mov eax, dword ptr [esi]
        add esi, 4
        mov g_activeSpriteRequest, eax
        cmp dword ptr [eax], 0
        je short draw_list_checked
draw_list_request:
        call Gfx_SubmitDrawListTriangleRequest
        mov eax, g_triangleDrawListStride
        shl eax, 2
        add g_activeSpriteRequest, eax
        mov ecx, g_activeSpriteRequest
        cmp dword ptr [ecx], 0
        jne short draw_list_request
draw_list_checked:
        cmp dword ptr [esi], 0
        jne short draw_list_batch
draw_list_next:
        add esi, 4
        cmp dword ptr [esi], 0
        jne short draw_list_group
draw_list_done:
        mov eax, 1
        pop esi
        ret
    }
}

extern volatile unsigned int g_triangleSpanWorkspaceAByteStep;
extern volatile unsigned int g_triangleSpanWorkspaceAPackedStep;
extern volatile unsigned int g_triangleSpanWorkspaceATextureWord;
extern volatile unsigned int g_triangleSpanWorkspaceALeftSample;

/* @original Gfx_SetWorkspaceATriangleSpanCore (IGN_WIN.EXE @ 0x00468030, unknown original source)
 * @fidelity EXACT
 */
__declspec(naked)
void Gfx_SetWorkspaceATriangleSpanCore(unsigned int gradient_v, unsigned int gradient_u,
        unsigned int texture_word)
{
    unsigned int negative_v;
    unsigned int negative_u;
    unsigned int rotated_u;
    __asm {
        neg eax
        neg ebx
        shr eax, 8
        mov g_triangleSpanWorkspaceATextureWord, ecx
        ror ebx, 16
        mov byte ptr g_triangleSpanWorkspaceAByteStep, bl
        mov bx, ax
        mov g_triangleSpanWorkspaceAPackedStep, ebx
        ret
    }
}

/* @original Gfx_SetWorkspaceATriangleSpanState (IGN_WIN.EXE @ 0x0045D7E0, unknown original source)
 * @fidelity EXACT
 */
void Gfx_SetWorkspaceATriangleSpanState(unsigned int gradient_v, unsigned int gradient_u,
        unsigned int texture_word)
{
    __asm {
        mov eax, gradient_v
        mov ebx, gradient_u
        mov ecx, texture_word
        call Gfx_SetWorkspaceATriangleSpanCore
    }
}

/* @original Gfx_DrawWorkspaceATriangleSpanCore (IGN_WIN.EXE @ 0x00468050, unknown original source)
 * @fidelity EXACT
 */
__declspec(naked)
void Gfx_DrawWorkspaceATriangleSpanCore(unsigned char *destination, int count,
        unsigned int packed_uv, unsigned int integer_u,
        const GfxTriangleSpanEdgeRecord *left)
{
    unsigned int texture;
    unsigned int byte_step;
    unsigned int packed_step;
    unsigned int remaining;
    unsigned int previous_uv;
    unsigned int carry;
    unsigned int address;
    unsigned char source_byte;
    __asm {
        push ebp
        mov ebp, ebx
        mov ebx, g_triangleSpanWorkspaceATextureWord
        mov bl, byte ptr [eax + 4]
        mov bh, byte ptr [eax]
        mov dh, byte ptr [ebx]
        mov byte ptr g_triangleSpanWorkspaceALeftSample, dh
        mov bx, bp
        mov dl, byte ptr g_triangleSpanWorkspaceAByteStep
        mov ebp, g_triangleSpanWorkspaceAPackedStep
        sub esi, 4
        js short span_raw_tail
span_raw_quad:
        add ecx, ebp
        mov bh, ch
        adc bl, dl
        mov al, byte ptr [ebx]
        add ecx, ebp
        mov bh, ch
        adc bl, dl
        add ecx, ebp
        mov ah, byte ptr [ebx]
        mov bh, ch
        adc bl, dl
        bswap eax
        add ecx, ebp
        mov ah, byte ptr [ebx]
        mov bh, ch
        adc bl, dl
        mov al, byte ptr [ebx]
        mov dword ptr [edi + esi], eax
        sub esi, 4
        jns short span_raw_quad
span_raw_tail:
        add esi, 3
        js short span_raw_left
span_raw_byte:
        add ecx, ebp
        mov bh, ch
        adc bl, dl
        mov al, byte ptr [ebx]
        mov byte ptr [edi + esi], al
        dec esi
        jns short span_raw_byte
span_raw_left:
        cmp esi, -1
        js short span_raw_done
        mov al, byte ptr g_triangleSpanWorkspaceALeftSample
        mov byte ptr [edi + esi], al
span_raw_done:
        pop ebp
        ret
    }
}

/* @original Gfx_DrawWorkspaceATriangleSpan (IGN_WIN.EXE @ 0x0045D800, unknown original source)
 * @fidelity EXACT
 */
void Gfx_DrawWorkspaceATriangleSpan(unsigned char *destination, int count,
        unsigned int packed_uv, unsigned int integer_u,
        const GfxTriangleSpanEdgeRecord *left)
{
    __asm {
        mov edi, destination
        mov esi, count
        mov ecx, packed_uv
        mov ebx, integer_u
        mov eax, left
        call Gfx_DrawWorkspaceATriangleSpanCore
    }
}

/* @original Gfx_DrawWorkspaceAClippedTriangleSpanCore (IGN_WIN.EXE @ 0x004680C6, unknown original source)
 * @fidelity EXACT
 */
__declspec(naked)
void Gfx_DrawWorkspaceAClippedTriangleSpanCore(unsigned char *destination, int count,
        unsigned int packed_uv, unsigned int integer_u)
{
    unsigned int texture;
    unsigned int byte_step;
    unsigned int packed_step;
    unsigned int remaining;
    unsigned int previous_uv;
    unsigned int carry;
    unsigned int address;
    unsigned char source_byte;
    __asm {
        push ebp
        mov ebp, ebx
        mov ebx, g_triangleSpanWorkspaceATextureWord
        mov bx, bp
        mov dl, byte ptr g_triangleSpanWorkspaceAByteStep
        mov ebp, g_triangleSpanWorkspaceAPackedStep
        sub esi, 4
        js short span_raw_clipped_tail
span_raw_clipped_quad:
        add ecx, ebp
        mov bh, ch
        adc bl, dl
        add ecx, ebp
        mov al, byte ptr [ebx]
        mov bh, ch
        adc bl, dl
        add ecx, ebp
        mov ah, byte ptr [ebx]
        mov bh, ch
        adc bl, dl
        bswap eax
        add ecx, ebp
        mov ah, byte ptr [ebx]
        mov bh, ch
        adc bl, dl
        mov al, byte ptr [ebx]
        mov dword ptr [edi + esi], eax
        sub esi, 4
        jns short span_raw_clipped_quad
span_raw_clipped_tail:
        add esi, 3
        js short span_raw_clipped_done
span_raw_clipped_byte:
        add ecx, ebp
        mov bh, ch
        adc bl, dl
        mov al, byte ptr [ebx]
        mov byte ptr [edi + esi], al
        dec esi
        jns short span_raw_clipped_byte
span_raw_clipped_done:
        pop ebp
        ret
    }
}

/* @original Gfx_DrawWorkspaceAClippedTriangleSpan (IGN_WIN.EXE @ 0x0045D820, unknown original source)
 * @fidelity EXACT
 */
void Gfx_DrawWorkspaceAClippedTriangleSpan(unsigned char *destination, int count,
        unsigned int packed_uv, unsigned int integer_u)
{
    __asm {
        mov edi, destination
        mov esi, count
        mov ecx, packed_uv
        mov ebx, integer_u
        call Gfx_DrawWorkspaceAClippedTriangleSpanCore
    }
}

/* @original Gfx_ComputeWorkspaceATriangleSlope (IGN_WIN.EXE @ 0x0045E5D0, unknown original source)
 * @fidelity EXACT
 */
/* This sibling uses memory-first CMP / JG on equal Y. Preserve its distinct
 * flags and the original wrapped numerator / signed IDIV, with the same documented
 * assembly exception and unchanged C2 local-declaration context.
 */
__declspec(naked)
int Gfx_ComputeWorkspaceATriangleSlope(int x0, int y0, int x1, int y1)
{
    unsigned int numerator_word;
    unsigned int denominator_word;
    __asm {
        mov edx, [esp + 16]
        push esi
        mov esi, [esp + 12]
        cmp edx, esi
        jne slope_divide
        mov ecx, [esp + 16]
        mov eax, 80010000h
        cmp [esp + 8], ecx
        jg slope_done
        pop esi
        mov eax, 7fff0000h
        ret
    slope_divide:
        mov eax, [esp + 8]
        sub esi, edx
        sub eax, [esp + 16]
        shl eax, 8
        cdq
        idiv esi
    slope_done:
        pop esi
        ret
    }
}

extern volatile GfxTriangleEdgePacket g_triangleWorkspaceAOrdinaryPacket;
extern const unsigned char *volatile g_triangleWorkspaceARasterTexture;
extern volatile unsigned int g_triangleWorkspaceARasterCursor;
extern volatile int g_triangleWorkspaceARasterMinimumX;
extern volatile int g_triangleWorkspaceARasterMaximumX;
extern volatile GfxTriangleEdgePacket g_triangleWorkspaceAClippedPacket;

/* @original Gfx_RasterizeWorkspaceATriangle (IGN_WIN.EXE @ 0x0045D8A0, unknown original source)
 * @fidelity EXACT
 * Assembly exception: native helper registers, flags, stack/slot borrowing
 * and live shared-state/row publication; windows_renderer_triangle_native_matching.md.
 */
__declspec(naked)
void Gfx_RasterizeWorkspaceATriangle(const GfxTexturedTrianglePacket *packet)
{
    const volatile GfxTexturedTrianglePacket *input;
    int x_start;
    int y_start;
    int x_end;
    int y_end;
    volatile int comparison;
    volatile int bound;
    unsigned int u_start;
    unsigned int v_start;
    unsigned int u_end;
    unsigned int v_end;
    unsigned int texture_word;
    unsigned int gradient_u;
    unsigned int gradient_v;
    int long_slope;
    int short_slope;
    volatile GfxTriangleEdgeBufferHeader *output;
    volatile GfxTriangleSpanEdgeRecord *left_record;
    volatile GfxTriangleSpanEdgeRecord *right_record;
    unsigned int left_base;
    unsigned int right_base;
    unsigned int left_offset;
    unsigned int right_offset;
    unsigned int processed_rows;
    int count;
    int left_x;
    int right_x;
    unsigned int texture_u;
    unsigned int texture_v;
    unsigned int integer_u;
    unsigned int packed_uv;
    unsigned int span_count;
    unsigned int destination;
    unsigned int stride;
    unsigned int frame_word;
    __asm {
        mov ecx, dword ptr [esp + 4]
        push ebx
        push esi
        push edi
        push ebp
        mov eax, dword ptr [ecx + 4]
        mov dword ptr [g_triangleVertices], eax
        mov edx, dword ptr [ecx + 8]
        mov dword ptr [g_triangleVertices + 4], edx
        mov ebx, dword ptr [ecx + 0ch]
        mov dword ptr [g_triangleVertices + 8], ebx
        mov eax, dword ptr [ecx + 10h]
        mov dword ptr [g_triangleVertices + 12], eax
        mov edx, dword ptr [ecx + 14h]
        mov dword ptr [g_triangleVertices + 16], edx
        mov ebx, dword ptr [ecx + 18h]
        mov dword ptr [g_triangleVertices + 20], ebx
        mov eax, dword ptr [ecx + 1ch]
        mov dword ptr [g_triangleVertices + 24], eax
        mov edx, dword ptr [ecx + 20h]
        mov dword ptr [g_triangleVertices + 28], edx
        mov ebx, dword ptr [ecx + 24h]
        mov dword ptr [g_triangleVertices + 32], ebx
        mov eax, dword ptr [ecx + 28h]
        mov dword ptr [g_triangleVertices + 36], eax
        mov edx, dword ptr [ecx + 2ch]
        mov dword ptr [g_triangleVertices + 40], edx
        mov edx, dword ptr [g_triangleViewportFramebuffer]
        mov ebx, dword ptr [ecx + 30h]
        mov dword ptr [g_triangleVertices + 44], ebx
        mov ebx, dword ptr [g_triangleVertices]
        mov eax, dword ptr [ecx + 34h]
        cmp dword ptr [g_triangleVertices + 8], ebx
        mov dword ptr [g_triangleWorkspaceARasterTexture], eax
        mov dword ptr [g_triangleWorkspaceARasterCursor], edx
        jge short Gfx_RasterizeWorkspaceATriangle_branch_a0
        mov edx, dword ptr [g_triangleVertices + 8]
        mov dword ptr [g_triangleWorkspaceARasterMaximumX], ebx
        jmp short Gfx_RasterizeWorkspaceATriangle_branch_b0
    }
Gfx_RasterizeWorkspaceATriangle_branch_a0:
    __asm {
        mov eax, dword ptr [g_triangleVertices + 8]
        mov edx, dword ptr [g_triangleVertices]
        mov dword ptr [g_triangleWorkspaceARasterMaximumX], eax
    }
Gfx_RasterizeWorkspaceATriangle_branch_b0:
    __asm {
        mov eax, dword ptr [g_triangleWorkspaceARasterMaximumX]
        mov dword ptr [g_triangleWorkspaceARasterMinimumX], edx
        cmp dword ptr [g_triangleVertices + 16], eax
        mov eax, dword ptr [g_triangleVertices + 16]
        jle short Gfx_RasterizeWorkspaceATriangle_branch_cf
        mov dword ptr [g_triangleWorkspaceARasterMaximumX], eax
        jmp short Gfx_RasterizeWorkspaceATriangle_branch_dc
    }
Gfx_RasterizeWorkspaceATriangle_branch_cf:
    __asm {
        cmp dword ptr [g_triangleWorkspaceARasterMinimumX], eax
        jle short Gfx_RasterizeWorkspaceATriangle_branch_dc
        mov dword ptr [g_triangleWorkspaceARasterMinimumX], eax
    }
Gfx_RasterizeWorkspaceATriangle_branch_dc:
    __asm {
        mov eax, dword ptr [g_triangleVertices + 20]
        cmp dword ptr [g_triangleVertices + 4], eax
        jle short Gfx_RasterizeWorkspaceATriangle_branch_13e
        mov edx, dword ptr [g_triangleVertices + 4]
        mov ebx, dword ptr [g_triangleVertices + 44]
        mov ebp, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleVertices + 20], edx
        mov edx, dword ptr [g_triangleVertices]
        mov dword ptr [g_triangleVertices + 4], eax
        mov eax, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleVertices + 16], edx
        mov dword ptr [g_triangleVertices + 44], eax
        mov dword ptr [g_triangleVertices + 28], ebx
        mov eax, dword ptr [g_triangleVertices + 40]
        mov ebx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleVertices], ebp
        mov dword ptr [g_triangleVertices + 40], ebx
        mov dword ptr [g_triangleVertices + 24], eax
    }
Gfx_RasterizeWorkspaceATriangle_branch_13e:
    __asm {
        mov eax, dword ptr [g_triangleVertices + 12]
        cmp dword ptr [g_triangleVertices + 4], eax
        jle short Gfx_RasterizeWorkspaceATriangle_branch_1a2
        mov edx, dword ptr [g_triangleVertices + 4]
        mov ebx, dword ptr [g_triangleVertices + 36]
        mov ebp, dword ptr [g_triangleVertices + 8]
        mov dword ptr [g_triangleVertices + 12], edx
        mov edx, dword ptr [g_triangleVertices]
        mov dword ptr [g_triangleVertices + 4], eax
        mov eax, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleVertices + 8], edx
        mov dword ptr [g_triangleVertices + 36], eax
        mov dword ptr [g_triangleVertices + 28], ebx
        mov eax, dword ptr [g_triangleVertices + 32]
        mov ebx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleVertices], ebp
        mov dword ptr [g_triangleVertices + 32], ebx
        mov dword ptr [g_triangleVertices + 24], eax
        jmp short Gfx_RasterizeWorkspaceATriangle_branch_204
    }
Gfx_RasterizeWorkspaceATriangle_branch_1a2:
    __asm {
        mov eax, dword ptr [g_triangleVertices + 12]
        cmp dword ptr [g_triangleVertices + 20], eax
        jge short Gfx_RasterizeWorkspaceATriangle_branch_204
        mov edx, dword ptr [g_triangleVertices + 20]
        mov ebx, dword ptr [g_triangleVertices + 36]
        mov ebp, dword ptr [g_triangleVertices + 8]
        mov dword ptr [g_triangleVertices + 12], edx
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleVertices + 20], eax
        mov eax, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleVertices + 8], edx
        mov dword ptr [g_triangleVertices + 36], eax
        mov dword ptr [g_triangleVertices + 44], ebx
        mov eax, dword ptr [g_triangleVertices + 32]
        mov ebx, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleVertices + 16], ebp
        mov dword ptr [g_triangleVertices + 32], ebx
        mov dword ptr [g_triangleVertices + 40], eax
    }
Gfx_RasterizeWorkspaceATriangle_branch_204:
    __asm {
        mov eax, dword ptr [g_triangleViewportState]
        cmp dword ptr [g_triangleVertices + 4], eax
        jge short Gfx_RasterizeWorkspaceATriangle_branch_21f
        push ecx
        call Gfx_RasterizeWorkspaceAClippedTriangle
        add esp, 4
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
Gfx_RasterizeWorkspaceATriangle_branch_21f:
    __asm {
        mov eax, dword ptr [g_triangleViewportState + 20]
        cmp dword ptr [g_triangleVertices + 20], eax
        jle short Gfx_RasterizeWorkspaceATriangle_branch_23a
        push ecx
        call Gfx_RasterizeWorkspaceAClippedTriangle
        add esp, 4
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
Gfx_RasterizeWorkspaceATriangle_branch_23a:
    __asm {
        mov eax, dword ptr [g_triangleViewportState + 32]
        cmp dword ptr [g_triangleWorkspaceARasterMaximumX], eax
        jle short Gfx_RasterizeWorkspaceATriangle_branch_255
        push ecx
        call Gfx_RasterizeWorkspaceAClippedTriangle
        add esp, 4
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
Gfx_RasterizeWorkspaceATriangle_branch_255:
    __asm {
        mov eax, dword ptr [g_triangleWorkspaceARasterMinimumX]
        cmp dword ptr [g_triangleViewportState + 28], eax
        jle short Gfx_RasterizeWorkspaceATriangle_branch_270
        push ecx
        call Gfx_RasterizeWorkspaceAClippedTriangle
        add esp, 4
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
Gfx_RasterizeWorkspaceATriangle_branch_270:
    __asm {
        call Gfx_ComputeTriangleGradients
        mov eax, dword ptr [g_triangleWorkspaceARasterTexture]
        mov ecx, dword ptr [g_triangleTextureGradients]
        push eax
        mov edx, dword ptr [g_triangleTextureGradients + 4]
        push ecx
        push edx
        call Gfx_SetWorkspaceATriangleSpanState
        add esp, 0ch
        mov ecx, dword ptr [g_triangleVertices + 20]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov eax, dword ptr [g_triangleVertices + 4]
        push ecx
        push edx
        push eax
        mov ecx, dword ptr [g_triangleVertices]
        push ecx
        call Gfx_ComputeWorkspaceATriangleSlope
        add esp, 10h
        mov esi, eax
        mov ecx, dword ptr [g_triangleVertices + 12]
        mov eax, dword ptr [g_triangleVertices + 8]
        push ecx
        mov edx, dword ptr [g_triangleVertices + 4]
        push eax
        mov ecx, dword ptr [g_triangleVertices]
        push edx
        push ecx
        call Gfx_ComputeWorkspaceATriangleSlope
        add esp, 10h
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 8]
        cmp esi, eax
        mov eax, dword ptr [g_triangleVertices]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket], eax
        mov eax, dword ptr [g_triangleVertices + 12]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 32]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 36]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 20], edx
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 24], eax
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 28], ecx
        jle Gfx_RasterizeWorkspaceATriangle_branch_526
        mov ebx, dword ptr [g_spriteWorkspaceABuffer0]
        mov esi, offset g_triangleWorkspaceAOrdinaryPacket
        call Gfx_BuildRawTriangleEdge
        mov eax, dword ptr [g_triangleVertices]
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 20], edx
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 24], eax
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceABuffer1]
        mov esi, offset g_triangleWorkspaceAOrdinaryPacket
        call Gfx_BuildCorrectedTriangleEdge
        mov eax, dword ptr [g_triangleVertices + 8]
        mov ecx, dword ptr [g_triangleVertices + 12]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 32]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 36]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 20], edx
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 24], eax
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceABuffer2]
        mov esi, offset g_triangleWorkspaceAOrdinaryPacket
        call Gfx_BuildRawTriangleEdge
        mov eax, dword ptr [g_spriteWorkspaceABuffer0]
        xor esi, esi
        mov eax, dword ptr [eax]
        imul eax, dword ptr [g_triangleViewportState + 24]
        add dword ptr [g_triangleWorkspaceARasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceABuffer0]
        cmp dword ptr [eax + 4], esi
        jle short Gfx_RasterizeWorkspaceATriangle_branch_4a1
        xor edi, edi
    }
Gfx_RasterizeWorkspaceATriangle_branch_441:
    __asm {
        mov ebp, dword ptr [g_spriteWorkspaceABuffer0]
        mov ebx, dword ptr [g_spriteWorkspaceABuffer1]
        add ebp, edi
        add ebx, edi
        add ebp, 8
        add edi, 0ch
        mov edx, dword ptr [ebx + 0ch]
        push ebp
        mov ecx, dword ptr [ebp + 8]
        mov eax, edx
        sar eax, 8
        inc esi
        shl edx, 18h
        push eax
        mov eax, dword ptr [ebx + 8]
        and eax, 0ffffh
        add eax, edx
        push eax
        mov eax, dword ptr [ebx + 10h]
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleWorkspaceARasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawWorkspaceATriangleSpan
        add esp, 14h
        mov ecx, dword ptr [g_triangleViewportState + 24]
        mov eax, dword ptr [g_spriteWorkspaceABuffer0]
        add dword ptr [g_triangleWorkspaceARasterCursor], ecx
        cmp dword ptr [eax + 4], esi
        jg short Gfx_RasterizeWorkspaceATriangle_branch_441
    }
Gfx_RasterizeWorkspaceATriangle_branch_4a1:
    __asm {
        xor edi, edi
        mov eax, dword ptr [g_spriteWorkspaceABuffer2]
        cmp dword ptr [eax + 4], edi
        jle Gfx_RasterizeWorkspaceATriangle_branch_708
        lea eax, [esi + esi*2]
        xor esi, esi
        lea ebx, [eax*4]
    }
Gfx_RasterizeWorkspaceATriangle_branch_4bd:
    __asm {
        mov edx, dword ptr [g_spriteWorkspaceABuffer2]
        mov ebp, dword ptr [g_spriteWorkspaceABuffer1]
        add edx, esi
        add ebp, ebx
        add edx, 8
        add ebx, 0ch
        mov eax, dword ptr [ebp + 0ch]
        push edx
        mov ecx, dword ptr [edx + 8]
        add esi, 0ch
        mov edx, eax
        inc edi
        sar edx, 8
        shl eax, 18h
        push edx
        mov edx, dword ptr [ebp + 8]
        and edx, 0ffffh
        add edx, eax
        mov eax, dword ptr [ebp + 10h]
        push edx
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleWorkspaceARasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawWorkspaceATriangleSpan
        add esp, 14h
        mov ecx, dword ptr [g_triangleViewportState + 24]
        mov eax, dword ptr [g_spriteWorkspaceABuffer2]
        add dword ptr [g_triangleWorkspaceARasterCursor], ecx
        cmp dword ptr [eax + 4], edi
        jg short Gfx_RasterizeWorkspaceATriangle_branch_4bd
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
Gfx_RasterizeWorkspaceATriangle_branch_526:
    __asm {
        mov ebx, dword ptr [g_spriteWorkspaceABuffer0]
        mov esi, offset g_triangleWorkspaceAOrdinaryPacket
        call Gfx_BuildCorrectedTriangleEdge
        mov eax, dword ptr [g_triangleVertices]
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 20], edx
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 24], eax
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceABuffer1]
        mov esi, offset g_triangleWorkspaceAOrdinaryPacket
        call Gfx_BuildRawTriangleEdge
        mov eax, dword ptr [g_triangleVertices + 8]
        mov ecx, dword ptr [g_triangleVertices + 12]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 32]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 36]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 20], edx
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 24], eax
        mov dword ptr [g_triangleWorkspaceAOrdinaryPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceABuffer2]
        mov esi, offset g_triangleWorkspaceAOrdinaryPacket
        call Gfx_BuildCorrectedTriangleEdge
        mov eax, dword ptr [g_spriteWorkspaceABuffer1]
        xor esi, esi
        xor edi, edi
        mov eax, dword ptr [eax]
        imul eax, dword ptr [g_triangleViewportState + 24]
        add dword ptr [g_triangleWorkspaceARasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceABuffer0]
        cmp dword ptr [eax + 4], esi
        jle short Gfx_RasterizeWorkspaceATriangle_branch_68c
    }
Gfx_RasterizeWorkspaceATriangle_branch_62c:
    __asm {
        mov ebp, dword ptr [g_spriteWorkspaceABuffer1]
        mov ebx, dword ptr [g_spriteWorkspaceABuffer0]
        add ebp, esi
        add ebx, esi
        add ebp, 8
        add esi, 0ch
        mov edx, dword ptr [ebx + 0ch]
        push ebp
        mov ecx, dword ptr [ebp + 8]
        mov eax, edx
        sar eax, 8
        inc edi
        shl edx, 18h
        push eax
        mov eax, dword ptr [ebx + 8]
        and eax, 0ffffh
        add eax, edx
        push eax
        mov eax, dword ptr [ebx + 10h]
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleWorkspaceARasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawWorkspaceATriangleSpan
        add esp, 14h
        mov ecx, dword ptr [g_triangleViewportState + 24]
        mov eax, dword ptr [g_spriteWorkspaceABuffer0]
        add dword ptr [g_triangleWorkspaceARasterCursor], ecx
        cmp dword ptr [eax + 4], edi
        jg short Gfx_RasterizeWorkspaceATriangle_branch_62c
    }
Gfx_RasterizeWorkspaceATriangle_branch_68c:
    __asm {
        mov eax, dword ptr [g_spriteWorkspaceABuffer2]
        xor esi, esi
        xor ebx, ebx
        cmp dword ptr [eax + 4], esi
        jle short Gfx_RasterizeWorkspaceATriangle_branch_708
        lea eax, [edi + edi*2]
        lea edi, [eax*4]
    }
Gfx_RasterizeWorkspaceATriangle_branch_6a4:
    __asm {
        mov edx, dword ptr [g_spriteWorkspaceABuffer1]
        mov ebp, dword ptr [g_spriteWorkspaceABuffer2]
        add edx, edi
        add ebp, esi
        add edx, 8
        add edi, 0ch
        mov eax, dword ptr [ebp + 0ch]
        push edx
        mov ecx, dword ptr [edx + 8]
        add esi, 0ch
        mov edx, eax
        inc ebx
        sar edx, 8
        shl eax, 18h
        push edx
        mov edx, dword ptr [ebp + 8]
        and edx, 0ffffh
        add edx, eax
        mov eax, dword ptr [ebp + 10h]
        push edx
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleWorkspaceARasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawWorkspaceATriangleSpan
        add esp, 14h
        mov ecx, dword ptr [g_triangleViewportState + 24]
        mov eax, dword ptr [g_spriteWorkspaceABuffer2]
        add dword ptr [g_triangleWorkspaceARasterCursor], ecx
        cmp dword ptr [eax + 4], ebx
        jg short Gfx_RasterizeWorkspaceATriangle_branch_6a4
    }
Gfx_RasterizeWorkspaceATriangle_branch_708:
    __asm {
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* @original Gfx_RasterizeWorkspaceAClippedTriangle (IGN_WIN.EXE @ 0x0045DFB0, unknown original source)
 * @fidelity EXACT
 * Assembly exception: native helper registers, flags, stack/slot borrowing
 * and live shared-state/row publication; windows_renderer_triangle_native_matching.md.
 */
__declspec(naked)
void Gfx_RasterizeWorkspaceAClippedTriangle(const GfxTexturedTrianglePacket *packet)
{
    const volatile GfxTexturedTrianglePacket *input;
    int x_start;
    int y_start;
    int x_end;
    int y_end;
    volatile int comparison;
    volatile int bound;
    unsigned int u_start;
    unsigned int v_start;
    unsigned int u_end;
    unsigned int v_end;
    unsigned int texture_word;
    unsigned int gradient_u;
    unsigned int gradient_v;
    int long_slope;
    int short_slope;
    volatile GfxTriangleEdgeBufferHeader *output;
    volatile GfxTriangleSpanEdgeRecord *left_record;
    volatile GfxTriangleSpanEdgeRecord *right_record;
    unsigned int left_base;
    unsigned int right_base;
    unsigned int left_offset;
    unsigned int right_offset;
    unsigned int processed_rows;
    int count;
    int left_x;
    int right_x;
    unsigned int texture_u;
    unsigned int texture_v;
    unsigned int integer_u;
    unsigned int packed_uv;
    unsigned int span_count;
    unsigned int destination;
    unsigned int stride;
    int clip_left;
    (void)input;
    __asm {
        push ebx
        mov eax, dword ptr [g_triangleViewportState]
        push esi
        cmp dword ptr [g_triangleVertices + 20], eax
        push edi
        push ebp
        jl Gfx_RasterizeWorkspaceAClippedTriangle_branch_614
        mov eax, dword ptr [g_triangleViewportState + 20]
        cmp dword ptr [g_triangleVertices + 4], eax
        jg Gfx_RasterizeWorkspaceAClippedTriangle_branch_614
        mov eax, dword ptr [g_triangleViewportState + 32]
        cmp dword ptr [g_triangleWorkspaceARasterMinimumX], eax
        jg Gfx_RasterizeWorkspaceAClippedTriangle_branch_614
        mov eax, dword ptr [g_triangleWorkspaceARasterMaximumX]
        cmp dword ptr [g_triangleViewportState + 28], eax
        jg Gfx_RasterizeWorkspaceAClippedTriangle_branch_614
        call Gfx_ComputeTriangleGradients
        mov eax, dword ptr [g_triangleWorkspaceARasterTexture]
        mov ecx, dword ptr [g_triangleTextureGradients]
        push eax
        mov edx, dword ptr [g_triangleTextureGradients + 4]
        push ecx
        push edx
        call Gfx_SetWorkspaceATriangleSpanState
        add esp, 0ch
        mov ecx, dword ptr [g_triangleVertices + 20]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov eax, dword ptr [g_triangleVertices + 12]
        push ecx
        push edx
        push eax
        mov ecx, dword ptr [g_triangleVertices + 8]
        push ecx
        call Gfx_ComputeWorkspaceATriangleSlope
        add esp, 10h
        mov esi, eax
        mov ecx, dword ptr [g_triangleVertices + 12]
        mov eax, dword ptr [g_triangleVertices + 8]
        push ecx
        mov edx, dword ptr [g_triangleVertices + 4]
        push eax
        mov ecx, dword ptr [g_triangleVertices]
        push edx
        push ecx
        call Gfx_ComputeWorkspaceATriangleSlope
        add esp, 10h
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 8]
        cmp esi, eax
        mov eax, dword ptr [g_triangleVertices]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleWorkspaceAClippedPacket], eax
        mov eax, dword ptr [g_triangleVertices + 12]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 32]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 36]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 20], edx
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 24], eax
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 28], ecx
        jle Gfx_RasterizeWorkspaceAClippedTriangle_branch_396
        mov ebx, dword ptr [g_spriteWorkspaceABuffer0]
        mov esi, offset g_triangleWorkspaceAClippedPacket
        call Gfx_BuildClippedRawTriangleEdge
        mov eax, dword ptr [g_triangleVertices]
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleWorkspaceAClippedPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 20], edx
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 24], eax
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceABuffer1]
        mov esi, offset g_triangleWorkspaceAClippedPacket
        call Gfx_BuildClippedCorrectedTriangleEdge
        mov eax, dword ptr [g_triangleVertices + 8]
        mov ecx, dword ptr [g_triangleVertices + 12]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleWorkspaceAClippedPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 32]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 36]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 20], edx
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 24], eax
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceABuffer2]
        mov esi, offset g_triangleWorkspaceAClippedPacket
        call Gfx_BuildClippedRawTriangleEdge
        mov eax, dword ptr [g_spriteWorkspaceABuffer0]
        xor esi, esi
        mov eax, dword ptr [eax]
        imul eax, dword ptr [g_triangleViewportState + 24]
        add dword ptr [g_triangleWorkspaceARasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceABuffer0]
        cmp dword ptr [eax + 4], esi
        jle Gfx_RasterizeWorkspaceAClippedTriangle_branch_2c7
        xor edi, edi
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_21d:
    __asm {
        mov ebp, dword ptr [g_spriteWorkspaceABuffer0]
        add ebp, edi
        mov ecx, dword ptr [ebp + 10h]
        cmp dword ptr [g_triangleViewportState + 16], ecx
        jle short Gfx_RasterizeWorkspaceAClippedTriangle_branch_26f
        mov edx, dword ptr [g_spriteWorkspaceABuffer1]
        add edx, edi
        mov ecx, dword ptr [edx + 0ch]
        mov eax, ecx
        sar eax, 8
        shl ecx, 18h
        push eax
        mov eax, dword ptr [edx + 8]
        and eax, 0ffffh
        add eax, ecx
        push eax
        mov eax, dword ptr [edx + 10h]
        sub eax, dword ptr [g_triangleViewportState + 16]
        push eax
        mov eax, dword ptr [g_triangleViewportState + 16]
        add eax, dword ptr [g_triangleWorkspaceARasterCursor]
        push eax
        call Gfx_DrawWorkspaceAClippedTriangleSpan
        add esp, 10h
        jmp short Gfx_RasterizeWorkspaceAClippedTriangle_branch_2aa
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_26f:
    __asm {
        mov ebx, dword ptr [g_spriteWorkspaceABuffer1]
        add ebp, 8
        add ebx, edi
        push ebp
        mov edx, dword ptr [ebx + 0ch]
        mov eax, edx
        sar eax, 8
        shl edx, 18h
        push eax
        mov eax, dword ptr [ebx + 8]
        and eax, 0ffffh
        add eax, edx
        push eax
        mov eax, dword ptr [ebx + 10h]
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleWorkspaceARasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawWorkspaceATriangleSpan
        add esp, 14h
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_2aa:
    __asm {
        mov eax, dword ptr [g_triangleViewportState + 24]
        add edi, 0ch
        inc esi
        add dword ptr [g_triangleWorkspaceARasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceABuffer0]
        cmp dword ptr [eax + 4], esi
        jg Gfx_RasterizeWorkspaceAClippedTriangle_branch_21d
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_2c7:
    __asm {
        xor edi, edi
        mov eax, dword ptr [g_spriteWorkspaceABuffer2]
        cmp dword ptr [eax + 4], edi
        jle Gfx_RasterizeWorkspaceAClippedTriangle_branch_614
        lea eax, [esi + esi*2]
        xor esi, esi
        lea ebx, [eax*4]
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_2e3:
    __asm {
        mov edx, dword ptr [g_spriteWorkspaceABuffer2]
        add edx, esi
        mov ecx, dword ptr [edx + 10h]
        cmp dword ptr [g_triangleViewportState + 16], ecx
        jle short Gfx_RasterizeWorkspaceAClippedTriangle_branch_335
        mov ecx, dword ptr [g_spriteWorkspaceABuffer1]
        add ecx, ebx
        mov edx, dword ptr [ecx + 0ch]
        mov eax, edx
        sar eax, 8
        shl edx, 18h
        push eax
        mov eax, dword ptr [ecx + 8]
        and eax, 0ffffh
        add eax, edx
        push eax
        mov eax, dword ptr [ecx + 10h]
        sub eax, dword ptr [g_triangleViewportState + 16]
        push eax
        mov eax, dword ptr [g_triangleViewportState + 16]
        add eax, dword ptr [g_triangleWorkspaceARasterCursor]
        push eax
        call Gfx_DrawWorkspaceAClippedTriangleSpan
        add esp, 10h
        jmp short Gfx_RasterizeWorkspaceAClippedTriangle_branch_371
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_335:
    __asm {
        mov ebp, dword ptr [g_spriteWorkspaceABuffer1]
        add edx, 8
        add ebp, ebx
        push edx
        mov eax, dword ptr [ebp + 0ch]
        mov edx, eax
        sar edx, 8
        shl eax, 18h
        push edx
        mov edx, dword ptr [ebp + 8]
        and edx, 0ffffh
        add edx, eax
        mov eax, dword ptr [ebp + 10h]
        push edx
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleWorkspaceARasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawWorkspaceATriangleSpan
        add esp, 14h
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_371:
    __asm {
        mov eax, dword ptr [g_triangleViewportState + 24]
        add ebx, 0ch
        add dword ptr [g_triangleWorkspaceARasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceABuffer2]
        add esi, 0ch
        inc edi
        cmp dword ptr [eax + 4], edi
        jg Gfx_RasterizeWorkspaceAClippedTriangle_branch_2e3
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_396:
    __asm {
        mov ebx, dword ptr [g_spriteWorkspaceABuffer0]
        mov esi, offset g_triangleWorkspaceAClippedPacket
        call Gfx_BuildClippedCorrectedTriangleEdge
        mov eax, dword ptr [g_triangleVertices]
        mov ecx, dword ptr [g_triangleVertices + 4]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleWorkspaceAClippedPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 24]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 28]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 20], edx
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 24], eax
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceABuffer1]
        mov esi, offset g_triangleWorkspaceAClippedPacket
        call Gfx_BuildClippedRawTriangleEdge
        mov eax, dword ptr [g_triangleVertices + 8]
        mov ecx, dword ptr [g_triangleVertices + 12]
        mov edx, dword ptr [g_triangleVertices + 16]
        mov dword ptr [g_triangleWorkspaceAClippedPacket], eax
        mov eax, dword ptr [g_triangleVertices + 20]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 4], ecx
        mov ecx, dword ptr [g_triangleVertices + 32]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 8], edx
        mov edx, dword ptr [g_triangleVertices + 36]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 12], eax
        mov eax, dword ptr [g_triangleVertices + 40]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 16], ecx
        mov ecx, dword ptr [g_triangleVertices + 44]
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 20], edx
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 24], eax
        mov dword ptr [g_triangleWorkspaceAClippedPacket + 28], ecx
        mov ebx, dword ptr [g_spriteWorkspaceABuffer2]
        mov esi, offset g_triangleWorkspaceAClippedPacket
        call Gfx_BuildClippedCorrectedTriangleEdge
        mov eax, dword ptr [g_spriteWorkspaceABuffer1]
        xor esi, esi
        xor edi, edi
        mov eax, dword ptr [eax]
        imul eax, dword ptr [g_triangleViewportState + 24]
        add dword ptr [g_triangleWorkspaceARasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceABuffer0]
        cmp dword ptr [eax + 4], esi
        jle Gfx_RasterizeWorkspaceAClippedTriangle_branch_54a
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_4a0:
    __asm {
        mov ebp, dword ptr [g_spriteWorkspaceABuffer1]
        add ebp, esi
        mov ecx, dword ptr [ebp + 10h]
        cmp dword ptr [g_triangleViewportState + 16], ecx
        jle short Gfx_RasterizeWorkspaceAClippedTriangle_branch_4f2
        mov edx, dword ptr [g_spriteWorkspaceABuffer0]
        add edx, esi
        mov ecx, dword ptr [edx + 0ch]
        mov eax, ecx
        sar eax, 8
        shl ecx, 18h
        push eax
        mov eax, dword ptr [edx + 8]
        and eax, 0ffffh
        add eax, ecx
        push eax
        mov eax, dword ptr [edx + 10h]
        sub eax, dword ptr [g_triangleViewportState + 16]
        push eax
        mov eax, dword ptr [g_triangleViewportState + 16]
        add eax, dword ptr [g_triangleWorkspaceARasterCursor]
        push eax
        call Gfx_DrawWorkspaceAClippedTriangleSpan
        add esp, 10h
        jmp short Gfx_RasterizeWorkspaceAClippedTriangle_branch_52d
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_4f2:
    __asm {
        mov ebx, dword ptr [g_spriteWorkspaceABuffer0]
        add ebp, 8
        add ebx, esi
        push ebp
        mov edx, dword ptr [ebx + 0ch]
        mov eax, edx
        sar eax, 8
        shl edx, 18h
        push eax
        mov eax, dword ptr [ebx + 8]
        and eax, 0ffffh
        add eax, edx
        push eax
        mov eax, dword ptr [ebx + 10h]
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleWorkspaceARasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawWorkspaceATriangleSpan
        add esp, 14h
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_52d:
    __asm {
        mov eax, dword ptr [g_triangleViewportState + 24]
        add esi, 0ch
        inc edi
        add dword ptr [g_triangleWorkspaceARasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceABuffer0]
        cmp dword ptr [eax + 4], edi
        jg Gfx_RasterizeWorkspaceAClippedTriangle_branch_4a0
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_54a:
    __asm {
        mov eax, dword ptr [g_spriteWorkspaceABuffer2]
        xor esi, esi
        xor ebx, ebx
        cmp dword ptr [eax + 4], esi
        jle Gfx_RasterizeWorkspaceAClippedTriangle_branch_614
        lea eax, [edi + edi*2]
        lea edi, [eax*4]
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_566:
    __asm {
        mov edx, dword ptr [g_spriteWorkspaceABuffer1]
        add edx, edi
        mov ecx, dword ptr [edx + 10h]
        cmp dword ptr [g_triangleViewportState + 16], ecx
        jle short Gfx_RasterizeWorkspaceAClippedTriangle_branch_5b8
        mov edx, dword ptr [g_spriteWorkspaceABuffer2]
        add edx, esi
        mov ecx, dword ptr [edx + 0ch]
        mov eax, ecx
        sar eax, 8
        shl ecx, 18h
        push eax
        mov eax, dword ptr [edx + 8]
        and eax, 0ffffh
        add eax, ecx
        push eax
        mov eax, dword ptr [edx + 10h]
        sub eax, dword ptr [g_triangleViewportState + 16]
        push eax
        mov eax, dword ptr [g_triangleViewportState + 16]
        add eax, dword ptr [g_triangleWorkspaceARasterCursor]
        push eax
        call Gfx_DrawWorkspaceAClippedTriangleSpan
        add esp, 10h
        jmp short Gfx_RasterizeWorkspaceAClippedTriangle_branch_5f4
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_5b8:
    __asm {
        mov ebp, dword ptr [g_spriteWorkspaceABuffer2]
        add edx, 8
        add ebp, esi
        push edx
        mov eax, dword ptr [ebp + 0ch]
        mov edx, eax
        sar edx, 8
        shl eax, 18h
        push edx
        mov edx, dword ptr [ebp + 8]
        and edx, 0ffffh
        add edx, eax
        mov eax, dword ptr [ebp + 10h]
        push edx
        sub eax, ecx
        dec eax
        push eax
        mov eax, dword ptr [g_triangleWorkspaceARasterCursor]
        add eax, ecx
        inc eax
        push eax
        call Gfx_DrawWorkspaceATriangleSpan
        add esp, 14h
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_5f4:
    __asm {
        mov eax, dword ptr [g_triangleViewportState + 24]
        add edi, 0ch
        add dword ptr [g_triangleWorkspaceARasterCursor], eax
        mov eax, dword ptr [g_spriteWorkspaceABuffer2]
        add esi, 0ch
        inc ebx
        cmp dword ptr [eax + 4], ebx
        jg Gfx_RasterizeWorkspaceAClippedTriangle_branch_566
    }
Gfx_RasterizeWorkspaceAClippedTriangle_branch_614:
    __asm {
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

extern volatile int g_viewDistance; /* VA 0x004C4E5C */

/* @original Gfx_SetViewDistance (IGN_WIN.EXE @ 0x00410D70, renderer.c)
 * @fidelity EXACT
 */
int Gfx_SetViewDistance(int dist) {
    g_viewDistance = dist;
    return 1;
}

/* Native adapter field views from the authenticated Windows access offsets. */
typedef char GfxAdapterNativeIntSize[(sizeof(int) == 4) ? 1 : -1];
typedef char GfxAdapterNativePointerSize[(sizeof(void *) == 4) ? 1 : -1];
typedef char GfxAdapterSprite_width[(offsetof(GfxSpriteState, width) == 0) ? 1 : -1];
typedef char GfxAdapterSprite_height[(offsetof(GfxSpriteState, height) == 4) ? 1 : -1];
typedef char GfxAdapterSprite_option[(offsetof(GfxSpriteState, option) == 8) ? 1 : -1];
typedef char GfxAdapterSprite_clip_left[(offsetof(GfxSpriteState, clip_left) == 12) ? 1 : -1];
typedef char GfxAdapterSprite_clip_top[(offsetof(GfxSpriteState, clip_top) == 16) ? 1 : -1];
typedef char GfxAdapterSprite_clip_right[(offsetof(GfxSpriteState, clip_right) == 20) ? 1 : -1];
typedef char GfxAdapterSprite_clip_bottom[(offsetof(GfxSpriteState, clip_bottom) == 24) ? 1 : -1];
typedef char GfxAdapterSprite_stride[(offsetof(GfxSpriteState, stride) == 28) ? 1 : -1];
typedef char GfxAdapterSprite_format[(offsetof(GfxSpriteState, format) == 32) ? 1 : -1];
typedef char GfxAdapterSprite_pixels[(offsetof(GfxSpriteState, pixels) == 36) ? 1 : -1];
typedef char GfxAdapterViewport_clip_top_fixed[(offsetof(GfxTriangleViewportState, clip_top_fixed) == 0) ? 1 : -1];
typedef char GfxAdapterViewport_clip_bottom_integer[(offsetof(GfxTriangleViewportState, clip_bottom_integer) == 4) ? 1 : -1];
typedef char GfxAdapterViewport_clip_top_integer[(offsetof(GfxTriangleViewportState, clip_top_integer) == 8) ? 1 : -1];
typedef char GfxAdapterViewport_clip_right_integer[(offsetof(GfxTriangleViewportState, clip_right_integer) == 12) ? 1 : -1];
typedef char GfxAdapterViewport_clip_left_integer[(offsetof(GfxTriangleViewportState, clip_left_integer) == 16) ? 1 : -1];
typedef char GfxAdapterViewport_clip_bottom_fixed[(offsetof(GfxTriangleViewportState, clip_bottom_fixed) == 20) ? 1 : -1];
typedef char GfxAdapterViewport_row_stride[(offsetof(GfxTriangleViewportState, row_stride) == 24) ? 1 : -1];
typedef char GfxAdapterViewport_clip_left_fixed[(offsetof(GfxTriangleViewportState, clip_left_fixed) == 28) ? 1 : -1];
typedef char GfxAdapterViewport_clip_right_fixed[(offsetof(GfxTriangleViewportState, clip_right_fixed) == 32) ? 1 : -1];

/* The shared public header and its declaration context stay unchanged. */
typedef char GfxEmissionVAt0[(offsetof(GfxTriangleEdgeEmission, texture_v)==0) ? 1 : -1];
typedef char GfxEmissionUAt4[(offsetof(GfxTriangleEdgeEmission, texture_u)==4) ? 1 : -1];
typedef char GfxEmissionXAt8[(offsetof(GfxTriangleEdgeEmission, x)==8) ? 1 : -1];
typedef char GfxEmissionOutputAt12[(offsetof(GfxTriangleEdgeEmission, output)==12) ? 1 : -1];
typedef char GfxEmissionCountAt16[(offsetof(GfxTriangleEdgeEmission, count)==16) ? 1 : -1];

#include "renderer_integer_edges.h"

/* The original has two copies of this scan converter, each addressing its
 * own scratch. Keep the signed double-width divide and the 16-bit row loop.
 * ESI is the edge packet and EBX the output header on entry.
 */
#define GFX_INTEGER_SLOPE(last, first, destination) \
    __asm mov eax, [esi]GfxTriangleEdgePacket.last \
    __asm sub eax, [esi]GfxTriangleEdgePacket.first \
    __asm cdq \
    __asm shld edx, eax, 16 \
    __asm shl eax, 16 \
    __asm idiv ecx \
    __asm mov destination, eax

#define GFX_INTEGER_TEXTURE_START(first, step, destination) \
    __asm mov ecx, [esi]GfxTriangleEdgePacket.first \
    __asm shl ecx, 8 \
    __asm mov eax, edx \
    __asm imul eax, step \
    __asm sar eax, 8 \
    __asm add eax, ecx \
    __asm mov destination, eax

#define GFX_INTEGER_EDGE_ROWS(state, done) \
    __asm mov edx, [esi]GfxTriangleEdgePacket.y0 \
    __asm sar edx, 8 \
    __asm mov [ebx], edx \
    __asm mov eax, [esi]GfxTriangleEdgePacket.y1 \
    __asm sar eax, 8 \
    __asm sub eax, edx \
    __asm mov [ebx + 4], eax \
    __asm test eax, eax \
    __asm jz done \
    __asm mov ecx, [esi]GfxTriangleEdgePacket.y1 \
    __asm sub ecx, [esi]GfxTriangleEdgePacket.y0 \
    __asm cmp ecx, 8 \
    __asm ja short integer_slopes \
    __asm xor eax, eax \
    __asm mov state.step_u, eax \
    __asm mov state.step_v, eax \
    __asm mov state.step_x, eax \
    __asm jmp short integer_starts \
    __asm integer_slopes: \
    GFX_INTEGER_SLOPE(texture_v1, texture_v0, state.step_v) \
    GFX_INTEGER_SLOPE(texture_u1, texture_u0, state.step_u) \
    GFX_INTEGER_SLOPE(x1, x0, state.step_x) \
    __asm integer_starts: \
    __asm mov eax, [esi]GfxTriangleEdgePacket.y0 \
    __asm and eax, 0ffh \
    __asm mov edx, 100h \
    __asm sub edx, eax \
    GFX_INTEGER_TEXTURE_START(texture_u0, state.step_u, state.initial_u) \
    GFX_INTEGER_TEXTURE_START(texture_v0, state.step_v, state.initial_v) \
    __asm mov ecx, [esi]GfxTriangleEdgePacket.x0 \
    __asm shl ecx, 8 \
    __asm imul edx, state.step_x \
    __asm sar edx, 8 \
    __asm add edx, ecx \
    __asm mov state.initial_x, edx \
    __asm mov eax, ebx \
    __asm mov ecx, [eax + 4] \
    __asm mov ebx, state.initial_v \
    __asm mov edx, state.initial_x \
    __asm mov esi, state.initial_u \
    __asm add eax, 8 \
    __asm integer_row: \
    __asm mov ebp, esi \
    __asm sar ebp, 16 \
    __asm mov [eax]GfxTriangleSpanEdgeRecord.texture_u, ebp \
    __asm add esi, state.step_u \
    __asm mov ebp, ebx \
    __asm sar ebp, 16 \
    __asm mov [eax]GfxTriangleSpanEdgeRecord.texture_v, ebp \
    __asm add ebx, state.step_v \
    __asm mov edi, edx \
    __asm sar edi, 16 \
    __asm mov ebp, state.step_x \
    __asm mov [eax]GfxTriangleSpanEdgeRecord.x, edi \
    __asm add edx, ebp \
    __asm add eax, 12 \
    __asm dec cx \
    __asm jg short integer_row

typedef char GfxIntegerEdgeOffsets[
    (offsetof(GfxIntegerEdgeState, initial_v) == 4 &&
     offsetof(GfxIntegerEdgeState, step_u) == 8 &&
     offsetof(GfxIntegerEdgeState, step_v) == 12 &&
     offsetof(GfxIntegerEdgeState, initial_x) == 20 &&
     offsetof(GfxIntegerEdgeState, step_x) == 24) ? 1 : -1];

#pragma code_seg(".raster")
/* @original Gfx_BuildIntegerTriangleEdge (IGN_WIN.EXE @ 0x0064EC80, original source unknown)
 * Private ESI/EBX entry and x86 divide/fault schedule, as in the adjacent
 * builders. See windows_renderer_integer_edges.md.
 */
__declspec(naked)
void Gfx_BuildIntegerTriangleEdge(void)
{
    __asm push ebp
    GFX_INTEGER_EDGE_ROWS(g_triangleIntegerEdge, integer_done)
    __asm integer_done:
    __asm pop ebp
    __asm ret
}
#pragma code_seg()

/* ECX is the unsigned clipping fraction halved. IMUL consumes a signed
 * doubled coordinate delta and the endpoint takes its high DWORD.
 */
#define GFX_INTEGER_CLIP_COMPONENT(first, last, operation, endpoint) \
    __asm mov eax, [esi]GfxTriangleEdgePacket.last \
    __asm sub eax, [esi]GfxTriangleEdgePacket.first \
    __asm shl eax, 1 \
    __asm imul ecx \
    __asm operation [esi]GfxTriangleEdgePacket.endpoint, edx

#pragma code_seg(".raster")
/* @original Gfx_BuildClippedIntegerTriangleEdge (IGN_WIN.EXE @ 0x0064EDA0, original source unknown)
 * In-place top/bottom clipping followed by the private integer row emitter.
 */
__declspec(naked)
void Gfx_BuildClippedIntegerTriangleEdge(void)
{
    __asm {
        push ebp
        mov eax, [esi]GfxTriangleEdgePacket.y1
        cmp g_triangleViewportState.clip_top_fixed, eax
        jl short integer_check_bottom
        mov dword ptr [ebx + 4], 0
        mov eax, g_triangleViewportState.clip_top_integer
        mov [ebx], eax
        jmp clipped_integer_done
    integer_check_bottom:
        mov eax, [esi]GfxTriangleEdgePacket.y0
        cmp g_triangleViewportState.clip_bottom_fixed, eax
        jg short integer_clip_top
        mov dword ptr [ebx + 4], 0
        mov eax, g_triangleViewportState.clip_bottom_integer
        mov [ebx], eax
        jmp clipped_integer_done
    integer_clip_top:
        mov eax, [esi]GfxTriangleEdgePacket.y0
        cmp g_triangleViewportState.clip_top_fixed, eax
        jle short integer_clip_bottom
        mov ecx, [esi]GfxTriangleEdgePacket.y1
        sub ecx, eax
        mov edx, g_triangleViewportState.clip_top_fixed
        sub edx, eax
        xor eax, eax
        div ecx
        shr eax, 1
        mov ecx, eax
    }
    GFX_INTEGER_CLIP_COMPONENT(texture_v0, texture_v1, add, texture_v0)
    GFX_INTEGER_CLIP_COMPONENT(texture_u0, texture_u1, add, texture_u0)
    GFX_INTEGER_CLIP_COMPONENT(x0, x1, add, x0)
    __asm {
        mov edx, g_triangleViewportState.clip_top_fixed
        mov [esi]GfxTriangleEdgePacket.y0, edx
    integer_clip_bottom:
        mov edx, [esi]GfxTriangleEdgePacket.y1
        cmp g_triangleViewportState.clip_bottom_fixed, edx
        jge short integer_clipped_rows
        mov ecx, edx
        sub ecx, [esi]GfxTriangleEdgePacket.y0
        sub edx, g_triangleViewportState.clip_bottom_fixed
        xor eax, eax
        div ecx
        shr eax, 1
        mov ecx, eax
    }
    GFX_INTEGER_CLIP_COMPONENT(texture_v0, texture_v1, sub, texture_v1)
    GFX_INTEGER_CLIP_COMPONENT(texture_u0, texture_u1, sub, texture_u1)
    GFX_INTEGER_CLIP_COMPONENT(x0, x1, sub, x1)
    __asm mov edx, g_triangleViewportState.clip_bottom_fixed
    __asm mov [esi]GfxTriangleEdgePacket.y1, edx
    __asm integer_clipped_rows:
    GFX_INTEGER_EDGE_ROWS(g_triangleClippedIntegerEdge, clipped_integer_done)
    __asm clipped_integer_done:
    __asm pop ebp
    __asm ret
}
#pragma code_seg()

#undef GFX_INTEGER_CLIP_COMPONENT
#undef GFX_INTEGER_EDGE_ROWS
#undef GFX_INTEGER_TEXTURE_START
#undef GFX_INTEGER_SLOPE

/* @original Gfx_InitSpriteWorkspaces (IGN_WIN.EXE @ 0x00465B94)
 * Preserve the register saves and the original register inputs to both calls. */
__declspec(naked)
void Gfx_InitSpriteWorkspaces(void)
{
    __asm {
        pushad
        mov eax, 4096
        mov ebx, 4096
        call Gfx_InitSpriteWorkspaceA
        mov eax, 4096
        mov ebx, 4096
        call Gfx_InitSpriteWorkspaceB
        popad
        ret
    }
}
