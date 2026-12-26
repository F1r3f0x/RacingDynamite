"""Bind the original wheel emitters and particle selection to the Linux race state."""
from pathlib import Path
import re
import sys
from textwrap import dedent, indent

FUNCTIONS = ('Race_SpawnDirtParticles', 'Race_SpawnLandingPuffParticles',
             'Race_SpawnTireSmokeParticles', 'Race_PublishSceneryParticle', 'Race_DispatchVehicleEffects',
             'Race_UpdateSceneryParticles', 'Race_SpawnEliminationParticles', 'Race_SpawnWaterSplashParticles',
             'Race_SpawnEnvironmentalParticles')


def selection(text):
    start = text.index('    type = input->type;', text.index('uint32_t Race_PublishSceneryParticle('))
    admit_end = text.index('    for (slot = 0; slot < 200; ++slot)', start)
    admit_code = text[start:admit_end]
    admit_code = '\n'.join(line for line in admit_code.splitlines()
                           if not line.strip().startswith(('offset = ', 'leader = ', '(void)now;')))
    for address, value in [('leader', 'leader_x'), ('(leader + 16)', 'leader_z'),
                           ('(g_pGameRacerStates + 0x484c)', 'second_x'),
                           ('(g_pGameRacerStates + 0x485c)', 'second_z')]:
        admit_code = admit_code.replace('*(const volatile double *)' + address, value)
    admit_code = admit_code.replace('(uint32_t)(__int64)camera', 'camera_word(camera)').replace('input->type', 'kind')
    admit_code = admit_code.replace('input->pos_x', 'px').replace('input->pos_z', 'pz')
    admit_code = admit_code.replace('g_raceConfirmDialogActive', 'prompt').replace('g_RaceTimer', 'timer')
    admit_code = admit_code.replace('g_IsSplitScreen', 'split')
    admit_only = admit_code.replace('return (uint32_t)-1;', 'return 0;')
    code = text[start:text.index('    /* Overlap feeds', start)]
    code = '\n'.join(line for line in code.splitlines()
                     if not line.strip().startswith(('offset = ', 'leader = ', '(void)now;')))
    for address, value in [('leader', 'leader_x'), ('(leader + 16)', 'leader_z'),
                           ('(g_pGameRacerStates + 0x484c)', 'second_x'),
                           ('(g_pGameRacerStates + 0x485c)', 'second_z')]:
        code = code.replace('*(const volatile double *)' + address, value)
    code = code.replace('(uint32_t)(__int64)camera', 'camera_word(camera)').replace('input->type', 'kind')
    code = code.replace('input->pos_x', 'px').replace('input->pos_z', 'pz')
    code = re.sub(r'pool\[(slot|i)\]\.type', r'type_at(pool, \1)', code)
    code = code.replace('g_raceConfirmDialogActive', 'prompt').replace('g_RaceTimer', 'timer')
    code = code.replace('g_IsSplitScreen', 'split')
    return """
// Windows converts through a signed 64-bit integer and keeps the low word.
// Invalid x87 conversions produce the integer indefinite, whose low word is zero.
static uint32_t camera_word(double value)
{
    return value >= -0x1p63 && value < 0x1p63 ? (uint32_t)(long long)value : 0;
}

int32_t rd_particle_priority(int32_t kind)
{
    return g_raceParticlePriorities[kind];
}

int rd_particle_admit(int32_t kind, int32_t px, int32_t pz, double leader_x, double leader_z,
                      double second_x, double second_z, int split, double timer, int prompt,
                      uint32_t *work_out)
{
    uint32_t x, delta, work = 0;
    int32_t type, distance;
    double camera;
    int visible;
""" + admit_only + """    *work_out = work;
    return 1;
}

uint32_t rd_particle_slot(int32_t kind, int32_t px, int32_t pz, double leader_x, double leader_z,
                          double second_x, double second_z, int split, double timer, int prompt,
                          const void *pool, int (*type_at)(const void *, uint32_t))
{
    const int32_t *priorities = g_raceParticlePriorities;
    uint32_t x, delta, slot, candidate, i, work = 0;
    int32_t type, distance, incoming, priority, least;
    double camera;
    int visible;
""" + code + """    return slot;
}"""


