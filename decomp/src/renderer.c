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

/* @original Gfx_SetTriangleSpanCore (IGN_WIN.EXE @ 0x00467F1C, unknown original source) */
void Gfx_SetTriangleSpanCore(unsigned int gradient_v, unsigned int gradient_u,
        unsigned int texture_word, unsigned int lookup_word)
{
    uint32_t backward_u = 0u - gradient_u;
    uint32_t backward_v = 0u - gradient_v;

    g_triangleSpanLookupWord = lookup_word;
    g_triangleSpanTextureWord = texture_word;
    *(volatile uint8_t *)&g_triangleSpanByteStepStorage = (uint8_t)(backward_u >> 16);
    g_triangleSpanPackedStep = (backward_u << 16) | ((backward_v >> 8) & 0xffffu);
}

/* @original Gfx_SetTriangleSpanState (IGN_WIN.EXE @ 0x0045C990, unknown original source) */
void Gfx_SetTriangleSpanState(unsigned int gradient_v, unsigned int gradient_u,
        unsigned int texture_word, unsigned int lookup_word)
{
    Gfx_SetTriangleSpanCore(gradient_v, gradient_u, texture_word, lookup_word);
}

/* The addition's carry enters U's low byte; V comes from the new packed word. */
static __inline uint32_t Gfx_AdvanceSpanTexture(uint32_t *packed_uv, uint32_t packed_step,
    uint32_t texture, uint8_t byte_step)
{
    uint32_t previous = *packed_uv;
    unsigned int u;

    *packed_uv += packed_step;
    u = (uint8_t)texture + byte_step + (*packed_uv < previous);
    return (texture & 0xffff0000u) | (*packed_uv & 0x0000ff00u) | (u & 0xffu);
}

static __inline uint8_t Gfx_ReadSpanTexture(uint32_t *packed_uv, uint32_t packed_step,
    uint32_t *texture, uint8_t byte_step)
{
    *texture = Gfx_AdvanceSpanTexture(packed_uv, packed_step, *texture, byte_step);
    return *(const volatile uint8_t *)(uintptr_t)*texture;
}

/* @original Gfx_DrawTriangleSpanCore (IGN_WIN.EXE @ 0x00467F42, unknown original source) */
void Gfx_DrawTriangleSpanCore(unsigned char *destination, int count,
    unsigned int packed_uv, unsigned int integer_u, const GfxTriangleSpanEdgeRecord *left)
{
    volatile uint32_t texture_word = g_triangleSpanTextureWord;
    uint32_t texture;
    const volatile uint8_t *edge = (const volatile uint8_t *)left;
    volatile uint8_t u = edge[4];
    uint8_t v = edge[0];
    uint8_t byte_step;
    uint32_t packed_step, lookup, index;
    const volatile uint8_t *sample =
        (const volatile uint8_t *)(uintptr_t)((texture_word & 0xffff0000u) | (uint32_t)v << 8 | u);

    *(volatile uint8_t *)&g_triangleSpanLeftSampleStorage = *sample;
    texture = (texture_word & 0xffff0000u) | (integer_u & 0xffffu);
    byte_step = *(const volatile uint8_t *)&g_triangleSpanByteStepStorage;
    packed_step = g_triangleSpanPackedStep;
    lookup = g_triangleSpanLookupWord & 0xffff0000u;

    index = (uint32_t)count - 1u;
    while ((int32_t)index >= 0) {
        volatile uint8_t *pixel = (volatile uint8_t *)((uintptr_t)destination + index);
        volatile uint8_t previous;
        uint8_t texel;

        texture = Gfx_AdvanceSpanTexture(&packed_uv, packed_step, texture, byte_step);
        previous = *pixel;
        texel = *(const volatile uint8_t *)(uintptr_t)texture;
        *pixel = *(const volatile uint8_t *)(uintptr_t)(lookup | (uint32_t)texel << 8 | previous);
        --index;
    }
    if ((int32_t)(index + 1u) >= 0) {
        volatile uint8_t texel = *(const volatile uint8_t *)&g_triangleSpanLeftSampleStorage;
        volatile uint8_t *pixel = (volatile uint8_t *)((uintptr_t)destination + index);
        uint8_t previous = *pixel;
        *pixel = *(const volatile uint8_t *)(uintptr_t)(lookup | (uint32_t)texel << 8 | previous);
    }
}

/* @original Gfx_DrawTriangleSpan (IGN_WIN.EXE @ 0x0045C9B0, unknown original source) */
void Gfx_DrawTriangleSpan(unsigned char *destination, int count,
    unsigned int packed_uv, unsigned int integer_u, const GfxTriangleSpanEdgeRecord *left)
{
    Gfx_DrawTriangleSpanCore(destination, count, packed_uv, integer_u, left);
}

/* @original Gfx_DrawClippedTriangleSpanCore (IGN_WIN.EXE @ 0x00467F97, unknown original source) */
void Gfx_DrawClippedTriangleSpanCore(unsigned char *destination, int count,
    unsigned int packed_uv, unsigned int integer_u)
{
    uint32_t texture = (g_triangleSpanTextureWord & 0xffff0000u) | (integer_u & 0xffffu);
    uint8_t byte_step = *(const volatile uint8_t *)&g_triangleSpanByteStepStorage;
    uint32_t packed_step = g_triangleSpanPackedStep;
    uint32_t lookup = g_triangleSpanLookupWord & 0xffff0000u;
    uint32_t index = (uint32_t)count - 1u;

    while ((int32_t)index >= 0) {
        volatile uint8_t *pixel = (volatile uint8_t *)((uintptr_t)destination + index);
        volatile uint8_t texel = Gfx_ReadSpanTexture(&packed_uv, packed_step, &texture, byte_step);
        uint8_t previous = *pixel;

        *pixel = *(const volatile uint8_t *)(uintptr_t)(lookup | (uint32_t)texel << 8 | previous);
        --index;
    }
}

/* @original Gfx_DrawClippedTriangleSpan (IGN_WIN.EXE @ 0x0045C9D0, unknown original source) */
void Gfx_DrawClippedTriangleSpan(unsigned char *destination, int count,
    unsigned int packed_uv, unsigned int integer_u)
{
    Gfx_DrawClippedTriangleSpanCore(destination, count, packed_uv, integer_u);
}

#pragma code_seg(".raster")
/* @original Gfx_EmitRawTriangleEdgeRecords (IGN_WIN.EXE @ 0x0064F1E0, unknown original source) */
void Gfx_EmitRawTriangleEdgeRecords(GfxTriangleEdgeEmission *emission)
{
    uint32_t texture_v = emission->texture_v;
    uint32_t texture_u = emission->texture_u;
    uint32_t x = emission->x;
    volatile GfxTriangleSpanEdgeRecord *output = emission->output;
    uint32_t count = emission->count;
    uint32_t previous_count;
    uint32_t step, value;

    do {
        output->texture_u = GFX_EDGE_SAR(texture_u, 16);
        texture_u += g_triangleEdgeSteps.texture_u_step;
        output->texture_v = GFX_EDGE_SAR(texture_v, 16);
        texture_v += g_triangleEdgeSteps.texture_v_step;
        value = GFX_EDGE_SAR(x, 16);
        step = g_triangleEdgeSteps.x_step;
        output->x = value;
        x += step;
        output = (volatile GfxTriangleSpanEdgeRecord *)((uintptr_t)output + 12u);
        previous_count = count;
        count = (count & 0xffff0000u) | ((count - 1u) & 0xffffu);
    } while ((int16_t)previous_count > 1);
    emission->texture_v = texture_v;
    emission->texture_u = texture_u;
    emission->x = x;
    emission->output = output;
    emission->count = count;
}

/* @original Gfx_EmitCorrectedTriangleEdgeRecords (IGN_WIN.EXE @ 0x0064F220, unknown original source) */
void Gfx_EmitCorrectedTriangleEdgeRecords(GfxTriangleEdgeEmission *emission)
{
    uint32_t texture_v = emission->texture_v;
    uint32_t texture_u = emission->texture_u;
    uint32_t x = emission->x;
    volatile GfxTriangleSpanEdgeRecord *output = emission->output;
    uint32_t count = emission->count;
    uint32_t previous_count;
    uint32_t step, value, bucket;

    do {
        bucket = (x >> 13) & 7u;
        value = g_triangleEdgeUCorrections[bucket];
        value += texture_u;
        output->texture_u = GFX_EDGE_SAR(value, 8);
        texture_u += g_triangleEdgeSteps.texture_u_step;
        value = g_triangleEdgeVCorrections[bucket];
        value += texture_v;
        output->texture_v = GFX_EDGE_SAR(value, 8);
        texture_v += g_triangleEdgeSteps.texture_v_step;
        value = GFX_EDGE_SAR(x, 16);
        step = g_triangleEdgeSteps.x_step;
        output->x = value;
        x += step;
        output = (volatile GfxTriangleSpanEdgeRecord *)((uintptr_t)output + 12u);
        previous_count = count;
        --count;
    } while ((int32_t)previous_count > 1);
    emission->texture_v = texture_v;
    emission->texture_u = texture_u;
    emission->x = x;
    emission->output = output;
    emission->count = count;
}

#pragma code_seg()

/* @original Gfx_ComputeTriangleEdgeSlope (IGN_WIN.EXE @ 0x0045D7A0, unknown original source) */
int Gfx_ComputeTriangleEdgeSlope(int x0, int y0, int x1, int y1)
{
    volatile int32_t end_y = y1;
    int32_t start_y = y0;
    uint32_t numerator, denominator;

    if (start_y == end_y)
        return x1 < x0 ? (int32_t)0x80010000u : 0x7fff0000;

    numerator = ((uint32_t)x0 - (uint32_t)x1) << 8;
    denominator = (uint32_t)start_y - (uint32_t)end_y;
    return (int32_t)numerator / (int32_t)denominator;
}

#pragma code_seg(".raster")
/* @original Gfx_ClampTriangleEdgeRightEndpoint (IGN_WIN.EXE @ 0x0064F489, unknown original source) */
void Gfx_ClampTriangleEdgeRightEndpoint(volatile GfxTriangleEdgePacket *edge)
{
    int32_t endpoint = edge->x1;
    int32_t right = g_triangleViewportState.clip_right_fixed;
    uint32_t distance, gradient, correction, texture;
    union { __int64 value; uint32_t words[2]; } product;

    if (right < endpoint) {
        distance = (uint32_t)edge->x1;
        distance -= (uint32_t)g_triangleViewportState.clip_right_fixed;
        gradient = (uint32_t)g_triangleTextureGradients.texture_u;
        product.value = (__int64)(int32_t)distance * (int32_t)gradient;
        correction = (product.words[0] >> 16) | (product.words[1] << 16);
        texture = edge->texture_u1;
        edge->texture_u1 = texture - correction;
        gradient = (uint32_t)g_triangleTextureGradients.texture_v;
        product.value = (__int64)(int32_t)distance * (int32_t)gradient;
        correction = (product.words[0] >> 16) | (product.words[1] << 16);
        texture = edge->texture_v1;
        edge->texture_v1 = texture - correction;
        right = g_triangleViewportState.clip_right_fixed;
        edge->x1 = right;
    }
}


/* @original Gfx_InitializeTriangleEdgeSteps (IGN_WIN.EXE @ 0x0064F4D0, unknown original source) */
void Gfx_InitializeTriangleEdgeSteps(const volatile GfxTriangleEdgePacket *edge)
{
    uint32_t denominator=(uint32_t)edge->y1;
    uint32_t delta, magnitude, quotient, initial, fraction;

    denominator-=(uint32_t)edge->y0;
    if (denominator<=64u) {
        delta=(uint32_t)edge->x1;
        delta-=(uint32_t)edge->x0;
        magnitude=(int32_t)delta>0 ? delta : 0u-delta;
        if (magnitude<=65536u)
            denominator=65;
        else if (denominator<=3u)
            denominator=3;
    }
    delta=edge->texture_v1;
    delta-=edge->texture_v0;
    GFX_EDGE_IDIV_WORDS(quotient, GFX_EDGE_SAR(delta,31), delta<<16, denominator);
    g_triangleEdgeSteps.texture_v_step=quotient;
    delta=edge->texture_u1;
    delta-=edge->texture_u0;
    GFX_EDGE_IDIV_WORDS(quotient, GFX_EDGE_SAR(delta,31), delta<<16, denominator);
    g_triangleEdgeSteps.texture_u_step=quotient;
    delta=(uint32_t)edge->x1;
    delta-=(uint32_t)edge->x0;
    GFX_EDGE_IDIV_WORDS(quotient, GFX_EDGE_SAR(delta,16), delta<<16, denominator);
    g_triangleEdgeSteps.x_step=quotient;

    fraction=256u-((uint32_t)edge->y0 & 255u);
    initial=edge->texture_u0<<8;
    delta=fraction*g_triangleEdgeSteps.texture_u_step;
    g_triangleEdgeSteps.initial_texture_u=initial+GFX_EDGE_SAR(delta,8);
    initial=edge->texture_v0<<8;
    delta=fraction*g_triangleEdgeSteps.texture_v_step;
    g_triangleEdgeSteps.initial_texture_v=initial+GFX_EDGE_SAR(delta,8);
    initial=(uint32_t)edge->x0<<8;
    delta=g_triangleEdgeSteps.x_step;
    delta=GFX_EDGE_SAR(delta,8);
    g_triangleEdgeSteps.initial_x=initial+fraction*delta;
}


