from replay import run


if __name__ == '__main__':
    run('raster-span-a-setup-v1', 'Gfx_SetWorkspaceATriangleSpanState', '_ProbeSetupA',
        'Gfx_SetWorkspaceATriangleSpanCore(gradient_v, gradient_u, texture_word);', 'gradient_u', '(gradient_u ^ 0x10000u)')
