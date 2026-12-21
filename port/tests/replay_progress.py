"""Check Pursue marker composition using the Windows descriptor and draw streams."""
from itertools import product
import struct
import subprocess
import sys

from replay_road import (ROOT, STACK, STOP, Uc, UC_ARCH_X86, UC_MODE_32, UC_X86_REG_ESP,
                         UC_X86_REG_EIP, UC_X86_REG_FPTAG)
from unicorn.x86_const import UC_X86_REG_FPCW

sys.path.insert(0, str(ROOT / 'tests'))
from hud_assets.run import Assets
from race_player_hud.run import HudOracle, PLAYERS, PLAYER_STRIDE

DATA = ROOT / 'build/port-assets/data'
RACER = 0x920000


def descriptors():
    oracle = Assets()
    vm = oracle.engine(None)
    oracle.observe(vm, True, color=1, layout=1)
    sheets = {1: (DATA/'N_PANGFX.PIC').read_bytes(), 3: (DATA/'H_PAN2.PIC').read_bytes()}
    result = {}
    for addr, count, base in ((0x52873c, 10, 2000), (0x528764, 12, 3000), (0x5287ec, 3, 5000)):
        for i in range(count):
            handle, = struct.unpack('<I', vm.uc.mem_read(addr + i*4, 4))
            w, h, ptr, pitch, ox, oy = oracle.requests[handle - 0xb0000001]
            assert ox == oy == 0
            page, offset = divmod(ptr - 0x20000000, 0x100000)
            result[base+i] = [sheets[page][offset+j*pitch:offset+j*pitch+w] for j in range(h)]
    return result


def animation(image, values):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, (len(image)+4095) & ~4095)
    cpu.mem_write(0x400000, image)
    cpu.mem_map(0x900000, 0x40000)
    cpu.mem_write(0x6192f0, struct.pack('<I', 1))
    cpu.mem_write(0x5daffc, struct.pack('<I', RACER))
    cpu.mem_write(0x432f20, b'\xc3')  # skip water effects and stop before weather
    for value in values:
        cpu.mem_write(RACER+0x60c, struct.pack('<d', value))
        cpu.mem_write(STACK, struct.pack('<I', STOP))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(0x435350, 0x434840, count=5000)
        assert cpu.reg_read(UC_X86_REG_EIP) == 0x434840
        yield bytes(cpu.mem_read(RACER+0x60c, 8))


def main():
    images = descriptors()
    pan = (DATA/'LEVELS/CANADA/CANADA.PAN').read_bytes()
    hud = HudOracle()
    vm = hud.engine(None)
    # Vary both model slots while retaining the oracle's original player setup.
    write = vm.write
    def set_models(addr, data):
        if addr in (PLAYERS, PLAYERS + PLAYER_STRIDE) and len(data) == 4:
            data = struct.pack('<i', cars[(addr - PLAYERS) // PLAYER_STRIDE][0])
        write(addr, data)

    vm.write = set_models
    seen = set()
    frames = [0., 1., 1.9, 3., 4.8, 6., 7., 8.9, 9.99, 10., 10.1, 2., 5.]
    steps = dict(zip(frames, animation(hud.image, frames), strict=True))
    inputs, expected = [], []
    for player, mode, elapsed, i in product(range(2), range(3), (249.99, 250., 301.), range(len(frames))):
        sec, rank, done = (0, 1, -7, 15)[i % 4], 1+i % 2, int(i % 3 == 1)
        cars = [[i % 12, 2, 1, 1, 2, frames[i]], [(i+1) % 12, 2, 1, 0, 2, 0.]]
        cars[player][1:5] = [sec, rank, done, 1 if i == 1 else 2]
        result = hud.observe(vm, True, mode=3, player=player, res=mode, n_racers=2, split=1,
                             elapsed=elapsed, sec=sec, rank=rank, done=done, rank_fin=cars[player][4],
                             r0_done=cars[0][3], r0_fin_frame=frames[i])
        height = 120 if i % 4 == 0 else 360
        inputs.append(' '.join(map(str, [player, mode, height, elapsed, *cars[0], *cars[1]])))
        pixels = bytearray([37]) * (40*360)
        for event in result['accesses']:
            if event[0] != 'draw' or event[1] not in images:
                continue
            _, handle, x, y, _ = event
            seen.add(handle)
            x = (x >> 8) - player*160
            y >>= 8
            for row, src in enumerate(images[handle], y):
                if not 0 <= row < height:
                    continue
                for col, value in enumerate(src, x):
                    assert 0 <= col < 40
                    k = row*40 + col
                    pixels[k] = pan[value*256 + pixels[k]]
        expected.append(pixels + steps[frames[i]])
    assert seen == images.keys(), images.keys() - seen
    raw = subprocess.check_output([ROOT/'port/build-san/rd_camera_tests', '--progress'],
                                  input='\n'.join(inputs).encode())
    size = 40*360 + 8
    assert len(raw) == len(inputs) * size
    for i, (case, ref) in enumerate(zip(inputs, expected, strict=True)):
        got = raw[i*size:(i+1)*size]
        if got != ref:
            k = next(j for j in range(size) if ref[j] != got[j])
            raise AssertionError((case, divmod(k, 40), got[k], ref[k]))
    print(f'Matched {len(inputs)} Pursue strips from Windows draw calls, descriptors and elimination timers.')


if __name__ == '__main__':
    main()