/* @original Gfx_ClipAndSplitTriangleEdge (IGN_WIN.EXE @ 0x0064F270, unknown original source) */
void Gfx_ClipAndSplitTriangleEdge(volatile GfxTriangleEdgePacket *edge)
{
    union { __int64 value; uint32_t words[2]; } product;
    volatile uint32_t coordinate;
    uint32_t denominator, distance, ratio;
    uint32_t delta, correction, value, gradient;
    int32_t bound;

#define GFX_SPLIT_INTERPOLATE(destination, end, start, operation) \
    do { \
        delta = (uint32_t)edge->end; \
        delta -= (uint32_t)edge->start; \
        delta <<= 1; \
        product.value = (__int64)(int32_t)delta * (int32_t)ratio; \
        correction = product.words[1]; \
        value = (uint32_t)edge->destination; \
        edge->destination = value operation correction; \
    } while (0)
#define GFX_SPLIT_SAVE_ENDPOINT() \
    do { \
        g_triangleEdgeSplit.active = 1; \
        g_triangleEdgeSplit.saved_x1 = edge->x1; \
        g_triangleEdgeSplit.saved_y1 = edge->y1; \
        g_triangleEdgeSplit.saved_texture_u1 = edge->texture_u1; \
        g_triangleEdgeSplit.saved_texture_v1 = edge->texture_v1; \
    } while (0)
#define GFX_SPLIT_CORRECT_TEXTURE(member, gradient_member) \
    do { \
        gradient = (uint32_t)g_triangleTextureGradients.gradient_member; \
        product.value = (__int64)(int32_t)distance * (int32_t)gradient; \
        correction = (product.words[0] >> 16) | (product.words[1] << 16); \
        value = edge->member; \
        edge->member = value - correction; \
    } while (0)

    coordinate = (uint32_t)edge->y0;
    bound = g_triangleViewportState.clip_top_fixed;
    if (bound > (int32_t)coordinate) {
        denominator = (uint32_t)edge->y1 - coordinate;
        distance = (uint32_t)g_triangleViewportState.clip_top_fixed - coordinate;
        GFX_EDGE_UDIV_WORDS(ratio, distance, 0u, denominator);
        ratio >>= 1;
        GFX_SPLIT_INTERPOLATE(texture_v0, texture_v1, texture_v0, +);
        GFX_SPLIT_INTERPOLATE(texture_u0, texture_u1, texture_u0, +);
        GFX_SPLIT_INTERPOLATE(x0, x1, x0, +);
        bound = g_triangleViewportState.clip_top_fixed;
        edge->y0 = bound;
    }
    coordinate = (uint32_t)edge->y1;
    bound = g_triangleViewportState.clip_bottom_fixed;
    if (bound < (int32_t)coordinate) {
        denominator = coordinate - (uint32_t)edge->y0;
        distance = coordinate - (uint32_t)g_triangleViewportState.clip_bottom_fixed;
        GFX_EDGE_UDIV_WORDS(ratio, distance, 0u, denominator);
        ratio >>= 1;
        GFX_SPLIT_INTERPOLATE(texture_v1, texture_v1, texture_v0, -);
        GFX_SPLIT_INTERPOLATE(texture_u1, texture_u1, texture_u0, -);
        GFX_SPLIT_INTERPOLATE(x1, x1, x0, -);
        bound = g_triangleViewportState.clip_bottom_fixed;
        edge->y1 = bound;
    }
    g_triangleEdgeSplit.active = 0;
    coordinate = (uint32_t)edge->x0;
    bound = g_triangleViewportState.clip_right_fixed;
    if (bound < (int32_t)coordinate) {
        coordinate = (uint32_t)edge->x1;
        bound = g_triangleViewportState.clip_right_fixed;
        if (bound <= (int32_t)coordinate) {
            distance = (uint32_t)edge->x1;
            distance -= (uint32_t)g_triangleViewportState.clip_right_fixed;
            GFX_SPLIT_CORRECT_TEXTURE(texture_u1, texture_u);
            GFX_SPLIT_CORRECT_TEXTURE(texture_v1, texture_v);
            bound = g_triangleViewportState.clip_right_fixed;
            edge->x1 = bound;
        } else {
            GFX_SPLIT_SAVE_ENDPOINT();
            denominator = (uint32_t)edge->x0;
            distance = (uint32_t)g_triangleViewportState.clip_right_fixed;
            coordinate = (uint32_t)edge->x1;
            denominator -= coordinate;
            distance -= coordinate;
            GFX_EDGE_UDIV_WORDS(ratio, distance, 0u, denominator);
            ratio >>= 1;
            GFX_SPLIT_INTERPOLATE(texture_u1, texture_u1, texture_u0, -);
            GFX_SPLIT_INTERPOLATE(texture_v1, texture_v1, texture_v0, -);
            GFX_SPLIT_INTERPOLATE(y1, y1, y0, -);
            bound = g_triangleViewportState.clip_right_fixed;
            edge->x1 = bound;
        }
        distance = (uint32_t)edge->x0;
        distance -= (uint32_t)g_triangleViewportState.clip_right_fixed;
        GFX_SPLIT_CORRECT_TEXTURE(texture_u0, texture_u);
        GFX_SPLIT_CORRECT_TEXTURE(texture_v0, texture_v);
        bound = g_triangleViewportState.clip_right_fixed;
        edge->x0 = bound;
    }
    coordinate = (uint32_t)edge->x1;
    bound = g_triangleViewportState.clip_right_fixed;
    if (bound < (int32_t)coordinate) {
        GFX_SPLIT_SAVE_ENDPOINT();
        coordinate = (uint32_t)edge->x1;
        distance = coordinate - (uint32_t)g_triangleViewportState.clip_right_fixed;
        denominator = coordinate - (uint32_t)edge->x0;
        if (distance == denominator)
            ratio = 0xffffffffu;
        else {
            GFX_EDGE_UDIV_WORDS(ratio, distance, 0u, denominator);
        }
        ratio >>= 1;
        GFX_SPLIT_INTERPOLATE(texture_u1, texture_u1, texture_u0, -);
        GFX_SPLIT_INTERPOLATE(texture_v1, texture_v1, texture_v0, -);
        GFX_SPLIT_INTERPOLATE(y1, y1, y0, -);
        bound = g_triangleViewportState.clip_right_fixed;
        edge->x1 = bound;
    }
#undef GFX_SPLIT_CORRECT_TEXTURE
#undef GFX_SPLIT_SAVE_ENDPOINT
#undef GFX_SPLIT_INTERPOLATE
}


/* @original Gfx_BuildClippedCorrectedTriangleEdge (IGN_WIN.EXE @ 0x0064EFA0, unknown original source) */
void Gfx_BuildClippedCorrectedTriangleEdge(volatile GfxTriangleEdgePacket *edge,
        volatile GfxTriangleEdgeBufferHeader *output)
{
    volatile uint32_t coordinate;
    int32_t bound;
    uint32_t start_y, end_y, count, total;
    GfxTriangleEdgeEmission emission;

    coordinate = (uint32_t)edge->y1;
    bound = g_triangleViewportState.clip_top_fixed;
    if (bound >= (int32_t)coordinate) {
        output->count = 0;
        bound = g_triangleViewportState.clip_top_integer;
        output->start_y = bound;
        return;
    }
    coordinate = (uint32_t)edge->y0;
    bound = g_triangleViewportState.clip_bottom_fixed;
    if (bound <= (int32_t)coordinate) {
        output->count = 0;
        bound = g_triangleViewportState.clip_bottom_integer;
        output->start_y = bound;
        return;
    }
    Gfx_ClipAndSplitTriangleEdge(edge);
    g_triangleEdgeSteps.advanced_corrected_output = (volatile GfxTriangleSpanEdgeRecord *)((uintptr_t)output + 8u);
    start_y = (uint32_t)edge->y0;
    start_y = GFX_EDGE_SAR(start_y, 8);
    output->start_y = start_y;
    end_y = (uint32_t)edge->y1;
    end_y = GFX_EDGE_SAR(end_y, 8);
    count = end_y - start_y;
    output->count = count;
    if (count != 0) {
        Gfx_InitializeTriangleEdgeSteps(edge);
        emission.count = output->count;
        emission.texture_v = g_triangleEdgeSteps.initial_texture_v;
        emission.x = g_triangleEdgeSteps.initial_x;
        emission.texture_u = g_triangleEdgeSteps.initial_texture_u;
        emission.output = (volatile GfxTriangleSpanEdgeRecord *)((uintptr_t)output + 8u);
        Gfx_EmitCorrectedTriangleEdgeRecords(&emission);
        g_triangleEdgeSteps.advanced_corrected_output = emission.output;
    }
    if (g_triangleEdgeSplit.active != 1)
        return;
    edge->x0 = edge->x1;
    edge->y0 = edge->y1;
    edge->texture_u0 = edge->texture_u1;
    edge->texture_v0 = edge->texture_v1;
    edge->x1 = g_triangleEdgeSplit.saved_x1;
    edge->y1 = g_triangleEdgeSplit.saved_y1;
    edge->texture_u1 = g_triangleEdgeSplit.saved_texture_u1;
    edge->texture_v1 = g_triangleEdgeSplit.saved_texture_v1;
    Gfx_ClampTriangleEdgeRightEndpoint(edge);
    end_y = (uint32_t)edge->y1;
    start_y = (uint32_t)edge->y0;
    end_y = GFX_EDGE_SAR(end_y, 8);
    start_y = GFX_EDGE_SAR(start_y, 8);
    count = end_y - start_y;
    g_triangleEdgeContinuation.corrected_count = count;
    if (count != 0) {
        total = output->count;
        output->count = total + count;
        Gfx_InitializeTriangleEdgeSteps(edge);
        emission.count = g_triangleEdgeContinuation.corrected_count;
        emission.texture_v = g_triangleEdgeSteps.initial_texture_v;
        emission.x = g_triangleEdgeSteps.initial_x;
        emission.texture_u = g_triangleEdgeSteps.initial_texture_u;
        emission.output = g_triangleEdgeSteps.advanced_corrected_output;
        Gfx_EmitCorrectedTriangleEdgeRecords(&emission);
    }
}


/* @original Gfx_BuildClippedRawTriangleEdge (IGN_WIN.EXE @ 0x0064F0C0, unknown original source) */
void Gfx_BuildClippedRawTriangleEdge(volatile GfxTriangleEdgePacket *edge,
        volatile GfxTriangleEdgeBufferHeader *output)
{
    volatile uint32_t coordinate;
    int32_t bound;
    uint32_t start_y, end_y, count, total;
    GfxTriangleEdgeEmission emission;

    coordinate = (uint32_t)edge->y1;
    bound = g_triangleViewportState.clip_top_fixed;
    if (bound >= (int32_t)coordinate) {
        output->count = 0;
        bound = g_triangleViewportState.clip_top_integer;
        output->start_y = bound;
        return;
    }
    coordinate = (uint32_t)edge->y0;
    bound = g_triangleViewportState.clip_bottom_fixed;
    if (bound <= (int32_t)coordinate) {
        output->count = 0;
        bound = g_triangleViewportState.clip_bottom_integer;
        output->start_y = bound;
        return;
    }
    Gfx_ClipAndSplitTriangleEdge(edge);
    g_triangleEdgeContinuation.raw_advanced_output = (volatile GfxTriangleSpanEdgeRecord *)((uintptr_t)output + 8u);
    start_y = (uint32_t)edge->y0;
    start_y = GFX_EDGE_SAR(start_y, 8);
    output->start_y = start_y;
    end_y = (uint32_t)edge->y1;
    end_y = GFX_EDGE_SAR(end_y, 8);
    count = end_y - start_y;
    output->count = count;
    if (count != 0) {
        Gfx_InitializeTriangleEdgeSteps(edge);
        emission.count = output->count;
        emission.texture_v = g_triangleEdgeSteps.initial_texture_v;
        emission.x = g_triangleEdgeSteps.initial_x;
        emission.texture_u = g_triangleEdgeSteps.initial_texture_u;
        emission.output = (volatile GfxTriangleSpanEdgeRecord *)((uintptr_t)output + 8u);
        Gfx_EmitRawTriangleEdgeRecords(&emission);
        g_triangleEdgeContinuation.raw_advanced_output = emission.output;
    }
    if (g_triangleEdgeSplit.active != 1)
        return;
    edge->x0 = edge->x1;
    edge->y0 = edge->y1;
    edge->texture_u0 = edge->texture_u1;
    edge->texture_v0 = edge->texture_v1;
    edge->x1 = g_triangleEdgeSplit.saved_x1;
    edge->y1 = g_triangleEdgeSplit.saved_y1;
    edge->texture_u1 = g_triangleEdgeSplit.saved_texture_u1;
    edge->texture_v1 = g_triangleEdgeSplit.saved_texture_v1;
    Gfx_ClampTriangleEdgeRightEndpoint(edge);
    end_y = (uint32_t)edge->y1;
    start_y = (uint32_t)edge->y0;
    end_y = GFX_EDGE_SAR(end_y, 8);
    start_y = GFX_EDGE_SAR(start_y, 8);
    count = end_y - start_y;
    g_triangleEdgeContinuation.raw_count = count;
    if (count != 0) {
        total = output->count;
        output->count = total + count;
        Gfx_InitializeTriangleEdgeSteps(edge);
        emission.count = g_triangleEdgeContinuation.raw_count;
        emission.texture_v = g_triangleEdgeSteps.initial_texture_v;
        emission.x = g_triangleEdgeSteps.initial_x;
        emission.texture_u = g_triangleEdgeSteps.initial_texture_u;
        emission.output = g_triangleEdgeContinuation.raw_advanced_output;
        Gfx_EmitRawTriangleEdgeRecords(&emission);
    }
}


/* @original Gfx_BuildCorrectedTriangleEdge (IGN_WIN.EXE @ 0x0064EC00, unknown original source) */
void Gfx_BuildCorrectedTriangleEdge(volatile GfxTriangleEdgePacket *edge,
        volatile GfxTriangleEdgeBufferHeader *output)
{
    uint32_t start_y, end_y, count;
    GfxTriangleEdgeEmission emission;

    start_y = (uint32_t)edge->y0;
    start_y = GFX_EDGE_SAR(start_y, 8);
    output->start_y = start_y;
    end_y = (uint32_t)edge->y1;
    end_y = GFX_EDGE_SAR(end_y, 8);
    count = end_y - start_y;
    output->count = count;
    if (count != 0) {
        Gfx_InitializeTriangleEdgeSteps(edge);
        emission.count = output->count;
        emission.texture_v = g_triangleEdgeSteps.initial_texture_v;
        emission.x = g_triangleEdgeSteps.initial_x;
        emission.texture_u = g_triangleEdgeSteps.initial_texture_u;
        emission.output = (volatile GfxTriangleSpanEdgeRecord *)((uintptr_t)output + 8u);
        Gfx_EmitCorrectedTriangleEdgeRecords(&emission);
    }
}


/* @original Gfx_BuildRawTriangleEdge (IGN_WIN.EXE @ 0x0064EC40, unknown original source) */
void Gfx_BuildRawTriangleEdge(volatile GfxTriangleEdgePacket *edge,
        volatile GfxTriangleEdgeBufferHeader *output)
{
    uint32_t start_y, end_y, count;
    GfxTriangleEdgeEmission emission;

    start_y = (uint32_t)edge->y0;
    start_y = GFX_EDGE_SAR(start_y, 8);
    output->start_y = start_y;
    end_y = (uint32_t)edge->y1;
    end_y = GFX_EDGE_SAR(end_y, 8);
    count = end_y - start_y;
    output->count = count;
    if (count != 0) {
        Gfx_InitializeTriangleEdgeSteps(edge);
        emission.count = output->count;
        emission.texture_v = g_triangleEdgeSteps.initial_texture_v;
        emission.x = g_triangleEdgeSteps.initial_x;
        emission.texture_u = g_triangleEdgeSteps.initial_texture_u;
        emission.output = (volatile GfxTriangleSpanEdgeRecord *)((uintptr_t)output + 8u);
        Gfx_EmitRawTriangleEdgeRecords(&emission);
    }
}


