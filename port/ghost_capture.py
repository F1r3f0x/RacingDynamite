"""Compile the original time-trial capture and save calculations against per-race inputs."""
from pathlib import Path
import sys
from textwrap import dedent, indent

FUNCTIONS = ('Race_CaptureGhostFrame', 'Race_SaveGhostAndStandings')


def generate(source, save_source):
    text = source.read_text()
    start = text.index('const double g_raceCaptureOrigin =')
    body = text.index('void Race_CaptureGhostFrame(void)\n{', start)
    end = text.index('\n}', body) + 2
    constants = [line for line in text[start:body].splitlines() if line.startswith('const double ')]
    assert len(constants) == 3
    capture = '''#include <rd/core/formats/ghost_capture.h>
#include <rd/core/math/x87_trig.h>
typedef RdCaptureRecord RaceCaptureRecord;
typedef RdCaptureCar RaceCollisionVehicleView;
_Static_assert(sizeof(RaceCaptureRecord) == 14, "GST record");
#ifdef __cplusplus
extern "C"
#endif
double Math_NormalizeAngleRadians(double);

#define g_raceOrderingTrackIndex cursor->index
#define g_ghostDisabledFlag cursor->disabled
''' + '\n'.join(constants) + '''

void rd_capture_frame(const RdCaptureCar *g_pGameRacerStates, int32_t g_TrackSplineCount,
                      double g_raceOrderingElapsedTime, int32_t g_raceTrialLimitFlag,
                      RdCaptureRecord *g_pRaceOrderingTrackRecords, RdCaptureCursor *cursor)
''' + text[text.index('{', body):end] + '\n'

    save = save_source.read_text()
    units = '\n'.join(line for line in save.splitlines() if line.startswith('const double g_ghostSave'))
    a = save.index('    if (g_gameMode == 2')
    b = save.index(') {', a)
    condition = save[a+8:b].replace('*(double *)(g_pGameRacerStates + 0x3a4)', 'seconds')
    condition = condition.replace('g_gameMode', 'mode').replace('g_ghostDisabledFlag', 'disabled')
    condition = condition.replace('g_ghostBestTime', 'best_centiseconds')
    # The original compares and truncates the scaled times while they are
    # still in x87 registers at the live race precision.
    condition = condition.replace('best_centiseconds *', '(rd_ext80_t)best_centiseconds *')
    a = save.index('        image->centiseconds = ')
    b = save.index(';', a)
    centiseconds = save[a:b].split(' = ', 1)[1]
    centiseconds = centiseconds.replace('__int64', 'long long')
    centiseconds = centiseconds.replace('*(double *)(g_pGameRacerStates + 0x3a4)', '(rd_ext80_t)seconds')
    a = save.index('        i = g_raceOrderingTrackIndex;')
    tail = save[a:save.index('\n\n        pool =', a)]
    tail = tail.replace('g_raceOrderingTrackIndex', 'count').replace('RaceCaptureRecord', 'RdCaptureRecord')
    # The caller owns a zero-initialized tail. Copy the six pose words
    # while leaving every progress word untouched.
    tail = tail.replace('g_pRaceOrderingTrackRecords +', '(uint8_t *)records +').replace('volatile int16_t', 'int16_t')
    return capture + f'''
{units}

int rd_ghost_is_best(int32_t mode, int32_t disabled, int32_t best_centiseconds, double seconds) {{
    return {condition};
}}

int16_t rd_ghost_centiseconds(double seconds) {{
    return {centiseconds};
}}

void rd_ghost_fill_tail(RdCaptureRecord records[21600], int32_t count) {{
    int32_t i;
    uint32_t offset, source, component;
    int16_t sample;
{indent(dedent(tail), "    ")}
}}
'''


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]), Path(sys.argv[2])))
