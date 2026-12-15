from replay import run


if __name__ == '__main__':
    run('raster-span-a-setup-core-v1', 'Gfx_SetWorkspaceATriangleSpanCore', '_Gfx_SetWorkspaceATriangleSpanState',
        'g_triangleSpanWorkspaceAPackedStep = (backward_u << 16) | ((backward_v >> 8) & 0xffffu);', '>> 8', '>> 9')
