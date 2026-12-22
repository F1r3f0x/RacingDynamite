"""Extract race HUD file requests and handle assignments from the Windows C loaders."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Race_LoadHudFonts', 'Race_LoadHudOverlays')


def generate(source):
    fonts = source.split('void Race_LoadHudFonts(void)', 1)[1].split('\n}', 1)[0]
    names = re.findall(r'sprintf\(path, "%s\\\\([^"]+)", g_raceFontAssetDirectory\);', fonts)
    slots = re.findall(r'g_raceHudAssetHandles\[(\d+)\] =', fonts)
    assert len(names) == 10 and len(slots) == 9
    text = source.split('typedef struct HudOverlayText {', 1)[1].split('enum {', 1)[0]
    fields = re.findall(r'char (\w+_path)\[', text)
    paths = dict(zip(fields, re.findall(r'"(\w+\.pic)"', text), strict=True))
    overlays = source.split('void Race_LoadHudOverlays(void)', 1)[1]
    requests = re.findall(r'_open\(g_hudOverlayText\.(\w+), 0x8000\);.*?LOAD_BYTES\((\w+)\);',
                          overlays, re.S)
    targets = ['g_raceHudAssetSourceA', 'g_raceHudAssetSourceB', 'g_raceHudAssetSourceWideA',
               'g_raceHudAssetSourceWideB', 'g_raceHudAssetSecondarySource',
               'g_raceHudAssetSecondarySourceStandard', 'g_raceHudAssetSecondarySourceWide',
               'g_raceHudAlternateSource']
    assert sorted(target for _, target in requests) == sorted(targets)
    result = '''int rd_load_hud(void *context, int (*font)(void *, const char *, int),
                int (*picture)(void *, const char *, int))
{
'''
    for name, slot in zip(names, ['-1', *slots], strict=True):
        result += f'    if (!font(context, "FONTS/{name.upper()}", {slot})) return 0;\n'
    for field, target in requests:
        result += f'    if (!picture(context, "{paths[field].upper()}", {targets.index(target)})) return 0;\n'
    return result + '    return 1;\n}\n'


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
