"""Share the Windows object rotation and matrix conversion between both projection modes."""
from pathlib import Path
import sys

FUNCTIONS = ('Lisa_BuildVisibilityMatrix', 'Lisa_TransformVertices', 'Lisa_TransformVerticesPanorama',
             'Lisa_TransformObjectVertices', 'Lisa_TransformObjectVerticesPanorama')


def generate(source):
    constants = source[source.index('const double g_lisaSceneAngleScale ='):
                       source.index('static int32_t Lisa_TransformObjectVerticesCore(')]
    constants = constants.replace('const double', 'static const double')
    constants = '\n'.join(line for line in constants.splitlines() if 'Scale4096' not in line)
    scene = source.split('static int32_t Lisa_TransformVerticesCore(', 1)[1]
    setup = scene[scene.index('    double scale_const'):scene.index('    double cam_x')]
    projection = scene[scene.index('    ax ='):scene.index('    for (i = 0; i < 9;')]
    for offset, field in ((0x18, 'rotation[0]'), (0x20, 'rotation[1]'), (0x28, 'rotation[2]'), (0x30, 'zoom')):
        projection = projection.replace(f'*(double *)(cam + 0x{offset:x})', field)
    projection = projection.replace('*(int32_t *)(cam + 0x80)', 'scale_x')
    projection = projection.replace('*(int32_t *)(cam + 0x84)', 'scale_y')
    # The x87 store at 449FA7 leaves sx*cy on the stack for cm[2]. Only
    # cm[5] reads the binary32 copy. Multiply the stored cz at full precision.
    projection = projection.replace('sx_cy * sz', '(sx * cy) * sz')

    core = source.split('static int32_t Lisa_TransformObjectVerticesCore(', 1)[1]
    declarations = core[core.index('    int16_t yaw'):core.index('    int32_t count,')]
    steps = core[core.index('    yaw ='):core.index('    count =')]
    for i in range(3):
        steps = steps.replace(f'*(volatile int16_t *)(obj + 0x{24+2*i:x})', f'angles[{i}]')
    # The original spills t0 and all nine rotation entries to binary32.
    # At 44AB4D it stores t1 without popping it, uses the live product for
    # r20, then reloads the rounded value for r21.
    declarations = declarations.replace('float cy, cr, cp, sy, sr, sp, t0, t1;',
                                        'double cy, cr, cp, sy, sr, sp, t1; float t0;')
    steps = steps.replace('sr * sp + t1 * cp', 'sr * sp + (float)t1 * cp')
    # On x87 the products accumulate before integer conversion. Preserve the
    # binary32 rotation stores but promote the final dot products to double.
    declarations = declarations.replace('    int32_t m00, m01, m02, m10, m11, m12, m20, m21, m22;', '')
    for i in range(9):
        steps = steps.replace(f'm{i//3}{i%3} = (int32_t)(', f'output[{i}] = truncate_word(')
        steps = steps.replace(f'* cm[{i}]', f'* (double)camera[{i}]')
    visibility = source.split('void Lisa_BuildVisibilityMatrix(', 1)[1]
    visibility = visibility[visibility.index('    double radians'):visibility.index('\n}')]
    for i in range(3):
        visibility = visibility.replace(f'camera->rotation[{i}].value', f'rotation[{i}]')
    visibility = visibility.replace('(int32_t)(', 'truncate_word(')
    scale = next(line for line in source.splitlines() if line.startswith('const volatile double g_lisaVisibilityScale ='))
    return '''#include <rd/core/gfx/lisa/object_matrix.h>
#include <math.h>

''' + constants + '''
void rd_camera_matrix(const double rotation[3], double zoom, int32_t scale_x, int32_t scale_y,
                      int panorama, float cm[9]) {
    double sx_scale, sy_scale, sx_sy, sx_cy, cz_f;
''' + setup + projection + '''}

static int32_t truncate_word(double value) {
    if (value >= -2147483648.0 && value < 2147483648.0) return (int32_t)value;
    return (-2147483647 - 1);
}
void rd_visibility_matrix(const double rotation[3], int32_t matrix[9]) {
    static ''' + scale + '''
''' + visibility + '''
}
void rd_object_matrix(uint16_t angles[3], const float *g_lisaSineBacking,
                      const float camera[9], int32_t output[9]) {
    const float *g_lisaCosineBacking = g_lisaSineBacking + 900;
''' + declarations + steps + '}\n'


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
