#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct { int x, cell, width, offset, alternate; } PausePanel;
typedef struct { int x, y, font, alignment; char text[30]; } PauseText;
typedef struct { int32_t x, y; } PauseIcon;
typedef struct {
    int width, height, language, mode, network, trial, demo, page, credits;
    int selection, prompt, music, track;
    void *context;
    int (*measure)(void *, const char *, int);
} PauseInput;

typedef struct {
    PausePanel panels[5];
    PauseText labels[5];
    PauseIcon icons[3];
    int panels_used, first_batch, labels_used, icons_used;
    int left, top, rows;
} PauseLayout;

// scratch holds the original surface prefix plus the 320x100 pause layer.
enum { PAUSE_OFFSET = 0x25800, PAUSE_BYTES = PAUSE_OFFSET + 32000 };
int rd_pause_layout(PauseInput *input, PauseLayout *layout, uint8_t *scratch);

#ifdef __cplusplus
}
#endif