def emitter(text, name):
    start = text.index('void ' + name + '(void)\n{')
    body = text[text.index('{', start):text.index('\n}', start)+2]
    # One fixed car and model throughout the call. Publication cannot change either.
    body = '\n'.join(line for line in body.splitlines() if not line.strip().startswith((
        'uint32_t offset =', 'offset = ', 'racer = ', 'uint8_t *racer =', 'const volatile uint8_t *racer =',
        'uint32_t player, model;', 'uint32_t model, player;', 'uint8_t * volatile players;',
        'players = ', 'player = ', 'model = ', 'if (early) player', 'if (!early) player')))
    body = body.replace('        if (puff != 0) {\n        }\n', '')
    body = body.replace('*(const volatile double *)racer', 'car->x')
    body = body.replace('*(const volatile int32_t *)(racer + 0x150 + 4 * contact)', 'car->surface[contact]')
    body = re.sub(r'\*\((?:const )?volatile int32_t \*\)\(racer \+ 0x360\)', 'car->dirt_contact', body)
    body = body.replace('(const volatile double *)(racer + (puff < 2 ? 0x68 : 0x48))',
                        '(puff < 2 ? car->front : car->rear)')
    fields = {8: 'y', 16: 'z', 0x18: 'vx', 0x28: 'vz', 0x48: 'rear[0]', 0x50: 'rear[1]',
              0xf8: 'yaw', 0x118: 'speed', 0x158: 'surface[2]', 0x15c: 'surface[3]',
              0x270: 'airborne', 0x278: 'landing'}
    body = re.sub(r'\*\(const volatile (?:double|int32_t) \*\)\(racer \+ (\w+)\)',
                  lambda m: 'car->' + fields[int(m[1], 0)], body)
    for axis in 'XZ':
        body = body.replace('g_ghostWheelOffset' + axis + '[model]', 'car->wheel_' + axis.lower())
    body = body.replace('g_pRaceWheelModelGeometry[model * 4u].unclassified_08', 'abs(car->wheel_z[0])')
    body = body.replace('((volatile uint8_t *)g_raceDustSurfaceBytes)[surface]',
                        '((uint32_t)rd_skid_material(30 + surface / 4) >> (8 * (surface % 4)) & 255u)')
    body = body.replace('(int32_t)g_raceSmokeFrames', '0').replace('Random_GetUnitFloat()', 'rd_impact_random(seed)')
    if name == 'Race_SpawnDirtParticles':
        body = body.replace('volatile uint32_t *output = (volatile uint32_t *)&g_raceParticleScratch;',
                            'uint32_t output[25] = {0};')
        body = body.replace('g_raceForceDirtDebris', 'car->force_dirt')
        body = body.replace('Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);',
                            'memcpy(&out[(*used)++], output, sizeof(output));')
    else:
        body = body.replace('&g_raceParticleScratch', '&out[*used]')
        body = body.replace('Race_PublishSceneryParticle((const SceneryParticle *)dust);',
                            '++*used; dust = &out[*used];')
        body = body.replace('Race_PublishSceneryParticle((const SceneryParticle *)smoke);', '++*used;')
    return f'static void {name}(RdWheelEffects *car, uint32_t *seed, SceneryParticle *out, int *used)\n' + body


def pursue(text):
    start = text.index('void Race_SpawnEliminationParticles(int32_t racer_index)')
    body = text[text.index('    int emission;', start):text.index('\n}', start)]
    body = body.replace('        racer = g_pGameRacerStates + offset;', '')
    body = body.replace('*(const volatile double *)racer', 'car->x')
    fields = {8: 'y', 16: 'z', 0x18: 'vx', 0x28: 'vz', 0xf8: 'yaw',
              0x108: 'pitch', 0x110: 'roll', 0x5b8: 'rear'}
    body = re.sub(r'\*\(const volatile (?:double|int32_t) \*\)\(racer \+ (\w+)\)',
                  lambda m: 'car->' + fields[int(m[1], 0)], body)
    body = body.replace('Random_GetUnitFloat()', 'rd_impact_random(seed)').replace('__int64', 'long long')
    # The native texture index selects the frame list without a 32-bit pointer.
    body = body.replace('(int32_t)(uintptr_t)g_raceRandomParticleFrames', '0')
    body = body.replace('(int32_t)(uintptr_t)g_raceEffectFrames', '0')
    body = body.replace('Race_PublishSceneryParticle((const SceneryParticle *)out);', '++out;')
    return """int rd_pursuit_trail(const RdTrailCar *car, uint32_t *seed, SceneryParticle packets[3])
{
    SceneryParticle *out = packets;
""" + body + """
    return emission;
}"""


