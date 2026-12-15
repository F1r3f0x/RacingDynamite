from replay import run


if __name__ == '__main__':
    run('raster-span-b-setup-v1', 'Gfx_SetTriangleSpanState', '_ProbeSetupB',
        'Gfx_SetTriangleSpanCore(gradient_v, gradient_u, texture_word, lookup_word);', 'gradient_u', '(gradient_u ^ 0x10000u)')
