"""Use input.c for the keyboard once the host has supplied buffered events."""
from pathlib import Path
import sys

FUNCTIONS = ('Input_ResetCallbacks', 'Input_DispatchKeyNative', 'Input_TimerCallbackNative',
             'Input_ReadHeldNative', 'Input_ConsumePressNative', 'Input_ConsumeRepeatNative',
             'Input_QueueCharacterNative', 'Input_MatchCheatCode', 'Input_PollNative')


def generate(source):
    text = source.read_text()

    def body(name):
        start = text.index('{', text.index('@original ' + name + ' '))
        return text[start+1:text.index('\n}', start)]

    # Use the device-independent part of Input_OpenKeyboard. Clear the
    # byte arrays without aliasing them through the Windows DWORD unions.
    first = text.index('    g_nativeCharacterQueueCursor =', text.index('int Input_OpenKeyboard(void)'))
    end = text.index('    return 1;', first)
    reset = text[text.index('    /* Keep the edge', first):end]
    table = text.index('unsigned char g_nativeCharacterMap[84] =')
    mapping = text[table:text.index('};', table)+2]
    poll = body('Input_PollNative')
    timers = poll[poll.index('    for (i = 0; i < 256;'):poll.index('    keyboard =')]
    events = poll[poll.index('        for (i = 0; i < (int32_t)batch.count;'):poll.index('    }\n    g_nativeRepeatEpoch =')]
    timer = body('Input_TimerCallbackNative')
    timer = timer[timer.index('    Input_PollNative();'):]
    # Keep an offset so copies of InputState never point into another engine.
    queue = body('Input_QueueCharacterNative')
    # The private enqueue call site masks the record to a byte.
    queue = queue[:queue.index('    /* Poll supplies')] + queue[queue.index('    character ='):]
    match = body('Input_MatchCheatCode')
    # Match offsets are relative to the ring. Clear its 64 payload bytes
    # without an unaligned uint32_t alias or disturbing the terminator.
    clear = match[match.index('        int index;'):match.index('    }\n    return match')]
    match = match.replace(clear, '        memset(keys->characters, 255, 64);\n')
    match = match.replace('return match;', 'return match ? (int)(match - (char *)keys->characters) : -1;')
    return f'''#include <rd/core/input/keyboard.h>
#include <string.h>

static const {mapping}
typedef RdKeyCallback InputKeyEventCallback;
typedef RdPollCallback InputPollCallback;
#define g_inputKeyEventCallback keys->on_key
#define g_inputPollCallback keys->on_poll
#define g_nativeKeyboardPressEdges keys->pressed
#define g_nativeKeyboardPressLatch keys->latch
#define g_nativeRepeatCounters keys->elapsed
#define g_nativeRepeatEpoch keys->epoch
#define g_nativeRepeatDelay keys->delay
#define g_nativeRepeatInterval keys->interval

void rd_keyboard_reopen(RdKeyboard *keys) {{
    keys->cursor = 0;
    memset(keys->characters, 255, 64);
    keys->characters[64] = 0;
    memset(keys->repeat, 0, sizeof keys->repeat);
    memset(keys->held, 0, sizeof keys->held);
    int key;
{reset}}}

void rd_keyboard_reset_callbacks(RdKeyboard *keys) {{{body('Input_ResetCallbacks')}
}}

static void dispatch(RdKeyboard *keys, int pressed, int scan_code) {{{body('Input_DispatchKeyNative')}
}}

int rd_keyboard_held(const RdKeyboard *keys, int scan_code) {{{body('Input_ReadHeldNative')}
}}

int rd_keyboard_press(RdKeyboard *keys, int scan_code) {{{body('Input_ConsumePressNative')}
}}

int rd_keyboard_repeat(RdKeyboard *keys, int scan_code) {{{body('Input_ConsumeRepeatNative')}
}}

static void enqueue(RdKeyboard *keys, int unused, int scan_code) {{
    unsigned char *g_nativeCharacterQueueCursor = keys->characters + keys->cursor;
{queue.replace('g_nativeCharacterQueue.bytes', 'keys->characters')}
    keys->cursor = (uint8_t)(g_nativeCharacterQueueCursor - keys->characters);
}}

static char *uppercase_ascii(char *text) {{
    for (char *p = text; *p; ++p)
        if (*p >= 'a' && *p <= 'z') *p -= 'a' - 'A';
    return text;
}}

int rd_keyboard_match(RdKeyboard *keys, char *code) {{{match.replace('_strupr', 'uppercase_ascii').replace('g_nativeCharacterQueue.bytes', 'keys->characters')}
}}

#define Input_DispatchKeyNative(down, scan) dispatch(keys, down, scan)
#define Input_QueueCharacterNative(down, scan) enqueue(keys, down, scan)
void rd_keyboard_poll(RdKeyboard *keys, uint32_t g_nativeLastFrameTime, RdKeyRecord *records, int count) {{
    int32_t i;
    if (count < 0 || count > 32) return;
{timers}
{events.replace('batch.count', 'count').replace('batch.records', 'records').replace('DIDEVICEOBJECTDATA', 'RdKeyRecord')}
    g_nativeRepeatEpoch = g_nativeLastFrameTime;
}}

#define Input_PollNative() rd_keyboard_poll(keys, now, records, count)
void rd_keyboard_tick(RdKeyboard *keys, uint32_t now, RdKeyRecord *records, int count) {{
    InputPollCallback callback;
{timer}
}}
'''.replace('g_nativeKeyboardHeld.bytes', 'keys->held').replace('g_nativeKeyboardPressEvents.bytes', 'keys->repeat')


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
