"""Bind startup, clocks and race control ticks to per-game state and callbacks."""
from pathlib import Path
from textwrap import dedent, indent
import re
import sys

FUNCTIONS = ('Game_InitSubsystems', 'Game_ShutdownSubsystems', 'Gfx_SelectBackend',
             'Gfx_Open', 'Gfx_Rebuild', 'Gfx_Shutdown', 'Gfx_SetPaletteNative', 'Gfx_SpriteOpenNative', 'Gfx_SpriteShutdownNative',
             'Game_SetDisplayResolution', 'Game_InitState', 'Game_GetTime', 'Timer_GetDeltaTime', 'Game_StateDispatcher', 'Race_StepPhysicsFrame',
             'Race_UpdateCountdown', 'Race_UpdateLapTimes', 'Race_UpdateRacerMidpoint', 'Game_ProcessCDPrompt')


def host_ticks(source):
    text = source.with_name('game_state.c').read_text()
    start = text.index('                int32_t quit_time')
    end = text.index('            if (g_MultiplayerMode != 2)', start)
    body = text[start:end].replace('g_gameHostQuitFlag', '(*quit)').replace('g_gameHostRestartFlag', '(*restart)')
    return """
int rd_host_ticks(int32_t *quit, int32_t *restart, double g_raceDeltaTime)
{
    int g_raceExitFlag = 0, g_raceExitRequested = 0;
    {
""" + indent(dedent(body).rstrip(), '    ') + """
    return g_raceExitFlag ? g_raceExitRequested : -1;
}
"""


def pos_ticks(source):
    text = source.with_name('game_state.c').read_text()
    constants = text.split('const volatile GameStateNumeric g_stateDispatcherNumeric = {', 1)[1].split('};', 1)[0]
    scale = constants.split(',')[3].strip()
    return '''
int rd_pos_ticks(uint32_t now, uint32_t origin, double *fraction, double *elapsed)
{
    /* The dispatcher compares each extended value before storing it as a
     * double. The next subtraction starts from the value actually stored. */
    const rd_ext80_t sample = (rd_ext80_t)(int32_t)(now - origin) * ''' + scale + ''';
    rd_ext80_t remaining = sample - *elapsed + *fraction;
    int steps = 0;
    *fraction = (double)remaining;
    while (remaining >= 1.0) {
        ++steps;
        remaining = (rd_ext80_t)*fraction - 1.0;
        *fraction = (double)remaining;
    }
    *elapsed = (double)sample;
    return steps;
}
'''


def race_ticks(source):
    text = source.with_name('game_state.c').read_text()
    start = text.index('            if ((g_subTickAccumulator +=')
    end = text.index('\n            }', start)
    body = dedent(text[start:text.index('}', end)+1])
    # Hotkeys are handled at the engine boundary. The transition adapter
    # already calls the exhaust emitter for model 8.
    for call in ('Input_ProcessRaceHotkeys', 'Race_SpawnPeriodicExhaustParticles'):
        line = body.index(call+'();')
        first = body.rindex('\n', 0, body.rindex('if (', 0, line))
        body = body[:first] + body[body.index('\n', body.index('}', line)):]
    driver = 'RdTickDriver driver = read_driver(context, g_ActiveVehicleIndex);'
    body = body.replace('do {\n                if', 'do {\n                '+driver+'\n                if')
    body = indent(body, '    ')
    for offset, field in [('0x604', 'follow'), ('0x350', 'reset')]:
        body = body.replace('*(int32_t *)(g_pGameRacerStates + g_ActiveVehicleIndex * 0x484C + '+offset+')', 'driver.'+field)
    body = body.replace('*(int32_t *)(g_pGamePlayers + g_ActiveVehicleIndex * 0x4C + 4)', 'driver.kind')
    for call, event in [('Race_UpdateVehicleVisualEffects', 'VISUAL'), ('Input_DispatchActiveControl', 'LOCAL'),
                        ('Race_UpdateVehicleTransitionParent', 'REMOTE'), ('Race_ResetVehicleToRoad', 'RESET'),
                        ('Race_UpdateSceneryParticles', 'SCENERY')]:
        index = '-1' if event in ('VISUAL', 'SCENERY') else 'g_ActiveVehicleIndex'
        body = body.replace(call+'();', f'if (!run_event(context, RD_TICK_{event}, {index})) return 0;')
    return """
int rd_race_ticks(double *accumulator, double delta_time, int32_t g_NumRacers, void *context,
                  RdReadDriver read_driver, RdRunEvent run_event)
{
    int32_t g_ActiveVehicleIndex;
""" + body.replace('g_subTickAccumulator', '(*accumulator)') + """
    return 1;
}
"""


