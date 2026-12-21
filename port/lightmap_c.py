"""Use the Windows lighting routines with native pointers and per-call outputs."""
from pathlib import Path
import sys

FUNCTIONS = ('Math3d_ClearRGB', 'Math3d_ExpandPaletteToRGB', 'Math3d_QuantizeRGBToPalette',
             'Math3d_ModulateTextureLightmap', 'Math3d_ApplyLight', 'Math3d_SetupTriangleLightmapQuad')


def generate(source):
    text = source.read_text()
    scale = next(line for line in text.splitlines() if line.startswith('const volatile float g_math3dLightmapScale'))
    text = text[:text.index('/* Shared rotation')] + scale + '\n'
    # Size assertions involving pointers describe the 32-bit executable only.
    for start, end in [('typedef char Math3d_TextureLayout', '/* @original Math3d_Modulate'),
                       ('typedef char Math3d_LightmapMesh24', '/*\n * @original Math3d_ApplyLight')]:
        text = text[:text.index(start)] + text[text.index(end):]
    text = text.replace('(uint32_t)light + offsetof', '(uintptr_t)light + offsetof')
    # Sign-extend byte displacements for flipped rows and negative origins.
    text = text.replace('(uint32_t)y *', '(intptr_t)y *')
    text = text.replace('(uint32_t)(light_v /', '(intptr_t)(light_v /')
    text = text.replace('3u * (light_u /', '(intptr_t)3 * (light_u /')
    text = text.replace('uint32_t index = (uint32_t)(v /', 'intptr_t index = (intptr_t)(v /')
    text = text.replace('void Math3d_SetupTriangleLightmapQuad(', '''void rd_lightmap_quad(
    LightmapVertex *g_lightmapTriangleVertices, LightmapVertex *g_lightmapQuadVertices,
    ''')
    # VC4 keeps the attenuation, scale products and UV differences on the
    # x87 stack. Round only at the explicit float stores in the executable.
    text = text.replace('300.0f / ((float)', '300.0 / (')
    text = text.replace('light_val = context->', 'light_val = (double)context->')
    text = text.replace('(float)light->color_', '(double)light->color_')
    text = text.replace('((g_lightmapQuadVertices[0].', '(((double)g_lightmapQuadVertices[0].')
    # Compare the second and third squared distances before their float
    # stores. The selected lengths still have explicit float conversions.
    text = text.replace('float len_edge;', 'double len_edge;').replace('float dist2;', 'double dist2;')
    return text


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
