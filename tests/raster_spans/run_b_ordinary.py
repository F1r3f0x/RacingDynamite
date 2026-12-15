from replay import run


if __name__ == '__main__':
    run('raster-span-b-ordinary-v1', 'Gfx_DrawTriangleSpan', '_ProbeOrdinaryB',
        'Gfx_DrawTriangleSpanCore(destination, count, packed_uv, integer_u, left);', 'count', '(int)((uint32_t)count - 1u)')