/* @original Gfx_ComputeTriangleGradients (IGN_WIN.EXE @ 0x0064EA80, unknown original source) */
void Gfx_ComputeTriangleGradients(void)
{
    volatile uint32_t *vertices = (volatile uint32_t *)&g_triangleVertices;
    union { __int64 signed_value; uint32_t words[2]; } product;
    uint32_t height, original_height, ratio;
    uint32_t value, multiplier;
    uint32_t quotient, numerator, denominator;
    uint32_t delta, step;
    unsigned int i;

    value = vertices[3] - vertices[1];
    g_triangleGradientScratch.height01 = value;
    original_height = vertices[5] - vertices[1];
    g_triangleGradientScratch.height02 = original_height;
    if (!original_height)
        g_triangleGradientScratch.height02 = 1;
    height = g_triangleGradientScratch.height01;
    if (original_height == height) {
        ratio = 0x7fffffffu;
    } else {
        denominator = g_triangleGradientScratch.height02;
        GFX_EDGE_UDIV_WORDS(ratio, height, 0u, denominator);
        ratio >>= 1;
    }
    g_triangleGradientScratch.ratio = ratio;
    value = vertices[2] - vertices[0];
    g_triangleGradientScratch.delta_x01 = value;

    value = (vertices[4] - vertices[0]) << 1;
    multiplier = g_triangleGradientScratch.ratio;
    product.signed_value = (__int64)(int32_t)value * (int32_t)multiplier;
    g_triangleGradientScratch.interpolated_x = product.words[1];
    value = (vertices[10] - vertices[6]) << 1;
    multiplier = g_triangleGradientScratch.ratio;
    product.signed_value = (__int64)(int32_t)value * (int32_t)multiplier;
    g_triangleGradientScratch.interpolated_u = product.words[1];
    value = (vertices[11] - vertices[7]) << 1;
    multiplier = g_triangleGradientScratch.ratio;
    product.signed_value = (__int64)(int32_t)value * (int32_t)multiplier;
    g_triangleGradientScratch.interpolated_v = product.words[1];
    value = g_triangleGradientScratch.interpolated_x - g_triangleGradientScratch.delta_x01;
    if ((int32_t)value >= -2 && (int32_t)value <= 2)
        value = (((int32_t)value >> 2) | 1u) << 2;
    g_triangleGradientScratch.denominator = value;

    numerator = g_triangleGradientScratch.interpolated_u - vertices[8];
    numerator += vertices[6];
    denominator = g_triangleGradientScratch.denominator;
    GFX_EDGE_IDIV_WORDS(quotient, GFX_EDGE_SAR(numerator, 16), numerator << 16, denominator);
    g_triangleTextureGradients.texture_u = quotient;
    step = GFX_EDGE_SAR(0u - quotient, 3);
    delta = 0;
    for (i = 0; i < 8; ++i) {
        g_triangleEdgeUCorrections[i] = delta;
        delta += step;
    }
    numerator = g_triangleGradientScratch.interpolated_v - vertices[9];
    numerator += vertices[7];
    denominator = g_triangleGradientScratch.denominator;
    GFX_EDGE_IDIV_WORDS(quotient, GFX_EDGE_SAR(numerator, 16), numerator << 16, denominator);
    g_triangleTextureGradients.texture_v = quotient;
    step = GFX_EDGE_SAR(0u - quotient, 3);
    delta = 0;
    for (i = 0; i < 8; ++i) {
        g_triangleEdgeVCorrections[i] = delta;
        delta += step;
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

/* @original Gfx_SpriteConfigureNative (IGN_WIN.EXE @ 0x00456F60) */
int Gfx_SpriteConfigureNative(unsigned char *pixels, int stride, int width, int height,
                              unsigned int option)
{
    int pitch, w, h, right_fixed, bottom_fixed;
    volatile unsigned int flags;

    /* The framebuffer becomes visible before the remaining arguments load. */
    g_spritePixels = pixels;
    pitch = *(const volatile int *)&stride;
    w = *(const volatile int *)&width;
    h = *(const volatile int *)&height;
    flags = *(const volatile unsigned int *)&option;
    g_spriteStride = pitch;
    g_spriteWidth = w;
    g_spriteHeight = h;
    g_spriteConfigOption = flags;

    right_fixed = (int)((unsigned int)w << 8);
    bottom_fixed = (int)((unsigned int)h << 8);
    g_spriteClipLeft = 0;
    g_spriteClipLeftFixed = 0;
    g_spriteClipTop = 0;
    g_spriteClipTopFixed = 0;
    g_spriteClipRight = w;
    g_spriteClipRightFixed = right_fixed;
    g_spriteClipBottom = h;
    g_spriteClipBottomFixed = bottom_fixed;

    g_triangleViewportState.clip_left_integer = 0;
    g_triangleViewportState.clip_top_integer = 0;
    g_triangleViewportState.clip_right_integer = w;
    g_triangleViewportState.clip_bottom_integer = h;
    g_triangleViewportState.clip_left_fixed = 0;
    g_triangleViewportState.clip_top_fixed = 0;
    g_triangleViewportState.clip_right_fixed = right_fixed;
    g_triangleViewportState.clip_bottom_fixed = bottom_fixed;
    g_triangleViewportFramebuffer = pixels;
    g_triangleViewportState.row_stride = pitch;
    g_triangleViewportHeight = h;
    return 1;
}

/* @original Gfx_SpriteSetClipNative (IGN_WIN.EXE @ 0x00457020) */
int Gfx_SpriteSetClipNative(int left, int top, int right, int bottom)
{
    const volatile int *right_arg = &right;
    const volatile int *bottom_arg = &bottom;
    int sprite_right, sprite_bottom, viewport_right, viewport_bottom;
    int left_fixed, top_fixed, right_fixed, bottom_fixed;

    if (left < 0 || top < 0 || *right_arg <= left || *bottom_arg <= top)
        return 0;
    if (*right_arg > g_spriteWidth || *bottom_arg > g_spriteHeight)
        return 0;

    /* The integer viewport reloads the far edges after the sprite writes.
     * Its fixed-point bounds use the earlier values. */
    left_fixed = (int)((unsigned int)left << 8);
    top_fixed = (int)((unsigned int)top << 8);
    sprite_right = *right_arg;
    right_fixed = (int)((unsigned int)sprite_right << 8);
    g_spriteClipLeft = left;
    g_spriteClipLeftFixed = left_fixed;
    g_spriteClipTop = top;
    g_spriteClipTopFixed = top_fixed;
    g_spriteClipRight = sprite_right;
    sprite_bottom = *bottom_arg;
    g_spriteClipRightFixed = right_fixed;
    g_spriteClipBottom = sprite_bottom;
    bottom_fixed = (int)((unsigned int)sprite_bottom << 8);
    viewport_right = *right_arg;
    g_spriteClipBottomFixed = bottom_fixed;
    g_triangleViewportState.clip_left_integer = left;
    viewport_bottom = *bottom_arg;
    g_triangleViewportState.clip_top_integer = top;
    g_triangleViewportState.clip_right_integer = viewport_right;
    g_triangleViewportState.clip_bottom_integer = viewport_bottom;
    g_triangleViewportState.clip_left_fixed = left_fixed;
    g_triangleViewportState.clip_top_fixed = top_fixed;
    g_triangleViewportState.clip_right_fixed = right_fixed;
    g_triangleViewportState.clip_bottom_fixed = bottom_fixed;
    return 1;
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

/* @original Gfx_RasterizeTexturedTriangle (IGN_WIN.EXE @ 0x0045CA50, original source unknown)
 * Volatile captures preserve the shared read/publication schedule with VC4.2.
 */
void Gfx_RasterizeTexturedTriangle(const GfxTexturedTrianglePacket *packet) {
    const volatile GfxTexturedTrianglePacket *input = packet;
    volatile int x_start;
    volatile int y_start;
    volatile int x_end;
    volatile int y_end;
    volatile int comparison;
    volatile int bound;
    volatile unsigned int u_start;
    volatile unsigned int v_start;
    volatile unsigned int u_end;
    volatile unsigned int v_end;
    volatile unsigned int texture_word;
    volatile unsigned int lookup_word;
    volatile unsigned int gradient_u;
    volatile unsigned int gradient_v;
    volatile unsigned int frame_word;
    volatile int long_slope;
    volatile int short_slope;
    volatile GfxTriangleEdgeBufferHeader *volatile output;
    volatile GfxTriangleSpanEdgeRecord *volatile left_record;
    volatile GfxTriangleSpanEdgeRecord *volatile right_record;
    volatile unsigned int left_base;
    volatile unsigned int right_base;
    volatile unsigned int left_offset;
    volatile unsigned int right_offset;
    volatile unsigned int processed_rows;
    volatile int count;
    volatile int left_x;
    volatile int right_x;
    volatile unsigned int texture_u;
    volatile unsigned int texture_v;
    volatile unsigned int integer_u;
    volatile unsigned int packed_uv;
    volatile unsigned int span_count;
    volatile unsigned int destination;
    volatile unsigned int stride;
    g_triangleVertices.x0 = input->x0;
    g_triangleVertices.y0 = input->y0;
    g_triangleVertices.x1 = input->x1;
    g_triangleVertices.y1 = input->y1;
    g_triangleVertices.x2 = input->x2;
    g_triangleVertices.y2 = input->y2;
    g_triangleVertices.texture_u0 = input->texture_u0;
    g_triangleVertices.texture_v0 = input->texture_v0;
    g_triangleVertices.texture_u1 = input->texture_u1;
    g_triangleVertices.texture_v1 = input->texture_v1;
    g_triangleVertices.texture_u2 = input->texture_u2;
    frame_word = (unsigned int)(uintptr_t)g_triangleViewportFramebuffer;
    g_triangleVertices.texture_v2 = input->texture_v2;
    x_end = g_triangleVertices.x1;
    texture_word = (unsigned int)(uintptr_t)input->texture;
    comparison = g_triangleVertices.x0;
    g_triangleRasterTexture = (unsigned char *)(uintptr_t)texture_word;
    g_triangleRasterCursor = frame_word;
    if (comparison > x_end) {
        x_start = g_triangleVertices.x0;
        g_triangleRasterMinimumX = x_end;
        g_triangleRasterMaximumX = x_start;
    } else {
        x_end = g_triangleVertices.x1;
        x_start = g_triangleVertices.x0;
        g_triangleRasterMaximumX = x_end;
        g_triangleRasterMinimumX = x_start;
    }
    bound = g_triangleRasterMaximumX;
    comparison = g_triangleVertices.x2;
    x_end = g_triangleVertices.x2;
    if (comparison > bound) {
        g_triangleRasterMaximumX = x_end;
    } else {
        comparison = g_triangleRasterMinimumX;
        if (comparison > x_end) {
            g_triangleRasterMinimumX = x_end;
        }
    }
    y_end = g_triangleVertices.y2;
    comparison = g_triangleVertices.y0;
    if (comparison > y_end) {
        y_start = g_triangleVertices.y0;
        v_end = g_triangleVertices.texture_v2;
        x_end = g_triangleVertices.x2;
        g_triangleVertices.y2 = y_start;
        x_start = g_triangleVertices.x0;
        g_triangleVertices.y0 = y_end;
        v_start = g_triangleVertices.texture_v0;
        g_triangleVertices.x2 = x_start;
        g_triangleVertices.texture_v2 = v_start;
        g_triangleVertices.texture_v0 = v_end;
        u_end = g_triangleVertices.texture_u2;
        u_start = g_triangleVertices.texture_u0;
        g_triangleVertices.x0 = x_end;
        g_triangleVertices.texture_u2 = u_start;
        g_triangleVertices.texture_u0 = u_end;
    }
    y_end = g_triangleVertices.y1;
    comparison = g_triangleVertices.y0;
    if (comparison > y_end) {
        y_start = g_triangleVertices.y0;
        v_end = g_triangleVertices.texture_v1;
        x_end = g_triangleVertices.x1;
        g_triangleVertices.y1 = y_start;
        x_start = g_triangleVertices.x0;
        g_triangleVertices.y0 = y_end;
        v_start = g_triangleVertices.texture_v0;
        g_triangleVertices.x1 = x_start;
        g_triangleVertices.texture_v1 = v_start;
        g_triangleVertices.texture_v0 = v_end;
        u_end = g_triangleVertices.texture_u1;
        u_start = g_triangleVertices.texture_u0;
        g_triangleVertices.x0 = x_end;
        g_triangleVertices.texture_u1 = u_start;
        g_triangleVertices.texture_u0 = u_end;
    } else {
        y_end = g_triangleVertices.y1;
        comparison = g_triangleVertices.y2;
        if (comparison < y_end) {
            y_start = g_triangleVertices.y2;
            v_end = g_triangleVertices.texture_v1;
            x_end = g_triangleVertices.x1;
            g_triangleVertices.y1 = y_start;
            x_start = g_triangleVertices.x2;
            g_triangleVertices.y2 = y_end;
            v_start = g_triangleVertices.texture_v2;
            g_triangleVertices.x1 = x_start;
            g_triangleVertices.texture_v1 = v_start;
            g_triangleVertices.texture_v2 = v_end;
            u_end = g_triangleVertices.texture_u1;
            u_start = g_triangleVertices.texture_u2;
            g_triangleVertices.x2 = x_end;
            g_triangleVertices.texture_u1 = u_start;
            g_triangleVertices.texture_u2 = u_end;
        }
    }
    bound = g_triangleViewportState.clip_top_fixed;
    comparison = g_triangleVertices.y0;
    if (comparison < bound) {
        Gfx_RasterizeClippedTriangle(packet);
        return;
    }
    bound = g_triangleViewportState.clip_bottom_fixed;
    comparison = g_triangleVertices.y2;
    if (comparison > bound) {
        Gfx_RasterizeClippedTriangle(packet);
        return;
    }
    bound = g_triangleViewportState.clip_right_fixed;
    comparison = g_triangleRasterMaximumX;
    if (comparison > bound) {
        Gfx_RasterizeClippedTriangle(packet);
        return;
    }
    bound = g_triangleViewportState.clip_left_fixed;
    comparison = g_triangleRasterMinimumX;
    if (comparison < bound) {
        Gfx_RasterizeClippedTriangle(packet);
        return;
    }
    Gfx_ComputeTriangleGradients();
    lookup_word = (unsigned int)(uintptr_t)input->lookup;
    texture_word = (unsigned int)(uintptr_t)g_triangleRasterTexture;
    gradient_u = (unsigned int)g_triangleTextureGradients.texture_u;
    gradient_v = (unsigned int)g_triangleTextureGradients.texture_v;
    Gfx_SetTriangleSpanState(gradient_v, gradient_u, texture_word, lookup_word);
    y_end = g_triangleVertices.y2;
    x_end = g_triangleVertices.x2;
    y_start = g_triangleVertices.y0;
    x_start = g_triangleVertices.x0;
    long_slope = Gfx_ComputeTriangleEdgeSlope(x_start, y_start, x_end, y_end);
    y_end = g_triangleVertices.y1;
    x_end = g_triangleVertices.x1;
    y_start = g_triangleVertices.y0;
    x_start = g_triangleVertices.x0;
    short_slope = Gfx_ComputeTriangleEdgeSlope(x_start, y_start, x_end, y_end);
    y_start = g_triangleVertices.y0;
    x_end = g_triangleVertices.x1;
    x_start = g_triangleVertices.x0;
    g_triangleOrdinaryPacket.y0 = y_start;
    u_start = g_triangleVertices.texture_u0;
    g_triangleOrdinaryPacket.x0 = x_start;
    y_end = g_triangleVertices.y1;
    g_triangleOrdinaryPacket.x1 = x_end;
    v_start = g_triangleVertices.texture_v0;
    g_triangleOrdinaryPacket.y1 = y_end;
    u_end = g_triangleVertices.texture_u1;
    g_triangleOrdinaryPacket.texture_u0 = u_start;
    v_end = g_triangleVertices.texture_v1;
    g_triangleOrdinaryPacket.texture_v0 = v_start;
    g_triangleOrdinaryPacket.texture_u1 = u_end;
    g_triangleOrdinaryPacket.texture_v1 = v_end;
    if (long_slope > short_slope) {
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
        Gfx_BuildRawTriangleEdge(&g_triangleOrdinaryPacket, output);
        x_start = g_triangleVertices.x0;
        y_start = g_triangleVertices.y0;
        x_end = g_triangleVertices.x2;
        g_triangleOrdinaryPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleOrdinaryPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u0;
        g_triangleOrdinaryPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v0;
        g_triangleOrdinaryPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleOrdinaryPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleOrdinaryPacket.texture_v0 = v_start;
        g_triangleOrdinaryPacket.texture_u1 = u_end;
        g_triangleOrdinaryPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer1;
        Gfx_BuildCorrectedTriangleEdge(&g_triangleOrdinaryPacket, output);
        x_start = g_triangleVertices.x1;
        y_start = g_triangleVertices.y1;
        x_end = g_triangleVertices.x2;
        g_triangleOrdinaryPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleOrdinaryPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u1;
        g_triangleOrdinaryPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v1;
        g_triangleOrdinaryPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleOrdinaryPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleOrdinaryPacket.texture_v0 = v_start;
        g_triangleOrdinaryPacket.texture_u1 = u_end;
        g_triangleOrdinaryPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer2;
        Gfx_BuildRawTriangleEdge(&g_triangleOrdinaryPacket, output);
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
        y_start = output->start_y;
        stride = (unsigned int)g_triangleViewportState.row_stride;
        g_triangleRasterCursor += (unsigned int)y_start * stride;
        processed_rows = 0;
        left_offset = 0;
        right_offset = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer0;
                right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer1;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                texture_u = right_record->texture_u;
                left_x = left_record->x;
                integer_u = GFX_EDGE_SAR(texture_u, 8);
                texture_v = right_record->texture_v;
                packed_uv = (texture_v & 65535u) + (texture_u << 24);
                right_x = right_record->x;
                span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                destination = g_triangleRasterCursor;
                destination += (unsigned int)left_x + 1u;
                Gfx_DrawTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                    packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                stride = (unsigned int)g_triangleViewportState.row_stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
                g_triangleRasterCursor += stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                count = output->count;
            } while (count > (int)processed_rows);
        }
        right_offset = processed_rows * 12u;
        left_offset = 0;
        processed_rows = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer2;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer2;
                right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer1;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                texture_u = right_record->texture_u;
                left_x = left_record->x;
                integer_u = GFX_EDGE_SAR(texture_u, 8);
                texture_v = right_record->texture_v;
                packed_uv = (texture_v & 65535u) + (texture_u << 24);
                right_x = right_record->x;
                span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                destination = g_triangleRasterCursor;
                destination += (unsigned int)left_x + 1u;
                Gfx_DrawTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                    packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                stride = (unsigned int)g_triangleViewportState.row_stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer2;
                g_triangleRasterCursor += stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                count = output->count;
            } while (count > (int)processed_rows);
        }
    } else {
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
        Gfx_BuildCorrectedTriangleEdge(&g_triangleOrdinaryPacket, output);
        x_start = g_triangleVertices.x0;
        y_start = g_triangleVertices.y0;
        x_end = g_triangleVertices.x2;
        g_triangleOrdinaryPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleOrdinaryPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u0;
        g_triangleOrdinaryPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v0;
        g_triangleOrdinaryPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleOrdinaryPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleOrdinaryPacket.texture_v0 = v_start;
        g_triangleOrdinaryPacket.texture_u1 = u_end;
        g_triangleOrdinaryPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer1;
        Gfx_BuildRawTriangleEdge(&g_triangleOrdinaryPacket, output);
        x_start = g_triangleVertices.x1;
        y_start = g_triangleVertices.y1;
        x_end = g_triangleVertices.x2;
        g_triangleOrdinaryPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleOrdinaryPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u1;
        g_triangleOrdinaryPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v1;
        g_triangleOrdinaryPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleOrdinaryPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleOrdinaryPacket.texture_v0 = v_start;
        g_triangleOrdinaryPacket.texture_u1 = u_end;
        g_triangleOrdinaryPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer2;
        Gfx_BuildCorrectedTriangleEdge(&g_triangleOrdinaryPacket, output);
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer1;
        y_start = output->start_y;
        stride = (unsigned int)g_triangleViewportState.row_stride;
        g_triangleRasterCursor += (unsigned int)y_start * stride;
        processed_rows = 0;
        left_offset = 0;
        right_offset = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer1;
                right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer0;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                texture_u = right_record->texture_u;
                left_x = left_record->x;
                integer_u = GFX_EDGE_SAR(texture_u, 8);
                texture_v = right_record->texture_v;
                packed_uv = (texture_v & 65535u) + (texture_u << 24);
                right_x = right_record->x;
                span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                destination = g_triangleRasterCursor;
                destination += (unsigned int)left_x + 1u;
                Gfx_DrawTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                    packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                stride = (unsigned int)g_triangleViewportState.row_stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
                g_triangleRasterCursor += stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                count = output->count;
            } while (count > (int)processed_rows);
        }
        left_offset = processed_rows * 12u;
        right_offset = 0;
        processed_rows = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer2;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer1;
                right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer2;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                texture_u = right_record->texture_u;
                left_x = left_record->x;
                integer_u = GFX_EDGE_SAR(texture_u, 8);
                texture_v = right_record->texture_v;
                packed_uv = (texture_v & 65535u) + (texture_u << 24);
                right_x = right_record->x;
                span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                destination = g_triangleRasterCursor;
                destination += (unsigned int)left_x + 1u;
                Gfx_DrawTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                    packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                stride = (unsigned int)g_triangleViewportState.row_stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer2;
                g_triangleRasterCursor += stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                count = output->count;
            } while (count > (int)processed_rows);
        }
    }
}