def water_spray(text):
    start = text.index('const volatile double g_raceWaterMinimumSpeed')
    prefix = text[start:text.index('#define WATER_RACER()', start)]
    start = text.index('void Race_SpawnWaterSplashParticles(void)\n{')
    body = text[text.index('    int32_t jitter,', start):text.index('\n}', start)]
    body = body.replace('    position_x.words.low = 0; position_x.words.high = 0;\n', '')
    body = body.replace('    position_z.words.low = 0; position_z.words.high = 0;\n', '')
    body = re.sub(r'^ +racer = WATER_RACER\(\);\n', '', body, flags=re.M)
    body = body.replace('WATER_WORD(0x33c)', 'car->ticks').replace('WATER_WORD(0x270)', 'car->airborne')
    for i in range(4):
        body = body.replace(f'WATER_WORD(0x{0x5d8 + 4*i:x})', f'car->current[{i}]')
        wheel_call = rf'WATER_WHEEL_(?:EVEN|ODD)\(0x{0x5e8 + 4*i:x},[^,]+,[^,]+,([01])\);'
        body = re.sub(wheel_call, rf'WATER_WHEEL({i}, \1);', body)
    body = re.sub(r'(?:WATER_SAVE_SURFACE\(\d\);\s*){3}WATER_SAVE_SURFACE\(3\);',
                  'memcpy(car->recent, car->current, sizeof(car->recent));', body)
    for offset, field in (('0x118', 'speed'), ('0xf8', 'yaw'), ('8', 'y')):
        body = body.replace(f'*(const volatile double *)(racer + {offset})', f'car->{field}')
    body = body.replace('(*(volatile uint32_t *)((uint32_t)g_pGamePlayers + (uint32_t)g_ActiveVehicleIndex * 76u + 4u) < 1u)',
                        '(car->controller == 0)')
    body = body.replace('position_x.value', 'position_x').replace('position_z.value', 'position_z')
    body = body.replace('Random_GetUnitFloat()', 'rd_impact_random(seed)')
    body = body.replace('Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch);',
                        'memcpy(&out[count++], output, sizeof(output));')
    start = text.index('#define WATER_WHEEL_EVEN')
    wheel = text[start:text.index('#define WATER_WHEEL_ODD', start)]
    wheel = wheel.replace('WATER_WHEEL_EVEN(surface, xoff, zoff, add_jitter)', 'WATER_WHEEL(w, add_jitter)')
    wheel = wheel.replace('WATER_WORD(surface)', 'car->recent[w]')
    for old, new in (('racer + 0xf8', 'car->yaw'), ('racer + (xoff)', 'car->corner_x[w]'),
                     ('racer + (zoff)', 'car->corner_z[w]'), ('racer + 0x10', 'car->z'), ('racer', 'car->x')):
        wheel = wheel.replace(f'*(const volatile double *)({old})', new)
    wheel = wheel.replace('position_x.value', 'position_x').replace('position_z.value', 'position_z')
    return prefix.replace('const volatile', 'static const') + wheel + """
int rd_water_spray(RdWaterSpray *car, uint32_t *seed, SceneryParticle out[2])
{
    double position_x = 0, position_z = 0;
    uint32_t output[14];
    int count = 0;
""" + body + """
    return count;
}
#undef WATER_WHEEL
"""


