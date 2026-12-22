#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct RdPeerRecord {
    char name[80];
    uint32_t caps_flags, max_buffer_size, hundred_baud, latency, timeout;
} RdPeerRecord;
typedef struct RdRoster {
    int32_t count, enumerated, full;
    uint32_t ids[23], incoming[23];
    int32_t active[23], seen[23];
    RdPeerRecord entries[23], records[23];
} RdRoster;
int rd_poll_roster(RdRoster *roster, const uint32_t *ids, int count);
#ifdef __cplusplus
}
#endif
