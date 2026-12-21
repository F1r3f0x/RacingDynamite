"""Use reconstructed CD timing and command construction with per-engine tables."""
from pathlib import Path
import sys

FUNCTIONS = ('Audio_ParseMSFFrames', 'Audio_ParseMSFPacked', 'Audio_FormatMSF',
             'Audio_CheckCDMediaPresent', 'Audio_InitCDTracks', 'Audio_SeekCDFrame',
             'Audio_PlayCDFrames', 'Audio_SeekCDTrack', 'Audio_PlayCDTrack',
             'Audio_PlayCDTrackRange', 'Audio_PlayWholeCD', 'Audio_SetCDAudioEnabled')


def generate(source):
    text = source.read_text()

    def body(name):
        start = text.index('{', text.index('int32_t Audio_' + name + '('))
        return text[start+1:text.index('\n}', start)]

    def parser(name):
        # Match 32-bit wrap before shifts, including signed device replies.
        code = body(name).replace('int32_t packed;', 'uint32_t packed;') if name == 'ParseMSFPacked' else body(name)
        code = code.replace('atoi(str) <<', '(uint32_t)atoi(str) <<')
        return code.replace("    while (*str < '0' && *str > '9') {\n        str++;\n    }",
                            "    if (!str || !strchr(str, ':') || !strchr(strchr(str, ':') + 1, ':')) return 0;")

    enabled = body('SetCDAudioEnabled')
    for value, option in enumerate(('off', 'on')):
        enabled = enabled.replace(
            f'mode = mciSendStringA("set cdaudio audio all {option}", (LPSTR)g_cdAudioReturnString, 256, NULL);',
            f'return apply(context, {value});')
    enabled = enabled.replace('    return mode == 0;', '')
    init = body('InitCDTracks')
    check = body('CheckCDMediaPresent')
    change = check[check.index('    if (*(volatile int32_t *)&g_cdLastLengthRaw'):check.index('    if (send(g_cdStatusPosition')]
    seek = body('SeekCDFrame').split('    return mciSendStringA')[0]
    play = body('PlayCDFrames').split('    return mciSendStringA')[0]
    play = play.replace('start_frame + length_frames - 1', '(int32_t)((uint32_t)start_frame + length_frames - 1u)')
    return f'''#include <rd/core/audio/cd_transport.h>
#include <stdlib.h>
#include <string.h>

int32_t rd_cd_parse_frames(const char *str) {{
{parser('ParseMSFFrames')}
}}
int32_t rd_cd_parse_packed(const char *str) {{
{parser('ParseMSFPacked')}
}}
int32_t rd_cd_format(int32_t frames, char *out_str) {{
{body('FormatMSF')}
}}

int32_t rd_cd_set_audio(int32_t mode, void *context, RdCdEnable apply) {{
{enabled}
}}

#define g_cdLastLengthRaw (*previous)
#define g_cdDiscChanged (*changed)
void rd_cd_check_length(int32_t raw_length, int32_t *previous, int32_t *changed) {{
{change}
}}

#define g_cdTrackCount table.count
#define g_cdTrackStartFrames table.starts
#define g_cdTrackLengths table.lengths
void rd_cd_finish_table(RdCdTable table) {{
    const int32_t *count = &table.count;
    const uintptr_t starts = (uintptr_t)table.starts, lengths = (uintptr_t)table.lengths;
    uint32_t track = (uint32_t)table.count + 1, end;
{init[init.index('    end ='):init.rindex('    return 1;')]}
}}

#define Audio_FormatMSF rd_cd_format
#define g_cdSeekCommand request->command
#define g_cdPlayCommand request->command
#define g_cdPlayEndFrame request->last
static void seek_frame(RdCdRequest *request, int32_t frame) {{
    request->first = request->last = frame;
    strcpy(request->command, "seek cdaudio to 00:00:00");
{seek}
}}
static void play_frames(RdCdRequest *request, int32_t start_frame, int32_t length_frames) {{
    request->first = start_frame;
    strcpy(request->command, "play cdaudio from XX:XX:XX to XX:XX:XX");
{play}
}}

#define Audio_SeekCDFrame(frame) seek_frame(request, frame)
#define Audio_PlayCDFrames(first, length) play_frames(request, first, length)
int32_t rd_cd_seek(RdCdTable table, RdCdRequest *request, int32_t track) {{
{body('SeekCDTrack')}
}}
int32_t rd_cd_track(RdCdTable table, RdCdRequest *request, int32_t track) {{
{body('PlayCDTrack')}
}}
int32_t rd_cd_range(RdCdTable table, RdCdRequest *request, int32_t first_track, int32_t last_track) {{
    if (last_track > table.count) return 0;
{body('PlayCDTrackRange')}
}}
int32_t rd_cd_whole(RdCdTable table, RdCdRequest *request) {{
{body('PlayWholeCD')}
}}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
