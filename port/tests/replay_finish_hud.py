"""Compare local finish overlays, effect positions and sound triggers to Windows."""
from itertools import product
import struct
import subprocess
import sys

from replay_road import (ROOT, STACK, STOP, Uc, UC_ARCH_X86, UC_MODE_32, UC_X86_REG_ESP,
                         UC_X86_REG_EIP, UC_X86_REG_FPTAG)
from unicorn.x86_const import UC_X86_REG_FPCW

sys.path.insert(0, str(ROOT / 'tests'))
from hud_assets.run import Assets, SHEETS
from race_player_hud.run import HudOracle
from race_viewport_main.run import ViewportOracle, RACERS, RACER_STRIDE


def compare(option, cases):
    inputs = '\n'.join(' '.join(map(str, row)) for row, _ in cases)
    raw = subprocess.check_output([ROOT/'port/build-san/rd_camera_tests', option], input=inputs, text=True)
    for (case, ref), line in zip(cases, raw.splitlines(), strict=True):
        got = list(map(int, line.split()))
        assert got == ref, (case, ref, got)
    print(f'Matched {len(cases)} Windows {option[2:]} cases.')


def motion():
    oracle = ViewportOracle()
    vm = oracle.engine(None)
    cases = []
    for row in product((-1, 0, .01, 10, 119, 120, 121), (.5, 1, 1.152, 2, 10.8), (0, 1)):
        timer, delta, done = row
        out = oracle.observe(vm, True, delta=delta, timer=timer, r0_done=done)
        frames = [struct.unpack('<i', vm.uc.mem_read(RACERS+i*RACER_STRIDE+0x5d4, 4))[0] for i in range(2)]
        cases.append((row, out['final']['shake'] + frames))
    compare('--finish-motion', cases)


def panels():
    oracle = HudOracle()
    vm = oracle.engine(None)
    write = vm.write

    def real_random(address, data):
        if address == 0x446180:
            write(0x4bb08c, struct.pack('<I', seed))
        else:
            write(address, data)

    vm.write = real_random
    cases = []
    states = [(0, 1, 100, 0), (1, 24, 101, 1), (39, 25, 13, 0), (40, 30, 100, 0),
              (119, 15, 12, 0), (120, 25, 100, 0), (5, 0, 99, 0), (2, 2, 100, 0)]
    for player, (mode, count), place, state in product(range(2), ((0, 2), (1, 2), (2, 1), (2, 2), (3, 2)),
                                                       range(1, 5), states):
        age, frame, ticks, sounded = state
        seed = 31 + len(cases)
        timer = -1 if frame == 2 else 10
        done = int(age != 119)
        result = oracle.observe(vm, True, player=player, mode=mode, n_racers=count, split=int(count == 2),
                                timer=timer, done=done, rank_fin=place, shake_cnt=age,
                                timer_5d4=frame, hud_t0=ticks, finish_snd=sounded)
        final = result['final']
        after, = struct.unpack('<I', vm.uc.mem_read(0x4bb08c, 4))
        draw, sound = [0]*4, 0
        for event in result['accesses']:
            if event[0] == 'draw' and 4001 <= event[1] <= 4003:
                _, handle, x, y, xf = event
                draw = [handle-4000, x, y, round(xf[0]*10000) if xf else 0]
            if event[0] == 'sound' and event[3] == 5:
                assert event[1:8] == (0, 4, 5, 0, 65536, 22000, 0)
                sound = 5
        ref = draw + [sound, final['finish_snd'][player], after]
        for slot in zip(final['hud_t'], final['fx'], final['fy'], strict=True):
            ref.extend(slot)
        cases.append(((player, mode, count, place, done, timer, age, frame, ticks, sounded, seed), ref))
    compare('--finish-hud', cases)


def transformed(image, sheet, offset, width, height, pitch, ox, oy, pan, frames):
    # Run Gfx_SpriteConfigureNative and Gfx_DrawSpriteNative with an aligned
    # 256-pitch atlas page, a single handle and its original fixed-point pivot.
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, (len(image)+4095) & ~4095)
    cpu.mem_write(0x400000, image)
    cpu.mem_map(0x900000, 0x60000)
    table, desc, handle, pos, xf = 0x920000, 0x921000, 0x922000, 0x923000, 0x924000
    atlas, lookup, screen = 0x930000, 0x940000, 0x950000

    def write(addr, *args):
        cpu.mem_write(addr, struct.pack('<'+'I'*len(args), *args))

    def call(entry, *args):
        write(STACK, STOP, *args)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(entry, STOP, count=1000000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP

    for y in range(height):
        start = offset+y*pitch
        cpu.mem_write(atlas+y*256, sheet[start:start+width])
    # Three 0x20d8-byte edge buffers per triangle workspace.
    cpu.mem_map(0x960000, 0x12000)
    write(0x51a9d8, 0x960000, 0x963000, 0x966000)
    write(0x51aa5c, 0x969000, 0x96c000, 0x96f000)
    write(0x520388, 2, table)
    write(table+4, desc)
    write(desc, 0, width, height, 0, atlas, 256)
    write(handle, 1, ox, oy)
    write(pos, 160*256, 100*256)
    cpu.mem_write(lookup, pan)
    call(0x456f60, screen, 320, 320, 200, 8)
    write(0x63f2d8, lookup)
    for step in range(1, 26):
        cpu.mem_write(screen, bytes([37])*64000)
        cpu.mem_write(xf, struct.pack('<ff', step*.04, 0.))
        call(0x4571b0, handle, pos, xf if step < 25 else 0)
        ref = cpu.mem_read(screen, 64000)
        got = frames[(step-1)*64000:step*64000]
        if got != ref:
            k = next(j for j in range(64000) if got[j] != ref[j])
            raise AssertionError((step, divmod(k, 320), ref[k], got[k]))


def pixels():
    oracle = Assets()
    vm = oracle.engine(None)
    oracle.observe(vm, True, color=1, layout=1)
    data = ROOT/'build/port-assets/data'
    sheet = (data/'N_SYSG_2.PIC').read_bytes()
    pan = (data/'LEVELS/CANADA/CANADA.PAN').read_bytes()
    opaque = {i: pan[i*256] for i in range(256) if len(set(pan[i*256:i*256+256])) == 1}
    for place in range(1, 4):
        handle, = struct.unpack('<I', vm.uc.mem_read(0x528794 + place*4, 4))
        width, height, ptr, pitch, ox, oy = oracle.requests[handle-0xb0000001]
        page, offset = divmod(ptr-0x20000000, 0x100000)
        assert SHEETS[page] == 0x553088
        frame = subprocess.check_output([ROOT/'port/build-san/rd_camera_tests', '--finish-frame', str(place)])
        assert len(frame) == 26*64000
        transformed(oracle.image, sheet, offset, width, height, pitch, ox, oy, pan, frame[64000:])
        checked = 0
        for y in range(height):
            for x in range(width):
                pixel = sheet[offset + y*pitch + x]
                if pixel in opaque:
                    dest = (100 - (oy >> 8) + y)*320 + 160 - (ox >> 8) + x
                    assert frame[dest] == opaque[pixel], (place, x, y, pixel, frame[dest], opaque[pixel])
                    checked += 1
        assert checked > 500
        print(f'Place {place} matched {checked} opaque finish sprite pixels in the Canada race.')


if __name__ == '__main__':
    motion()
    panels()
    pixels()
    print('Matched 75 podium frames against the Windows sprite renderer.')
