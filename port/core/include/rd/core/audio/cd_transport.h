#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The caller supplies track_count + 2 entries, including slot zero and lead-out.
typedef struct RdCdTable {
    int32_t count;
    int32_t *starts;
    int32_t *lengths;
} RdCdTable;

typedef struct RdCdRequest {
    int32_t first, last;
    char command[40];
} RdCdRequest;

typedef int32_t (*RdCdEnable)(void *context, int32_t enabled);
int32_t rd_cd_set_audio(int32_t mode, void *context, RdCdEnable apply);

// MSF input must be a terminated device reply with two separators.
int32_t rd_cd_parse_frames(const char *text);
int32_t rd_cd_parse_packed(const char *text);
int32_t rd_cd_format(int32_t frames, char *text);
void rd_cd_finish_table(RdCdTable table);
void rd_cd_check_length(int32_t minutes, int32_t *previous, int32_t *changed);
int32_t rd_cd_seek(RdCdTable table, RdCdRequest *request, int32_t track);
int32_t rd_cd_track(RdCdTable table, RdCdRequest *request, int32_t track);
int32_t rd_cd_range(RdCdTable table, RdCdRequest *request, int32_t first, int32_t last);
int32_t rd_cd_whole(RdCdTable table, RdCdRequest *request);

#ifdef __cplusplus
}
#endif
