#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef void (*RdKeyCallback)(int pressed, int scan);
typedef void (*RdPollCallback)(void);
typedef struct {
    uint8_t held[256], pressed[256], latch[256], repeat[256];
    uint32_t elapsed[256], epoch, delay, interval;
    uint8_t characters[65], cursor;
    RdKeyCallback on_key;
    RdPollCallback on_poll;
} RdKeyboard;
typedef struct {
    uint32_t dwOfs, dwData;
} RdKeyRecord;

void rd_keyboard_reopen(RdKeyboard *keys);
void rd_keyboard_reset_callbacks(RdKeyboard *keys);
void rd_keyboard_poll(RdKeyboard *keys, uint32_t now, RdKeyRecord *records, int count);
void rd_keyboard_tick(RdKeyboard *keys, uint32_t now, RdKeyRecord *records, int count);
int rd_keyboard_held(const RdKeyboard *keys, int scan);
int rd_keyboard_press(RdKeyboard *keys, int scan);
int rd_keyboard_repeat(RdKeyboard *keys, int scan);
int rd_keyboard_match(RdKeyboard *keys, char *code);
#ifdef __cplusplus
}
#endif
