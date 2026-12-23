"""Extract starting grid positions and the live body, wheel and projected shadow poses from Race_UpdateVehicleObjects."""
from pathlib import Path
import re
import sys


def grid_position(setup):
    # Keep the original 32-bit world offsets and distinct solo placement.
    offsets = setup[setup.index('        ix=(int32_t)((uint32_t)placement[3]'):]
    offsets = offsets[:offsets.index('        road=')]
    grid = setup[setup.index('        cosine=cos(angle_argument);'):]
    grid = grid[:grid.index('        R32(0x568)')]
    constants = re.findall(r'^const double g_raceSetup(?:HalfPi|GridDistance)=[^;]+;', setup, re.M)
    return '\n'.join(['#include <math.h>\n#include <rd/core/math/x87_trig.h>', *('static '+c for c in constants), '''
double rd_grid_position(int count, int32_t slot, int32_t x, int32_t y, int32_t z,
                        double angle, double pos[3]) {
    const int32_t placement[] = {0,0,0,x,y,z};
    const double angle_argument = angle - g_raceSetupHalfPi;
    int32_t ix, iy, iz, grid_row, longitudinal, lateral;
    double world_x, world_y, world_z, cosine, sine, position_x, position_z;
''', (offsets+grid).replace('g_NumRacers', 'count').replace('g_raceFallbackOrder[model]', 'slot'),
    '''    pos[0] = position_x;
    pos[1] = world_y;
    pos[2] = position_z;
    return angle_argument;
}'''])


def generate(source, setup):
    code = source.split('void Race_UpdateVehicleObjects(int32_t index)', 1)[1]
    code = code[:code.index('    if (VEHICLE_WORD((volatile uint8_t *)((uint32_t)g_pGamePlayers + player_offset), 4)')]
    # Wheel vertex deformation is handled separately by the mesh writer.
    code = code[:code.index('    angle =')] + code[code.index('    wheel_offset ='):]
    # The original uses byte offsets into the racer and pointer arithmetic
    # over descriptor arrays. Bind one car at a time without host pointers.
    fields = {0: 'x', 8: 'y', 16: 'z', 0x120: 'ground', 0x108: 'pitch', 0xf8: 'yaw',
              0x110: 'roll', 0x584: 'body_pitch', 0x58c: 'body_roll'}
    loads = {offset: 'car->'+name for offset, name in fields.items()}
    for base, indexes in ((0x2fc, (0, 0, 1, 1)), (0x31c, (2, 3, 3, 2))):
        for i, index in enumerate(indexes):
            loads[base+i*8] = f'(bounds[{index}] * g_raceSetupBoundsScale)'
    code = re.sub(r'\*\(const volatile double \*\)\(racer \+ (\w+)\)',
                  lambda m: loads[int(m[1], 0)], code)
    constants = re.findall(r'^const volatile double g_raceObject\w+ = [^;]+;', source, re.M)
    constants += re.findall(r'^const double g_raceSetupBoundsScale=[^;]+;', setup, re.M)
    lines = ['#include <rd/core/hal/vehicle_pose.h>']
    for c in constants:
        if c.split('double ')[1].split('=')[0].strip() in code:
            lines.append('static '+c)
    lines += ['void rd_vehicle_pose(const RdVehiclePose *car, const int32_t bounds[4], RdPartPose *body,',
              '                     RdPartPose *wheel, RdPartPose *shadow, int32_t output[12]) {',
              '    double delta, shadow_x, shadow_z, ground;']
    parts = {'Car': 'body', 'Wheel': 'wheel', 'Shadow': 'shadow'}
    written = set()
    for line in code.splitlines():
        line = line.strip()
        if line.startswith(('delta =', 'shadow_x =', 'shadow_z =', 'ground =', 'if (shadow_',
                            'if (ground <', 'output[')):
            lines.append('    '+line)
        if 'value = ' in line:
            value = line.split('value = ')[1].rstrip(';')
        match = re.search(r'g_pRace(Car|Wheel|Shadow)Descriptors, .*; descriptor->(position|parameter)_([xyz]) = (.*);', line)
        if match:
            part, kind, axis, expr = match.groups()
            dest = parts[part]+'->'+('rotation' if kind == 'parameter' else kind)+'['+str('xyz'.index(axis))+']'
            written.add(dest)
            lines.append('    '+dest+' = '+(value if expr == 'value' else expr)+';')
    if len(written) != 18 or sum('output[' in line for line in lines) != 9:
        raise ValueError('Unexpected vehicle pose layout')
    return '\n'.join(lines+['}', grid_position(setup), ''])


def labels(scene):
    start = scene.index('                mesh[0] =', scene.index('mesh = (volatile uint32_t *)name_mesh;'))
    end = scene.index('                if (Lisa_CreateDynamicObject', start)
    fields = scene[start:end]
    if fields.count('mesh[') != 14:
        raise ValueError('Unexpected name mesh')
    return """
void rd_name_mesh(uint32_t mesh[14], uint32_t index) {
    const uint32_t name_texture = index * 0x1800u;
""" + fields.replace('                ', '    ') + "}\n"


def recovery_easing(race, easing):
    data = race[race.index('const volatile double g_raceEasingInputScale'):]
    data = data[:data.index('\n};') + 3]
    data = re.sub(r'^(const volatile double|int32_t) g_raceEasing',
                  r'static \1 g_raceEasing', data, flags=re.M)
    start = easing.index('double Race_LookupEasingSample(double fraction)')
    body = easing[start:easing.index('\n}', start) + 2]
    # The original x87 conversion truncates the extended product.
    body = body.replace('Race_LookupEasingSample', 'rd_recovery_ease')
    body = body.replace('(fraction * g_raceEasingInputScale)',
                        '((rd_ext80_t)fraction * g_raceEasingInputScale)')
    return f'\n{data}\n\n{body}\n'


if __name__ == '__main__':
    source = Path(sys.argv[1])
    race = source.read_text()
    Path(sys.argv[3]).write_text(generate(race, Path(sys.argv[2]).read_text()) +
                                 labels(source.with_name('race_scene_init.c').read_text()) +
                                 recovery_easing(race, source.with_name('race_easing.c').read_text()))