/* @original Gfx_RasterizeClippedTriangle (IGN_WIN.EXE @ 0x0045D170, original source unknown)
 * Volatile captures preserve the shared read/publication schedule with VC4.2.
 */
void Gfx_RasterizeClippedTriangle(const GfxTexturedTrianglePacket *packet) {
    const volatile GfxTexturedTrianglePacket *input = packet;
    volatile int x_start;
    volatile int y_start;
    volatile int x_end;
    volatile int y_end;
    volatile int comparison;
    volatile int bound;
    volatile unsigned int u_start;
    volatile unsigned int v_start;
    volatile unsigned int u_end;
    volatile unsigned int v_end;
    volatile unsigned int texture_word;
    volatile unsigned int lookup_word;
    volatile unsigned int gradient_u;
    volatile unsigned int gradient_v;
    volatile int long_slope;
    volatile int short_slope;
    volatile GfxTriangleEdgeBufferHeader *volatile output;
    volatile GfxTriangleSpanEdgeRecord *volatile left_record;
    volatile GfxTriangleSpanEdgeRecord *volatile right_record;
    volatile unsigned int left_base;
    volatile unsigned int right_base;
    volatile unsigned int left_offset;
    volatile unsigned int right_offset;
    volatile unsigned int processed_rows;
    volatile int count;
    volatile int left_x;
    volatile int right_x;
    volatile unsigned int texture_u;
    volatile unsigned int texture_v;
    volatile unsigned int integer_u;
    volatile unsigned int packed_uv;
    volatile unsigned int span_count;
    volatile unsigned int destination;
    volatile unsigned int stride;
    volatile int clip_left;
    bound = g_triangleViewportState.clip_top_fixed;
    comparison = g_triangleVertices.y2;
    if (comparison < bound) {
        return;
    }
    bound = g_triangleViewportState.clip_bottom_fixed;
    comparison = g_triangleVertices.y0;
    if (comparison > bound) {
        return;
    }
    bound = g_triangleViewportState.clip_right_fixed;
    comparison = g_triangleRasterMinimumX;
    if (comparison > bound) {
        return;
    }
    bound = g_triangleViewportState.clip_left_fixed;
    comparison = g_triangleRasterMaximumX;
    if (comparison < bound) {
        return;
    }
    Gfx_ComputeTriangleGradients();
    texture_word = (unsigned int)(uintptr_t)g_triangleRasterTexture;
    lookup_word = (unsigned int)(uintptr_t)input->lookup;
    gradient_u = (unsigned int)g_triangleTextureGradients.texture_u;
    gradient_v = (unsigned int)g_triangleTextureGradients.texture_v;
    Gfx_SetTriangleSpanState(gradient_v, gradient_u, texture_word, lookup_word);
    y_end = g_triangleVertices.y2;
    x_end = g_triangleVertices.x2;
    y_start = g_triangleVertices.y1;
    x_start = g_triangleVertices.x1;
    long_slope = Gfx_ComputeTriangleEdgeSlope(x_start, y_start, x_end, y_end);
    y_end = g_triangleVertices.y1;
    x_end = g_triangleVertices.x1;
    y_start = g_triangleVertices.y0;
    x_start = g_triangleVertices.x0;
    short_slope = Gfx_ComputeTriangleEdgeSlope(x_start, y_start, x_end, y_end);
    y_start = g_triangleVertices.y0;
    x_end = g_triangleVertices.x1;
    x_start = g_triangleVertices.x0;
    g_triangleClippedPacket.y0 = y_start;
    u_start = g_triangleVertices.texture_u0;
    g_triangleClippedPacket.x0 = x_start;
    y_end = g_triangleVertices.y1;
    g_triangleClippedPacket.x1 = x_end;
    v_start = g_triangleVertices.texture_v0;
    g_triangleClippedPacket.y1 = y_end;
    u_end = g_triangleVertices.texture_u1;
    g_triangleClippedPacket.texture_u0 = u_start;
    v_end = g_triangleVertices.texture_v1;
    g_triangleClippedPacket.texture_v0 = v_start;
    g_triangleClippedPacket.texture_u1 = u_end;
    g_triangleClippedPacket.texture_v1 = v_end;
    if (long_slope > short_slope) {
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
        Gfx_BuildClippedRawTriangleEdge(&g_triangleClippedPacket, output);
        x_start = g_triangleVertices.x0;
        y_start = g_triangleVertices.y0;
        x_end = g_triangleVertices.x2;
        g_triangleClippedPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleClippedPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u0;
        g_triangleClippedPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v0;
        g_triangleClippedPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleClippedPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleClippedPacket.texture_v0 = v_start;
        g_triangleClippedPacket.texture_u1 = u_end;
        g_triangleClippedPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer1;
        Gfx_BuildClippedCorrectedTriangleEdge(&g_triangleClippedPacket, output);
        x_start = g_triangleVertices.x1;
        y_start = g_triangleVertices.y1;
        x_end = g_triangleVertices.x2;
        g_triangleClippedPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleClippedPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u1;
        g_triangleClippedPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v1;
        g_triangleClippedPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleClippedPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleClippedPacket.texture_v0 = v_start;
        g_triangleClippedPacket.texture_u1 = u_end;
        g_triangleClippedPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer2;
        Gfx_BuildClippedRawTriangleEdge(&g_triangleClippedPacket, output);
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
        y_start = output->start_y;
        stride = (unsigned int)g_triangleViewportState.row_stride;
        g_triangleRasterCursor += (unsigned int)y_start * stride;
        processed_rows = 0;
        left_offset = 0;
        right_offset = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer0;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                left_x = left_record->x;
                clip_left = g_triangleViewportState.clip_left_integer;
                if (clip_left > left_x) {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer1;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    span_count = (unsigned int)right_x - (unsigned int)clip_left;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    destination = (unsigned int)clip_left + g_triangleRasterCursor;
                    Gfx_DrawClippedTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                        packed_uv, integer_u);
                } else {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer1;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                    destination = g_triangleRasterCursor;
                    destination += (unsigned int)left_x + 1u;
                    Gfx_DrawTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                    packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                }
                stride = (unsigned int)g_triangleViewportState.row_stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                g_triangleRasterCursor += stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
                count = output->count;
            } while (count > (int)processed_rows);
        }
        right_offset = processed_rows * 12u;
        left_offset = 0;
        processed_rows = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer2;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer2;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                left_x = left_record->x;
                clip_left = g_triangleViewportState.clip_left_integer;
                if (clip_left > left_x) {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer1;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    span_count = (unsigned int)right_x - (unsigned int)clip_left;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    destination = (unsigned int)clip_left + g_triangleRasterCursor;
                    Gfx_DrawClippedTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                        packed_uv, integer_u);
                } else {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer1;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                    destination = g_triangleRasterCursor;
                    destination += (unsigned int)left_x + 1u;
                    Gfx_DrawTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                    packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                }
                stride = (unsigned int)g_triangleViewportState.row_stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                g_triangleRasterCursor += stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer2;
                count = output->count;
            } while (count > (int)processed_rows);
        }
    } else {
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
        Gfx_BuildClippedCorrectedTriangleEdge(&g_triangleClippedPacket, output);
        x_start = g_triangleVertices.x0;
        y_start = g_triangleVertices.y0;
        x_end = g_triangleVertices.x2;
        g_triangleClippedPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleClippedPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u0;
        g_triangleClippedPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v0;
        g_triangleClippedPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleClippedPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleClippedPacket.texture_v0 = v_start;
        g_triangleClippedPacket.texture_u1 = u_end;
        g_triangleClippedPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer1;
        Gfx_BuildClippedRawTriangleEdge(&g_triangleClippedPacket, output);
        x_start = g_triangleVertices.x1;
        y_start = g_triangleVertices.y1;
        x_end = g_triangleVertices.x2;
        g_triangleClippedPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleClippedPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u1;
        g_triangleClippedPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v1;
        g_triangleClippedPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleClippedPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleClippedPacket.texture_v0 = v_start;
        g_triangleClippedPacket.texture_u1 = u_end;
        g_triangleClippedPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer2;
        Gfx_BuildClippedCorrectedTriangleEdge(&g_triangleClippedPacket, output);
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer1;
        y_start = output->start_y;
        stride = (unsigned int)g_triangleViewportState.row_stride;
        g_triangleRasterCursor += (unsigned int)y_start * stride;
        processed_rows = 0;
        left_offset = 0;
        right_offset = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer1;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                left_x = left_record->x;
                clip_left = g_triangleViewportState.clip_left_integer;
                if (clip_left > left_x) {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer0;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    span_count = (unsigned int)right_x - (unsigned int)clip_left;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    destination = (unsigned int)clip_left + g_triangleRasterCursor;
                    Gfx_DrawClippedTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                        packed_uv, integer_u);
                } else {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer0;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                    destination = g_triangleRasterCursor;
                    destination += (unsigned int)left_x + 1u;
                    Gfx_DrawTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                    packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                }
                stride = (unsigned int)g_triangleViewportState.row_stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                g_triangleRasterCursor += stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer0;
                count = output->count;
            } while (count > (int)processed_rows);
        }
        left_offset = processed_rows * 12u;
        right_offset = 0;
        processed_rows = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer2;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer1;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                left_x = left_record->x;
                clip_left = g_triangleViewportState.clip_left_integer;
                if (clip_left > left_x) {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer2;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    span_count = (unsigned int)right_x - (unsigned int)clip_left;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    destination = (unsigned int)clip_left + g_triangleRasterCursor;
                    Gfx_DrawClippedTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                        packed_uv, integer_u);
                } else {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceBBuffer2;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                    destination = g_triangleRasterCursor;
                    destination += (unsigned int)left_x + 1u;
                    Gfx_DrawTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                    packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                }
                stride = (unsigned int)g_triangleViewportState.row_stride;
                left_offset += 12u;
                g_triangleRasterCursor += stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceBBuffer2;
                right_offset += 12u;
                processed_rows++;
                count = output->count;
            } while (count > (int)processed_rows);
        }
    }
}

extern volatile GfxTransformedSpriteScratch g_transformedSpriteScratch; /* VA 0x004BAF1C */

