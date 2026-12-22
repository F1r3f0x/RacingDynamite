"""Bind platform.c startup and clocks to explicit counter samples and per-game state."""
from pathlib import Path
import sys

FUNCTIONS = ('Game_InitState', 'Game_GetTime', 'Timer_GetDeltaTime')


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
    for name in ('g_frameRateEstimateSum', 'g_frameRateSampleCount'):
        timer = timer.replace('*(volatile uint32_t *)&' + name, name)
    # The VC4.2 conversion keeps the low DWORD of a signed 64-bit result.
    timer = timer.replace('= (int32_t)(paused_milliseconds +', '= low_word(paused_milliseconds +')
    timer = timer.replace('double Timer_GetDeltaTime(void)',
                          'double rd_timer_delta(RdRaceClock *clock, uint32_t g_nativeLastFrameTime, '
                          'int32_t g_racePaused, int32_t g_MultiplayerMode)')
    assert 'accumulator_words' not in timer and 'low_word(' in timer
    return '''#include <rd/core/hal/game_time.h>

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

static int32_t low_word(double value) {
    if (!(value >= -0x1p63 && value < 0x1p63)) return 0;
    return (int32_t)(uint32_t)(long long)value;
}

#define g_timerFrameDeltaAccumulator clock->accumulator
#define g_timerFrameRateEstimate clock->rate
#define g_frameRateEstimateSum clock->sum
#define g_frameRateSampleCount clock->count
#define g_racePauseElapsedMilliseconds clock->origin
#define g_raceTime clock->seconds
''' + timer + '\n'


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