def environment(text):
    start = text.index('void Race_SpawnEnvironmentalParticles(void)\n{')
    body = text[start:text.index('\n}', start)]
    gate = body[body.index('        first_smoke ='):body.index('        descriptor_offset =')]
    # The checked placement and flags remain stable across RNG calls.
    old_position = ('*(volatile int32_t *)((uint32_t)g_raceTrackPositions +\n'
                    '                                      ((uint32_t)index << 2))')
    assert old_position in gate
    gate = gate.replace(old_position, 'position_flag')
    gate = gate.replace('g_raceTireSmokeEnabled', 'smoke').replace('g_raceSceneryDetailEnabled', 'detail')
    gate = gate.replace('g_gameMode', 'mode').replace('ENV_SOURCE()->timer', '(*timer)')
    gate = gate.replace('row->timer', '(*timer)').replace('continue;', 'return 0;')
    packet_start = body.index('        if (drop) {\n            /* Drops')
    packet = body[packet_start:body.index('        Race_PublishSceneryParticle', packet_start)]
    packet = packet.replace('state.y', 'y').replace('state.variant', 'kind')
    packet = packet.replace('(int32_t)&g_raceSmokeFrames[kind == 8 ? 9 : 0]', 'kind == 8 ? 9 : 0')
    packet = packet.replace('(int32_t)&g_raceSmokeFrames[first_smoke ? 0 : 9]', 'first_smoke ? 0 : 9')
    code = (gate + packet).replace('Random_GetUnitFloat()', 'rd_impact_random(seed)')
    return """int rd_environment_source(int32_t kind, int32_t *timer, const int32_t position[3],
                          int smoke, int detail, int mode, int32_t position_flag,
                          uint32_t *seed, SceneryParticle *particle)
{
    const int32_t x = position[0], y = position[1], z = position[2];
    volatile double coordinate;
    int32_t converted;
    double threshold, jitter;
    int first_smoke, drop;
""" + indent(dedent(code), '    ') + """    *timer = 0;
    return 1;
}
"""


def generate(source):
    text = source.read_text()
    yield """#include "particle_c.h"
#include "skid_audio.h"
#include <stdlib.h>
#include <math.h>
#include <string.h>
extern float rd_impact_random(uint32_t *seed);
_Static_assert(sizeof(SceneryParticle) == 100, "particle words");"""
    for line in text.splitlines():
        if line.startswith('const volatile double g_raceEnvJitterBias '):
            continue
        if line.startswith('int32_t g_raceParticlePriorities['):
            yield 'static const ' + line
        if line.startswith(('const volatile double g_raceSmoke', 'const volatile double g_raceLanding',
                            'const volatile double g_raceElimination', 'const volatile double g_raceDirt',
                            'const volatile double g_raceParticleFarTime', 'const volatile double g_raceEnv')):
            yield 'static ' + line
    # Advance the clock even on tracks with no registered groups.
    intervals = next(line for line in text.splitlines() if line.startswith('int32_t g_racePathIntervals['))
    start = text.index('    next_timer = g_racePathTimer;')
    timer = text[start:text.index('    if (g_raceCheckpointCount', start)]
    timer = timer.replace('Menu_UpdateItemGroups();', 'advance = 1;')
    timer = timer.replace('g_CurrentTrackIndex', 'track').replace('g_racePathTimerStep', '1.0f')
    timer = timer.replace('g_racePathTimer', '(*timer)')
    yield 'static const ' + intervals + """
int rd_texture_tick(int32_t track, float *timer)
{
    int32_t period_value;
    float next_timer, interval;
    int advance = 0;
    if ((uint32_t)track >= 7u) return 0;
""" + timer + """
    return advance;
}
"""
    yield selection(text)
    yield pursue(text)
    yield water_spray(text)
    yield environment(text)
    for name in FUNCTIONS[:3]:
        yield emitter(text, name)
    start = text.index('void Race_DispatchVehicleEffects(void)\n{')
    dispatch = text[text.index('    int32_t disabled =', start):text.index('\n}', start)]
    for offset, field in [('354', 'wrecked'), ('358', 'submerged'), ('35c', 'rolling')]:
        dispatch = dispatch.replace(f'*(const volatile int32_t *)(racer + 0x{offset}u)', f'car->{field}')
    dispatch = dispatch.replace('Race_UpdateVehicleEffects();', 'if (!skids(ctx)) return -1;')
    for name in FUNCTIONS[:3]:
        dispatch = dispatch.replace(name + '();', name + '(car, seed, out, &used);')
    yield """
int rd_wheel_effects(RdWheelEffects *car, uint32_t *seed, SceneryParticle out[13],
                     void *ctx, int (*skids)(void *))
{
    int used = 0;
""" + dispatch + """
    return used;
}"""



if __name__ == '__main__':
    emitted = '\n'.join(generate(Path(sys.argv[1]))) + '\n'
    emitted = re.sub(
        r'\bvolatile (SceneryParticle|uint8_t|uint32_t|uint16_t|int32_t|int16_t)\b',
        r'\1',
        emitted,
    )
    emitted = re.sub(r'\bconst volatile (double|float)\b', r'const \1', emitted)
    Path(sys.argv[2]).write_text(emitted)
