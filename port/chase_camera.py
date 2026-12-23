"""Bind the original chase update to a single checked vehicle and road link."""
from pathlib import Path
import re
import sys


def generate(source):
    constants = source[source.index('const volatile double g_chase'):source.index('#pragma pack')]
    body = source.split('void Race_UpdateChaseCamera(void)', 1)[1]
    body = body[body.index('    divisor ='):body.rindex('}')]
    # The portable caller already validated the absolute road index and
    # selected the terrain class. Keep the signed index for angle selection.
    start = body.index('    road_index =', body.index('    vertical_divisor ='))
    body = body[:start] + body[body.index('    if (terrain_class < 1)', start):]
    body = body.replace('CHASE_RACER()->', 'racer->').replace('CHASE_CONFIG()->', 'cfg->')
    body = re.sub(r'^ *(?:(?:cfg|racer) = CHASE_(?:CONFIG|RACER)\(\); *)+\n', '', body, flags=re.M)
    body = re.sub(r'^    (?:absolute_index =|road = CHASE_ROAD|if \(racer->state270|/\* Native dead).*\n',
                  '', body, flags=re.M)
    # Adjacent high/low word copies in the packed VC4.2 layout become
    # one assignment between native doubles.
    body, copies = re.subn(r'(\S+)\.words\.high = (\S+)\.words\.high;\n +\1\.words\.low = \2\.words\.low;',
                           r'\1 = \2;', body)
    if copies != 7:
        raise ValueError('Unexpected chase double copies')
    body = body.replace('.value', '').replace('road->', '')
    # During a race the original retains the extended x87 result through
    # the distance-to-integer conversion. A double rounding can cross it.
    body = body.replace('double old_distance = (double)cfg->distance;',
                        'rd_ext80_t old_distance = cfg->distance;')
    body = body.replace('cfg->distance = (int32_t)(((lookahead *',
                        'cfg->distance = (int32_t)((((rd_ext80_t)lookahead *')
    assert '(rd_ext80_t)lookahead' in body
    return '''#include "chase_camera.h"
#include <rd/core/math/x87_trig.h>
#include <math.h>
''' + constants.replace('const volatile double', 'static const double') + '''
int rd_update_chase(RdChaseConfig *cfg, const RdChaseRacer *racer, double g_RaceTimer_P2,
                    double forward_angle, double reverse_angle, int terrain_class, int g_CameraShakeActive)
{
    double work, divisor, vertical_divisor, lookahead;
    uint32_t road_index;
''' + body + '''    return g_CameraShakeActive;
}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
