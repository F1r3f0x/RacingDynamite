"""Compare menu panel measurements and text draws against the initialized Windows pages."""
from itertools import product
import struct
import subprocess
import sys
from unicorn import UC_HOOK_CODE
from replay_lisa import ROOT, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target, machine, pefile, run, words

STATE, FONTS, MODE = 0x4c4fc8, 0x552fd0, 0x4c4e58
# Last page of each language block, including the shared language selector.
ROOTS = (0x481868, 0x4847e8, 0x487750, 0x48a6b8, 0x48d620, 0x490588)
MEASURE, DRAW, ADD = 0x4564d0, 0x456660, 0x401140


def elements(binary):
    # Run both widget functions down to the renderer and font service boundaries.
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    visual, fonts, lookup, game = 0xa00000, 0xa01000, 0x63f2d8, 0x525e64
    cpu.mem_write(fonts, words(17, 11, 19))
    sprite = 0x456d20

    def read(address):
        return int.from_bytes(cpu.mem_read(address, 4), 'little')

    def record(cpu, pc, size, user):
        sp = cpu.reg_read(UC_X86_REG_ESP)
        if pc == sprite:
            handle, point, transform = struct.unpack('<3I', cpu.mem_read(sp + 4, 12))
            calls.extend(('S', handle, *struct.unpack('<ii', cpu.mem_read(point, 8)), transform, read(lookup)))
            if mode == 5:
                cpu.mem_write(visual + 14, words(ord('B')))
                cpu.mem_write(STATE + 0x138, words(not scale))
                cpu.mem_write(lookup, words(3))
                cpu.mem_write(game, words(4))
            if mode == 6:
                cpu.mem_write(visual + 14, words(0))
        else:
            string, font, x, y = struct.unpack('<4i', cpu.mem_read(sp + 4, 16))
            calls.extend((chr(string), font, x, y, read(lookup)))
            cpu.mem_write(lookup, words(5))

    for pc in (sprite, DRAW):
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, record, begin=pc, end=pc)
    cases, expected = [], []
    sizes = ((320, 200), (640, 480), (800, 600), (321, 201), (100000, 200000))
    positions = ((320, -240, -32768, 32767), (-32768, 32767, 320, -240), (0, 0, -11, 13))
    for mode, (w, h), scale, center, coords, font in product(
            range(7), sizes, (0, 1), (0, 1, -1), positions, (-1, 0, 1)):
        handle = (0, 0x456, 0xffffffff)[font + 1]
        cases.append((mode, w, h, scale, center, *coords, font, handle))
        calls = []
        cpu.mem_write(STATE + 0x108, words(w, h))
        cpu.mem_write(STATE + 0x130, words(fonts + 4, center, scale))
        cpu.mem_write(lookup, words(1))
        cpu.mem_write(game, words(2))
        x, y, tx, ty = coords
        string = ord('A') if mode == 2 or mode >= 4 else 0
        cpu.mem_write(visual, struct.pack('<IhhhhhIhhh', mode >= 3, x, y, 10, 20, 0, string, tx, ty, font))
        run(cpu, 0x411960, visual if mode else 0, handle)
        expected.append(' '.join(map(str, (*calls, read(lookup)))))
    data = ''.join(' '.join(map(str, case)) + '\n' for case in cases)
    output = subprocess.check_output([binary, '--widget-element'], input=data, text=True)
    for case, want, got in zip(cases, expected, output.splitlines(), strict=True):
        assert want == got, (case, want, got)
    print(f'Matched {len(cases)} Windows widget element and sprite dispatch cases.')


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    # Keep the startup stores to course titles and record overlays.
    for pc in (0x4576b0, 0x410930):
        cpu.mem_write(pc, b'\x31\xc0\xc3')
    run(cpu, 0x404a60)
    cpu.mem_write(FONTS, words(*range(8)))
    cpu.mem_write(0x4be8b8, words(0xb00000))

    def read(addr):
        return int.from_bytes(cpu.mem_read(addr, 4), 'little')

    # Observe the real frame's lock decisions and shade bounds before drawing.
    cpu.mem_write(0x4be81c, words(0xb20000))
    track, settings = read(0x4be768+6*4), read(0x4be768+15*4)
    for pc in (0x456d40, 0x403e70, 0x40b7a0, 0x40b7d0, 0x40c740):
        cpu.mem_write(pc, b'\xc3')
    for tier in range(3):
        for offset in (0x358, 0x2d0):
            cpu.mem_write(STATE+offset, words(track))
        cpu.mem_write(0x4be728, words(1))
        cpu.mem_write(0x4be58c, words(0))
        cpu.mem_write(read(settings+16)+8, words(tier))
        cpu.mem_write(0x4be840, words(0xb10000))
        run(cpu, 0x409fb0, stop=0x446240)
        args = struct.unpack('<11I', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP)+4, 44))
        assert args[1:5] == (0, 59, 319, 197), args
        assert read(track+12) == 7
        enabled = [cpu.mem_read(read(track+16)+28*i+26, 1)[0] for i in range(7)]
        assert enabled == [i < 5+tier for i in range(7)], (tier, enabled)

    def capture(cpu, pc, size, user):
        sp = cpu.reg_read(UC_X86_REG_ESP)
        a, b, x, y, flags = struct.unpack('<5i', cpu.mem_read(sp+4, 20))
        if pc == ADD:
            panels.append((a+13, b*19+y+12, flags))
        else:
            text = bytes(cpu.mem_read(a, 128)).split(b'\0')[0]
            if pc == DRAW:
                captions.append((x, y, b, text))
            else:
                measures.append((b, text))
                cpu.reg_write(UC_X86_REG_EAX, 20)

    for pc in (MEASURE, DRAW, ADD, 0x403e70, 0x456cc0, 0x4010f0, 0x401190):
        cpu.mem_write(pc, b'\xc3')
        if pc in (MEASURE, DRAW, ADD):
            cpu.hook_add(UC_HOOK_CODE, capture, begin=pc, end=pc)
    # Confirmation headings are a separate pass following the page widgets.
    cpu.mem_write(0x4be768 + 22*4, bytes(12))
    cases, expected = [], []
    for lang, root in enumerate(ROOTS):
        for page in (0, 1, 2, 7, 8, 9, 10, 11, 12, 13, 15, 18, 20, 21, 22, 23):
            addr = root - (24-page)*24
            count, items = read(addr+12), read(addr+16)
            assert 0 < count <= 8, (lang, page, count)
            first_y = struct.unpack('<h', cpu.mem_read(read(items+12)+6, 2))[0]
            for n in range({11: 27, 7: 32, 8: 32, 15: 21}.get(page, max(8, count))):
                courses = 5 + n % 3
                selected = n % (courses if page == 15 else count)
                championship = n % 2
                editing = 3 if page in (7, 8) and n % 3 == 0 else 1 if page in (12, 13) and n == 0 else 0
                values = [0]*8
                keys = [(n*8+i) % 256 for i in range(8)]
                for i in range(count):
                    item = items + 28*i
                    value, minimum, maximum, visual = struct.unpack('<IiiI', cpu.mem_read(item, 16))
                    if value:
                        if (page, i) == (11, 2): maximum = 25
                        if (page, i) == (9, 0): maximum = 3
                        values[i] = minimum + n % (maximum-minimum+1)
                        cpu.mem_write(value, words(values[i]))
                    editor = read(item+22)
                    if editor:
                        cpu.mem_write(read(editor+4), bytes([keys[i]]) if page in (7, 8) else b'ABZ\0')
                    enabled = not ((page == 15 and i >= courses) or (page == 18 and i == 0 and not championship))
                    cpu.mem_write(item+26, struct.pack('<h', enabled))
                cpu.mem_write(STATE+0x2d0, words(addr))
                cpu.mem_write(STATE+0x358, words(addr))
                cpu.mem_write(STATE+0x36c, struct.pack('<H', editing))
                cpu.mem_write(MODE, words(editing))
                cpu.mem_write(STATE, b'Q\0' if editing == 1 else b'\0\0')
                cpu.mem_write(STATE+0x174, words(int(editing == 1)))
                scale = int(n % 5 == 4)
                w, h = (640, 480) if scale else (320, 200)
                cpu.mem_write(STATE+0x104, words(selected, w, h))
                cpu.mem_write(STATE+0x130, words(FONTS, 1, scale))
                captions, measures, panels = [], [], []
                run(cpu, 0x40b820)
                case = [lang, page, selected, courses, championship, editing, w, h, scale, 1, *values, *keys]
                cases.append(' '.join(map(str, case)))
                result = [f'{count} {first_y} {len(captions)}'.encode()]
                assert captions, case
                for (x, y, font, text), (panel_font, panel_text), (px, py, secondary) in zip(
                        captions, measures, panels, strict=True):
                    if not scale:
                        assert (px, py) == (x, y), (case, px, py, x, y)
                    result.append(f'{x} {y} {font} {panel_font} {secondary}\t'.encode() + text + b'\t' + panel_text)
                expected.append(result)
    binary = sys.argv[1] if len(sys.argv) > 1 else ROOT / 'port/build-san/rd_camera_tests'
    elements(binary)
    output = subprocess.check_output([binary, '--widgets'], input=('\n'.join(cases)+'\n').encode())
    actual = iter(output.split(b'\n'))
    for case, lines in zip(cases, expected):
        for line in lines:
            result = next(actual)
            assert result == line, (case, result, line)
    assert list(actual) == [b'']
    print(f'Matched {len(cases)} Windows widget pages across six languages.')


if __name__ == '__main__':
    main()
