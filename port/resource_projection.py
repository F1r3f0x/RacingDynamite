"""Share Windows fixed-angle and resource projection calculations with Linux."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Gfx_InitSineTable', 'Gfx_SineFixedAngle', 'Gfx_CosineFixedAngle',
             'Gfx_BuildResourceRotation', 'Gfx_BuildCombinedResourceRotation',
             'Gfx_ProjectResourcePoint', 'Gfx_ProjectResourceVertices', 'Gfx_DrawResourceInstance')


def body(src, name):
    start = src.index('{', src.index('@original Gfx_' + name + ' ('))
    return src[start:src.index('\n}', start)+2]


def generate(src, sine, math):
    constants = ''.join('static ' + line + '\n' for line in (src + '\n' + math).splitlines()
                        if re.match(r'(volatile const|const volatile) (double|float) '
                                    r'g_(nativeSine(Step|FullCircle|Amplitude)|resourceRotationScale|'
                                    r'resourceProjectCenter[XY]|math3dLightmapScale) =', line))
    sample = src[src.index('static __inline double Gfx_SampleResourceRotation'):
                 src.index('/* @original Gfx_BuildCombinedResourceRotation')]
    sample = sample.replace('(uint32_t phase)', '(const int32_t *g_nativeSineTable, uint32_t phase)')
    combined = body(src, 'BuildCombinedResourceRotation').replace(
        'Gfx_SampleResourceRotation(', 'Gfx_SampleResourceRotation(g_nativeSineTable, ')
    # x87 multiplies these two rounded operands without a further float store.
    rotation = body(src, 'BuildResourceRotation').replace('sy_cx * sz', '(double)sy_cx * sz')
    vertices = body(src, 'ProjectResourceVertices').replace('GfxResourceVector3f', 'float')
    vertices = vertices.replace('(void)unused_output;', '').replace('++point', 'point += 3')
    for i, axis in enumerate('xyz'):
        vertices = vertices.replace('point->' + axis, f'point[{i}]')
        vertices = vertices.replace('(uint32_t)(int32_t)' + axis, f'low_word({axis})')
    # The host registry resolves descriptors and owns the point buffer.
    draw = body(src, 'DrawResourceInstance')
    draw = draw[:draw.index('    Gfx_CopyPrimitiveDescriptor')]
    draw = draw.replace('object.descriptor.opaque_prefix', 'object->position')
    draw = draw.replace('camera.opaque_prefix', 'camera->position')
    draw = draw.replace('object.descriptor.opaque24.words', 'object->rotation')
    draw = draw.replace('camera.opaque24.words', 'camera->rotation')
    draw = draw.replace('    GfxPrimitiveDescriptorView surface, projection;', '')
    draw = draw.replace('Gfx_BuildResourceRotation(', 'rd_rotation(table, ')
    draw = draw.replace('Gfx_BuildCombinedResourceRotation(', 'rd_combined_rotation(table, ')
    return f"""#include <math.h>
#include <rd/core/gfx/resource_projection.h>
typedef RdRotation GfxResourceMatrix3f;
typedef RdProjectionVector GfxResourceVector3d;
typedef RdMeshParameters GfxPrimitiveKind1Parameters;
typedef RdPrimitiveTwo GfxPrimitiveKind2Parameters;
{constants}
int32_t rd_sine_init(int32_t *g_nativeSineTable)
{body(sine, 'InitSineTable')}
int32_t rd_sine_fixed(const int32_t *g_nativeSineTable, uint32_t phase)
{body(sine, 'SineFixedAngle')}
int32_t rd_cosine_fixed(const int32_t *g_nativeSineTable, uint32_t phase)
{body(sine, 'CosineFixedAngle')}
void rd_rotation(const int32_t *g_nativeSineTable, RdRotation *output,
                 uint32_t phase_x, uint32_t phase_y, uint32_t phase_z)
{rotation}
{sample}
void rd_combined_rotation(const int32_t *g_nativeSineTable, RdRotation *output,
    uint32_t ax, uint32_t ay, uint32_t az, uint32_t bx, uint32_t by, uint32_t bz)
{combined}
void rd_project_point(const RdProjectionVector *point, const RdRotation *matrix,
                      RdProjectionVector *output, const RdProjectionVector *translation)
{body(src, 'ProjectResourcePoint')}
// CRT _ftol returns the low word of a truncated signed quadword.
// Invalid conversions produce the x87 indefinite integer with zero low word.
static uint32_t low_word(double x) {{
    return x >= -0x1p63 && x < 0x1p63 ? (uint32_t)(long long)x : 0;
}}
void rd_project_vertices(const RdMeshParameters *vertices, const RdPrimitiveTwo *projection,
    const RdRotation *matrix, uint32_t *g_resourceDrawNodeCursor,
    float translate_x, float translate_y, float translate_z)
{vertices}
void rd_project_instance(const int32_t *table, const RdInstance *object, const RdInstance *camera,
                         const RdMeshParameters *mesh, const RdPrimitiveTwo *lens, uint32_t *points)
{draw}    rd_project_vertices(mesh, lens, &rotation, points, tx, ty, tz);
}}
"""


if __name__ == '__main__':
    import resource_queue
    src, sine, math = (Path(p).read_text() for p in sys.argv[1:4])
    Path(sys.argv[4]).write_text(generate(src, sine, math) + resource_queue.generate(src, math, body))