def motion(source):
    coordinator = source.with_name('race_collision_coordinator.c').read_text()
    start = coordinator.index('            *(double *)(racer + 0xf8) = Math_NormalizeAngleRadians')
    end = coordinator.index('            if (g_physicsStepToggle == 1)', start)
    publish = '\n'.join(line for line in coordinator[start:end].splitlines()
                        if not line.strip().startswith(('racer =', 'cam =')))
    publish = publish.replace('g_raceNetworkState[0]', 'mode')
    # Resolve only the scalar fields touched by the final physics pass.
    fields = {0: 'x', 0x10: 'z', 0x18: 'dx', 0x28: 'dz', 0x30: 'previous_dx', 0x40: 'previous_dz',
              0x48: 'rear_x', 0x50: 'rear_z', 0x58: 'rear_dx', 0x60: 'rear_dz',
              0x68: 'front_x', 0x70: 'front_z', 0x78: 'front_dx', 0x80: 'front_dz',
              0x88: 'rear_heading', 0x90: 'rear_slip', 0x98: 'front_heading', 0xa0: 'front_slip',
              0xf8: 'yaw', 0x100: 'heading', 0x118: 'speed', 0x2f8: 'skid_ticks'}
    mapping = {'racer': {k: 'r->'+v for k, v in fields.items()}, 'player': {4: 'kind'},
               'cam': {0x28: 'angle', 0x68: 'x', 0x70: 'z', 0x98: 'speed', 0xac: 'steering'}}
    mapping['racer'].update({0x5ac: 'front', 0x5b0: 'rear'})
    pattern = r'\*\((?:int32_t|double) \*\)\((racer|cam|player) \+ (\w+)\)'
    publish = re.sub(pattern, lambda m: mapping[m[1]][int(m[2], 0)], publish)
    # The live x87 path subtracts from the scaled position before storing
    # it as binary64. AI heading uses even this residual on the grid.
    for axis in ('x', 'z'):
        publish = publish.replace(f'{axis} * g_coordinatorPositionScale', f'(rd_ext80_t){axis} * g_coordinatorPositionScale')
    # Subtract the old axle positions from the extended registers before the
    # final stores. The original also saves the front slip argument after
    # subtracting the extended steering + yaw sum.
    publish = (publish.replace('cos(heading)', 'rd_x87_cos(heading)')
               .replace('sin(heading)', 'rd_x87_sin(heading)')
               .replace('atan2(', 'rd_x87_atan2(')
               .replace('fabs(speed *', 'rd_x87_fabs((rd_ext80_t)speed *')
               .replace('r->rear_heading - r->yaw', '(rd_ext80_t)r->rear_heading - r->yaw')
               .replace('r->front_heading - (steering + r->yaw)',
                        'r->front_heading - ((rd_ext80_t)steering + r->yaw)'))
    midpoint = source.with_name('race_midpoint.c').read_text()
    body = midpoint[midpoint.index('    double value;'):]
    body = body.replace('    racer = g_pGameRacerStates + offset;\n', '')
    averages = {0x58: 'rear[0]', 0x60: 'rear[1]', 0x78: 'front[0]', 0x80: 'front[1]',
                0x640: 'out[0]', 0x648: 'out[1]'}
    body = re.sub(r'\*\((?:const )?volatile double \*\)\(racer \+ (\w+)\)',
                  lambda m: averages[int(m[1], 0)], body)
    constants = [line for line in coordinator.splitlines() if line.startswith(
        ('const double g_coordinatorPositionScale=', 'const double g_coordinatorSpeedDisplayScale='))]
    return """
#include <math.h>
#include <rd/core/math/x87_trig.h>
#ifdef __cplusplus
extern "C" {
#endif
double Math_NormalizeAngleRadians(double);
double Math_WrapRange(double, double);
#ifdef __cplusplus
}
#endif

void rd_publish_motion(RdMotion *r, int i, int mode, int kind, int front, int rear,
                       double angle, double x, double z, double speed, double steering)
{
    double heading, rear_off, front_off;
    rd_ext80_t ch, sh, nx_r, nz_r, nx_f, nz_f;
""" + indent('\n'.join(constants) + '\n' + dedent(publish), '    ') + """
}

void rd_midpoint(const double rear[2], const double front[2], double out[2])
{
""" + body


