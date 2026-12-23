"""Share Windows camera, visibility and object matrix code between projection modes."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Lisa_SetCameraViewport', 'Lisa_UpdateCameraOrientation',
             'Lisa_BuildVisibilityMatrix', 'Lisa_TransformVertices', 'Lisa_TransformVerticesPanorama',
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
    # Keep the binary32 rotation stores and use x87 precision until conversion.
    # Summing in binary64 can round a coefficient just below an integer up to it.
    declarations = declarations.replace('    int32_t m00, m01, m02, m10, m11, m12, m20, m21, m22;', '')
    # Preserve the accumulation order in the two Windows projection routines.
    for before, after in (
        ('r22 * cm[2] + r12 * cm[1] + r02 * cm[0]', 'r22 * cm[2] + r02 * cm[0] + r12 * cm[1]'),
        ('r21 * cm[5] + r11 * cm[4] + r01 * cm[3]', 'r21 * cm[5] + r01 * cm[3] + r11 * cm[4]'),
        ('r22 * cm[5] + r12 * cm[4] + r02 * cm[3]', 'r22 * cm[5] + r02 * cm[3] + r12 * cm[4]'),
        ('r22 * cm[8] + r12 * cm[7] + r02 * cm[6]', 'r02 * cm[6] + r22 * cm[8] + r12 * cm[7]'),
    ):
        steps = steps.replace(before, after)
    steps = steps.replace(
        'r21 * cm[8] + r11 * cm[7] + r01 * cm[6]',
        'panorama ? r01 * cm[6] + r21 * cm[8] + r11 * cm[7]\n'
        '                               : r01 * cm[6] + r11 * cm[7] + r21 * cm[8]')
    for i in range(9):
        steps = steps.replace(f'm{i//3}{i%3} = (int32_t)(', f'output[{i}] = truncate_word(')
        steps = steps.replace(f'* cm[{i}]', f'* (rd_ext80_t)camera[{i}]')
    visibility = source.split('void Lisa_BuildVisibilityMatrix(', 1)[1]
    visibility = visibility[visibility.index('    double radians'):visibility.index('\n}')]
    for i in range(3):
        visibility = visibility.replace(f'camera->rotation[{i}].value', f'rotation[{i}]')
    visibility = visibility.replace('(int32_t)(', 'truncate_word(')
    scale = next(line for line in source.splitlines() if line.startswith('const volatile double g_lisaVisibilityScale ='))
    return '''#include <rd/core/gfx/lisa/object_matrix.h>
#include <rd/core/math/x87_trig.h>
#include <math.h>

''' + constants + '''
void rd_camera_matrix(const double rotation[3], double zoom, int32_t scale_x, int32_t scale_y,
                      int panorama, float cm[9]) {
    double sx_scale, sy_scale, sx_sy, sx_cy, cz_f;
''' + setup + projection + '''}

static int32_t truncate_word(rd_ext80_t value) {
    if (value >= -2147483648.0 && value < 2147483648.0) return (int32_t)value;
    return (-2147483647 - 1);
}
void rd_visibility_matrix(const double rotation[3], int32_t matrix[9]) {
    static ''' + scale + '''
''' + visibility + '''
}
void rd_object_matrix(uint16_t angles[3], const float *g_lisaSineBacking,
                      const float camera[9], int panorama, int32_t output[9]) {
    const float *g_lisaCosineBacking = g_lisaSineBacking + 900;
''' + declarations + steps + '}\n' + camera_code(source)


def camera_code(source):
    numeric = source[source.index('typedef struct LisaProjectionNumeric'):
                     source.index('typedef char LisaProjectionNumericLayout')]
    numeric = numeric.replace('#pragma pack(pop)', '').replace('volatile const', 'static volatile const')
    viewport = source.split('int Lisa_SetCameraViewport(int32_t width, int32_t height)', 1)[1]
    viewport = viewport[viewport.index('{'):viewport.index('    return 0;')]
    viewport = viewport.replace('s_lisaCameraViewportFactors', 'g_lisaProjectionNumeric.viewport')
    viewport = viewport.replace('s_lisaCameraCenterFactor', 'g_lisaProjectionNumeric.center')
    viewport = viewport.replace('__int64', 'long long')
    for i, field in enumerate(('projection_scale_x', 'projection_scale_y', 'depth_bias',
                               'screen_center_x', 'screen_center_y')):
        viewport = viewport.replace('camera->' + field, f'out[{i}]')
    constants = source[source.index('const double g_lisaOrientationToTenths'):
                       source.index('/* @original Lisa_UpdateCameraOrientation')]
    orientation = source.split('int32_t Lisa_UpdateCameraOrientation(void)', 1)[1]
    orientation = orientation[orientation.index('    double dx'):orientation.index('    return 0;')]
    # Replace the pair of x86 word stores with a single endian-independent assignment.
    orientation = orientation.replace('camera->', '').replace('.value', '').replace('.words[1]', '')
    orientation = '\n'.join(line for line in orientation.splitlines() if '.words[0]' not in line)
    for angle in (900, 1800, 2700):
        orientation = orientation.replace(f'HIGH_{angle}', str(angle))
    # The x87 conversion returns a 64-bit integer. Only the low word survives.
    orientation = re.sub(r'int32_t ([xyz]) = \(int32_t\)([^;]+);',
                         r'int32_t \1 = camera_word(\2);', orientation)
    tables = source.split('volatile int32_t g_lisaVisibilityRowTemplate[46]', 1)[1]
    tables = tables[:tables.index('};', tables.index('g_lisaVisibilityOffsets')) + 2]
    tables = tables.replace('volatile int32_t g_lisaVisibilityOffsets', 'static const int32_t offsets')
    predicate = source.split('        /* Keep the low 32 bits before each arithmetic shift', 1)[1]
    predicate = predicate[predicate.index('        depth ='):predicate.index('        camera->visible_object_count++')]
    predicate = predicate.replace('continue;', 'return 0;').replace(' / depth;', ' / (long long)depth;')
    predicate = predicate.replace('        horizontal =', '        if (!depth) return 0;\n        horizontal =')
    return (numeric + 'void rd_camera_viewport(int32_t width, int32_t height, int32_t out[5])\n'
            + viewport.replace('    volatile LisaCamera *camera = g_lisaCamera;\n', '') + '}\n'
            + constants.replace('const double', 'static const double') + """
static int32_t camera_word(double value) {
    if (!(value >= -0x1p63 && value < 0x1p63)) return 0;
    return (int32_t)(long long)value;
}
void rd_camera_orientation(double rotation[3], const double position[3],
                           const int32_t target_position[3], int32_t target_roll) {
""" + orientation + """
}
const int32_t rd_scan_rows[46]""" + tables + """
const int32_t *rd_scan_offset(int32_t pitch, int32_t yaw) {
    uint32_t index = (uint32_t)pitch * 36u + (uint32_t)yaw;
    if (index >= 1296)
        index = ((pitch % 36 + 36) % 36) * 36 + (yaw % 36 + 36) % 36;
    return offsets + 2 * index;
}
int rd_camera_visible(const int32_t matrix[9], uint32_t x, uint32_t y, uint32_t z,
                      int32_t radius, int32_t bias, int32_t center_x, int32_t center_y,
                      uint32_t scale_x, uint32_t scale_y, int32_t left, int32_t right,
                      int32_t top, int32_t bottom) {
        int32_t depth, horizontal, vertical;
        uint32_t center, extent;
""" + predicate + "        return 1;\n}\n")


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