/* @original Gfx_PrepareTransformedSprite (IGN_WIN.EXE @ 0x00468C70, unknown original source) */
void Gfx_PrepareTransformedSprite(const GfxTransformedSpriteInput *input)
{
    const volatile GfxTransformedSpriteInput *live = input;
    const volatile uint32_t *prepared = live->prepared;
    const volatile int32_t *coefficients;
    volatile uint32_t *corners = (volatile uint32_t *)&g_transformedSpriteScratch;
    volatile GfxTexturedTrianglePacket *packet = &g_transformedSpriteScratch.packet;
    union { __int64 value; uint32_t words[2]; } product;
    uint32_t left, right, value, previous, span;
    unsigned i;

#define GFX_SPRITE_PRODUCT() \
    do { \
        product.value = (__int64)(int32_t)left * (int32_t)right; \
        value = (product.words[0] >> 16) | (product.words[1] << 16); \
    } while (0)

    g_transformedSpriteScratch.param_u0 = prepared[3];
    g_transformedSpriteScratch.param_v0 = prepared[5] - 16u;
    g_transformedSpriteScratch.param_u1 = prepared[2];
    g_transformedSpriteScratch.param_v1 = prepared[4] - 16u;
    g_transformedSpriteScratch.lookup = (unsigned char *)(uintptr_t)prepared[7];
    g_transformedSpriteScratch.texture = (unsigned char *)(uintptr_t)prepared[6];
    coefficients = live->coefficients;
    left = 0u - prepared[0];
    right = (uint32_t)coefficients[0];
    GFX_SPRITE_PRODUCT();
    g_transformedSpriteScratch.corner0_x = value;
    left = 0u - prepared[1];
    right = (uint32_t)coefficients[2];
    GFX_SPRITE_PRODUCT();
    previous = (uint32_t)g_transformedSpriteScratch.corner0_x;
    g_transformedSpriteScratch.corner0_x = previous + value;
    left = 0u - prepared[0];
    right = (uint32_t)coefficients[1];
    GFX_SPRITE_PRODUCT();
    g_transformedSpriteScratch.corner0_y = value;
    left = 0u - prepared[1];
    right = (uint32_t)coefficients[3];
    GFX_SPRITE_PRODUCT();
    previous = (uint32_t)g_transformedSpriteScratch.corner0_y;
    g_transformedSpriteScratch.corner0_y = previous + value;

    span = prepared[4] - 16u;
    span -= prepared[2];
    left = (uint32_t)coefficients[1]; right = span;
    GFX_SPRITE_PRODUCT();
    g_transformedSpriteScratch.corner1_y = value;
    left = (uint32_t)coefficients[0]; right = span;
    GFX_SPRITE_PRODUCT();
    g_transformedSpriteScratch.corner1_x = value;
    span = prepared[5] - 16u;
    span -= prepared[3];
    left = (uint32_t)coefficients[3]; right = span;
    GFX_SPRITE_PRODUCT();
    previous = (uint32_t)g_transformedSpriteScratch.corner0_y;
    value += previous;
    g_transformedSpriteScratch.corner2_y = value;
    previous = (uint32_t)g_transformedSpriteScratch.corner1_y;
    g_transformedSpriteScratch.corner3_y = value + previous;
    value = (uint32_t)g_transformedSpriteScratch.corner1_y;
    value += (uint32_t)g_transformedSpriteScratch.corner0_y;
    g_transformedSpriteScratch.corner1_y = value;
    left = (uint32_t)coefficients[2]; right = span;
    GFX_SPRITE_PRODUCT();
    previous = (uint32_t)g_transformedSpriteScratch.corner0_x;
    value += previous;
    g_transformedSpriteScratch.corner2_x = value;
    previous = (uint32_t)g_transformedSpriteScratch.corner1_x;
    g_transformedSpriteScratch.corner3_x = value + previous;
    value = (uint32_t)g_transformedSpriteScratch.corner1_x;
    value += (uint32_t)g_transformedSpriteScratch.corner0_x;
    g_transformedSpriteScratch.corner1_x = value;
    for (i = 0; i < 8; ++i) {
        value = corners[i];
        value += (uint32_t)((i & 1u) ? live->position_y : live->position_x);
        corners[i] = value;
    }

    packet->x0 = g_transformedSpriteScratch.corner0_x;
    packet->y0 = g_transformedSpriteScratch.corner0_y;
    packet->x1 = g_transformedSpriteScratch.corner1_x;
    packet->y1 = g_transformedSpriteScratch.corner1_y;
    packet->x2 = g_transformedSpriteScratch.corner2_x;
    packet->y2 = g_transformedSpriteScratch.corner2_y;
    value = g_transformedSpriteScratch.param_u0;
    packet->texture_v0 = value; packet->texture_v1 = value;
    packet->texture_v2 = g_transformedSpriteScratch.param_v0;
    value = g_transformedSpriteScratch.param_u1;
    packet->texture_u0 = value; packet->texture_u2 = value;
    packet->texture_u1 = g_transformedSpriteScratch.param_v1;
    packet->texture = g_transformedSpriteScratch.texture;
    packet->lookup = g_transformedSpriteScratch.lookup;
    Gfx_RasterizeTexturedTriangle((const GfxTexturedTrianglePacket *)packet);
    packet->x0 = g_transformedSpriteScratch.corner1_x;
    packet->y0 = g_transformedSpriteScratch.corner1_y;
    packet->x1 = g_transformedSpriteScratch.corner2_x;
    packet->y1 = g_transformedSpriteScratch.corner2_y;
    packet->x2 = g_transformedSpriteScratch.corner3_x;
    packet->y2 = g_transformedSpriteScratch.corner3_y;
    packet->texture_v0 = g_transformedSpriteScratch.param_u0;
    value = g_transformedSpriteScratch.param_v0;
    packet->texture_v1 = value; packet->texture_v2 = value;
    value = g_transformedSpriteScratch.param_v1;
    packet->texture_u0 = value; packet->texture_u2 = value;
    packet->texture_u1 = g_transformedSpriteScratch.param_u1;
    packet->texture = g_transformedSpriteScratch.texture;
    packet->lookup = g_transformedSpriteScratch.lookup;
    Gfx_RasterizeTexturedTriangle((const GfxTexturedTrianglePacket *)packet);
#undef GFX_SPRITE_PRODUCT
}

volatile unsigned int g_spriteBlitSource = 0; /* VA 0x004BAD28 */
volatile int g_spriteBlitWidth = 0; /* VA 0x004BAD2C */
volatile int g_spriteBlitHeight = 0; /* VA 0x004BAD30 */
volatile GfxTransformedSpriteInput g_transformedSpriteInput = {0, 0, 0, 0, 0}; /* VA 0x004BAD34 */

/* @original Gfx_RasterizeSpritePacket (IGN_WIN.EXE @ 0x00465BB5, unknown original source) */
void Gfx_RasterizeSpritePacket(const GfxSpriteRasterPacket *packet)
{
    const volatile GfxSpriteRasterPacket *live = packet;
    const volatile uint32_t *volatile prepared;
    const volatile GfxPoint2D *volatile position;
    volatile uint32_t screen_x, screen_y, value, previous, delta, bound;
    uint32_t source, destination, rows, remaining, old_remaining, lookup;
    uint32_t packed;
    volatile uint32_t destination0, destination1, destination2, destination3, destination5;
    volatile uint32_t source0, source1, source2, source3, source5;
    volatile uint32_t pending_right, pending_left, result2, result3, result4;
    volatile uint32_t carry_source, carry_destination;

#define GFX_SPRITE_BYTE(base, offset) \
    (*(volatile uint8_t *)(uintptr_t)((base) + (offset)))
#define GFX_SPRITE_LOOKUP(texel, old_pixel) \
    (*(const volatile uint8_t *)(uintptr_t)(lookup | ((texel) << 8) | (old_pixel)))

    if (live->coefficients) {
        position = live->position;
        g_transformedSpriteInput.position_x = position->x;
        g_transformedSpriteInput.position_y = position->y;
        g_transformedSpriteInput.prepared = live->prepared;
        g_transformedSpriteInput.coefficients = live->coefficients;
        Gfx_PrepareTransformedSprite((const GfxTransformedSpriteInput *)&g_transformedSpriteInput);
        return;
    }
    prepared = live->prepared;
    value = prepared[3];
    previous = *(const volatile uint8_t *)((uintptr_t)prepared + 9u);
    value = (value & 0xffffff00u) | previous;
    value += prepared[6];
    g_spriteBlitSource = value;
    value = prepared[4];
    value = GFX_EDGE_SAR(value, 8);
    previous = prepared[2];
    previous = GFX_EDGE_SAR(previous, 8);
    g_spriteBlitWidth = value - previous;
    value = prepared[5];
    value = GFX_EDGE_SAR(value, 8);
    previous = prepared[3];
    previous = GFX_EDGE_SAR(previous, 8);
    g_spriteBlitHeight = value - previous;
    position = live->position;
    screen_x = (uint32_t)position->x;
    screen_y = (uint32_t)position->y;
    screen_x -= prepared[0];
    screen_y -= prepared[1];
    screen_x = GFX_EDGE_SAR(screen_x, 8);
    screen_y = GFX_EDGE_SAR(screen_y, 8);

    bound = (uint32_t)g_triangleViewportState.clip_top_integer;
    if ((int32_t)screen_y < (int32_t)bound) {
        delta = 0u - screen_y;
        delta += (uint32_t)g_triangleViewportState.clip_top_integer;
        previous = (uint32_t)g_spriteBlitHeight;
        g_spriteBlitHeight = previous - delta;
        if ((int32_t)previous <= (int32_t)delta)
            return;
        value = g_spriteBlitSource;
        g_spriteBlitSource = value + (delta << 8);
        screen_y = (uint32_t)g_triangleViewportState.clip_top_integer;
    }
    value = screen_y;
    value += (uint32_t)g_spriteBlitHeight;
    bound = (uint32_t)g_triangleViewportState.clip_bottom_integer;
    delta = value - bound;
    if ((int32_t)value > (int32_t)bound) {
        previous = (uint32_t)g_spriteBlitHeight;
        g_spriteBlitHeight = previous - delta;
        if ((int32_t)previous <= (int32_t)delta)
            return;
    }
    bound = (uint32_t)g_triangleViewportState.clip_left_integer;
    if ((int32_t)screen_x < (int32_t)bound) {
        delta = 0u - screen_x;
        delta += (uint32_t)g_triangleViewportState.clip_left_integer;
        previous = (uint32_t)g_spriteBlitWidth;
        g_spriteBlitWidth = previous - delta;
        if ((int32_t)previous <= (int32_t)delta)
            return;
        value = g_spriteBlitSource;
        g_spriteBlitSource = value + delta;
        screen_x = (uint32_t)g_triangleViewportState.clip_left_integer;
    }
    value = screen_x;
    value += (uint32_t)g_spriteBlitWidth;
    bound = (uint32_t)g_triangleViewportState.clip_right_integer;
    delta = value - bound;
    if ((int32_t)value > (int32_t)bound) {
        previous = (uint32_t)g_spriteBlitWidth;
        g_spriteBlitWidth = previous - delta;
        if ((int32_t)previous <= (int32_t)delta)
            return;
    }
    value = (uint32_t)g_triangleViewportState.row_stride;
    value *= screen_y;
    prepared = live->prepared;
    value += screen_x;
    value += (uint32_t)(uintptr_t)g_triangleViewportFramebuffer;
    destination = value;
    lookup = prepared[7] & 0xffff0000u;
    rows = (uint32_t)g_spriteBlitHeight;
    source = g_spriteBlitSource;
    remaining = (uint32_t)g_spriteBlitWidth;

    /* Only clipping subtractions reject nonpositive sizes. Preserve the
     * wrapping row countdown and the grouped prefetch order for aliases. */
begin_row:
    old_remaining = remaining;
    remaining -= 6u;
    if ((int32_t)old_remaining < 6)
        goto small_span;
    destination5 = GFX_SPRITE_BYTE(destination, remaining + 5u);
    carry_source = GFX_SPRITE_BYTE(source, remaining + 4u);
    source5 = GFX_SPRITE_BYTE(source, remaining + 5u);
    carry_destination = GFX_SPRITE_BYTE(destination, remaining + 4u);
    pending_right = GFX_SPRITE_LOOKUP(source5, destination5);
draw_group:
    destination3 = GFX_SPRITE_BYTE(destination, remaining + 3u);
    result4 = GFX_SPRITE_LOOKUP(carry_source, carry_destination);
    source3 = GFX_SPRITE_BYTE(source, remaining + 3u);
    destination2 = GFX_SPRITE_BYTE(destination, remaining + 2u);
    packed = (pending_right << 24) | (result4 << 16);
    source2 = GFX_SPRITE_BYTE(source, remaining + 2u);
    result3 = GFX_SPRITE_LOOKUP(source3, destination3);
    destination1 = GFX_SPRITE_BYTE(destination, remaining + 1u);
    result2 = GFX_SPRITE_LOOKUP(source2, destination2);
    carry_destination = GFX_SPRITE_BYTE(destination, remaining);
    source1 = GFX_SPRITE_BYTE(source, remaining + 1u);
    packed |= (result3 << 8) | result2;
    *(volatile uint32_t *)(uintptr_t)(destination + remaining + 2u) = packed;
    carry_source = GFX_SPRITE_BYTE(source, remaining);
    remaining -= 4u;
    pending_right = GFX_SPRITE_LOOKUP(source1, destination1);
    if ((int32_t)remaining >= 0)
        goto draw_group;
finish_pending:
    GFX_SPRITE_BYTE(destination, remaining + 5u) = (uint8_t)pending_right;
    remaining += 3u;
    pending_left = GFX_SPRITE_LOOKUP(carry_source, carry_destination);
    if ((int32_t)remaining < 0)
        goto write_first;
byte_tail:
    source0 = GFX_SPRITE_BYTE(source, remaining);
    GFX_SPRITE_BYTE(destination, remaining + 1u) = (uint8_t)pending_left;
    destination0 = GFX_SPRITE_BYTE(destination, remaining);
    --remaining;
    pending_left = GFX_SPRITE_LOOKUP(source0, destination0);
    if ((int32_t)remaining >= 0)
        goto byte_tail;
write_first:
    GFX_SPRITE_BYTE(destination, 0u) = (uint8_t)pending_left;
next_row:
    value = (uint32_t)g_triangleViewportState.row_stride;
    source += 256u;
    destination += value;
    --rows;
    remaining = (uint32_t)g_spriteBlitWidth;
    if (rows != 0)
        goto begin_row;
    return;
small_span:
    remaining += 4u;
    if ((int32_t)remaining < 0)
        goto one_pixel;
    destination1 = GFX_SPRITE_BYTE(destination, remaining + 1u);
    carry_source = GFX_SPRITE_BYTE(source, remaining);
    source1 = GFX_SPRITE_BYTE(source, remaining + 1u);
    carry_destination = GFX_SPRITE_BYTE(destination, remaining);
    remaining -= 4u;
    pending_right = GFX_SPRITE_LOOKUP(source1, destination1);
    goto finish_pending;
one_pixel:
    ++remaining;
    if ((int32_t)remaining < 0)
        goto next_row;
    destination0 = GFX_SPRITE_BYTE(destination, 0u);
    source0 = GFX_SPRITE_BYTE(source, 0u);
    pending_left = GFX_SPRITE_LOOKUP(source0, destination0);
    goto write_first;
#undef GFX_SPRITE_LOOKUP
#undef GFX_SPRITE_BYTE
}

volatile unsigned int g_spritePreparedStorage[8] = {0, 0, 0, 0, 0, 0, 0, 0}; /* VA 0x004BA758 */
volatile GfxSpriteRasterPacket g_spriteRasterPacket = {
    4u,
    (const GfxPoint2D *)0,
    (const unsigned int *)g_spritePreparedStorage,
    (const int *)0
}; /* VA 0x004BA778 */
extern const unsigned char *volatile g_spriteRenderLookup; /* VA 0x0063F2D8; shared PE zero region */

