"""Compile the original live time-trial recorder against per-race inputs."""
from pathlib import Path
import sys

FUNCTIONS = ('Race_CaptureGhostFrame',)


def generate(source):
    text = source.read_text()
    start = text.index('const double g_raceCaptureOrigin =')
    body = text.index('void Race_CaptureGhostFrame(void)\n{', start)
    end = text.index('\n}', body) + 2
    constants = [line for line in text[start:body].splitlines() if line.startswith('const double ')]
    assert len(constants) == 3
    return '''#include <rd/core/formats/ghost_capture.h>
typedef RdCaptureRecord RaceCaptureRecord;
typedef RdCaptureCar RaceCollisionVehicleView;
_Static_assert(sizeof(RaceCaptureRecord) == 14, "GST record");
double Math_NormalizeAngleRadians(double);

#define g_raceOrderingTrackIndex cursor->index
#define g_ghostDisabledFlag cursor->disabled
''' + '\n'.join(constants) + '''

void rd_capture_frame(const RdCaptureCar *g_pGameRacerStates, int32_t g_TrackSplineCount,
                      double g_raceOrderingElapsedTime, int32_t g_raceTrialLimitFlag,
                      RdCaptureRecord *g_pRaceOrderingTrackRecords, RdCaptureCursor *cursor)
''' + text[text.index('{', body):end] + '\n'


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
