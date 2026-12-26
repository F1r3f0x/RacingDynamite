"""Bind race.c turbo physics, particles and activation to the active Linux car."""
import re
from pathlib import Path
import sys

FUNCTIONS = ('Race_UpdateVehicleTransitionParent', 'Race_UpdateVehicleTransition',
             'Race_ApplyVehicleControlSink', 'Race_SpawnPeriodicExhaustParticles', 'Race_PlayAttachedBurstVoice')


def fields(code):
    offsets = {0: 'x', 8: 'y', 0x10: 'z', 0x18: 'dx', 0x28: 'dz', 0xf8: 'yaw',
               0x108: 'pitch', 0x110: 'roll', 0x528: 'finished', 0x534: 'energy',
               0x53c: 'active', 0x544: 'handle', 0x548: 'cooldown', 0x54c: 'counter',
               0x550: 'pending', 0x5b8: 'rear', 0x5a8: 'high', 0x5c4: 'siren',
               0x48: 'rear_x', 0x50: 'rear_z'}
    code = re.sub(r'\*\((?:const )?volatile (?:double|u?int\d+_t) \*\)\(racer \+ (\w+?)u?\)',
                  lambda m: 's->' + offsets[int(m[1], 0)], code)
    code = code.replace('*(const volatile double *)racer', 's->x')
    code = re.sub(r'CONTROL_WORD\(racer, (\w+)\)', lambda m: 's->' + offsets[int(m[1], 0)], code)
    return code.replace('CONTROL_WORD(player, 4)', 's->controller')


def trail(text, body):
    # Use small frame identifiers instead of addresses in packet word 14.
    macros = text[text.index('#define TRANSITION_POSITION()'):text.index('/* @original Race_UpdateVehicleTransition ')]
    code = macros + '''
void rd_turbo_trail(RdTurbo *s) {
    uint32_t output[23];
''' + body[body.index('    volatile uint32_t *counter_cell;'):] + '\n}\n'
    code = re.sub(r'^ +(?:racer_offset|player_offset|racer) = .*\n', '', code, flags=re.M)
    code = code.replace('uint32_t racer_offset, player_offset, frame_address;', 'uint32_t frame_address;')
    code = code.replace('TRANSITION_SELECT_RACER();', '(void)0;')
    code = code.replace('TRANSITION_SELECT_AFTER_TYPE();', 'output[0] = 1;')
    code = code.replace('(volatile uint32_t *)(racer + 0x54cu)', '&s->counter')
    code = code.replace('*(const volatile int32_t *)((uint32_t)g_pGamePlayers + player_offset)', 's->model')
    code = code.replace('Random_GetUnitFloat()', 's->random(s->context)')
    code = code.replace('Race_PublishSceneryParticle((const SceneryParticle *)&g_raceParticleScratch)',
                        's->publish(s->context, output)')
    for old, new in [('(uint32_t)g_raceEffectFrames', '0'), ('(uint32_t)&g_raceSmokeFrames[9]', '9'),
                     ('(uint32_t)g_raceTransitionBaseFrame', '8'),
                     ('(uint32_t)((frame_side & 8u) ? g_raceTransitionFramesB : g_raceTransitionFramesA)',
                      '(frame_side & 8u) ? 4u : 0u'), ('(uint32_t)frame * 16u', '(uint32_t)frame')]:
        code = code.replace(old, new)
    return fields(code)


def sounds(code):
    code = code.replace('Race_PlayAttachedBurstVoice();', 'rd_burst(s);')
    code = re.sub(r'voice = Audio_ResolveVoiceHandle\((\w+)\);\n +if \(voice != NULL\) voice->frequency = 0;',
                  r's->stop(s->context, \1);', code)
    code = re.sub(r'TRANSITION_PARENT_SOUND\((\d+),(\w+)\);',
                  r's->handle = s->play(s->context, \1, \2);', code)
    code = re.sub(r'CONTROL_PLAY_SOUND\(3, (\d+), (\w+)\);',
                  r'converted = s->play(s->context, \1, \2);', code)
    return fields(code)


def parent(body):
    code = body[body.index('    TRANSITION_PARENT_RACER();'):]
    code = re.sub(r'^ +(?:TRANSITION_PARENT_RACER\(\)|(?:camera_offset|player_offset|player) = .*);\n',
                  '', code, flags=re.M)
    code = re.sub(r'energy_words = .*;\n +energy_words\[0\] = 0;\n +energy_words\[1\] = (\w+);',
                  lambda m: 's->energy = ' + {'0': '0;', '0x40590000u': '100;'}[m[1]], code)
    code = code.replace('*(const volatile int32_t *)(player + 4u)', 's->controller')
    code = code.replace('*(const volatile int32_t *)player', 's->model')
    for table, n in [('g_raceTransitionModelForces', 4), ('g_raceTransitionRecovery', 8)]:
        code = re.sub(r'\*\(const volatile \w+ \*\)\(\(uint32_t\)' + table +
                      rf' \+ \(uint32_t\)model \* {n}u\)', table + '[model]', code)
    code = code.replace('*(const volatile double *)(camera + 0x98u)', 's->speed')
    code = re.sub(r'\*\((?:const )?volatile double \*\)\(camera \+ 0xd8u\)', 's->force', code)
    code = re.sub(r'^ +camera = .*camera_offset\);\n', '', code, flags=re.M)
    code = re.sub(r'camera = .*camera_offset \+ (\w+)\);', lambda m: 'camera = &s->' +
                  {'0x78u': 'vx;', '0x80u': 'vz;'}[m[1]], code)
    return sounds(code.replace('g_ActiveVehicleIndex', 's->index').replace('g_IsSplitScreen', 's->split')
                  .replace('Race_UpdateVehicleTransition();', 'rd_turbo_trail(s);'))


