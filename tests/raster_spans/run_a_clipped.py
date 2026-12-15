from replay import run


if __name__ == '__main__':
    run('raster-span-a-clipped-v1', 'Gfx_DrawWorkspaceAClippedTriangleSpan', '_ProbeClippedA',
        'Gfx_DrawWorkspaceAClippedTriangleSpanCore(destination, count, packed_uv, integer_u);', 'count', '(int)((uint32_t)count - 1u)')
