"""Compare intro and idle steps with the original Menu_Tick across boundaries."""
import hashlib
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE
from replay_lisa import ROOT, UC_X86_REG_FPCW, UC_X86_REG_ESP, load_target, machine, pefile, run, words
from replay_widgets import ROOTS, STATE

sys.path.insert(0, str(ROOT / 'tests'))
from menu_tick.run import MenuTickOracle, ENTRY, EXTENT, BODY_HASH, BASE


class Reference(MenuTickOracle):
    def __init__(self):
        pe = pefile.PE(data=load_target(ROOT)[1])
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        image = bytearray(pe.get_memory_mapped_image())
        # Give the movie palette its own identity in the blend call log.
        struct.pack_into("<I", image, 0x4be5b8 + 0x10 - BASE, 0x550500)
        self.image = bytes(image)
        self.helper_mem = b''  # Only the executable side of the contract.


def cases():
    for start in (0.01, 28.8, 1249.2, 1306.8):
        for n in range(271):
            yield start + n / 9.375, 0., 0., 0., 23
    for dt in (0., .01, .576, 1., 1.188, 3.6, 10.8):
        for movie in (.01, 28., 28.8, 57., 1249., 1277., 1278., 1306.8, 1312.56, 1312.5600000000002, 1334., 1335., 1335.59):
            for accumulator in (0., 2.15):
                yield movie, accumulator, 0., dt, 23
        for page in (14, 23, 24):
            for idle in (0., 1079., 1079.9, 1080., 1247.8, 3599.5, 3767.99, 3779.5):
                yield 0., 0., idle, dt, page


def bounds(binary):
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    for pc in (0x4576b0, 0x410930):
        cpu.mem_write(pc, b'\x31\xc0\xc3')
    run(cpu, 0x404a60)
    for pc in (0x456d40, 0x403e70, 0x40b7a0, 0x40b7d0, 0x40c740, 0x40c1e0):
        cpu.mem_write(pc, b'\xc3')
    cpu.mem_write(0x4be81c, words(0xb20000))
    cpu.mem_write(0x4be840, words(0xb10000))
    cpu.mem_write(0x4be8b8, words(0xb00000))
    cpu.mem_write(0x563c58, words(0xb30000))
    def unexpected_shade(cpu, pc, size, user):
        raise AssertionError(('unexpected shade call', page, timer))

    rows, expected = [], []
    for page in range(25):
        for timer, now, intro in ((1080., 499, 0.), (1080.01, 499, 0.), (1080.01, 500, 0.),
                                  (1248., 809, 0.), (1080., 499, 1278.), (1080., 499, 1306.79),
                                  (1080., 499, 1306.8)):
            cpu.mem_write(0x4be850, struct.pack('<d', intro))
            for offset in (0x358, 0x2d0):
                cpu.mem_write(STATE+offset, words(ROOTS[0] - (24-page)*24))
            cpu.mem_write(0x4be58c, words(0))
            cpu.mem_write(0x4be598, struct.pack('<d', timer))
            cpu.mem_write(0x49373c, words(now))
            rows.append(f'{page} {timer} {now} {intro}')
            if timer == 1080 and (page in (16, 17, 19, 24) or
                                  (0 < intro < 1306.8 and page not in (*range(7), 14, 21))):
                # Ordinary widgets wait for the fade threshold. Some pages have no visual.
                hook = cpu.hook_add(UC_HOOK_CODE, unexpected_shade, begin=0x446240, end=0x446240)
                run(cpu, 0x409fb0)
                cpu.hook_del(hook)
                expected.append((0, 0, 0, 0))
            else:
                run(cpu, 0x409fb0, stop=0x446240)
                expected.append(struct.unpack('<4i', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP)+8, 16)))
    result = subprocess.check_output([binary, '--menu-bounds'], input='\n'.join(rows)+'\n', text=True)
    for row, want, line in zip(rows, expected, result.splitlines(), strict=True):
        got = tuple(map(int, line.split()))
        assert got == want, (row, got, want)
    print(f'Matched {len(rows)} Windows page shading decisions at credit and blink boundaries.')