def emitters(exhaust, burst):
    exhaust = exhaust.replace('g_raceOrderingElapsedTime', 's->elapsed')
    exhaust = exhaust.replace('*(const volatile double *)(cam + 0x98)', 's->speed')
    exhaust = exhaust.replace('(int32_t)g_raceEffectFrames', '0')
    exhaust = exhaust.replace('Race_PublishSceneryParticle((SceneryParticle *)&g_raceParticleScratch);',
                              'publish_sprite(s, &g_raceParticleScratch);')
    burst = burst.replace('volatile SceneryParticle *particle = &g_raceParticleScratch;',
                          'SceneryParticle local, *particle = &local;')
    burst = burst.replace('*(volatile double *)racer', 's->x')
    burst = burst.replace('*(volatile int32_t *)(g_pGamePlayers + offset)', 's->model')
    burst = burst.replace('SoundVoice *voice;', 'int voice;')
    burst = burst.replace('Audio_ResolveVoiceHandle(', 's->live(s->context, ')
    burst = burst.replace('Race_PlaySpatialSound(0, 3, ', 's->spatial(s->context, ')
    burst = burst.replace('(int32_t)g_raceSmokeFrames[9]', '9')
    burst = burst.replace('Race_PublishSceneryParticle((const SceneryParticle *)particle);',
                          'publish_sprite(s, particle);')
    code = """
#include "scenery_particle.h"
#include <string.h>
static void publish_sprite(RdTurbo *s, const SceneryParticle *sprite) {
    uint32_t output[23];
    memcpy(output, sprite, sizeof(output));
    s->publish(s->context, output);
}
void rd_exhaust(RdTurbo *s) {
    SceneryParticle g_raceParticleScratch;
""" + exhaust + "\n}\nstatic void rd_burst(RdTurbo *s) {\n" + burst + "\n}\n"
    code = re.sub(r'^ +(?:int32_t idx|volatile uint8_t \*(?:cam|racer)|uint32_t offset|offset =|racer =).*;\n',
                  '', code, flags=re.M)
    return fields(code.replace('Random_GetUnitFloat()', 's->random(s->context)'))


def generate(text):
    def body(name):
        start = text.index('{', text.index('@original ' + name + ' '))
        return text[start+1:text.index('\n}', start)]

    constants = re.findall(r'^const volatile (?:double|float) g_race(?:Transition\w+|Effect\w+|ControlBurst\w+|Control(?:Energy|Warning)Limit) = [^;]+;', text, re.M)
    tables = re.findall(r'^(?:double|int32_t) g_raceTransition(?:Frames[AB]|BaseFrame|ModelForces|Recovery)\[.*?= [^;]+;', text, re.M)
    action = body(FUNCTIONS[2])
    action = action[action.index('    if (action == 1)'):].replace('g_RaceTimer_P2', 's->countdown')
    action = re.sub(r'^ +CONTROL_(?:RACER|PLAYER)\(\);\n', '', action, flags=re.M)
    return '''#include <rd/core/race/turbo.h>
#include <math.h>
''' + '\n'.join('static ' + line for line in constants) + '\n' + '\n'.join('static const ' + t for t in tables) + f'''

const int32_t *rd_turbo_uv(int frame) {{
    if (frame == 8) return g_raceTransitionBaseFrame;
    return frame < 4 ? g_raceTransitionFramesA[frame] : g_raceTransitionFramesB[frame - 4];
}}

{emitters(body(FUNCTIONS[3]), body(FUNCTIONS[4]))}
{trail(text, body(FUNCTIONS[1]))}
void rd_turbo_step(RdTurbo *s) {{
    double *camera, value;
    int32_t state, model, force;
    uint32_t handle;
    float correction;
{parent(body(FUNCTIONS[0]))}
}}

void rd_turbo_action(RdTurbo *s, int32_t action) {{
    int32_t converted;
{sounds(action)}
}}
'''


if __name__ == '__main__':
    emitted = generate(Path(sys.argv[1]).read_text())
    emitted = re.sub(
        r'\bvolatile (SceneryParticle|uint8_t|uint32_t|uint16_t|int32_t|int16_t)\b',
        r'\1',
        emitted,
    )
    emitted = re.sub(r'\bconst volatile (double|float)\b', r'const \1', emitted)
    Path(sys.argv[2]).write_text(emitted)
