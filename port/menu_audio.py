"""Bind Menu_PlaySound to a per-engine request sink."""
from pathlib import Path
import sys


def generate(source):
    text = source.read_text()
    start = text.index('{', text.index('int32_t Menu_PlaySound('))
    body = text[start + 1:text.index('\n}', start)]
    return f'''#include <rd/core/audio/menu_audio.h>

#define Audio_PlaySoundRequest(request) submit(context, request)
int32_t rd_menu_play_sound(int32_t g_menuAudioEnabled, int32_t sample_id, int32_t priority,
                           int32_t volume_or_pan, int32_t frequency, RdSubmitSound submit, void* context)
{{
    RdMenuRequest g_menuSoundRequest;{body}
}}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
