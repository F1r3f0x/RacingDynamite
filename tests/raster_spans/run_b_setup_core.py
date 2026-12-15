from replay import run


if __name__ == '__main__':
    run('raster-span-b-setup-core-v1', 'Gfx_SetTriangleSpanCore', '_Gfx_SetTriangleSpanState',
        'g_triangleSpanPackedStep = (backward_u << 16) | ((backward_v >> 8) & 0xffffu);', '>> 8', '>> 9')
