"""Compile race.c listener and voice math against typed Linux driver state."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Race_UpdateSurfaceVoice', 'Race_UpdateEngineVoice', 'Race_PlaySpatialSound',
             'Race_UpdateDynamicSourceVolumes')


def listeners(code):
    for old, new in [('g_RaceTimer', 'l->timer'), ('g_IsSplitScreen', 'l->split'),
                     ('g_SplitScreenMode', 'l->merged'), ('g_CurrentTrackIndex', 'l->track'),
                     ('g_CinematicCameraAngleState', 'l->camera'), ('g_TrackFlybyCameras', 'rd_flyby')]:
        code = code.replace('*(const volatile int32_t *)&' + old, new).replace(old, new)
    offsets = {'0x528': 'finish0', '0x4d74': 'finish1', '0x604': 'follow',
               '0x484c': 'second_x', '0x485c': 'second_z'}
    return re.sub(r'\*\((?:const )?(?:volatile )?(?:int32_t|double) \*\)\((?:base|\(uint8_t \*\)g_pGameRacerStates|racer) \+ (0x\w+?)u?\)',
                  lambda m: 'l->' + offsets[m[1]], code)


def car(code):
    offsets = {0x354: 'wreck', 0x358: 'rolling', 0x35c: 'submerged', 0x270: 'airborne',
               0x118: 'speed', 0x158: 'material', 0x288: 'rpm', 0: 'x', 16: 'z'}
    code = re.sub(r'\*\((?:const volatile )?(?:int32_t|double) \*\)\(racer \+ (0x\w+?)u?\)',
                  lambda m: 's->' + offsets[int(m[1], 0)] if int(m[1], 0) in offsets else m[0], code)
    code = code.replace("*(double *)(leader + 0x00)", "l->leader_x")
    for pointer, name in [('leader', 'l->leader_'), ('p2', 'l->second_'), ('racer', 's->')]:
        code = re.sub(r'\*\((?:const volatile )?double \*\)\(' + pointer + r' \+ 0x10u?\)', name + 'z', code)
        code = re.sub(r'\*\((?:const volatile )?double \*\)' + pointer, name + 'x', code)
    code = re.sub(r'^ +(?:(?:const volatile (?:uint8_t|int32_t) \*)?(?:racer|leader|base|ghost|p2)|active|offset) = .*;\n',
                  '', code, flags=re.M)
    return listeners(code)


def surface(code):
    code = code.replace('active, i,', 'i,').replace('    uint8_t *racer, *leader;\n', '')
    code = re.sub(r'handle = .*0x978\);', 'handle = i;', code)
    code = code.replace('Audio_ResolveVoiceHandle(handle)', '&s->road[handle]')
    # Signed remainders address the preceding table, including -1 for missing ground.
    code = code.replace('g_raceSurfaceVoiceRates[selector]', '(selector < 0 ? g_raceSurfaceVoicePrecedingRates[10 + selector] : g_raceSurfaceVoiceRates[selector])')
    code = re.sub(r'\(int32_t\)\(\(g_raceSurfaceVoiceRadius - sqrt\(\(double\)(dist_sq2?)\)\)',
                  r'ftol32((g_raceSurfaceVoiceRadius - sqrt((double)\1))', code)
    code = code.replace('dx * dx + dz * dz', '(int32_t)((uint32_t)dx * dx + (uint32_t)dz * dz)')
    code = code.replace('(dx2 * dx2) * 2', '(int32_t)((uint32_t)dx2 * dx2 * 2u)')
    return car(code)


def engine(code):
    code = code.replace('    const volatile uint8_t *racer, *base;\n', '').replace('    uint32_t offset;\n', '')
    code = code.replace('*(const volatile int32_t *)(racer + 0x650u)', '0')
    code = code.replace('*(const volatile int32_t *)((uint32_t)base + offset + 0x654u)', '1')
    for i, offset in enumerate(('658', '71f', '7e8', '8af')):
        old = '*(const volatile int8_t *)((uint32_t)base + offset + (uint32_t)index + 0x' + offset + 'u)'
        code = code.replace(old, f's->curve[{i}][index - {i % 2}]')
    code = code.replace('Audio_ResolveVoiceHandle(handle)', '&s->engine[handle]')
    code = code.replace('Audio_ResolveVoiceHandle(g_raceOptionalVoice)', '&s->opponent')
    code = code.replace('g_raceOrderingModeFlag != 1 || g_gameMode != 2', '!s->ghost')
    code = code.replace('ghost[1]', 's->ghost_x').replace('ghost[3]', 's->ghost_z')
    code = code.replace('(int32_t)((double)amplitude', 'ftol32((double)amplitude')
    code = code.replace('(int32_t)(factor_val *', 'ftol32(factor_val *')
    return car(code)


def spatial(code):
    code = code[:code.index('    return Audio_PlaySoundRequest')]
    code = code.replace('    volatile uint8_t * volatile racer;\n', '').replace('track, camera, leader, positive', 'track, camera, positive')
    code = code.replace("        offset = (uint32_t)leader * 18508u;", "")
    code = re.sub(r'^ +(?:racer|leader) = .*;\n', '', code, flags=re.M)
    code = re.sub(r'        difference_z = -negative_z - \*\(const volatile double \*\)\n.*?;\n        difference_x = -negative_x - \*\(const volatile double \*\)\n.*?;',
                  '        difference_z = -negative_z - l->leader_z;\n        difference_x = -negative_x - l->leader_x;', code)
    code = code.replace('(int32_t)(volume * factor.value)', 'ftol32(volume * factor.value)')
    return listeners(code) + '    return submit(context, &g_raceSpatialSoundRequest);'


def scenery(code):
    # The host resolves live handles and skips disabled descriptors. Run
    # the original numeric loop once per remaining source.
    code = code[code.index('        cinematic = 0;'):code.index('advance_source:')]
    code = re.sub(r'^ +(?:sources|descriptors|descriptor|leader|racer|listener|source|source_x|source_z) = .*;\n',
                  '', code, flags=re.M)
    code = code.replace('*(const volatile double *)listener', 'l->leader_x')
    code = code.replace('*(const volatile double *)(listener + 16)', 'l->leader_z')
    code = code.replace('(int32_t)(__int64)fabs(', 'ftol32(fabs(')
    code = re.sub(r'(ftol32\(fabs\([^;]+);', r'\1);', code)
    code = code.replace('(int32_t)(__int64)(', 'ftol32(')
    code = code.replace('if (voice != 0) {', '{').replace('voice->volume', 'volume')
    return listeners(code)


def generate(text):
    def body(name):
        start = text.index('{', text.index('@original ' + name + ' '))
        return text[start+1:text.index('\n}', start)]

    def section(start, end):
        pos = text.index(start)
        return text[pos:text.index(end, pos)]

    constants = re.findall(r'^const volatile double g_race(?:Engine|Surface)Voice[^;]+;', text, re.M)
    prior = section('int32_t g_raceSurfaceVoicePrecedingRates[10] =', ';')
    rates = section('int32_t g_raceSurfaceVoiceRates[9] =', ';')
    cameras = section('float g_TrackFlybyCameras[105] =', '\n};').replace('g_TrackFlybyCameras', 'rd_flyby')
    # Spatial and ghost sounds use camera 3 without the engine's fallback.
    # Track 6 then reads the next three words (0, 0, 5) at VA 0x4986dc.
    cameras = cameras.replace('[105]', '[108]') + '\n    0.f, 0.f, 0x1.4p-147f,'
    factor = section('#define ENGINE_VOICE_FACTOR_C(', '/* @original Race_UpdateEngineVoice')
    factor = factor.replace('(int32_t)(DIST_SQ)', 'ftol32(DIST_SQ)')
    return f'''#include <rd/core/race/voices.h>
#include <math.h>
#include <stddef.h>

typedef RdVoice SoundVoice;
{section('typedef union RaceSpatialDouble', '/* @original Race_PlaySpatialSound')}
{section('typedef struct RaceDopplerNumericView', '/* @original Race_UpdateDynamicSourceVolumes')}
const {cameras}
}};
static const {prior};
static const {rates};
{chr(10).join('static ' + line for line in constants)}

// Signed x87 FTOL returns a 64-bit indefinite integer on overflow or NaN.
// The voice routines consume its low word.
static int32_t ftol32(double x) {{
    return fabs(x) < 0x1p63 ? (int32_t)(long long)x : 0;
}}

static void surface(const RdListeners *l, RdCarAudio *s) {{
{surface(body(FUNCTIONS[0]))}
}}

{factor}
static void engine(const RdListeners *l, RdCarAudio *s) {{
{engine(body(FUNCTIONS[1]))}
}}

void rd_car_audio(const RdListeners *l, RdCarAudio *s) {{
    surface(l, s);
    engine(l, s);
}}

int32_t rd_spatial_sound(const RdListeners *l, const RdSoundRequest *input, float source_x,
                         float source_z, RdSubmitSound submit, void *context) {{
    RdSoundRequest g_raceSpatialSoundRequest;
    rd_init_request(&g_raceSpatialSoundRequest);
    const int32_t bank = input->bank_index, group = input->group_index, sample = input->sample_index;
    const int32_t loops = input->loop_remaining, volume = input->volume;
    const int32_t frequency = input->frequency, priority = input->priority_bias;
{spatial(body(FUNCTIONS[2]))}
}}

int32_t rd_scenery_volume(const RdListeners *l, int32_t source_x, int32_t source_z, uint32_t slot) {{
    RaceSpatialDouble factor, second;
    double timer;
    uint32_t cursor = slot * 8u, squared, camera_offset;
    int32_t track, camera, dx, dz, volume;
    int cinematic, factor_is_nan, second_is_nan, take_second;
{scenery(body(FUNCTIONS[3]))}
    return volume;
}}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
