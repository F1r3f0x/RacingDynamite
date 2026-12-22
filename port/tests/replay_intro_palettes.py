"""Compare the engine's complete intro palettes with Windows menu ticks and blends."""
import struct
import subprocess

from replay_menu_clock import Reference
from replay_lisa import ROOT, UC_X86_REG_FPCW, load_target, machine, pefile, run


def main():
    oracle = Reference()
    vm = oracle.engine(None)
    for address in (0x900000, 0x901000):
        if not any(lo <= address <= hi for lo, hi, _ in vm.uc.mem_regions()):
            vm.uc.mem_map(address, 4096)
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    assets = ROOT / 'build/port-assets/data/BALTAZAR/DATA'
    clips = [(assets / (name + '.CDP')).read_bytes() for name in
             ('IGN1', 'IGN2', 'IGN3_0', 'IGN3_1', 'IGN3_2', 'IGN3_3')]
    sizes = [struct.unpack_from('<H', clip, 6)[0] for clip in clips]
    colors = {0x550000: (assets / 'MENU.COL').read_bytes()[8:],
              0x550100: bytes(768), 0x550200: b'\xff' * 768}
    for ms in (300, 100, 33, 17, 16):
        data = subprocess.check_output([ROOT/'port/build-san/rd_camera_tests', '--intro-palettes', str(ms)])
        elapsed, phase, pending, clip, index = .01, 0., 1, 0, 0
        palette = colors[0x550100]
        blends = starts = 0
        for tick, (actual, started) in enumerate(struct.iter_unpack('<768sB', data), 1):
            dt = min(10.8, (tick*ms)*.036 - ((tick-1)*ms)*.036)
            vm.uc.reg_write(UC_X86_REG_FPCW, 0x37f)
            # The clock oracle stubs decoding. Supply the last clip's EOF
            # when its next frame ends the movie, including the timer jump.
            final = clip == 5 and index + 1 == sizes[5]
            obs = oracle.observe(vm, True, page_slot=0, t850=elapsed, t560=phase,
                                 dt=dt, cdp_idx=clip, cdp_rc=int(not final), intro_flag=pending)
            elapsed, phase = [struct.unpack('<d', vm.uc.mem_read(a, 8))[0] for a in (0x4be850, 0x4be560)]
            pending = obs['final']['intro_flag']
            for event, *args in obs['accesses']:
                if event == 'cdp_dec':
                    index += 1
                    if index == 2:
                        palette = clips[clip][16:784]
                    if index == sizes[clip] and clip < 5:
                        clip += 1
                        index = 0
                elif event == 'blend':
                    a, b, _, factor = args
                    colors[0x550500] = clips[clip][16:784]
                    cpu.mem_write(0x940000, colors[a])
                    cpu.mem_write(0x941000, colors[b])
                    run(cpu, 0x4464f0, 0x940000, 0x941000, 0x942000, factor)
                    palette = bytes(cpu.mem_read(0x942000, 768))
                    blends += 1
                elif event == 'set_pal' and args == [0x550000]:
                    palette = colors[0x550000]
                elif event == 'play_snd':
                    assert args == [0, 3, 65000, 22050]
                    starts += 1
            assert started == int(not pending and elapsed != 0), (ms, tick, elapsed, started)
            assert actual == palette, (ms, tick, elapsed, clip, index, actual[:9], palette[:9])
        assert starts == 2 and elapsed == 0 and clip == 5 and blends > 0
        print(f'{ms} ms: matched {tick} complete palettes, {blends} blends and both voice starts.')


if __name__ == '__main__':
    main()
