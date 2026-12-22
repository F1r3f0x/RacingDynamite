"""Bind the race.c engine loop to typed driver fields without 32-bit pointers."""
import re


def powertrain(text, body):
    constants = re.findall(r'^(?:const volatile )?double g_racePowertrain[^;]+;', text, re.M)
    # The caller has resolved the active driver and selected model/gear row.
    code = body[body.index('    int32_t converted'):body.index('    racer_offset =')]
    code += body[body.index('    converted ='):]
    code = re.sub(r'^ +(?:POWERTRAIN_\w+\(\)|racer = .*|offset = .*);\n', '', code, flags=re.M)
    code = code.replace('    parameter = (const volatile int32_t *)((uint32_t)g_racePowertrainStyleDivisors + offset);\n', '')
    code = code.replace('*(const volatile double *)parameter', 'g_racePowertrainStyleDivisors[s->tier]')
    # At live x87 precision, 91 divided by the binary64 value 1.3 is just
    # below 70. Truncating the extended quotient selects torque entry 69.
    code = code.replace('(double)converted / g_racePowertrainStyleDivisors',
                        '(long double)converted / g_racePowertrainStyleDivisors')
    code = code.replace('*(const volatile int16_t *)((uint32_t)curve + (uint32_t)index * 2u)', 'curve[index]')
    code = re.sub(r'parameter = .*?\n +\(model \* 3u .*?;', 'parameter = &rd_torque_parameters[model][gear][4];', code)
    code = re.sub(r'parameter = .*?\n +11u \* .*?;', 'parameter = &rd_torque_parameters[11][gear][4];', code)
    # The original copies these doubles as a pair of integer stores.
    code = re.sub(r'POWERTRAIN_WORD\(racer, 0x5a0\) = .*?;\n +POWERTRAIN_WORD\(racer, 0x59c\) = .*?;',
                  's->last_boost = s->elapsed;', code)
    code = code.replace('POWERTRAIN_WORD(racer, 0x594) = 0;\n            POWERTRAIN_WORD(racer, 0x598) = 0;',
                        's->rank_boost = 0;')
    words = {
        'player': {0: 'model', 4: 'controller', 8: 'device'},
        'camera': {0xa8: 'limited'},
        'racer': {0x27c: 'gear', 0x528: 'finished', 0x604: 'gate', 0x3a0: 'position',
                  0x2f8: 'skid_ticks', 0x520: 'ticks', 0x51c: 'bonus', 0x39c: 'rank',
                  0x524: 'adjustment', 0x5a8: 'high', 0x270: 'airborne', 0x298: 'skidding'},
    }
    doubles = {'camera': {0x98: 'speed', 0xd8: 'force'},
               'racer': {0x3a4: 'finish_time', 0x90: 'angle', 0x118: 'slip', 0x59c: 'last_boost',
                         0x594: 'rank_boost', 0x288: 'rpm'}}

    def field(table):
        return lambda m: 's->' + table[m[1]][int(m[2], 0)]

    code = re.sub(r'POWERTRAIN_WORD\((\w+), (\w+)\)', field(words), code)
    code = re.sub(r'\*\((?:const )?volatile double \*\)\((\w+) \+ (\w+)\)', field(doubles), code)
    for original, name in [('*(const volatile int32_t *)&g_NumRacers', 'count'),
                           ('g_raceTime', 'seconds'), ('g_racePowertrainBoostEnabled', 'boost'),
                           ('g_gameMode', 'game_mode'), ('g_raceOrderingElapsedTime', 'elapsed'),
                           ('g_RaceTimer_P2', 'countdown')]:
        code = code.replace(original, 's->' + name)
    # Preserve the x87 intermediates at the live precision. The force target
    # and RPM ratio still spill to scratch.value at the original boundaries.
    for original, extended in [
        ('s->speed * g_racePowertrainSpeedScale', '(long double)s->speed * g_racePowertrainSpeedScale'),
        ('(double)temporary * g_racePowertrainFinishDelay', '(long double)temporary * g_racePowertrainFinishDelay'),
        ('s->last_boost + g_racePowertrainBoostInterval', '(long double)s->last_boost + g_racePowertrainBoostInterval'),
        ('double base_force = (double)s->adjustment + (double)temporary',
         'long double base_force = (long double)s->adjustment + temporary'),
        ('double throttle_scaled = (double)throttle', 'long double throttle_scaled = (long double)throttle'),
        ('(scratch.value - s->force)', '((long double)scratch.value - s->force)'),
        ('s->speed * g_racePowertrainCoastScale', '(long double)s->speed * g_racePowertrainCoastScale'),
        ('double rpm;', 'long double rpm;'),
        ('rpm = (double)index / (double)(*parameter)', 'rpm = (long double)index / *parameter'),
        ('scratch.value * g_racePowertrainRpmScale', '(long double)scratch.value * g_racePowertrainRpmScale'),
        ('((double)temporary - s->rpm)', '((long double)temporary - s->rpm)'),
        ('((double)throttle - s->rpm)', '((long double)throttle - s->rpm)'),
        ('(g_racePowertrainRpmTarget - s->rpm)', '((long double)g_racePowertrainRpmTarget - s->rpm)'),
        ('(-s->rpm)', '(-(long double)s->rpm)'),
    ]:
        code = code.replace(original, extended)
    return '\n'.join('static ' + line for line in constants) + '''
#include "race_powertrain.h"
void rd_powertrain(RdPowertrain *s, const int16_t *curve, int32_t throttle, int32_t mode) {
    const int32_t *parameter;
    uint32_t model, sign;
''' + code + '\n}\n'
