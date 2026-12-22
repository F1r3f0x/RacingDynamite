#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RdCaptureRecord {
    int16_t x, y, z, pitch, heading, roll, progress;
} RdCaptureRecord;

typedef struct RdCaptureCar {
    double x, y, z, pitch, heading, roll;
    int32_t alternate_height, section, lap, section_exception;
} RdCaptureCar;

typedef struct RdCaptureCursor {
    int32_t index, disabled;
} RdCaptureCursor;

// The caller provides storage through cursor->index inclusive (0..21599).
void rd_capture_frame(const RdCaptureCar *car, int32_t sections, double elapsed,
                      int32_t limit, RdCaptureRecord *records, RdCaptureCursor *cursor);

int rd_ghost_is_best(int32_t mode, int32_t disabled, int32_t best_centiseconds, double seconds);
int16_t rd_ghost_centiseconds(double seconds);
// Storage holds all 21600 records. Count is in 1..21600.
void rd_ghost_fill_tail(RdCaptureRecord records[21600], int32_t count);

#ifdef __cplusplus
}
#endif