def return_path(oracle, vm, binary):
    # Menu_InitConfiguration, initial preview, Enter injection, control poll
    # and the real language callback. No file reads, audio, drawing or 3D init.
    pe = pefile.PE(data=load_target(ROOT)[1])
    for lang, root in enumerate(ROOTS):
        cpu = machine(pe)
        cpu.mem_write(0x4694b0, b'\xb8' + words(0xb40000) + b'\xc3')
        for pc in (0x4576b0, 0x409ef0, 0x403d40, 0x411630, 0x409fb0, 0x411b40,
                   0x458d80, 0x40ca60):
            cpu.mem_write(pc, b'\x31\xc0\xc3')
        cpu.mem_write(0x47dc68, words(0))
        run(cpu, 0x404a60)
        assert cpu.mem_read(STATE + 0x358, 4) == words(ROOTS[0])
        cpu.mem_write(0x4bfb13, words(lang))
        obs = oracle.observe(vm, True, page_slot=21, load_set=0, dt=.576)
        edges = bytes.fromhex(obs['final']['ctrl'])
        assert edges[28] == 1
        target, = struct.unpack('<I', cpu.mem_read(STATE + 0x118, 4))
        cpu.mem_write(target, edges)
        run(cpu, 0x4109d0)
        assert cpu.mem_read(STATE + 0x2d0, 8) == words(root - 24, 1)
        assert cpu.mem_read(STATE + 0x104, 4) == words(0)
        assert cpu.mem_read(0x4be60c, 4) == words(lang)
        assert cpu.mem_read(0x4be5a8, 8) == struct.pack('<d', .01)
    rows, expected = [], []
    for timer in (0., .01, 5.75, 5.76, 10., 27.8, 28.224, 28.79):
        for dt in (0., .036, .576, 1., 1.25, 2.5, 29.):
            obs = oracle.observe(vm, True, page_slot=0, load_set=0, t5a8=timer, dt=dt)
            remaining, = struct.unpack('<d', vm.uc.mem_read(0x4be5a8, 8))
            waves = [w for name, *args in obs['accesses'] if name == 'wave' for w in args]
            assert len(waves) == int(remaining != 0)
            rows.append(f'{timer} {dt}')
            expected.append((remaining, waves[0] if waves else -1.))
    result = subprocess.check_output([binary, '--opening-wave'], input='\n'.join(rows)+'\n', text=True)
    for row, want, line in zip(rows, expected, result.splitlines(), strict=True):
        timer, wave = map(float, line.split())
        assert (timer, round(wave, 6)) == want, (row, timer, wave, want)
    print(f'Checked six Windows language returns and matched {len(rows)} opening wave ticks.')


def main():
    oracle = Reference()
    vm = oracle.engine(None)
    for addr in (0x900000, 0x901000):
        if not any(lo <= addr <= hi for lo, hi, _ in vm.uc.mem_regions()):
            vm.uc.mem_map(addr, 4096)
    rows, expected = [], []
    for movie, accumulator, idle, dt, page in cases():
        vm.uc.reg_write(UC_X86_REG_FPCW, 0x37f)
        obs = oracle.observe(vm, True, page_slot={14: 8, 23: 0, 24: 21}[page],
                             t850=movie, t560=accumulator, t598=idle, dt=dt, intro_flag=1)
        clocks = [struct.unpack('<d', vm.uc.mem_read(addr, 8))[0] for addr in (0x4be850, 0x4be560, 0x4be598)]
        palettes = {0x550100: 1, 0x550200: 2, 0x550500: 3, 0x550000: 4}
        fades = [(palettes[a], palettes[b], factor) for name, *args in obs['accesses']
                 if name == 'blend' for a, b, dest, factor in [args]]
        assert len(fades) <= 1
        sounds = [args for name, *args in obs['accesses'] if name == 'play_snd']
        assert not sounds or (len(sounds) == 2 and sounds[0] == sounds[1] and sounds[0][0] == 0)
        audio = [1, *sounds[0][1:]] if sounds else [0] * 4
        expected.append([*clocks, sum(e[0] == 'cdp_dec' for e in obs['accesses']),
                         obs['final']['flags'][1], sum(e[0] == 'view_dist' for e in obs['accesses']),
                         *(fades or [(0, 0, 0)])[0], *audio])
        rows.append(f'{movie} {accumulator} {idle} {dt} {page}')
    binary = sys.argv[1] if len(sys.argv) > 1 else ROOT / 'port/build-san/rd_camera_tests'
    return_path(oracle, vm, binary)
    bounds(binary)
    result = subprocess.check_output([binary, '--menu-clock'], input='\n'.join(rows)+'\n', text=True)
    for row, want, line in zip(rows, expected, result.splitlines(), strict=True):
        got = list(map(float, line.split()))
        assert got == want, (row, got, want)
    print(f'Matched {len(rows)} Windows menu ticks including decoder calls, redraw flags and palette fades.')


if __name__ == '__main__':
    main()