/* @original Gfx_SubmitSpriteRequest (IGN_WIN.EXE @ 0x00457370, unknown original source) */
void Gfx_SubmitSpriteRequest(void)
{
    GfxSpriteDescriptor descriptor;
    const volatile GfxSpriteRequest *request = g_activeSpriteRequest;
    const volatile GfxSpriteHandle *handle;
    uint32_t word4, value, origin_y;

    g_spriteRasterPacket.position = (const GfxPoint2D *)request->position;
    g_spriteRasterPacket.coefficients = (const int *)request->coefficients;
    handle = request->handle;
    Gfx_CopySpriteDescriptor(&descriptor, handle->image_id);
    g_spritePreparedStorage[0] = (uint32_t)handle->origin_x;
    word4 = descriptor.words[4];
    origin_y = (uint32_t)handle->origin_y;
    g_spritePreparedStorage[1] = origin_y;
    g_spritePreparedStorage[2] = (word4 & 255u) << 8;
    g_spritePreparedStorage[3] = word4 & 0xff00u;
    value = descriptor.words[1] << 8;
    value += g_spritePreparedStorage[2];
    g_spritePreparedStorage[6] = word4 & 0xffff0000u;
    g_spritePreparedStorage[4] = value;
    value = descriptor.words[2] << 8;
    value += g_spritePreparedStorage[3];
    g_spritePreparedStorage[5] = value;
    g_spritePreparedStorage[7] = (uint32_t)(uintptr_t)g_spriteRenderLookup;
    Gfx_RasterizeSpritePacket((const GfxSpriteRasterPacket *)&g_spriteRasterPacket);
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

/* @original Gfx_SubmitDrawListTriangleRequest (IGN_WIN.EXE @ 0x004572C0) */
void Gfx_SubmitDrawListTriangleRequest(void)
{
    /* Each slot holds a pointer. Packet stores can replace a later pointer
     * or change the data behind it, even between X and Y of one vertex. */
    const volatile unsigned int *volatile *request;
    volatile unsigned int *packet = g_triangleWorkspacePacket;
    int i;

    request = (const volatile unsigned int *volatile *)g_activeSpriteRequest;
    packet[1] = request[0][0];
    packet[2] = request[0][1];
    packet[3] = request[1][0];
    packet[4] = request[1][1];

    request = (const volatile unsigned int *volatile *)g_activeSpriteRequest;
    packet[5] = request[2][0];
    packet[6] = request[2][1];

    /* Copy three UV pairs, then the texture word. Leave the header intact. */
    request = (const volatile unsigned int *volatile *)g_activeSpriteRequest;
    for (i = 0; i < 6; ++i)
        packet[7 + i] = request[3][2 + i];
    packet[13] = request[3][0];
    Gfx_RasterizeWorkspaceATriangle((const GfxTexturedTrianglePacket *)packet);
}

/* @original Gfx_SpriteDrawListNative (IGN_WIN.EXE @ 0x00457250) */
int Gfx_SpriteDrawListNative(const unsigned int *list)
{
    const volatile unsigned int *cursor = list;

    /* Each group has a header, a run of batch addresses and a zero.
     * Another zero in place of a header ends the list. */
    while (*cursor) {
        Gfx_SpriteDrawListCallback(*cursor++);
        while (*cursor) {
            const volatile unsigned int *batch = (const volatile unsigned int *)*cursor++;
            g_activeSpriteRequest = (volatile GfxSpriteRequest *)batch;
            while (*batch) {
                unsigned int step;

                Gfx_SubmitDrawListTriangleRequest();
                /* The rasterizer can change either the stride or the cursor. */
                step = g_triangleDrawListStride * sizeof(unsigned int);
                g_activeSpriteRequest = (volatile GfxSpriteRequest *)
                    ((uintptr_t)g_activeSpriteRequest + step);
                batch = (const volatile unsigned int *)g_activeSpriteRequest;
            }
        }
        ++cursor;
    }
    return 1;
}

extern volatile unsigned int g_triangleSpanWorkspaceAByteStep;
extern volatile unsigned int g_triangleSpanWorkspaceAPackedStep;
extern volatile unsigned int g_triangleSpanWorkspaceATextureWord;
extern volatile unsigned int g_triangleSpanWorkspaceALeftSample;

/* @original Gfx_SetWorkspaceATriangleSpanCore (IGN_WIN.EXE @ 0x00468030, unknown original source) */
void Gfx_SetWorkspaceATriangleSpanCore(unsigned int gradient_v, unsigned int gradient_u,
        unsigned int texture_word)
{
    uint32_t backward_u = 0u - gradient_u;
    uint32_t backward_v = 0u - gradient_v;

    g_triangleSpanWorkspaceATextureWord = texture_word;
    *(volatile uint8_t *)&g_triangleSpanWorkspaceAByteStep = (uint8_t)(backward_u >> 16);
    g_triangleSpanWorkspaceAPackedStep = (backward_u << 16) | ((backward_v >> 8) & 0xffffu);
}

/* @original Gfx_SetWorkspaceATriangleSpanState (IGN_WIN.EXE @ 0x0045D7E0, unknown original source) */
void Gfx_SetWorkspaceATriangleSpanState(unsigned int gradient_v, unsigned int gradient_u,
        unsigned int texture_word)
{
    Gfx_SetWorkspaceATriangleSpanCore(gradient_v, gradient_u, texture_word);
}

static __inline uint32_t Gfx_DrawWorkspaceASpanPixels(uint8_t *destination,
    int count, uint32_t packed_uv, uint32_t texture, uint8_t byte_step, uint32_t packed_step)
{
    uint32_t index = (uint32_t)count - 4u;

    while ((int32_t)index >= 0) {
        volatile uint8_t first = Gfx_ReadSpanTexture(&packed_uv, packed_step, &texture, byte_step);
        volatile uint8_t second = Gfx_ReadSpanTexture(&packed_uv, packed_step, &texture, byte_step);
        volatile uint8_t third = Gfx_ReadSpanTexture(&packed_uv, packed_step, &texture, byte_step);
        uint8_t fourth = Gfx_ReadSpanTexture(&packed_uv, packed_step, &texture, byte_step);
        uint32_t pixels = (uint32_t)first << 24 | (uint32_t)second << 16 | (uint32_t)third << 8 | fourth;

        *(volatile uint32_t *)((uintptr_t)destination + index) = pixels;
        index -= 4u;
    }
    index += 3u;
    while ((int32_t)index >= 0) {
        uint8_t texel = Gfx_ReadSpanTexture(&packed_uv, packed_step, &texture, byte_step);
        *(volatile uint8_t *)((uintptr_t)destination + index) = texel;
        --index;
    }
    return index;
}

/* @original Gfx_DrawWorkspaceATriangleSpanCore (IGN_WIN.EXE @ 0x00468050, unknown original source) */
void Gfx_DrawWorkspaceATriangleSpanCore(unsigned char *destination, int count,
    unsigned int packed_uv, unsigned int integer_u, const GfxTriangleSpanEdgeRecord *left)
{
    volatile uint32_t texture_word = g_triangleSpanWorkspaceATextureWord;
    uint32_t texture;
    const volatile uint8_t *edge = (const volatile uint8_t *)left;
    volatile uint8_t u = edge[4];
    uint8_t v = edge[0];
    uint8_t byte_step;
    uint32_t packed_step, index;
    const volatile uint8_t *sample =
        (const volatile uint8_t *)(uintptr_t)((texture_word & 0xffff0000u) | (uint32_t)v << 8 | u);

    *(volatile uint8_t *)&g_triangleSpanWorkspaceALeftSample = *sample;
    texture = (texture_word & 0xffff0000u) | (integer_u & 0xffffu);
    byte_step = *(const volatile uint8_t *)&g_triangleSpanWorkspaceAByteStep;
    packed_step = g_triangleSpanWorkspaceAPackedStep;

    index = Gfx_DrawWorkspaceASpanPixels(destination, count, packed_uv, texture, byte_step, packed_step);
    if ((int32_t)(index + 1u) >= 0)
        *(volatile uint8_t *)((uintptr_t)destination + index) =
            *(const volatile uint8_t *)&g_triangleSpanWorkspaceALeftSample;
}

/* @original Gfx_DrawWorkspaceATriangleSpan (IGN_WIN.EXE @ 0x0045D800, unknown original source) */
void Gfx_DrawWorkspaceATriangleSpan(unsigned char *destination, int count,
    unsigned int packed_uv, unsigned int integer_u, const GfxTriangleSpanEdgeRecord *left)
{
    Gfx_DrawWorkspaceATriangleSpanCore(destination, count, packed_uv, integer_u, left);
}

/* @original Gfx_DrawWorkspaceAClippedTriangleSpanCore (IGN_WIN.EXE @ 0x004680C6, unknown original source) */
void Gfx_DrawWorkspaceAClippedTriangleSpanCore(unsigned char *destination, int count,
    unsigned int packed_uv, unsigned int integer_u)
{
    uint32_t texture = (g_triangleSpanWorkspaceATextureWord & 0xffff0000u) | (integer_u & 0xffffu);
    uint8_t byte_step = *(const volatile uint8_t *)&g_triangleSpanWorkspaceAByteStep;
    uint32_t packed_step = g_triangleSpanWorkspaceAPackedStep;

    Gfx_DrawWorkspaceASpanPixels(destination, count, packed_uv, texture, byte_step, packed_step);
}

/* @original Gfx_DrawWorkspaceAClippedTriangleSpan (IGN_WIN.EXE @ 0x0045D820, unknown original source) */
void Gfx_DrawWorkspaceAClippedTriangleSpan(unsigned char *destination, int count,
    unsigned int packed_uv, unsigned int integer_u)
{
    Gfx_DrawWorkspaceAClippedTriangleSpanCore(destination, count, packed_uv, integer_u);
}

/* @original Gfx_ComputeWorkspaceATriangleSlope (IGN_WIN.EXE @ 0x0045E5D0, unknown original source) */
int Gfx_ComputeWorkspaceATriangleSlope(int x0, int y0, int x1, int y1)
{
    volatile int32_t end_y = y1;
    int32_t start_y = y0;
    uint32_t numerator, denominator;

    if (start_y == end_y)
        return x1 < x0 ? (int32_t)0x80010000u : 0x7fff0000;

    numerator = ((uint32_t)x0 - (uint32_t)x1) << 8;
    denominator = (uint32_t)start_y - (uint32_t)end_y;
    return (int32_t)numerator / (int32_t)denominator;
}

extern volatile GfxTriangleEdgePacket g_triangleWorkspaceAOrdinaryPacket;
extern const unsigned char *volatile g_triangleWorkspaceARasterTexture;
extern volatile unsigned int g_triangleWorkspaceARasterCursor;
extern volatile int g_triangleWorkspaceARasterMinimumX;
extern volatile int g_triangleWorkspaceARasterMaximumX;
extern volatile GfxTriangleEdgePacket g_triangleWorkspaceAClippedPacket;

/* @original Gfx_RasterizeWorkspaceATriangle (IGN_WIN.EXE @ 0x0045D8A0, original source unknown)
 * Volatile captures preserve the shared read/publication schedule with VC4.2.
 */
void Gfx_RasterizeWorkspaceATriangle(const GfxTexturedTrianglePacket *packet) {
    const volatile GfxTexturedTrianglePacket *input = packet;
    volatile int x_start;
    volatile int y_start;
    volatile int x_end;
    volatile int y_end;
    volatile int comparison;
    volatile int bound;
    volatile unsigned int u_start;
    volatile unsigned int v_start;
    volatile unsigned int u_end;
    volatile unsigned int v_end;
    volatile unsigned int texture_word;
    volatile unsigned int gradient_u;
    volatile unsigned int gradient_v;
    volatile int long_slope;
    volatile int short_slope;
    volatile GfxTriangleEdgeBufferHeader *volatile output;
    volatile GfxTriangleSpanEdgeRecord *volatile left_record;
    volatile GfxTriangleSpanEdgeRecord *volatile right_record;
    volatile unsigned int left_base;
    volatile unsigned int right_base;
    volatile unsigned int left_offset;
    volatile unsigned int right_offset;
    volatile unsigned int processed_rows;
    volatile int count;
    volatile int left_x;
    volatile int right_x;
    volatile unsigned int texture_u;
    volatile unsigned int texture_v;
    volatile unsigned int integer_u;
    volatile unsigned int packed_uv;
    volatile unsigned int span_count;
    volatile unsigned int destination;
    volatile unsigned int stride;
    volatile unsigned int frame_word;
    g_triangleVertices.x0 = input->x0;
    g_triangleVertices.y0 = input->y0;
    g_triangleVertices.x1 = input->x1;
    g_triangleVertices.y1 = input->y1;
    g_triangleVertices.x2 = input->x2;
    g_triangleVertices.y2 = input->y2;
    g_triangleVertices.texture_u0 = input->texture_u0;
    g_triangleVertices.texture_v0 = input->texture_v0;
    g_triangleVertices.texture_u1 = input->texture_u1;
    g_triangleVertices.texture_v1 = input->texture_v1;
    g_triangleVertices.texture_u2 = input->texture_u2;
    frame_word = (unsigned int)(uintptr_t)g_triangleViewportFramebuffer;
    g_triangleVertices.texture_v2 = input->texture_v2;
    comparison = g_triangleVertices.x0;
    texture_word = (unsigned int)(uintptr_t)input->texture;
    x_end = g_triangleVertices.x1;
    g_triangleWorkspaceARasterTexture = (const unsigned char *)(uintptr_t)texture_word;
    g_triangleWorkspaceARasterCursor = frame_word;
    if (comparison > x_end) {
        x_end = g_triangleVertices.x1;
        g_triangleWorkspaceARasterMaximumX = comparison;
        x_start = x_end;
    } else {
        x_end = g_triangleVertices.x1;
        x_start = g_triangleVertices.x0;
        g_triangleWorkspaceARasterMaximumX = x_end;
    }
    bound = g_triangleWorkspaceARasterMaximumX;
    g_triangleWorkspaceARasterMinimumX = x_start;
    comparison = g_triangleVertices.x2;
    x_end = g_triangleVertices.x2;
    if (comparison > bound) {
        g_triangleWorkspaceARasterMaximumX = x_end;
    } else {
        comparison = g_triangleWorkspaceARasterMinimumX;
        if (comparison > x_end) {
            g_triangleWorkspaceARasterMinimumX = x_end;
        }
    }
    y_end = g_triangleVertices.y2;
    comparison = g_triangleVertices.y0;
    if (comparison > y_end) {
        y_start = g_triangleVertices.y0;
        v_end = g_triangleVertices.texture_v2;
        x_end = g_triangleVertices.x2;
        g_triangleVertices.y2 = y_start;
        x_start = g_triangleVertices.x0;
        g_triangleVertices.y0 = y_end;
        v_start = g_triangleVertices.texture_v0;
        g_triangleVertices.x2 = x_start;
        g_triangleVertices.texture_v2 = v_start;
        g_triangleVertices.texture_v0 = v_end;
        u_end = g_triangleVertices.texture_u2;
        u_start = g_triangleVertices.texture_u0;
        g_triangleVertices.x0 = x_end;
        g_triangleVertices.texture_u2 = u_start;
        g_triangleVertices.texture_u0 = u_end;
    }
    y_end = g_triangleVertices.y1;
    comparison = g_triangleVertices.y0;
    if (comparison > y_end) {
        y_start = g_triangleVertices.y0;
        v_end = g_triangleVertices.texture_v1;
        x_end = g_triangleVertices.x1;
        g_triangleVertices.y1 = y_start;
        x_start = g_triangleVertices.x0;
        g_triangleVertices.y0 = y_end;
        v_start = g_triangleVertices.texture_v0;
        g_triangleVertices.x1 = x_start;
        g_triangleVertices.texture_v1 = v_start;
        g_triangleVertices.texture_v0 = v_end;
        u_end = g_triangleVertices.texture_u1;
        u_start = g_triangleVertices.texture_u0;
        g_triangleVertices.x0 = x_end;
        g_triangleVertices.texture_u1 = u_start;
        g_triangleVertices.texture_u0 = u_end;
    } else {
        y_end = g_triangleVertices.y1;
        comparison = g_triangleVertices.y2;
        if (comparison < y_end) {
            y_start = g_triangleVertices.y2;
            v_end = g_triangleVertices.texture_v1;
            x_end = g_triangleVertices.x1;
            g_triangleVertices.y1 = y_start;
            x_start = g_triangleVertices.x2;
            g_triangleVertices.y2 = y_end;
            v_start = g_triangleVertices.texture_v2;
            g_triangleVertices.x1 = x_start;
            g_triangleVertices.texture_v1 = v_start;
            g_triangleVertices.texture_v2 = v_end;
            u_end = g_triangleVertices.texture_u1;
            u_start = g_triangleVertices.texture_u2;
            g_triangleVertices.x2 = x_end;
            g_triangleVertices.texture_u1 = u_start;
            g_triangleVertices.texture_u2 = u_end;
        }
    }
    bound = g_triangleViewportState.clip_top_fixed;
    comparison = g_triangleVertices.y0;
    if (comparison < bound) {
        Gfx_RasterizeWorkspaceAClippedTriangle(packet);
        return;
    }
    bound = g_triangleViewportState.clip_bottom_fixed;
    comparison = g_triangleVertices.y2;
    if (comparison > bound) {
        Gfx_RasterizeWorkspaceAClippedTriangle(packet);
        return;
    }
    bound = g_triangleViewportState.clip_right_fixed;
    comparison = g_triangleWorkspaceARasterMaximumX;
    if (comparison > bound) {
        Gfx_RasterizeWorkspaceAClippedTriangle(packet);
        return;
    }
    comparison = g_triangleWorkspaceARasterMinimumX;
    bound = g_triangleViewportState.clip_left_fixed;
    if (comparison < bound) {
        Gfx_RasterizeWorkspaceAClippedTriangle(packet);
        return;
    }
    Gfx_ComputeTriangleGradients();
    texture_word = (unsigned int)(uintptr_t)g_triangleWorkspaceARasterTexture;
    gradient_u = (unsigned int)g_triangleTextureGradients.texture_u;
    gradient_v = (unsigned int)g_triangleTextureGradients.texture_v;
    Gfx_SetWorkspaceATriangleSpanState(gradient_v, gradient_u, texture_word);
    y_end = g_triangleVertices.y2;
    x_end = g_triangleVertices.x2;
    y_start = g_triangleVertices.y0;
    x_start = g_triangleVertices.x0;
    long_slope = Gfx_ComputeWorkspaceATriangleSlope(x_start, y_start, x_end, y_end);
    y_end = g_triangleVertices.y1;
    x_end = g_triangleVertices.x1;
    y_start = g_triangleVertices.y0;
    x_start = g_triangleVertices.x0;
    short_slope = Gfx_ComputeWorkspaceATriangleSlope(x_start, y_start, x_end, y_end);
    y_start = g_triangleVertices.y0;
    x_end = g_triangleVertices.x1;
    x_start = g_triangleVertices.x0;
    g_triangleWorkspaceAOrdinaryPacket.y0 = y_start;
    u_start = g_triangleVertices.texture_u0;
    g_triangleWorkspaceAOrdinaryPacket.x0 = x_start;
    y_end = g_triangleVertices.y1;
    g_triangleWorkspaceAOrdinaryPacket.x1 = x_end;
    v_start = g_triangleVertices.texture_v0;
    g_triangleWorkspaceAOrdinaryPacket.y1 = y_end;
    u_end = g_triangleVertices.texture_u1;
    g_triangleWorkspaceAOrdinaryPacket.texture_u0 = u_start;
    v_end = g_triangleVertices.texture_v1;
    g_triangleWorkspaceAOrdinaryPacket.texture_v0 = v_start;
    g_triangleWorkspaceAOrdinaryPacket.texture_u1 = u_end;
    g_triangleWorkspaceAOrdinaryPacket.texture_v1 = v_end;
    if (long_slope > short_slope) {
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
        Gfx_BuildRawTriangleEdge(&g_triangleWorkspaceAOrdinaryPacket, output);
        x_start = g_triangleVertices.x0;
        y_start = g_triangleVertices.y0;
        x_end = g_triangleVertices.x2;
        g_triangleWorkspaceAOrdinaryPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleWorkspaceAOrdinaryPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u0;
        g_triangleWorkspaceAOrdinaryPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v0;
        g_triangleWorkspaceAOrdinaryPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleWorkspaceAOrdinaryPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleWorkspaceAOrdinaryPacket.texture_v0 = v_start;
        g_triangleWorkspaceAOrdinaryPacket.texture_u1 = u_end;
        g_triangleWorkspaceAOrdinaryPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer1;
        Gfx_BuildCorrectedTriangleEdge(&g_triangleWorkspaceAOrdinaryPacket, output);
        x_start = g_triangleVertices.x1;
        y_start = g_triangleVertices.y1;
        x_end = g_triangleVertices.x2;
        g_triangleWorkspaceAOrdinaryPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleWorkspaceAOrdinaryPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u1;
        g_triangleWorkspaceAOrdinaryPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v1;
        g_triangleWorkspaceAOrdinaryPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleWorkspaceAOrdinaryPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleWorkspaceAOrdinaryPacket.texture_v0 = v_start;
        g_triangleWorkspaceAOrdinaryPacket.texture_u1 = u_end;
        g_triangleWorkspaceAOrdinaryPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer2;
        Gfx_BuildRawTriangleEdge(&g_triangleWorkspaceAOrdinaryPacket, output);
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
        y_start = output->start_y;
        stride = (unsigned int)g_triangleViewportState.row_stride;
        g_triangleWorkspaceARasterCursor += (unsigned int)y_start * stride;
        processed_rows = 0;
        left_offset = 0;
        right_offset = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer0;
                right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer1;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                texture_u = right_record->texture_u;
                left_x = left_record->x;
                integer_u = GFX_EDGE_SAR(texture_u, 8);
                texture_v = right_record->texture_v;
                packed_uv = (texture_v & 65535u) + (texture_u << 24);
                right_x = right_record->x;
                span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                destination = g_triangleWorkspaceARasterCursor;
                destination += (unsigned int)left_x + 1u;
                Gfx_DrawWorkspaceATriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                    packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                stride = (unsigned int)g_triangleViewportState.row_stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
                g_triangleWorkspaceARasterCursor += stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                count = output->count;
            } while (count > (int)processed_rows);
        }
        right_offset = processed_rows * 12u;
        left_offset = 0;
        processed_rows = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer2;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer2;
                right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer1;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                texture_u = right_record->texture_u;
                left_x = left_record->x;
                integer_u = GFX_EDGE_SAR(texture_u, 8);
                texture_v = right_record->texture_v;
                packed_uv = (texture_v & 65535u) + (texture_u << 24);
                right_x = right_record->x;
                span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                destination = g_triangleWorkspaceARasterCursor;
                destination += (unsigned int)left_x + 1u;
                Gfx_DrawWorkspaceATriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                    packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                stride = (unsigned int)g_triangleViewportState.row_stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer2;
                g_triangleWorkspaceARasterCursor += stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                count = output->count;
            } while (count > (int)processed_rows);
        }
    } else {
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
        Gfx_BuildCorrectedTriangleEdge(&g_triangleWorkspaceAOrdinaryPacket, output);
        x_start = g_triangleVertices.x0;
        y_start = g_triangleVertices.y0;
        x_end = g_triangleVertices.x2;
        g_triangleWorkspaceAOrdinaryPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleWorkspaceAOrdinaryPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u0;
        g_triangleWorkspaceAOrdinaryPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v0;
        g_triangleWorkspaceAOrdinaryPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleWorkspaceAOrdinaryPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleWorkspaceAOrdinaryPacket.texture_v0 = v_start;
        g_triangleWorkspaceAOrdinaryPacket.texture_u1 = u_end;
        g_triangleWorkspaceAOrdinaryPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer1;
        Gfx_BuildRawTriangleEdge(&g_triangleWorkspaceAOrdinaryPacket, output);
        x_start = g_triangleVertices.x1;
        y_start = g_triangleVertices.y1;
        x_end = g_triangleVertices.x2;
        g_triangleWorkspaceAOrdinaryPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleWorkspaceAOrdinaryPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u1;
        g_triangleWorkspaceAOrdinaryPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v1;
        g_triangleWorkspaceAOrdinaryPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleWorkspaceAOrdinaryPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleWorkspaceAOrdinaryPacket.texture_v0 = v_start;
        g_triangleWorkspaceAOrdinaryPacket.texture_u1 = u_end;
        g_triangleWorkspaceAOrdinaryPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer2;
        Gfx_BuildCorrectedTriangleEdge(&g_triangleWorkspaceAOrdinaryPacket, output);
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer1;
        y_start = output->start_y;
        stride = (unsigned int)g_triangleViewportState.row_stride;
        g_triangleWorkspaceARasterCursor += (unsigned int)y_start * stride;
        processed_rows = 0;
        left_offset = 0;
        right_offset = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer1;
                right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer0;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                texture_u = right_record->texture_u;
                left_x = left_record->x;
                integer_u = GFX_EDGE_SAR(texture_u, 8);
                texture_v = right_record->texture_v;
                packed_uv = (texture_v & 65535u) + (texture_u << 24);
                right_x = right_record->x;
                span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                destination = g_triangleWorkspaceARasterCursor;
                destination += (unsigned int)left_x + 1u;
                Gfx_DrawWorkspaceATriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                    packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                stride = (unsigned int)g_triangleViewportState.row_stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
                g_triangleWorkspaceARasterCursor += stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                count = output->count;
            } while (count > (int)processed_rows);
        }
        left_offset = processed_rows * 12u;
        right_offset = 0;
        processed_rows = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer2;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer1;
                right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer2;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                texture_u = right_record->texture_u;
                left_x = left_record->x;
                integer_u = GFX_EDGE_SAR(texture_u, 8);
                texture_v = right_record->texture_v;
                packed_uv = (texture_v & 65535u) + (texture_u << 24);
                right_x = right_record->x;
                span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                destination = g_triangleWorkspaceARasterCursor;
                destination += (unsigned int)left_x + 1u;
                Gfx_DrawWorkspaceATriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                    packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                stride = (unsigned int)g_triangleViewportState.row_stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer2;
                g_triangleWorkspaceARasterCursor += stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                count = output->count;
            } while (count > (int)processed_rows);
        }
    }
}

