from replay import run


if __name__ == '__main__':
    run('raster-span-a-ordinary-v1', 'Gfx_DrawWorkspaceATriangleSpan', '_ProbeOrdinaryA',
        'Gfx_DrawWorkspaceATriangleSpanCore(destination, count, packed_uv, integer_u, left);', 'count', '(int)((uint32_t)count - 1u)')
