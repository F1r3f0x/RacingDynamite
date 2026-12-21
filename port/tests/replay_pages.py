"""Inspect menu screenshots against original indexed graphics and saved settings."""
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from menu_timing import car_route, key_args

from replay_driving import profile, BINARY, ROOT, DOWN, RIGHT, ENTER

DATA = ROOT / 'build/port-assets/data/BALTAZAR/DATA'


def main(folder):
    path = folder / 'screen.tga'
    palette = (DATA / 'MENU.COL').read_bytes()[8:]

    shade = (DATA / 'MENU.TAB').read_bytes()
    # Use the backdrop stream independently compared to the Windows rasterizer.
    frames = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--backdrop'],
                                     input=b'16 ' * 140)
    background = bytes(64000)

    def frame(*keys, tier=0, settle=0, saved=None):
        nonlocal background
        if ENTER in keys:
            count = 2 * (len(keys) - keys.index(ENTER)) - 1 + settle
            background = frames[(count-1)*64000:count*64000]
        else:
            background = bytes(64000)
        args = key_args(keys)
        if keys:
            args.extend(['--ticks', str(len(keys)*2 + settle)])
        if saved:
            args.extend(["--settings-in", saved])
        if tier:
            args.extend(profile(folder, tier))
        subprocess.run([BINARY, '--frame-out', path, *args], check=True)
        data = path.read_bytes()
        path.unlink()
        assert struct.unpack_from('<HHBB', data, 12) == (320, 200, 8, 32)
        assert data[18:786] == b''.join(palette[i:i+3][::-1] for i in range(0, 768, 3))
        assert len(data) == 786+64000 and any(data[786:])
        return data[786:]

    def sprite(pixels, name, x, y, height, index):
        pic = (DATA / (name + '.PIC')).read_bytes()
        width, = struct.unpack_from('<H', pic, 6)
        start = 846 + width*height*index
        for i, b in enumerate(pic[start:start+width*height]):
            offset = (y+i//width)*320+x+i%width
            table = shade[b*256:(b+1)*256]
            if name == 'TRK_SPR' and x+i%width < 280:
                # The left of the preview can cover course text and panel edges.
                assert pixels[offset] in table, (name, index, i)
            else:
                base = background[offset]
                if name == 'TRK_SPR' and y+i//width < 59+19*7+5:
                    base = shade[base]
                assert pixels[offset] == table[base], (name, index, i, pixels[offset], table[base])

    # Waiting for the language selection must not consume any scene frames.
    def delayed(ticks, confirm=None):
        args = [] if confirm is None else ['--hold', str(ENTER), str(confirm), str(confirm + 1)]
        subprocess.run([BINARY, '--ticks', str(ticks), '--frame-out', path, *args], check=True)
        pixels = path.read_bytes()[786:]
        path.unlink()
        return pixels

    assert delayed(160) == delayed(1)
    assert delayed(180, 160) == delayed(20, 0)
    languages = set()
    for n, selected in enumerate([0, 2, 3, 4]):
        keys = [RIGHT]*n
        flags = frame(*keys)
        assert not any(flags[:74*320])
        for i, slot in enumerate([0, 2, 3, 4]):
            sprite(flags, 'FLAGGOR', 26+69*i, 74, 53, slot+6*(slot == selected))
        page = frame(*keys, ENTER)
        sprite(page, 'IGN_LOGO', 75, 2, 57, 0)
        if n == 0:
            # Left cap of the first main menu row, before the first glyph.
            tiles = (DATA.parent.parent / 'MENUBKG.DAT').read_bytes()
            colors = tiles[:16]
            assert any(colors)
            assert page[78*320+67:78*320+83] == bytes(shade[c*256] for c in colors)
        languages.add(page)
    assert len(languages) == 4
    for i, car in enumerate([0, 2, 3, 4, 5, 7, 8]):
        pixels = frame(*car_route([ENTER]*3 + [RIGHT]*i))
        sprite(pixels, 'BILAR', 67, 59, 61, car)
    for i, track in enumerate([1, 2, 3, 6, 4, 0, 5]):
        pixels = frame(ENTER, ENTER, DOWN, ENTER, ENTER, *([DOWN]*i), tier=max(0, i-4), settle=16)
        sprite(pixels, 'IGN_LOGO', 75, 2, 57, 0)
        sprite(pixels, 'TRK_SPR', 193, 78, 99, track)
    route = [ENTER, ENTER, DOWN, ENTER, ENTER]
    courses = [frame(*route, tier=tier, settle=16) for tier in range(3)]
    # Same selection and animation time. Only the newly enabled title changes.
    for row in (5, 6):
        start = 63 + 19*row
        labels = [b''.join(p[y*320+34:y*320+150] for y in range(start+2, start+13))
                  for p in courses]
        assert all(len(set(label)) > 1 for label in labels)
        assert (labels[0] == labels[1]) == (row == 6)
        assert (labels[1] == labels[2]) == (row == 5)
    for tier, count in enumerate((5, 6, 7)):
        sprite(frame(*route, *([DOWN]*count), tier=tier, settle=16), 'TRK_SPR', 193, 78, 99, 1)
        sprite(frame(*route, 200, tier=tier, settle=16), 'TRK_SPR', 193, 78, 99, [4, 0, 5][tier])
    # The conflict panel replaces both columns on either driver's binding page.
    for player in range(2):
        keys = [ENTER, DOWN, DOWN, ENTER] + [DOWN]*(3+player) + [ENTER] + [DOWN]*4 + [ENTER, ENTER, RIGHT]
        for extra in (0, 39, 40):
            pixels = frame(*keys, settle=extra)
            # The key press starts the counter at 1. At 41 steps it exceeds 1100.
            rows = range(22*320, 75*320)
            hidden = all(pixels[i] == shade[background[i]] for i in rows if i % 320 != 319)
            assert hidden == (extra < 40), (player, extra)
            assert any(pixels[i] != shade[background[i]] for i in range(90*320, 105*320))
    records = [ENTER, DOWN, DOWN, DOWN, ENTER]
    from replay_record_layer import record_pixels
    for track, mode, layer, custom in record_pixels():
        saved = None
        if custom:
            saved = folder / 'custom.btz'
            image = bytearray(profile(folder, 2)[1].read_bytes())
            start = 0x1bf + 60*(track*2+mode)
            image[start:start+60] = custom
            saved.write_bytes(image)
        route = records + [RIGHT]*track + [DOWN, RIGHT]*mode
        pixels = frame(*route, settle=16, saved=saved)
        for y in range(74, 170):
            for x in range(32, 288):
                i = y*320+x
                expected = shade[layer[i]*256+background[i]]
                assert pixels[i] == expected, (track, mode, x, y, pixels[i], expected, layer[i])
    path.write_bytes(b'existing')
    result = subprocess.run([BINARY, '--frame-out', path], capture_output=True)
    assert result.returncode and path.read_bytes() == b'existing'
    print('Verified four language menus, seven car banners, seven track previews and both record tables.')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        main(Path(tmp))
