#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t resolution, size, shadow, last, saw;
    int32_t capture, resolution_changes, viewport_changes, selections, rebuilds;
} RdDisplayKeys;

typedef struct {
    int32_t last, saw, pending, prompt, language, mode, network, credits;
    int32_t event, quitting, quit, restart, request, limit, exit_flag, demo;
} RdConfirmation;

typedef struct {
    int32_t page, limit, mode, prompt, credits, offer, selection;
    int32_t request, retry_ticks, split, camera, cleared, revealed, width, active, count;
    int32_t settle, paused, last, saw;
} RdResultsKeys;

void rd_results_enter(RdResultsKeys *state, int32_t first, int32_t second);
void rd_results_choose(RdResultsKeys *state, const uint8_t held[256]);
void rd_confirmation(RdConfirmation *state, const uint8_t held[256]);
void rd_display_keys(RdDisplayKeys *state, const uint8_t held[256], double finish);

#ifdef __cplusplus
}
#endif
