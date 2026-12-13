/* Pinned compiler producers for inter-entry padding in the writable raster section.
 * These symbols supply instruction encodings and initialized data to the linker
 * recipe. The producer object itself is never linked.
 */

__declspec(naked) void Ignition_RasterExchangePadding(void)
{
    __asm xchg ebx, ebx
}

__declspec(naked) void Ignition_RasterNopPadding(void)
{
    __asm nop
}

#pragma data_seg(".rpad")
unsigned char Ignition_RasterBoundaryZeros[3] = {0};
#pragma data_seg()