/* @original Gfx_RasterizeWorkspaceAClippedTriangle (IGN_WIN.EXE @ 0x0045DFB0, original source unknown)
 * Volatile captures preserve the shared read/publication schedule with VC4.2.
 */
void Gfx_RasterizeWorkspaceAClippedTriangle(const GfxTexturedTrianglePacket *packet) {
    const volatile GfxTexturedTrianglePacket *input = packet;
    volatile int x_start;
    volatile int y_start;
    volatile int x_end;
    volatile int y_end;
    volatile int comparison;
    volatile int bound;
    volatile unsigned int u_start;
    volatile unsigned int v_start;
    volatile unsigned int u_end;
    volatile unsigned int v_end;
    volatile unsigned int texture_word;
    volatile unsigned int gradient_u;
    volatile unsigned int gradient_v;
    volatile int long_slope;
    volatile int short_slope;
    volatile GfxTriangleEdgeBufferHeader *volatile output;
    volatile GfxTriangleSpanEdgeRecord *volatile left_record;
    volatile GfxTriangleSpanEdgeRecord *volatile right_record;
    volatile unsigned int left_base;
    volatile unsigned int right_base;
    volatile unsigned int left_offset;
    volatile unsigned int right_offset;
    volatile unsigned int processed_rows;
    volatile int count;
    volatile int left_x;
    volatile int right_x;
    volatile unsigned int texture_u;
    volatile unsigned int texture_v;
    volatile unsigned int integer_u;
    volatile unsigned int packed_uv;
    volatile unsigned int span_count;
    volatile unsigned int destination;
    volatile unsigned int stride;
    volatile int clip_left;
    (void)input;
    bound = g_triangleViewportState.clip_top_fixed;
    comparison = g_triangleVertices.y2;
    if (comparison < bound) {
        return;
    }
    bound = g_triangleViewportState.clip_bottom_fixed;
    comparison = g_triangleVertices.y0;
    if (comparison > bound) {
        return;
    }
    bound = g_triangleViewportState.clip_right_fixed;
    comparison = g_triangleWorkspaceARasterMinimumX;
    if (comparison > bound) {
        return;
    }
    comparison = g_triangleWorkspaceARasterMaximumX;
    bound = g_triangleViewportState.clip_left_fixed;
    if (bound > comparison) {
        return;
    }
    Gfx_ComputeTriangleGradients();
    texture_word = (unsigned int)(uintptr_t)g_triangleWorkspaceARasterTexture;
    gradient_u = (unsigned int)g_triangleTextureGradients.texture_u;
    gradient_v = (unsigned int)g_triangleTextureGradients.texture_v;
    Gfx_SetWorkspaceATriangleSpanState(gradient_v, gradient_u, texture_word);
    y_end = g_triangleVertices.y2;
    x_end = g_triangleVertices.x2;
    y_start = g_triangleVertices.y1;
    x_start = g_triangleVertices.x1;
    long_slope = Gfx_ComputeWorkspaceATriangleSlope(x_start, y_start, x_end, y_end);
    y_end = g_triangleVertices.y1;
    x_end = g_triangleVertices.x1;
    y_start = g_triangleVertices.y0;
    x_start = g_triangleVertices.x0;
    short_slope = Gfx_ComputeWorkspaceATriangleSlope(x_start, y_start, x_end, y_end);
    y_start = g_triangleVertices.y0;
    x_end = g_triangleVertices.x1;
    x_start = g_triangleVertices.x0;
    g_triangleWorkspaceAClippedPacket.y0 = y_start;
    u_start = g_triangleVertices.texture_u0;
    g_triangleWorkspaceAClippedPacket.x0 = x_start;
    y_end = g_triangleVertices.y1;
    g_triangleWorkspaceAClippedPacket.x1 = x_end;
    v_start = g_triangleVertices.texture_v0;
    g_triangleWorkspaceAClippedPacket.y1 = y_end;
    u_end = g_triangleVertices.texture_u1;
    g_triangleWorkspaceAClippedPacket.texture_u0 = u_start;
    v_end = g_triangleVertices.texture_v1;
    g_triangleWorkspaceAClippedPacket.texture_v0 = v_start;
    g_triangleWorkspaceAClippedPacket.texture_u1 = u_end;
    g_triangleWorkspaceAClippedPacket.texture_v1 = v_end;
    if (long_slope > short_slope) {
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
        Gfx_BuildClippedRawTriangleEdge(&g_triangleWorkspaceAClippedPacket, output);
        x_start = g_triangleVertices.x0;
        y_start = g_triangleVertices.y0;
        x_end = g_triangleVertices.x2;
        g_triangleWorkspaceAClippedPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleWorkspaceAClippedPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u0;
        g_triangleWorkspaceAClippedPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v0;
        g_triangleWorkspaceAClippedPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleWorkspaceAClippedPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleWorkspaceAClippedPacket.texture_v0 = v_start;
        g_triangleWorkspaceAClippedPacket.texture_u1 = u_end;
        g_triangleWorkspaceAClippedPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer1;
        Gfx_BuildClippedCorrectedTriangleEdge(&g_triangleWorkspaceAClippedPacket, output);
        x_start = g_triangleVertices.x1;
        y_start = g_triangleVertices.y1;
        x_end = g_triangleVertices.x2;
        g_triangleWorkspaceAClippedPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleWorkspaceAClippedPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u1;
        g_triangleWorkspaceAClippedPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v1;
        g_triangleWorkspaceAClippedPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleWorkspaceAClippedPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleWorkspaceAClippedPacket.texture_v0 = v_start;
        g_triangleWorkspaceAClippedPacket.texture_u1 = u_end;
        g_triangleWorkspaceAClippedPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer2;
        Gfx_BuildClippedRawTriangleEdge(&g_triangleWorkspaceAClippedPacket, output);
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
        y_start = output->start_y;
        stride = (unsigned int)g_triangleViewportState.row_stride;
        g_triangleWorkspaceARasterCursor += (unsigned int)y_start * stride;
        processed_rows = 0;
        left_offset = 0;
        right_offset = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer0;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                left_x = left_record->x;
                clip_left = g_triangleViewportState.clip_left_integer;
                if (clip_left > left_x) {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer1;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    span_count = (unsigned int)right_x - (unsigned int)clip_left;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    destination = (unsigned int)clip_left + g_triangleWorkspaceARasterCursor;
                    Gfx_DrawWorkspaceAClippedTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                        packed_uv, integer_u);
                } else {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer1;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                    destination = g_triangleWorkspaceARasterCursor;
                    destination += (unsigned int)left_x + 1u;
                    Gfx_DrawWorkspaceATriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                        packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                }
                stride = (unsigned int)g_triangleViewportState.row_stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                g_triangleWorkspaceARasterCursor += stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
                count = output->count;
            } while (count > (int)processed_rows);
        }
        right_offset = processed_rows * 12u;
        left_offset = 0;
        processed_rows = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer2;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer2;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                left_x = left_record->x;
                clip_left = g_triangleViewportState.clip_left_integer;
                if (clip_left > left_x) {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer1;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    span_count = (unsigned int)right_x - (unsigned int)clip_left;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    destination = (unsigned int)clip_left + g_triangleWorkspaceARasterCursor;
                    Gfx_DrawWorkspaceAClippedTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                        packed_uv, integer_u);
                } else {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer1;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                    destination = g_triangleWorkspaceARasterCursor;
                    destination += (unsigned int)left_x + 1u;
                    Gfx_DrawWorkspaceATriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                        packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                }
                stride = (unsigned int)g_triangleViewportState.row_stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                g_triangleWorkspaceARasterCursor += stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer2;
                count = output->count;
            } while (count > (int)processed_rows);
        }
    } else {
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
        Gfx_BuildClippedCorrectedTriangleEdge(&g_triangleWorkspaceAClippedPacket, output);
        x_start = g_triangleVertices.x0;
        y_start = g_triangleVertices.y0;
        x_end = g_triangleVertices.x2;
        g_triangleWorkspaceAClippedPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleWorkspaceAClippedPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u0;
        g_triangleWorkspaceAClippedPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v0;
        g_triangleWorkspaceAClippedPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleWorkspaceAClippedPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleWorkspaceAClippedPacket.texture_v0 = v_start;
        g_triangleWorkspaceAClippedPacket.texture_u1 = u_end;
        g_triangleWorkspaceAClippedPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer1;
        Gfx_BuildClippedRawTriangleEdge(&g_triangleWorkspaceAClippedPacket, output);
        x_start = g_triangleVertices.x1;
        y_start = g_triangleVertices.y1;
        x_end = g_triangleVertices.x2;
        g_triangleWorkspaceAClippedPacket.x0 = x_start;
        y_end = g_triangleVertices.y2;
        g_triangleWorkspaceAClippedPacket.y0 = y_start;
        u_start = g_triangleVertices.texture_u1;
        g_triangleWorkspaceAClippedPacket.x1 = x_end;
        v_start = g_triangleVertices.texture_v1;
        g_triangleWorkspaceAClippedPacket.y1 = y_end;
        u_end = g_triangleVertices.texture_u2;
        g_triangleWorkspaceAClippedPacket.texture_u0 = u_start;
        v_end = g_triangleVertices.texture_v2;
        g_triangleWorkspaceAClippedPacket.texture_v0 = v_start;
        g_triangleWorkspaceAClippedPacket.texture_u1 = u_end;
        g_triangleWorkspaceAClippedPacket.texture_v1 = v_end;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer2;
        Gfx_BuildClippedCorrectedTriangleEdge(&g_triangleWorkspaceAClippedPacket, output);
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer1;
        y_start = output->start_y;
        stride = (unsigned int)g_triangleViewportState.row_stride;
        g_triangleWorkspaceARasterCursor += (unsigned int)y_start * stride;
        processed_rows = 0;
        left_offset = 0;
        right_offset = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer1;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                left_x = left_record->x;
                clip_left = g_triangleViewportState.clip_left_integer;
                if (clip_left > left_x) {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer0;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    span_count = (unsigned int)right_x - (unsigned int)clip_left;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    destination = (unsigned int)clip_left + g_triangleWorkspaceARasterCursor;
                    Gfx_DrawWorkspaceAClippedTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                        packed_uv, integer_u);
                } else {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer0;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                    destination = g_triangleWorkspaceARasterCursor;
                    destination += (unsigned int)left_x + 1u;
                    Gfx_DrawWorkspaceATriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                        packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                }
                stride = (unsigned int)g_triangleViewportState.row_stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                g_triangleWorkspaceARasterCursor += stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer0;
                count = output->count;
            } while (count > (int)processed_rows);
        }
        left_offset = processed_rows * 12u;
        right_offset = 0;
        processed_rows = 0;
        output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer2;
        count = output->count;
        if (count > 0) {
            do {
                left_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer1;
                left_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(left_base + left_offset + 8u);
                left_x = left_record->x;
                clip_left = g_triangleViewportState.clip_left_integer;
                if (clip_left > left_x) {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer2;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    span_count = (unsigned int)right_x - (unsigned int)clip_left;
                    clip_left = g_triangleViewportState.clip_left_integer;
                    destination = (unsigned int)clip_left + g_triangleWorkspaceARasterCursor;
                    Gfx_DrawWorkspaceAClippedTriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                        packed_uv, integer_u);
                } else {
                    right_base = (unsigned int)(uintptr_t)g_spriteWorkspaceABuffer2;
                    right_record = (volatile GfxTriangleSpanEdgeRecord *)(uintptr_t)(right_base + right_offset + 8u);
                    texture_u = right_record->texture_u;
                    integer_u = GFX_EDGE_SAR(texture_u, 8);
                    texture_v = right_record->texture_v;
                    packed_uv = (texture_v & 65535u) + (texture_u << 24);
                    right_x = right_record->x;
                    span_count = (unsigned int)right_x - (unsigned int)left_x - 1u;
                    destination = g_triangleWorkspaceARasterCursor;
                    destination += (unsigned int)left_x + 1u;
                    Gfx_DrawWorkspaceATriangleSpan((unsigned char *)(uintptr_t)destination, (int)span_count,
                        packed_uv, integer_u, (const GfxTriangleSpanEdgeRecord *)left_record);
                }
                stride = (unsigned int)g_triangleViewportState.row_stride;
                left_offset += 12u;
                right_offset += 12u;
                processed_rows++;
                g_triangleWorkspaceARasterCursor += stride;
                output = (volatile GfxTriangleEdgeBufferHeader *)g_spriteWorkspaceABuffer2;
                count = output->count;
            } while (count > (int)processed_rows);
        }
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

