"""Compare keyboard motion, action edges, manual gear changes and the control call."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG, UC_X86_REG_FP7)

from font_scan.contract import FTOL, locked_conversion
from table_init.contract import BASE, STACK, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

ENTRY, DISPATCH, HELD, SIGN, SINK, SELECT = 0x421bc0, 0x420e60, 0x456070, 0x4461d0, 0x442030, 0x444e20
INDEX, PLAYERS, RACERS, ROAD, KEYS = 0x5285c0, 0x552ffc, 0x5daffc, 0x552f60, 0x50de60
BIAS, EARLY = 0x479a30, 0x479a38
HEAP, PLAY, CAR, TRACK, END = 0x700000, 0x7000fc, 0x701000, 0x71a000, 0x71b000


class Vehicle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, ENTRY, 1766, 'e158b645d90ac33ff6126f7f64e450be0dc4f171b9f2a69778d7ccf235a2e762',
                         DISPATCH, 0x420e88, 65, '11117019f4090d79980c6c485abc0fcb7ba801ce45f2d798000f35b063151424')
        self.targets = dict(_Input_ReadHeldNative=HELD, _Math_SignDouble=SIGN, _Race_ApplyVehicleControlSink=SINK,
                            _Race_SelectAutomaticGear=SELECT, __ftol=FTOL)
        self.bindings = dict(_g_ActiveVehicleIndex=INDEX, _g_pGamePlayers=PLAYERS, _g_pGameRacerStates=RACERS,
                             _g_pTrackRoadSequence=ROAD, _g_inputVehicleHeadingBias=BIAS, _g_inputVehicleEarlyTime=EARLY)
        self.runtime = locked_conversion(root, self.image)
        assert self.image[BIAS-BASE:EARLY-BASE+8] == struct.pack('<dd', 1.5707963267949, 0.25)
        assert digest(self.image[HELD-BASE:HELD-BASE+15]) == '4be4b0c8433812e5d7a3abe390a16531f5998e56ae6a2e26b95da51a0eba564a'
        assert digest(self.image[SIGN-BASE:SIGN-BASE+71]) == '9dde5be66d57a060e5fe440911e09ca96d4384f4917e5b3626cf5821b5b89772'

    def observe(self, code, mode, mask, device=0, node=1, gear=1, turn=-13, clock=0.0, cw=0x37f):
        e = self.mapped((), code)
        e.reg_write(UC_X86_REG_FPCW, cw)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        if mode == 'stack':
            e.reg_write(UC_X86_REG_FP7, (0xa000000000000000, 0x4001))
            e.reg_write(UC_X86_REG_FPSW, 0x3800)
            e.reg_write(UC_X86_REG_FPTAG, 0x3fff)
        e.mem_map(HEAP, END-HEAP)
        e.mem_write(INDEX, words(1))
        e.mem_write(PLAYERS, words(PLAY))
        e.mem_write(RACERS, words(CAR))
        e.mem_write(ROAD, words(TRACK))
        e.mem_write(TRACK+4, struct.pack('<d', -0.125))
        e.mem_write(TRACK+16, struct.pack('<d', 1.75))
        e.mem_write(TRACK+28, struct.pack('<d', 2.5))
        e.mem_write(TRACK+40, struct.pack('<d', -3.5))
        e.mem_write(KEYS, bytes(256))
        for i in range(8):
            if mask & (1 << i):
                e.mem_write(KEYS+20+i, bytes([2 if mode == 'noncanonical' else 1]))
        for i in (1, 2):
            p, r = PLAY+i*76, CAR+i*0x484c
            e.mem_write(p+8, words(device, mode == 'automatic-gear'))
            e.mem_write(p+24, words(mode == 'auto'))
            e.mem_write(p+28, bytes(range(20, 28)))
            e.mem_write(p+40, words(24 if mode == 'latched' else 117))
            e.mem_write(r+0x364, words(node))
            e.mem_write(r+0x27c, words(gear))
            e.mem_write(r+0x9a4, words(turn))
            e.mem_write(r+0x344, words(-0x80000000))
            e.mem_write(r+0x3a4, struct.pack('<d', clock))
            e.mem_write(r+0x558, words(mode == 'reverse'))
            e.mem_write(r+0x5a4, words(mode == 'release'))
            if mode.startswith('block'):
                e.mem_write(r+int(mode[5:], 16), words(1))
            if mode == 'duplicate':
                e.mem_write(p+29, bytes([20]))
        if mode in ('player', 'racer', 'road'):
            e.mem_write(dict(player=PLAYERS, racer=RACERS, road=ROAD)[mode], words(0))
        events, calls = [], []
        reads = 0

        def external(uc, pc, size, data):
            nonlocal reads
            sp = uc.reg_read(UC_X86_REG_ESP)
            n = {HELD: 1, SIGN: 2, SELECT: 1, SINK: 4}[pc]
            args = tuple(read_word(uc, sp + 4 + j*4) for j in range(n))
            # Deeper engine code can read an alias of the caller's scratch.
            depth = STACK-sp if pc == SINK else None
            calls.append((pc, args, depth))
            events.append(('call', pc, args, depth))
            if pc == HELD:
                reads += 1
                if mode == 'switch' and reads == 3:
                    uc.mem_write(INDEX, words(2))
                if mode == 'release-key' and reads == 4:
                    uc.mem_write(KEYS+20, b'\0')
            elif pc == SIGN and mode == 'decay':
                uc.mem_write(INDEX, words(2))
            elif pc in (SINK, SELECT):
                if mode == 'move':
                    uc.mem_write(INDEX, words(2))
                    uc.mem_write(CAR+2*0x484c+0x52c, words(33))
                if mode == 'gear':
                    uc.mem_write(PLAY+76+32, bytes([25]))
                uc.reg_write(UC_X86_REG_EAX, 0x23456789)
                uc.reg_write(UC_X86_REG_ECX, 0xaaaaaaaa)
                uc.reg_write(UC_X86_REG_EDX, 0xbbbbbbbb)

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            events.append((op, address, size, value & ((1 << (size*8))-1)))

        for pc in (HELD, SIGN, SINK, SELECT):
            if pc in (SINK, SELECT):
                e.mem_write(pc, b'\xc3')
            e.hook_add(UC_HOOK_CODE, external, begin=pc, end=pc)
        for hook, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
            e.hook_add(hook, access, op, begin=BASE, end=END-1)
        faults = execute(e, ENTRY if code is None else CANDIDATE)
        if mode == 'stack':
            assert e.reg_read(UC_X86_REG_FP7) == (0xa000000000000000, 0x4001)
        if code is None:
            assert bool(faults) == (mode in ('player', 'racer', 'road'))
            if not faults:
                controls = [(a, depth) for pc, a, depth in calls if pc == SINK]
                assert len(controls) == (device == 0)
                if not device:
                    a, depth = controls[0]
                    assert depth == 44
                    if mode == 'chord':
                        assert a == (100 if mask & 4 else 0, 100 if mask & 8 else 0,
                                     100 if mask & 2 else 0xffffff9c if mask & 1 else 0,
                                     2 if mask & 64 else 0)
                    if mode == 'time':
                        assert a[3] == (1 if clock >= 0.25 else 2)
                r = CAR+read_word(e, INDEX)*0x484c
                assert read_word(e, r+0x530) == read_word(e, r+0x52c)
        return dict(final=dict(calls=calls, faults=faults, heap=digest(e.mem_read(HEAP, END-HEAP)),
                               shared=digest(e.mem_read(0x490000, 0x1b0000)),
                               control=e.reg_read(UC_X86_REG_FPCW), status=e.reg_read(UC_X86_REG_FPSW),
                               tags=e.reg_read(UC_X86_REG_FPTAG)),
                    accesses=events)

    def compare(self, variants):
        cases = [('chord', mask) for mask in range(256)]
        cases.extend(('device', mask, dev, 1, gear) for mask in (0, 16, 32, 48) for dev in (-1, 1, 3)
                     for gear in (-1, 0, 1, 2, 3))
        cases.extend(('time', 65, 0, node, 1, 0, clock) for node in (-2147483648, -1, 0, 1)
                     for clock in (-0.5, 0.24999999999999997, 0.25, float('nan')))
        cases.extend(('turn', 0, 0, 1, 1, turn, 0, cw) for turn in (0, 1, -1, 2147483647, -2147483648)
                     for cw in (0x37f, 0x27f, 0x77f, 0xb7f, 0xf7f))
        cases.extend((m, mask) for m in ('stack', 'auto', 'reverse', 'noncanonical', 'latched', 'automatic-gear',
                                         'duplicate', 'move', 'switch', 'gear', 'release', 'release-key',
                                         'block354', 'block35c', 'block358', 'block530', 'block53c')
                     for mask in (0, 0x51, 0xff))
        cases.extend([('player', 0), ('racer', 0), ('road', 1), ('decay', 0)])
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
