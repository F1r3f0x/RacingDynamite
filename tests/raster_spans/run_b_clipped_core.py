from replay import run


if __name__ == '__main__':
    run('raster-span-b-clipped-core-v1', 'Gfx_DrawClippedTriangleSpanCore', '_Gfx_DrawClippedTriangleSpan',
        'uint32_t index = (uint32_t)count - 1u;', '1u', '2u')
