"""Compare retry credit spacing and the final game-over pose with Windows."""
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
    for lang, credits in enumerate([3, 2, 1, 3, 2, 1]):
        raw = subprocess.check_output([CAMERA, '--retry-layer', str(credits), str(lang)])
        assert len(raw) == 128000
        layer = raw[:64000]
        result = oracle.observe(vm, True, page=6, mode=0, lang=lang, r0_place=4,
                                credits=credits, phase=1.6)
        draws = [e for e in result['accesses'] if e[0] == 'draw']
        assert len(draws) == credits
        # The Windows harness substitutes a fixed-width font. Locate the
        # first icon independently before checking offsets and all pixels.
        def matches(x, y):
            for row in range(25):
                for col in range(25):
                    src = source[0x41a + row*256 + col]
                    if src and layer[(y+row)*320+x+col] != src:
                        return False
            return True
        positions = [x for x in range(90, 293) if matches(x, draws[0][3]//256)]
        assert len(positions) == credits, (lang, positions)
        for pos, (_, handle, x, y, _) in zip(positions, draws, strict=True):
            assert handle == 700 and pos - positions[0] == (x-draws[0][2])//256
            assert matches(pos, y//256)
        for _, _, _, x, y in [e for e in result['accesses'] if e[0] == 'font']:
            assert any(layer[j*320+x:j*320+x+25].strip(b'\0') for j in range(y, y+10))

    # With the final credit spent, Windows keeps drawing the choice labels
    # during the retry instead of switching to the game-over sprite.
    def retrying(cpu, address, size, data):
        cpu.mem_write(ui.DATA['_g_TimeTrialActive'], struct.pack('<i', 1))

    hook = vm.uc.hook_add(UC_HOOK_CODE, retrying, begin=ui.ENTRY, end=ui.ENTRY)
    result = oracle.observe(vm, True, page=7, mode=0, lang=0, r0_place=4, credits=0)
    vm.uc.hook_del(hook)
    assert not any(e[0] == 'draw' for e in result['accesses'])
    assert {(64, 92), (64, 111)} <= {e[-2:] for e in result['accesses'] if e[0] == 'font'}

    def dimensions(cpu, address, size, data):
        cpu.mem_write(0x553000, struct.pack('<i', width))
        cpu.mem_write(0x563c10, struct.pack('<i', height))

    vm.uc.hook_add(UC_HOOK_CODE, dimensions, begin=ui.ENTRY, end=ui.ENTRY)
    for mode, (width, height) in enumerate(((320, 200), (640, 480), (800, 600))):
        size = width * height
        frames = subprocess.check_output([CAMERA, '--retry-layer', '0', '0', str(mode)])
        assert len(frames) == 15 * size
        for step in range(2, 17):
            frame = frames[(step-2)*size:(step-1)*size]
            result = oracle.observe(vm, True, page=6, mode=0, res=mode, r0_place=4,
                                    credits=0, phase=step*.1)
            [(_, handle, x, y, _)] = [e for e in result['accesses'] if e[0] == 'draw']
            assert handle == 500
            checked = 0
            for row in range(50):
                if y//256 + row < 0:
                    continue
                for col in range(153):
                    src = source[0xc14e + row*256 + col]
                    if src in opaque:
                        assert frame[(y//256+row)*width+x//256+col] == opaque[src], (step, row, col)
                        checked += 1
            assert checked > 1000
    print('Verified 12 retry icons in six languages and 45 Windows game-over positions.')


if __name__ == '__main__':
    main()
