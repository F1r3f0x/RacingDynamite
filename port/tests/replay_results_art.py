"""Compare complete results layers before the original viewport shade pass."""
import struct
import subprocess

from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG
from replay_pause_pixels import sprite_machine, styles, BINARY, DATA, STACK, STOP, SURFACE

RACERS, PLAYERS, ATLAS = 0x1100000, 0x1120000, 0x1130000
SIZE = 320 * 480


def machine(roster, ghost=None):
    cpu, write, live = sprite_machine(styles(), mini=True)
    cpu.mem_map(RACERS, 0x160000)
    write(0x50ebb4, 0x457020)
    write(0x553000, 320)
    write(0x563c10, 200)
    write(0x6192f0, len(roster)//17)
    write(0x552ffc, PLAYERS)
    write(0x5daffc, RACERS)
    write(0x553010, *([1]*8))
    write(0x54f978, 1)
    write(0x5db038, 319)
    sheet = (DATA/'N_SYSGFX.PIC').read_bytes()
    for i in range(18):
        ident, texels = 800+i, ATLAS + i*65536
        if i < 6:
            width, height, offset = 29, 24, 846+227+256*(80+i*24)
        else:
            width, height, offset = 51, 44, 846+(i-6)%4*51+256*((i-6)//4)*44
        for y in range(height):
            start = offset+y*256
            cpu.mem_write(texels+y*256, sheet[start:start+width])
        desc, handle = 0x9b0000+64*ident, 0x9a0000+12*ident
        write(0x990000+4*ident, desc)
        write(desc, 0, width, height, 0, texels, 256)
        write(handle, ident, 0, 0)
        write(0x5286f4+i*4, handle)
    for i, (model, name) in enumerate(struct.iter_unpack('<B16s', roster)):
        write(PLAYERS+76*i, model, int(i != 0))
        cpu.mem_write(PLAYERS+76*i+60, name)
        cpu.mem_write(RACERS+0x484c*i+0x3a4, struct.pack('<d', 120+(i+1)%6+1))

    if ghost:
        name, best, seconds = ghost
        write(0x553068, 1)
        write(0x525e44, best)
        cpu.mem_write(0x601680, name)
        cpu.mem_write(RACERS+0x3a4, struct.pack('<d', seconds))

    def render(page, mode, network, lang, count, stage=0, split=0):
        write(0x6393a0+0xf3, stage)
        write(0x55306c, split)
        write(0x5530a8, page-1)
        write(0x527f6c, mode)
        write(0x552f10, network)
        write(0x639933, lang)
        write(0x553280, count)
        write(0x553070, 0)
        write(0x563d00, 10 if page == 5 else 0)
        for i in range(len(roster)//17):
            write(RACERS+0x484c*i+0x3a0, (i+1)%count+1 if i < count else 0)
            write(RACERS+0x484c*i+0x528, int(i < count))
        write(STACK, STOP)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(0x438a60, 0x446240, count=8000000)
        assert cpu.reg_read(UC_X86_REG_EIP) == 0x446240 and not live
        return bytes(cpu.mem_read(SURFACE, SIZE))
    return render


def main():
    cases = [(page, mode, network, lang, count, stage)
             for page, mode, network in ((1, 0, 2), (1, 1, 2), (1, 3, 2), (3, 0, 2), (5, 0, 2), (1, 1, 3), (1, 1, 4))
             for count in (6, 2) for lang in range(6) for stage in ((0, 4) if page == 5 else (0,))]
    request = ''.join(' '.join(map(str, case))+'\n' for case in cases)
    output = subprocess.check_output([BINARY, '--board-art'], input=request.encode())
    assert len(output) == 102+len(cases)*SIZE
    render = machine(output[:102])
    for i, case in enumerate(cases):
        expected = render(*case)
        actual = output[102+i*SIZE:102+(i+1)*SIZE]
        if expected != actual:
            bad = [j for j in range(SIZE) if expected[j] != actual[j]]
            raise AssertionError((case, len(bad), [(j%320, j//320, expected[j], actual[j]) for j in bad[:8]]))
    trials = subprocess.check_output([BINARY, '--trial-art'])
    assert len(trials) == 2*(22+SIZE)
    for i, (best, seconds) in enumerate(((15000, 125.375), (12537, 129.0))):
        offset = i*(22+SIZE)
        record = trials[offset:offset+22+SIZE]
        trial = machine(record[:17], (record[17:21], best, seconds))
        expected = trial(1, record[21], 2, 0, 1)
        assert expected == record[22:], (i, sum(a != b for a,b in zip(expected, record[22:], strict=True)))
    print(f'Matched {len(cases)} Windows results layers and both time trial finishing orders.')


if __name__ == '__main__':
    main()
