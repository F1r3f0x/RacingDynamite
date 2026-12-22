"""Check the first two results frames after a reduced race viewport."""
from itertools import product
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from replay_awards import CAMERA, ROOT, WindowsResults, ui
from replay_results_art import machine as board_machine
from race_palette import contract as display
from race_shade.contract import BLIT
from race_viewport_main import run as viewport
from table_init.contract import STACK, STOP, words
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP


def composite(cpu, mode, split, length, layer, pan, events):
    # Run the original clear on a nonzero framebuffer. Stub the device
    # calls and stop at scene setup before replaying the UI shade calls.
    source, table = 0x780000, 0x7b0000
    cpu.mem_write(display.MODE, words(mode))
    cpu.mem_write(display.SPLIT, words(split))
    cpu.mem_write(display.BUFFER, b'\x9d'*length)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(display.CONFIGURE, display.SCENE, count=2000000)
    assert cpu.reg_read(UC_X86_REG_EIP) == display.SCENE
    assert cpu.mem_read(display.BUFFER, length) == bytes(length)
    cpu.mem_write(source, layer)
    cpu.mem_write(table, pan)
    for event in events:
        if event[0] != 'shade':
            continue
        _, _, x, y, right, bottom, _, dx, dy, _, pitch, stride = event
        cpu.mem_write(STACK, words(STOP, source, x, y, right, bottom, display.BUFFER,
                                   dx, dy, table, pitch, stride))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(BLIT, STOP, count=3000000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
    return cpu.mem_read(display.BUFFER, length)


def frames(mode, size, split, length, seed_next=None):
    command = [CAMERA, '--opening-board', str(mode), str(size), str(split)]
    if seed_next is not None:
        command.append('--seed-next-frame')
    raw = subprocess.check_output(command, input=seed_next)
    stride = 1 + 320*480 + length
    roster, raw = raw[:102], raw[102:]
    assert len(raw) == stride*2
    artwork = board_machine(roster)(1, 0, 2, 0, 6, split=split)
    for offset in (0, stride):
        assert raw[offset+1:offset+stride-length] == artwork, (mode, size, split, offset)
        yield raw[offset], artwork, raw[offset+stride-length:offset+stride]


def main():
    assets = ROOT / 'build/port-assets/data'
    pan = (assets/'LEVELS/CANADA/CANADA.PAN').read_bytes()
    sprites = (assets/'N_SYSGFX.PIC').read_bytes()
    oracle = WindowsResults()
    vm = oracle.engine(None)
    cpu = display.ResolutionOracle(ROOT).mapped((), None)
    cpu.mem_map(0x780000, 0x40000)
    cpu.mem_write(display.REBUILD, b'\xb8\x01\x00\x00\x00\xc3')
    cpu.mem_write(display.RESTORE, b'\xc3')
    cpu.mem_write(display.DISPATCH, b'\xc3')

    def inputs(cpu, address, size, data):
        cpu.mem_write(0x553000, struct.pack('<i', width))
        cpu.mem_write(0x563c10, struct.pack('<i', height))
        cpu.mem_write(0x5db038, struct.pack('<i', reveal))

    vm.uc.hook_add(UC_HOOK_CODE, inputs, begin=ui.ENTRY, end=ui.ENTRY)
    render = viewport.ViewportOracle()
    screen = render.engine(None)

    def put_board(machine, pc, n, data):
        # Resume the original viewport after the separate results calls.
        machine.mem_write(display.BUFFER, bytes(board))
        machine.mem_write(viewport.DATA['_g_ScreenSizeSetting'], words(0))
        machine.mem_write(viewport.SPRITES, words(236, 0, 20, 20))
        machine.mem_write(viewport.PLAYERS + 0x34, words(width, height))
        machine.mem_write(display.WIDTH, words(width))
        machine.mem_write(display.HEIGHT, words(height))

    screen.uc.hook_add(UC_HOOK_CODE, put_board, begin=ui.ENTRY, end=ui.ENTRY)
    for (mode, (width, height)), split in product(enumerate(((320, 200), (640, 480), (800, 600))), (0, 1)):
        length = width*height
        full, _ = frames(mode, 0, split, length)
        for size in range(1, 4):
            (reveal, layer, frame), next_frame = frames(mode, size, split, length)
            result = oracle.observe(vm, True, page=0, mode=0, res=mode, screen_sz=size, split=split,
                                    finished_cnt=2, word_978=1, pos_9d0=0)
            assert result['final']['screen_sz'] == 0
            assert result['accesses'][0] == ('resize',)
            board = composite(cpu, mode, split, length, layer, pan, result['accesses'])
            calls = render.observe(screen, True, timer=119, delta=2, timer_p2=-1, screen_size=size,
                                   r0_done=1, n_racers=2, split=split)['accesses']
            assert calls.count(('results',)) == 1
            expected = screen.uc.mem_read(display.BUFFER, length)
            corners = [e for e in calls if e[0] == 'gfx' and 101 <= e[1] <= 104]
            assert len(corners) == (0 if split else 4)
            for _, handle, px, py, _ in corners:
                for y in range(20):
                    for x in range(20):
                        i = (py//256+y)*width + px//256+x
                        texel = sprites[846+((handle-101)*20+y)*256+236+x]
                        expected[i] = pan[texel*256 + expected[i]]
            if expected != frame:
                bad = [i for i in range(length) if expected[i] != frame[i]]
                raise AssertionError((mode, size, split, reveal, len(bad),
                                      [(i%width, i//width, expected[i], frame[i]) for i in bad[:6]]))
            assert frame != full[2]
            # The race renderer leaves some pixels untouched. Start the next
            # update from the same preceding framebuffer in both runs.
            prior, following = frames(mode, 0, split, length, seed_next=frame)
            assert prior == full
            assert next_frame == following, (mode, size, split, 'next frame')
        print(width, height, 'split' if split else 'solo', 'matched three results resizes and following frames')


if __name__ == '__main__':
    main()
