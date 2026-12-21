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

#ifdef __cplusplus
}
#endif
