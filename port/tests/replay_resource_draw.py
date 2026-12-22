"""Compare complete indexed frames from grouped Windows draw-list requests."""
from random import Random
import struct
import subprocess

from replay_lisa import ROOT, UC_X86_REG_EAX, load_target, machine, pefile, run, words

FRAME, PAGE, LIST, BATCH, CORNERS, ATTR = range(0x980000, 0x9e0000, 0x10000)


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    run(cpu, 0x456f60, FRAME, 64, 64, 64, 8)
    for address in (0x51a9d8, 0x51aa5c):
        cpu.mem_write(address, words(0xa00000, 0xa10000, 0xa20000))
    cpu.mem_write(0x50ebb8, words(0x457250))
    cpu.mem_write(PAGE, bytes((i*17 + (i>>8)*31) & 255 for i in range(65536)))
    cpu.mem_write(LIST, words(9, BATCH, BATCH+256, 0, 8, BATCH+512, 0, 0))
    rng = Random(457250)
    frames, requests = [], bytearray()
    for case in range(600):
        n = 0 if case == 0 else 1 if case < 100 else rng.randrange(2, 9)
        requests.extend(words(n))
        cpu.mem_write(BATCH, bytes(768))
        cpu.mem_write(FRAME, bytes([9])*4096)
        for i in range(n):
            if case < 6:
                shift = (0, 0, -24, 40, -100, 100)[case]
                xy = [(x+shift, y) for x, y in ((8, 8), (40, 20), (16, 48))]
            else:
                xy = [(rng.randrange(-24, 88), rng.randrange(-24, 88)) for _ in range(3)]
            subpixel = 256 if case >= 150 else 1
            pts = b"".join(struct.pack("<iii", x*256 + rng.randrange(subpixel),
                                       y*256 + rng.randrange(subpixel), 1) for x, y in xy)
            uv = words(*(rng.randrange(65536) for _ in range(6)))
            requests.extend(pts+uv)
            v, tex = CORNERS+36*i, ATTR+32*i
            cpu.mem_write(v, pts)
            cpu.mem_write(tex, words(PAGE, 0)+uv)
            slot = BATCH+16*i if i < n//2 else BATCH+512+16*(i-n//2)
            cpu.mem_write(slot, words(v, v+12, v+24, tex))
        run(cpu, 0x456d10, LIST)
        assert cpu.reg_read(UC_X86_REG_EAX) == 1
        frames.append(bytes(cpu.mem_read(FRAME, 4096)))
    actual = subprocess.check_output([ROOT/'port/build-san/rd_phase5_tests', '--draw-list'], input=requests)
    assert len(actual) == len(frames)*4096 and len(set(frames[1])) > 100
    diffs = []
    for case, frame in enumerate(frames):
        got = actual[4096*case:4096*(case+1)]
        changed = [(i%64, i//64, a, b) for i, (a, b) in enumerate(zip(frame, got)) if a != b]
        if changed:
            diffs.append((case, len(changed), changed[:2]))
    assert not diffs, (len(diffs), diffs[:6])
    print(f'Matched {len(frames)} complete Windows draw-list frames.')


if __name__ == '__main__':
    main()
