"""Bind race.c transmission and brake decisions to one active Linux driver."""
from pathlib import Path
import re
import sys

if __package__:
    from .powertrain import powertrain
else:
    from powertrain import powertrain

FUNCTIONS = ('Race_SelectAutomaticGear', 'Race_UpdateVehicleCamera', 'Race_ApplyVehicleControlSink',
             'Race_UpdateVehiclePowertrain', 'Race_UpdateCameraSmoothing')


def steering(text, body):
    tables = re.findall(r'^(?:double|int32_t) g_car(?:SpeedThresholds|SpeedScales|CameraDivisors)\[12\] = [^;]+;', text, re.M)
    constants = re.findall(r'^const volatile double g_raceSmoothing\w+ = [^;]+;', text, re.M)
    code = body[body.index('    const volatile double *threshold'):]
    code = re.sub(r'^ +(?:offset|player|racer_offset|racer|state) = .*;\n', '', code, flags=re.M)
    code = code.replace('parameter_model, racer_offset, high', 'parameter_model, high')
    code = code.replace('*(const volatile int32_t *)((uintptr_t)g_carCameraDivisors + model * 4u)',
                        'g_carCameraDivisors[model]')
    code = re.sub(r'\(const volatile double \*\)\(\(uintptr_t\)(g_carSpeed\w+) \+ parameter_model \* 8u\)',
                  r'&\1[parameter_model]', code)
    # One native double store replaces the two VC4 word stores.
    lo = code.index('        volatile RaceCameraValue *destination;')
    hi = code.index('    } else {', lo)
    code = code[:lo] + '        state->steering = delta.value;\n' + code[hi:]
    # The live x87 sequence stores the filter, factor and delta separately.
    # Each expression before its store uses extended precision.
    code = code.replace('double numerator, scaled_time, raw_zoom, filter_step, response;',
                        'double numerator, response;\n    rd_ext80_t scaled_time, raw_zoom, filter_step;')
    code = code.replace('racer->control_a8 *', '(rd_ext80_t)racer->control_a8 *')
    code = code.replace('(filter_step * response) * delta.value', '(filter_step * delta.value) * response')
    code = code.replace('(*threshold - racer->speed)', '((rd_ext80_t)*threshold - racer->speed)')
    code = code.replace('scaled_time = delta.value *', 'scaled_time = (rd_ext80_t)delta.value *')
    code = code.replace('(numerator / racer->scale_148)', '((rd_ext80_t)numerator / racer->scale_148)')
    code = code.replace('(delta.value - state->steering)', '((rd_ext80_t)delta.value - state->steering)')
    code = re.sub(r'(?:player|racer|state)->', 's->', code)
    return ('#include <math.h>\n#include <rd/core/math/x87_trig.h>\n' + '\n'.join('static const ' + table for table in tables)
            + '\n' + '\n'.join(constants)
            + '\nvoid rd_steer(RdSteering *s, int32_t delta_time) {\n' + code + '\n}\n')


def generate(source):
    text = source.read_text()

    def body(name):
        start = text.index('{', text.index('@original ' + name + ' '))
        return text[start+1:text.index('\n}', start)]

    start = text.index('int32_t g_racePowertrainParameters[12][3][8] =')
    parameters = text[start:text.index('};', start)+2].replace('g_racePowertrainParameters', 'rd_torque_parameters')
    constants = re.findall(r'^const volatile double g_race(?:Gear|Camera|Control)\w+ = [^;]+;', text, re.M)
    gear = body(FUNCTIONS[0])
    gear = gear[gear.index('    volatile int32_t converted'):]
    gear = gear[:gear.index('    racer_offset =')] + '''
    converted = (int32_t)(s->speed * g_raceGearSpeedScale);
''' + gear[gear.index('    if (converted <'):]
    gear = gear[:gear.index('    curve_offset =')] + '''
    second_curve = second[converted];
    first_curve = first[converted];
''' + gear[gear.index('    gear = 1;'):]
    gear = gear[:gear.index('        angle =')] + gear[gear.index('        if (*angle'):].replace('*angle', 's->angle')
    gear = re.sub(r'^ +(?:racer|player) = .*;\n', '', gear, flags=re.M)
    for offset, field in [('gear', 'gear'), ('counter', 'counter'), ('limit', 'limit'),
                          ('ai', 'ai'), ('source_x', 'rear_x'), ('source_z', 'rear_z')]:
        gear = re.sub(r'\*\(volatile (?:int32_t|double) \*\)\((?:racer|player) \+ ' +
                      offset + r'_offset\)', 's->' + field, gear)

    brake = body(FUNCTIONS[1])
    brake = brake[brake.index('    int32_t selected'):]
    brake = re.sub(r'^ +(?:offset|state|racer) = .*;\n', '', brake, flags=re.M)
    for old, new in [('*(volatile int32_t *)&g_NumRacers', 's->count'), ('g_raceTime', 's->elapsed'),
                     ('g_RaceTimer_P2', 's->countdown'), ('racer->', 's->'), ('state->forward_velocity', 's->speed'),
                     ('state->', 's->')]:
        brake = brake.replace(old, new)

    direction = body(FUNCTIONS[2])
    direction = direction[direction.index('        Race_UpdateVehicleCamera(0);'):direction.index('    Race_UpdateCameraSmoothing')]
    direction = direction[:direction.rindex('    }')]
    direction = re.sub(r'^ +(?:CONTROL_(?:RACER|PLAYER)\(\)|camera = .*);\n', '', direction, flags=re.M)
    for old, new in [('*(const volatile double *)(racer + 0x90)', 's->angle'),
                     ('*(const volatile double *)(camera + 0x98)', 's->speed'),
                     ('CONTROL_WORD(racer, 0x27c)', 's->gear'), ('CONTROL_WORD(player, 4)', 's->ai'),
                     ('Race_UpdateVehicleCamera(', 'rd_brake(s, ')]:
        direction = direction.replace(old, new)
    return '''#include <rd/core/race/transmission.h>
''' + 'const ' + parameters + '\n' + '\n'.join('static ' + line for line in constants if line.split()[3] in gear + brake + direction) + f'''

// Both branches request the same sound. Preserve two calls on simultaneous pedals.
static void shift_sound(RdTransmission *s, float x, float z) {{
    s->sounds++;
    s->sound_x = x;
    s->sound_z = z;
}}
#define Race_PlaySpatialSound(a,b,c,d,e,f,g,x,z) shift_sound(s, x, z)
#define CONTROL_PLAY_SOUND(group,sample,volume) shift_sound(s, (float)(int32_t)s->rear_x, (float)(int32_t)s->rear_z)

void rd_select_gear(RdTransmission *s, const int16_t *first, const int16_t *second) {{
{gear}
}}

void rd_brake(RdTransmission *s, int32_t progress) {{
{brake}
}}

void rd_drive_direction(RdTransmission *s, int32_t first, int32_t second) {{
    int32_t gear;
{direction}
}}

#include <rd/core/math/x87_trig.h>
{powertrain(text, body(FUNCTIONS[3]))}
#include "race_vehicle_camera.h"
{steering(text, body(FUNCTIONS[4]))}
'''


if __name__ == '__main__':
    emitted = generate(Path(sys.argv[1]))
    emitted = re.sub(
        r'\bvolatile (RaceCameraValue|uint8_t|uint32_t|uint16_t|int32_t|int16_t)\b',
        r'\1',
        emitted,
    )
    Path(sys.argv[2]).write_text(emitted)