def ai_dispatch(source):
    text = source.with_name('race_collision_coordinator.c').read_text()
    start = text.index('            if (g_physicsStepToggle == 1)')
    end = text.index('\n            }', start)
    body = dedent(text[start:text.index('}', end)+1])
    # The caller has already excluded wrecks and pending road resets.
    # Return the coordinator's requests instead of indexing packed records.
    body = '\n'.join(line for line in body.splitlines()
                     if not line.strip().startswith(('player =', 'racer =', 'g_ActiveVehicleIndex =')))
    for base, offset, name in [('player', '4', 'kind'), ('player', '0x0c', 'automatic'),
                               ('racer', '0x604', 'follow'), ('racer', '0x27c', 'gear')]:
        body = body.replace(f'*(int32_t *)({base} + {offset})', name)
    body = body.replace('g_raceNetworkState[0]', 'mode')
    body = body.replace('Race_SelectAutomaticGear(i);', 'requests |= RD_AI_GEAR;')
    body = body.replace('Race_UpdateAiController((int8_t)i);', 'requests |= RD_AI_DECIDE;')
    body = body.replace('Race_ApplyVehicleControlSink(0x1f02, 0, 0, 0);', 'requests |= RD_AI_CACHED;')
    limit = next(line for line in text.splitlines() if line.startswith('const double g_coordinatorAiTimerLimit='))
    return """
int rd_ai_dispatch(uint32_t g_physicsStepToggle, uint32_t g_physicsStepRacerCursor,
                   int i, int mode, int kind, int automatic, int gear, int follow, double g_RaceTimer_P2)
{
    int requests = 0;
    """ + limit + '\n' + indent(body, '    ') + """
    return requests;
}
"""