typedef char GfxIntegerEdgeOffsets[
    (offsetof(GfxIntegerEdgeState, initial_v) == 4 &&
     offsetof(GfxIntegerEdgeState, step_u) == 8 &&
     offsetof(GfxIntegerEdgeState, step_v) == 12 &&
     offsetof(GfxIntegerEdgeState, initial_x) == 20 &&
     offsetof(GfxIntegerEdgeState, step_x) == 24) ? 1 : -1];

#pragma code_seg(".raster")
/* @original Gfx_BuildIntegerTriangleEdge (IGN_WIN.EXE @ 0x0064EC80, original source unknown)
 * Pure C conversion matching the adjacent cdecl edge builders. No direct or
 * table callers exist in IGN_WIN.EXE; see windows_renderer_integer_edges.md.
 */
void Gfx_BuildIntegerTriangleEdge(volatile GfxTriangleEdgePacket *edge,
        volatile GfxTriangleEdgeBufferHeader *output)
{
    uint32_t start_y, end_y, count, dy, delta, quotient, fraction;
    uint32_t u, v, x, initial;
    int16_t remaining;
    volatile GfxTriangleSpanEdgeRecord *row;

    start_y = (uint32_t)edge->y0;
    start_y = GFX_EDGE_SAR(start_y, 8);
    output->start_y = start_y;
    end_y = (uint32_t)edge->y1;
    end_y = GFX_EDGE_SAR(end_y, 8);
    count = end_y - start_y;
    output->count = count;
    if (count == 0)
        return;

    dy = (uint32_t)edge->y1 - (uint32_t)edge->y0;
    if (dy <= 8u) {
        g_triangleIntegerEdge.step_u = 0;
        g_triangleIntegerEdge.step_v = 0;
        g_triangleIntegerEdge.step_x = 0;
    } else {
        delta = (uint32_t)edge->texture_v1 - (uint32_t)edge->texture_v0;
        GFX_EDGE_IDIV_WORDS(quotient, GFX_EDGE_SAR(delta, 16), delta << 16, dy);
        g_triangleIntegerEdge.step_v = (int)quotient;
        delta = (uint32_t)edge->texture_u1 - (uint32_t)edge->texture_u0;
        GFX_EDGE_IDIV_WORDS(quotient, GFX_EDGE_SAR(delta, 16), delta << 16, dy);
        g_triangleIntegerEdge.step_u = (int)quotient;
        delta = (uint32_t)edge->x1 - (uint32_t)edge->x0;
        GFX_EDGE_IDIV_WORDS(quotient, GFX_EDGE_SAR(delta, 16), delta << 16, dy);
        g_triangleIntegerEdge.step_x = (int)quotient;
    }

    fraction = 256u - ((uint32_t)edge->y0 & 255u);
    initial = (uint32_t)edge->texture_u0 << 8;
    delta = (uint32_t)((int32_t)fraction * (int32_t)g_triangleIntegerEdge.step_u);
    g_triangleIntegerEdge.initial_u = (int)(initial + GFX_EDGE_SAR(delta, 8));
    initial = (uint32_t)edge->texture_v0 << 8;
    delta = (uint32_t)((int32_t)fraction * (int32_t)g_triangleIntegerEdge.step_v);
    g_triangleIntegerEdge.initial_v = (int)(initial + GFX_EDGE_SAR(delta, 8));
    initial = (uint32_t)edge->x0 << 8;
    delta = (uint32_t)((int32_t)fraction * (int32_t)g_triangleIntegerEdge.step_x);
    g_triangleIntegerEdge.initial_x = (int)(initial + GFX_EDGE_SAR(delta, 8));

    remaining = (int16_t)output->count;
    v = (uint32_t)g_triangleIntegerEdge.initial_v;
    x = (uint32_t)g_triangleIntegerEdge.initial_x;
    u = (uint32_t)g_triangleIntegerEdge.initial_u;
    row = (volatile GfxTriangleSpanEdgeRecord *)((uintptr_t)output + 8u);
    do {
        row->texture_u = (int32_t)GFX_EDGE_SAR(u, 16);
        u += (uint32_t)g_triangleIntegerEdge.step_u;
        row->texture_v = (int32_t)GFX_EDGE_SAR(v, 16);
        v += (uint32_t)g_triangleIntegerEdge.step_v;
        row->x = (int32_t)GFX_EDGE_SAR(x, 16);
        x += (uint32_t)g_triangleIntegerEdge.step_x;
        row = (volatile GfxTriangleSpanEdgeRecord *)((uintptr_t)row + 12u);
        remaining = (int16_t)(remaining - 1);
    } while (remaining > 0);
}
#pragma code_seg()

#pragma code_seg(".raster")
/* @original Gfx_BuildClippedIntegerTriangleEdge (IGN_WIN.EXE @ 0x0064EDA0, original source unknown)
 * In-place top/bottom clipping followed by the integer row emitter.
 * Pure C conversion matching the adjacent cdecl edge builders.
 */
void Gfx_BuildClippedIntegerTriangleEdge(volatile GfxTriangleEdgePacket *edge,
        volatile GfxTriangleEdgeBufferHeader *output)
{
    uint32_t coordinate, denominator, distance, ratio, delta, correction;
    uint32_t start_y, end_y, count, dy, quotient, fraction;
    uint32_t u, v, x, initial;
    int32_t bound;
    int16_t remaining;
    volatile GfxTriangleSpanEdgeRecord *row;

    coordinate = (uint32_t)edge->y1;
    bound = g_triangleViewportState.clip_top_fixed;
    if (bound >= (int32_t)coordinate) {
        output->count = 0;
        output->start_y = g_triangleViewportState.clip_top_integer;
        return;
    }
    coordinate = (uint32_t)edge->y0;
    bound = g_triangleViewportState.clip_bottom_fixed;
    if (bound <= (int32_t)coordinate) {
        output->count = 0;
        output->start_y = g_triangleViewportState.clip_bottom_integer;
        return;
    }

    coordinate = (uint32_t)edge->y0;
    bound = g_triangleViewportState.clip_top_fixed;
    if (bound > (int32_t)coordinate) {
        denominator = (uint32_t)edge->y1 - coordinate;
        distance = (uint32_t)bound - coordinate;
        GFX_EDGE_UDIV_WORDS(ratio, distance, 0u, denominator);
        ratio >>= 1;
        delta = ((uint32_t)edge->texture_v1 - (uint32_t)edge->texture_v0) << 1;
        GFX_EDGE_PRODUCT_HIGH(correction, delta, ratio);
        edge->texture_v0 = (uint32_t)edge->texture_v0 + correction;
        delta = ((uint32_t)edge->texture_u1 - (uint32_t)edge->texture_u0) << 1;
        GFX_EDGE_PRODUCT_HIGH(correction, delta, ratio);
        edge->texture_u0 = (uint32_t)edge->texture_u0 + correction;
        delta = ((uint32_t)edge->x1 - (uint32_t)edge->x0) << 1;
        GFX_EDGE_PRODUCT_HIGH(correction, delta, ratio);
        edge->x0 = (uint32_t)edge->x0 + correction;
        edge->y0 = g_triangleViewportState.clip_top_fixed;
    }

    coordinate = (uint32_t)edge->y1;
    bound = g_triangleViewportState.clip_bottom_fixed;
    if (bound < (int32_t)coordinate) {
        denominator = coordinate - (uint32_t)edge->y0;
        distance = coordinate - (uint32_t)bound;
        GFX_EDGE_UDIV_WORDS(ratio, distance, 0u, denominator);
        ratio >>= 1;
        delta = ((uint32_t)edge->texture_v1 - (uint32_t)edge->texture_v0) << 1;
        GFX_EDGE_PRODUCT_HIGH(correction, delta, ratio);
        edge->texture_v1 = (uint32_t)edge->texture_v1 - correction;
        delta = ((uint32_t)edge->texture_u1 - (uint32_t)edge->texture_u0) << 1;
        GFX_EDGE_PRODUCT_HIGH(correction, delta, ratio);
        edge->texture_u1 = (uint32_t)edge->texture_u1 - correction;
        delta = ((uint32_t)edge->x1 - (uint32_t)edge->x0) << 1;
        GFX_EDGE_PRODUCT_HIGH(correction, delta, ratio);
        edge->x1 = (uint32_t)edge->x1 - correction;
        edge->y1 = g_triangleViewportState.clip_bottom_fixed;
    }

    start_y = (uint32_t)edge->y0;
    start_y = GFX_EDGE_SAR(start_y, 8);
    output->start_y = start_y;
    end_y = (uint32_t)edge->y1;
    end_y = GFX_EDGE_SAR(end_y, 8);
    count = end_y - start_y;
    output->count = count;
    if (count == 0)
        return;

    dy = (uint32_t)edge->y1 - (uint32_t)edge->y0;
    if (dy <= 8u) {
        g_triangleClippedIntegerEdge.step_u = 0;
        g_triangleClippedIntegerEdge.step_v = 0;
        g_triangleClippedIntegerEdge.step_x = 0;
    } else {
        delta = (uint32_t)edge->texture_v1 - (uint32_t)edge->texture_v0;
        GFX_EDGE_IDIV_WORDS(quotient, GFX_EDGE_SAR(delta, 16), delta << 16, dy);
        g_triangleClippedIntegerEdge.step_v = (int)quotient;
        delta = (uint32_t)edge->texture_u1 - (uint32_t)edge->texture_u0;
        GFX_EDGE_IDIV_WORDS(quotient, GFX_EDGE_SAR(delta, 16), delta << 16, dy);
        g_triangleClippedIntegerEdge.step_u = (int)quotient;
        delta = (uint32_t)edge->x1 - (uint32_t)edge->x0;
        GFX_EDGE_IDIV_WORDS(quotient, GFX_EDGE_SAR(delta, 16), delta << 16, dy);
        g_triangleClippedIntegerEdge.step_x = (int)quotient;
    }

    fraction = 256u - ((uint32_t)edge->y0 & 255u);
    initial = (uint32_t)edge->texture_u0 << 8;
    delta = (uint32_t)((int32_t)fraction * (int32_t)g_triangleClippedIntegerEdge.step_u);
    g_triangleClippedIntegerEdge.initial_u = (int)(initial + GFX_EDGE_SAR(delta, 8));
    initial = (uint32_t)edge->texture_v0 << 8;
    delta = (uint32_t)((int32_t)fraction * (int32_t)g_triangleClippedIntegerEdge.step_v);
    g_triangleClippedIntegerEdge.initial_v = (int)(initial + GFX_EDGE_SAR(delta, 8));
    initial = (uint32_t)edge->x0 << 8;
    delta = (uint32_t)((int32_t)fraction * (int32_t)g_triangleClippedIntegerEdge.step_x);
    g_triangleClippedIntegerEdge.initial_x = (int)(initial + GFX_EDGE_SAR(delta, 8));

    remaining = (int16_t)output->count;
    v = (uint32_t)g_triangleClippedIntegerEdge.initial_v;
    x = (uint32_t)g_triangleClippedIntegerEdge.initial_x;
    u = (uint32_t)g_triangleClippedIntegerEdge.initial_u;
    row = (volatile GfxTriangleSpanEdgeRecord *)((uintptr_t)output + 8u);
    do {
        row->texture_u = (int32_t)GFX_EDGE_SAR(u, 16);
        u += (uint32_t)g_triangleClippedIntegerEdge.step_u;
        row->texture_v = (int32_t)GFX_EDGE_SAR(v, 16);
        v += (uint32_t)g_triangleClippedIntegerEdge.step_v;
        row->x = (int32_t)GFX_EDGE_SAR(x, 16);
        x += (uint32_t)g_triangleClippedIntegerEdge.step_x;
        row = (volatile GfxTriangleSpanEdgeRecord *)((uintptr_t)row + 12u);
        remaining = (int16_t)(remaining - 1);
    } while (remaining > 0);
}
#pragma code_seg()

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
