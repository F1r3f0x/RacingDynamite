"""Compare race result sprites on the portable layer with Windows draw calls."""
from itertools import product
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from replay_awards import CAMERA, ROOT, WindowsResults, ui


def main():
    source = (ROOT / 'build/port-assets/data/N_SYSGFX.PIC').read_bytes()
    pan = (ROOT / 'build/port-assets/data/LEVELS/CANADA/CANADA.PAN').read_bytes()
    opaque = {i: pan[i*256] for i in range(256) if len(set(pan[i*256:i*256+256])) == 1}
    oracle = WindowsResults()
    vm = oracle.engine(None)
    racers, players = 0x800000, 0x820000
    vm.uc.mem_map(racers, 0x30000)

    def roster(cpu, address, size, data):
        cpu.mem_write(0x553000, struct.pack('<i', screen_w))
        cpu.mem_write(0x563c10, struct.pack('<i', screen_h))
        cpu.mem_write(0x5db038, struct.pack('<I', reveal))
        cpu.mem_write(0x5daffc, struct.pack('<I', racers))
        cpu.mem_write(0x552ffc, struct.pack('<I', players))
        for i, model in enumerate(models):
            cpu.mem_write(players + i * ui.PLAYER_STRIDE, struct.pack('<i', model))
            base = racers + i * ui.RACER_STRIDE
            rank = (i + 1) % 6 + 1
            cpu.mem_write(base + 0x3a0, struct.pack('<id', rank, 120 + rank))
            cpu.mem_write(base + 0x528, struct.pack('<i', 1))

    vm.uc.hook_add(UC_HOOK_CODE, roster, begin=ui.ENTRY, end=ui.ENTRY)
    screens = [(320, 200), (640, 480), (800, 600)]
    # Noncommutative shades expose row ordering even on transparent texels.
    models = range(6)
    layer = bytes((i*13 + i//320) % 256 for i in range(320*480))
    cases = []
    expected_frames = bytearray()
    for (mode, (screen_w, screen_h)), (page, game), pos in product(
            enumerate(screens), ((1, 0), (3, 0), (5, 0), (1, 3)), range(6)):
        reveal = (0, 10, 87, 160, 278, 319)[pos]
        cases.append(f'{screen_w} {screen_h} {page} {game} {pos} {reveal}')
        result = oracle.observe(vm, True, page=page-1, mode=game, res=mode, n_racers=6,
                                finished_cnt=6, saved0=10 if page == 5 else 0,
                                word_978=1, pos_9d0=pos)
        frame = bytearray([37]) * (screen_w*screen_h)
        for event in result['accesses']:
            if event[0] != 'shade':
                continue
            _, _, x, y, right, bottom, _, dx, dy, _, pitch, stride = event
            for row in range(bottom-y):
                source_offset = (row+y)*pitch+x
                dest = (row+dy)*stride+dx
                for col in range(right-x):
                    frame[dest+col] = (layer[source_offset+col] + 3*frame[dest+col]) % 256
        expected_frames.extend(frame)
    actual = subprocess.check_output([CAMERA, '--board-shade'], input='\n'.join(cases).encode())
    assert len(actual) == len(expected_frames)
    if actual != expected_frames:
        k = next(i for i, (a, b) in enumerate(zip(actual, expected_frames)) if a != b)
        raise AssertionError((k, actual[k], expected_frames[k]))
    print(f'Matched {len(cases)} intermediate board frames against ordered Windows shade calls.')
    reveal = 319
    boards = [(1, 0), (1, 1), (3, 2), (3, 3), (5, 5), (6, 4)]
    for (mode, (screen_w, screen_h)), (board, lang) in product(enumerate(screens), boards):
        raw = subprocess.check_output([CAMERA, '--board-layer', str(board), str(lang), str(mode)])
        size = screen_w * screen_h
        models, layer, frame = raw[:6], raw[6:-size], raw[-size:]
        assert len(layer) == 320 * 480
        result = oracle.observe(vm, True, page=0 if board == 6 else board-1,
                                mode=3 if board == 6 else 0, res=mode, n_racers=6, lang=lang,
                                finished_cnt=6, saved0=10 if board == 5 else 0,
                                word_978=1, pos_9d0=0 if board == 6 else 5)
        badges = cars = 0
        expected = {}
        for event in result['accesses']:
            if event[0] == 'shade':
                _, _, x, y, right, bottom, _, dx, dy, _, pitch, stride = event
                assert stride == screen_w and pitch in (320, 640)
                if dy == screen_h - (16 if mode else 8):
                    assert pitch == (640 if mode else 320)
                    assert any(layer[y*pitch:bottom*pitch])
                for j in range(bottom-y):
                    for i in range(right-x):
                        pixel = layer[(j+y)*pitch + x+i]
                        if pixel:
                            expected[(j+dy)*stride + dx+i] = opaque.get(pixel)
            if event[0] != 'draw':
                continue
            _, handle, x, y, _ = event
            x, y = x//256, y//256
            if 300 <= handle < 306:
                base = 0x5431 + (handle-300)*0x1800
                # The name panel overlaps two columns on the time and Pursue pages.
                width, height = (29 if board in (3, 5) else 27), 24
                badges += 1
            elif 400 <= handle < 412:
                model = handle - 400
                base = 0x34e + model//4 * 0x2c00 + model%4 * 51
                width, height = 51, 44
                cars += 1
            else:
                continue
            for row in range(height):
                start = (y+row)*320+x
                for col, pixel in enumerate(source[base+256*row:base+256*row+width]):
                    if pixel:
                        assert layer[start+col] == pixel, (board, handle, x, y, row, col)
        # Race_RenderViewportFrame composites the system border after the board.
        # At 320x200 the longer localized continuation prompts overlap it.
        for tile in range(4):
            left, top = (tile % 2) * (screen_w-20), (tile // 2) * (screen_h-20)
            for y in range(20):
                for x in range(20):
                    i = (top+y)*screen_w + left+x
                    if expected.get(i) is not None:
                        texel = source[846 + (tile*20+y)*256 + 236+x]
                        expected[i] = pan[texel*256 + expected[i]]
        checked = 0
        for index, pixel in expected.items():
            if pixel is not None:
                assert frame[index] == pixel, (board, index, frame[index], pixel)
                checked += 1
        assert checked > 10000, checked
        assert badges == cars == 6, (board, badges, cars)
        print(screen_w, screen_h, board, lang, checked, 'opaque pixels at Windows destinations')
    print('Matched 108 rank badges and 108 car portraits at Windows results positions.')


if __name__ == '__main__':
    main()
