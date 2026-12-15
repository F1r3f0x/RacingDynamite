from replay import run


if __name__ == '__main__':
    run('raster-span-b-clipped-v1', 'Gfx_DrawClippedTriangleSpan', '_ProbeClippedB',
        'Gfx_DrawClippedTriangleSpanCore(destination, count, packed_uv, integer_u);', 'count', '(int)((uint32_t)count - 1u)')
