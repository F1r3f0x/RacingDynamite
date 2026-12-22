#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const uint8_t *file_data, *end, *palette, *frame_data_start, *cur_frame_ptr;
    uint8_t *pixel_buffer;
    size_t capacity;
    int16_t frame_count, loop_flag, width, height, current_frame, is_open;
} MenuCdpStream;

int32_t Menu_CdpOpenFile(MenuCdpStream *cdp);
int32_t Menu_CdpDecodeFrame(MenuCdpStream *cdp);

#ifdef __cplusplus
}
#endif