def countdown(source):
    race = source.with_name('race.c').read_text()
    start = race.index('void Race_UpdateLapTimes(void)')
    laps = race[start:race.index('\n}', start)+2]
    laps = laps.replace('void Race_UpdateLapTimes(void)', 'static void update_laps(RdLapClock *rows, int size, int mode, double seconds)')
    laps = laps.replace('volatile RaceStandingFields', 'RdLapClock').replace('    uint8_t *active;\n', '')
    laps = laps.replace('*(volatile int32_t *)&g_NumRacers', 'size').replace('g_gameMode', 'mode')
    laps = laps.replace('&((RaceLapRecord *)g_pGameRacerStates)[i].standings', '&rows[i]')
    # The two unaligned word stores publish a single binary64 snapshot.
    laps = laps[:laps.index('            racer->race_time_snapshot_high')] + """            *racer->snapshot = seconds;
""" + laps[laps.index('            now = g_raceTime;'):]
    laps = laps.replace('g_raceTime', 'seconds').replace('            active = ((RaceLapRecord *)g_pGameRacerStates)[i].bytes;\n', '')
    laps = laps.replace('*(double *)(active + LAP_ELAPSED)', '*racer->elapsed').replace('*(double *)(active + LAP_START)', 'racer->lap_start')

    text = source.with_name('race_countdown.c').read_text()
    constants = text[text.index('const volatile double'):text.index('typedef char')].replace('const volatile', 'static const')
    body = text[text.index('{', text.index('void Race_UpdateCountdown(void)')):]
    body = body.replace('    uint8_t *racers;\n', '').replace('        racers = g_pGameRacerStates;\n', '')
    body = body.replace('*(const uint32_t *)&g_racePauseElapsedMilliseconds', 'state->origin')
    body = body.replace('*(const int32_t *)&g_nativeLastFrameTime', '(int32_t)tick')
    body = body.replace('*(volatile uint32_t *)&g_raceOrderingResetState', 'state->updates')
    body = body.replace('*(const int32_t *)&g_TimeTrialActive', 'state->trials')
    body = body.replace('(int32_t)(-', 'low_word(-').replace('(int32_t)((double)', 'low_word((double)')
    body = body.replace('(void)Timer_GetDeltaTime();', 'seconds = restart(context);')
    body = body.replace('Race_ResetRacerTiming();', 'state->origin = tick;')
    body = body.replace('(volatile int32_t *)(g_pGameRacerStates + 0x4844)', '&state->signal')
    body = body.replace('Race_UpdateLapTimes();', 'update_laps(rows, size, mode, seconds);')
    body = body.replace('*(volatile int32_t *)(racers + 0x528)', 'rows[0].has_quit_or_finished')
    body = body.replace('*(volatile int32_t *)(racers + 0x4d74)', 'rows[1].has_quit_or_finished')
    body = body.replace('g_IsSplitScreen == 1', 'split == 1 && size >= 2')
    body = body.replace('(void)Race_ConfigureScreenResolution();', '/* advance_clock requests the display rebuild on the merge edge. */')
    for field, target in [('g_RaceTimer_P2', 'countdown'), ('g_RaceTimer', 'finish'),
                          ('g_raceCountdownSkipFlag', 'skip'), ('g_racePauseElapsedMilliseconds', 'origin'),
                          ('g_SplitScreenMode', 'merged'), ('g_TimeTrialActive', 'trials'),
                          ('g_raceDeltaTime', 'delta'), ('g_raceTrialLimitFlag', 'limit')]:
        body = body.replace(field, 'state->'+target)
    return '\n' + laps + '\n' + constants + """
void rd_countdown(RdCountdown *state, uint32_t tick, int split, int mode, int size,
                  RdLapClock *rows, double seconds, RdRestartClock restart, void *context)
""" + body.replace('g_nativeLastFrameTime', 'tick')


def subsystems(source):
    dispatch = source.with_name('graphics_dispatch.c').read_text()
    platform = source.read_text()

    def bind(text, name, signature):
        start = text.index('{', text.index(name + '('))
        body = text[start:text.index('\n}', start)+2]
        return signature + ' ' + body

    # Replace only the Windows global callback cells and state addresses.
    # Keep the original ordering, short circuits and return values.
    return """
#define Gfx_InstallSurfaceDispatch() ops->install_surface(ops->context)
#define Gfx_InstallSpriteDispatch() ops->install_sprite(ops->context)
#define g_surfaceOpen() ops->surface_open(ops->context)
#define g_surfaceRebuild() ops->surface_rebuild(ops->context)
#define g_surfaceShutdown() ops->surface_shutdown(ops->context)
#define g_surfaceSetPalette(rgb) ops->set_palette(ops->context, rgb)
#define g_spriteOpen() ops->sprite_open()
#define g_spriteShutdown() ops->sprite_shutdown()
#define Gfx_SelectBackend(id) rd_select_backend(ops, id)
#define Gfx_Open() rd_gfx_open(ops)
#define Gfx_Shutdown() rd_gfx_shutdown(ops)
#define Input_InitNative() ops->input_init(ops->context)
#define Input_ShutdownNative() ops->input_shutdown(ops->context)
#define g_nativeInitialized (*initialized)
""" + '\n'.join((
        bind(dispatch, 'int Gfx_SpriteOpenNative', 'int rd_sprite_open(void)'),
        bind(dispatch, 'int Gfx_SpriteShutdownNative', 'int rd_sprite_shutdown(void)'),
        bind(dispatch, 'int Gfx_SelectBackend', 'int rd_select_backend(const RdSubsystems *ops, int backend)'),
        bind(dispatch, 'int Gfx_Open', 'int rd_gfx_open(const RdSubsystems *ops)'),
        bind(dispatch, 'int Gfx_Rebuild', 'int rd_gfx_rebuild(const RdSubsystems *ops)'),
        bind(dispatch, 'int Gfx_Shutdown', 'int rd_gfx_shutdown(const RdSubsystems *ops)'),
        bind(dispatch, 'int Gfx_SetPaletteNative',
             'int rd_gfx_set_palette(const RdSubsystems *ops, const unsigned char *rgb)'),
        bind(platform, 'int32_t Game_InitSubsystems',
             'int32_t rd_init_subsystems(const RdSubsystems *ops, int32_t *initialized)'),
        bind(platform, 'void Game_ShutdownSubsystems', 'void rd_shutdown_subsystems(const RdSubsystems *ops)'),
    )) + '\n'


