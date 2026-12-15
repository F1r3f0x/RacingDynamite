from replay import run


if __name__ == '__main__':
    run('raster-span-a-clipped-core-v1', 'Gfx_DrawWorkspaceAClippedTriangleSpanCore', '_Gfx_DrawWorkspaceAClippedTriangleSpan',
        'Gfx_DrawWorkspaceASpanPixels(destination, count, packed_uv, texture, byte_step, packed_step);', 'count', '(int)((uint32_t)count - 1u)')
