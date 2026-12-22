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

void rd_confirmation(RdConfirmation *state, const uint8_t held[256]);
void rd_display_keys(RdDisplayKeys *state, const uint8_t held[256], double finish);

#ifdef __cplusplus
}
#endif