def display(source):
    text = source.read_text()
    start = text.index('int32_t Game_SetDisplayResolution(void)')
    body = text[text.index('{', start):text.index('\n}', start)+2]
    message = next(line for line in source.with_name('race.c').read_text().splitlines()
                   if line.startswith('char g_graphicsModeErrorText['))
    return '''
#include <stdio.h>
#define g_nativeSurfaceWidth state->width
#define g_nativeSurfaceHeight state->height
#define g_nativeSurfaceBitDepth state->depth
#define g_nativeBackbufferCount state->buffers
#define g_gameGraphicsInitErrorFlag state->failed
#define g_gameErrorMessage state->error
#define Gfx_Rebuild() rebuild(context, state)
static const ''' + message + '''
int32_t rd_set_resolution(int32_t g_gameResolutionMode, RdDisplayMode *state,
                          RdRebuild rebuild, void *context)
''' + body + '\n'


def cd_prompt(source):
    text = source.read_text()
    strings_start = text.index('CdPromptStringEntry g_cdPromptStrings[6] = {')
    strings_end = text.index('};', strings_start) + 2
    strings_decl = text[strings_start:strings_end]
    scale_line = next(line for line in text.splitlines() if line.startswith('const double g_cdPromptScale[3] = '))
    return '''
typedef struct {
    char line1[50];
    char line2[50];
} CdPromptStringEntry;
static ''' + strings_decl + '''
static ''' + scale_line + '''

void rd_cd_prompt_layout(int32_t language, int32_t width, int32_t height, RdCdPromptLayout *out)
{
    int32_t lang = (language >= 0 && language < 6) ? language : 0;
    out->line1 = g_cdPromptStrings[lang].line1;
    out->line2 = g_cdPromptStrings[lang].line2;
    out->loading = "LOADING";
    out->x = (int32_t)(width * g_cdPromptScale[1]);
    out->y1 = (int32_t)(height * g_cdPromptScale[0]);
    out->y2 = (int32_t)(height * g_cdPromptScale[2]);
    out->y_loading = (int32_t)(height * g_cdPromptScale[1]);
}
'''


