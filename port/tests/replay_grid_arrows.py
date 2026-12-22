"""Check countdown arrow timing against Windows and exercise loaded race views."""
from itertools import product
import struct
import subprocess
import sys

from replay_video_modes import ViewportOracle, ENTRY, UC_HOOK_CODE, BINARY
from race_viewport_main.run import DESCS, UC_X86_REG_ESP


def main(binary):
    oracle = ViewportOracle()
    vm = oracle.engine(None)
    base = DESCS + 2 * 32

    # The viewport harness stubs Lisa. Model its runtime_state writes so
    # each pass must explicitly place and then unlink its own arrow.
    def update(cpu, address, size, data):
        if address == ENTRY:
            for obj in (base, base+32):
                cpu.mem_write(obj+28, bytes(4))
        else:
            sp = cpu.reg_read(UC_X86_REG_ESP)
            obj, = struct.unpack('<I', cpu.mem_read(sp+4, 4))
            cpu.mem_write(obj+28, struct.pack('<I', int(address == 0x446eb0)))

    for address in (ENTRY, 0x446eb0, 0x447150):
        vm.uc.hook_add(UC_HOOK_CODE, update, begin=address, end=address)
    timers = [-1, 0, 200] + [edge+offset for edge in (60, *range(64, 129, 8), 130)
                              for offset in (-.001, 0, .001)]
    data = ''.join(f'{t}\n' for t in timers)
    count = 0
    for split in range(2):
        expected = []
        for timer in timers:
            result = oracle.observe(vm, True, timer_p2=timer, split=split, n_racers=2)
            calls = [e for e in result['accesses'] if e[0] in ('move_obj', 'render', 'vis_obj')]
            active = int(calls[0][0] == 'move_obj')
            order = []
            for view in range(1+split):
                arrow = base + 32*view
                if active:
                    order.append(('move_obj', arrow))
                order.append(('render',))
                if active:
                    order.append(('vis_obj', arrow))
            assert calls == order, (timer, split, calls)
            expected.append(active)
        for mode, size in product(range(3), range(4)):
            output = subprocess.check_output([binary, '--arrows'], text=True,
                                             input=f'{mode} {size} {split}\n'+data)
            assert list(map(int, output.split())) == expected, (mode, size, split)
            count += 1 + split
    print(f'Matched {len(timers)*2} Windows arrow sequences and checked {count} Canada views.')


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else BINARY.with_name('rd_camera_tests'))
