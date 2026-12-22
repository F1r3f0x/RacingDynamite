"""Compare fresh Linux menu scenes with the Windows model and scene initializers."""
import struct
import subprocess

from replay_lisa import ROOT, UC_HOOK_CODE, UC_X86_REG_EAX, UC_X86_REG_ESP, init_scene, run, words


def reference():
    cpu, camera = init_scene()
    heap = 0x2000000
    cpu.mem_map(heap, 0x1000000)
    allocations, reads = [], []
    root = ROOT / 'build/port-assets/data'

    def word(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    def service(vm, pc, size, data):
        nonlocal heap
        sp = vm.reg_read(UC_X86_REG_ESP) + 4
        arg = word(sp)
        if pc == 0x4694b0:
            allocations.append(arg)
            result = heap
            heap += (arg + 15) & ~15
            assert heap < 0x3000000
        else:
            path = bytes(vm.mem_read(arg, 64)).split(b'\0')[0].decode().upper().replace('\\', '/')
            assert path.startswith('BALTAZAR/DATA/')
            asset = root / path
            if pc == 0x457630:
                result = asset.stat().st_size
            else:
                dest, count, offset = struct.unpack('<III', vm.mem_read(sp + 4, 12))
                assert count == asset.stat().st_size and offset == 0
                vm.mem_write(dest, asset.read_bytes())
                reads.append(asset.name)
                result = 1
        vm.reg_write(UC_X86_REG_EAX, result)

    for pc in (0x4694b0, 0x457630, 0x457420):
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)
    # The backdrop, mip and raster paths have separate pixel comparisons.
    for pc in (0x40cd60, 0x40ce00, 0x40ffe0, 0x447280, 0x4466d0, 0x40c720):
        cpu.mem_write(pc, b'\xc3')
    run(cpu, 0x446ca0, 2000, 2000, 11)
    cpu.mem_write(0x4be818, words(camera))
    cpu.mem_write(0x4be730, words(0))
    run(cpu, 0x402970)
    assert allocations == [11 * 32]
    models = word(0x4be570)
    run(cpu, 0x40ca60)
    assert reads == ['DEFAULT.PSQ', 'TEST.PFM', 'MENUCAR.PLC', 'MENUCAR.MSH', 'MENUCAR.TEX']
    pose = struct.unpack('<3d', cpu.mem_read(camera, 24))
    target = struct.unpack('<4i', cpu.mem_read(camera + 0x70, 16))
    zoom, = struct.unpack('<d', cpu.mem_read(camera + 0x30, 8))
    expected = [[*pose, *target, word(camera + 0x9c), zoom]]
    objects, meshes = word(0x63c5dc), word(0x4be5f4)
    for i in range(11):
        obj, *fields = struct.unpack('<I7i', cpu.mem_read(models + 32 * i, 32))
        radius, = struct.unpack('<H', cpu.mem_read(obj + 34, 2))
        expected.append([(obj - objects) // 42, word(obj + 4) - meshes, radius, *fields])
    slots = []
    for car in range(-1, 12):
        run(cpu, 0x40c5a0, car, 30, 0, 0x3ff00000, 160, 100)
        slots.append((word(word(0x63c5cc)) - objects) // 42)
    return [*expected, slots]


if __name__ == '__main__':
    expected = reference()
    result = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--menu-scene'], text=True)
    for want, line in zip(expected * 3, result.splitlines(), strict=True):
        got = list(map(int, line.split()))
        assert got == want, (want, got)
    print('Matched camera, 11 model descriptors and 13 car lookups across three engine lifecycles')