def generate(source):
    text = source.read_text()
    start = text.index('int32_t Game_InitState(void) {')
    init = text[text.index('{', start):text.index('\n}', start) + 2]
    start = text.index('uint32_t Game_GetTime(void) {')
    game = text[text.index('{', start):text.index('\n}', start) + 2]
    start = text.index('const struct TimerDeltaFactors')
    timer = text[start:text.index('\n}', text.index('double Timer_GetDeltaTime(void)', start)) + 2]
    # The two word stores publish one binary64 value. Use a typed assignment
    # instead of addressing a double through pointers to its integer halves.
    timer = timer.replace('    volatile uint32_t *accumulator_words = (volatile uint32_t *)&g_timerFrameDeltaAccumulator;\n', '')
    timer = timer.replace('accumulator_words[1] = scaled.words.high;\n    accumulator_words[0] = scaled.words.low;',
                          'g_timerFrameDeltaAccumulator = scaled.value;')
    # The Windows race thread keeps the x87 product on its stack for the
    # delta. Only the published absolute accumulator rounds to binary64.
    timer = timer.replace('    scaled.value = (double)first_tick * factors->units_per_tick;',
                          '    rd_ext80_t scaled_ticks = (rd_ext80_t)first_tick * factors->units_per_tick;\n'
                          '    scaled.value = (double)scaled_ticks;')
    timer = timer.replace('    if (!((elapsed = scaled.value - g_timerFrameDeltaAccumulator) >= factors->minimum_sample))',
                          '    rd_ext80_t difference = scaled_ticks - g_timerFrameDeltaAccumulator;\n'
                          '    elapsed = (double)difference;\n'
                          '    if (!(difference >= factors->minimum_sample))')
    timer = timer.replace('double frequency;', 'rd_ext80_t frequency;')
    timer = timer.replace('frequency = factors->units_per_second / elapsed;',
                          'frequency = (rd_ext80_t)factors->units_per_second / elapsed;')
    for name in ('g_frameRateEstimateSum', 'g_frameRateSampleCount'):
        timer = timer.replace('*(volatile uint32_t *)&' + name, name)
    # The VC4.2 conversion keeps the low DWORD of a signed 64-bit result.
    timer = timer.replace('= (int32_t)(paused_milliseconds +', '= low_word(paused_milliseconds +')
    timer = timer.replace('elapsed * factors->milliseconds_per_unit);',
                          '(rd_ext80_t)elapsed * factors->milliseconds_per_unit);')
    timer = timer.replace('(double)race_tick * factors->seconds_per_tick;',
                          '(double)((rd_ext80_t)race_tick * factors->seconds_per_tick);')
    timer = timer.replace('double Timer_GetDeltaTime(void)',
                          'double rd_timer_delta(RdRaceClock *clock, uint32_t g_nativeLastFrameTime, '
                          'int32_t g_racePaused, int32_t g_MultiplayerMode)')
    assert 'accumulator_words' not in timer and 'low_word(' in timer and 'rd_ext80_t difference' in timer
    return '''#include <rd/core/hal/game_time.h>
#include <rd/core/math/x87_trig.h>
#include <math.h>

typedef volatile int32_t GameCdLengthStateView[4];
#define Audio_CheckCDMediaPresent() probe(engine)
#define Audio_InitCDTracks() tracks(engine)
#define g_cdAudioMediaPresent (*present)
#define g_cdTrackLengths lengths
#define g_CameraShakeActive (*shake)
#define g_gameStateFlag (*flag)
#define g_gameMainState (*state)
int32_t rd_init_state(void *engine, RdStartupStep probe, RdStartupStep tracks,
                      const int32_t *present, const int32_t *lengths, volatile int32_t *shake,
                      int32_t *flag, int32_t *state)
''' + init + '''

typedef long long LONGLONG;
#define g_nativeAccumulatedActiveTime clock->accumulated
#define g_nativeLastActiveTime clock->last
#define QueryPerformanceCounter(out) ((out)->QuadPart = counter)
#define timeGetTime() fallback

uint32_t rd_game_time(RdGameClock *clock, int g_nativeIsAppActive, int g_nativePerfFrequencyAvailable,
                      long long start, long long counter, long long frequency, uint32_t fallback)
{
    struct { LONGLONG QuadPart; } g_nativeStartCounter = {start}, g_nativeCurrentCounter,
                                  g_nativePerfFrequency = {frequency};
''' + game[1:] + '''

static int32_t low_word(rd_ext80_t value) {
    if (!(value >= -0x1p63 && value < 0x1p63)) return 0;
    return (int32_t)(uint32_t)(long long)value;
}

#define g_timerFrameDeltaAccumulator clock->accumulator
#define g_timerFrameRateEstimate clock->rate
#define g_frameRateEstimateSum clock->sum
#define g_frameRateSampleCount clock->count
#define g_racePauseElapsedMilliseconds clock->origin
#define g_raceTime clock->seconds
''' + timer + '''

uint32_t rd_race_timer_wait_ms(uint32_t tick, double accumulator)
{
    const rd_ext80_t scale = g_timerDeltaFactors.units_per_tick;
    const rd_ext80_t scaled = (rd_ext80_t)(int32_t)tick * scale;
    const rd_ext80_t remaining = g_timerDeltaFactors.minimum_sample - (scaled - accumulator);
    // A race clock spanning the Windows signed tick wrap still needs polling.
    if (!(remaining > 0 && remaining <= g_timerDeltaFactors.units_per_second)) return 0;
    return (uint32_t)rd_x87_ceil(remaining / scale);
}
''' + motion(source) + host_ticks(source) + race_ticks(source) + ai_dispatch(source) + countdown(source) + display(source) + pos_ticks(source) + subsystems(source) + cd_prompt(source)


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
