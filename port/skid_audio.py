"""Compile skid gates, smoke and rear skid voice branches with typed racer inputs."""
from pathlib import Path
import re
import sys


def smoke(text):
    start = text.index('        double p_w =', text.index('#define EMIT_SKID_PARTICLE'))
    stop = text.index('        Race_PublishSceneryParticle', start)
    body = '\n'.join(line.removesuffix(' \\')[4:] for line in text[start:stop].splitlines()
                     if not any(field in line for field in ('double p_w =', 'uint8_t *p_r =', '*p_s =')))
    for offset, value in (('(pos_x_off)', 'x'), ('0x08', 'y'), ('(pos_z_off)', 'z')):
        body = body.replace(f'*(double *)(p_r + {offset})', value)
    body = body.replace('Random_GetUnitFloat()', 'rd_impact_random(seed)')
    body = body.replace('(int32_t)g_raceSmokeFrames', '0')
    # The original converts the x87 quotient to int before spilling to binary64.
    body = body.replace('(g_skidSpeedThreshold / p_scale)',
                        '((rd_ext80_t)g_skidSpeedThreshold / p_scale)')
    return '''#ifdef __cplusplus
extern "C"
#endif
float rd_impact_random(uint32_t *seed);

void rd_skid_smoke(double x, double y, double z, double p_angle, double p_w,
                   uint32_t *seed, SceneryParticle *out)
{
    int32_t p_s[25] = {0};
''' + body + '''
    memcpy(out, p_s, sizeof(*out));
}'''


def generate(source):
    text = source.read_text()
    table = text[text.index('int32_t g_skidMaterialAudioData[57]'):].split(';', 1)[0]
    macros = text[text.index('#define SKID_IS_NAN_BITS'):text.index('#define SKID_ACTIVE_RACER')]
    rear, front = text.split('/* Second wheel pair', 1)
    gates = []
    for part, marker in [(rear, 'if (((slip_ok'), (front, 'if (slip_ok &&')]:
        start = part.index(marker, part.index('slip_ok ='))
        cond = part[start+3:part.index(' {', start)]
        gates.append(cond.replace('*(int32_t *)(racer + 0x2f8)', 'force')
                     .replace('*(int32_t *)(racer + 0x270)', 'airborne')
                     .replace('*(double *)(racer + 0x118)', 'speed'))
    slip = rear[rear.index('slip_ok ='):].split(';', 1)[0]
    update = rear[rear.index('int32_t cur_sample;'):].split('\n            }\n        } else {', 1)[0]
    start = rear[rear.index('sample = (int32_t)fmod((double)*(int32_t *)(sr'):].split('\n            }', 1)[0]
    stop = rear[rear.rindex('SoundVoice *voice ='):].split('\n        }', 1)[0]
    body = f'''if (active) {{
        if (was_active) {{
            {update}
        }} else {{
            int32_t sample;
            {start}
        }}
    }} else if (was_active) {{
        {stop}
    }}'''
    # Replace each 32-bit racer address with its local value. Keep both
    # original remainder divisors and the distinct start/update pitch scales.
    body = re.sub(r' +(?:uint8_t \*\w+|racer) = SKID_ACTIVE_RACER\(\);\n', '', body)
    for offset, field in [('158', 'material'), ('168', 'previous'), ('118', 'speed'),
                          ('48', 'x'), ('50', 'z'), ('99c', 'handle')]:
        body = re.sub(r'\*\((?:int32_t|double) \*\)\(\w+ \+ 0x' + offset + r'\)', field, body)
    body = body.replace('*(int32_t *)((uint8_t *)voice + 0x10)', 'voice->old_frequency')
    body = body.replace('*(int32_t *)(SKID_ACTIVE_RACER() + 0x99c)', 'handle')
    body = re.sub(r'handle =\n +Race_PlaySpatialSound', 'Race_PlaySpatialSound', body)
    body = body.replace('SoundVoice *voice = Audio_ResolveVoiceHandle(handle);',
                        'RdSkidSound *voice = valid ? &out : NULL;')
    assert 'handle' not in body and body.count('Race_PlaySpatialSound(') == 2
    smoke_source = smoke(text)
    constants = '\n'.join('static ' + line for line in text.splitlines()
                          if line.startswith('const double g_skid') and
                          line.split('=')[0].split()[-1] in body + slip + ''.join(gates) + smoke_source)
    return f'''#include "skid_audio.h"
#include <rd/core/math/x87_trig.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

{constants}
static const {table};
{macros}
typedef union {{ double d; uint32_t u[2]; }} Comparison;

{smoke_source}

int32_t rd_skid_material(int32_t mat)
{{
    return mat >= 0 && mat < 40 ? g_skidMaterialAudioData[mat] : -1;
}}

int rd_skid_active(int front, int32_t mat, double slip, double speed, int force, int airborne)
{{
    Comparison cmp_a, cmp_b;
    int skid_mat = rd_skid_material(mat);
    int {slip};
    if (front) return {gates[1]};
    return {gates[0]};
}}

#define Race_PlaySpatialSound(bank, group, id, count, level, hz, priority, rx, rz) \\
    (out = (RdSkidSound){{out.old_frequency, id, count, level, hz, rx, rz}})

RdSkidSound rd_skid_sound(int active, int was_active, int valid, int32_t material,
                          int32_t previous, double speed, double x, double z)
{{
    Comparison cmp_a, cmp_b;
    RdSkidSound out = {{-1, -1, 0, 0, 0, 0, 0}};
    {body}
    return out;
}}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
