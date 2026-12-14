"""Stage-two sample groups, engine curves, error exits and spatial voice publication."""
import hashlib
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)

from font_scan.contract import FTOL, locked_conversion
from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

ENTRY, STAGE = 0x41f9b0, 0x418be0
INIT, LOG, EXIT, FORMAT, LOAD = 0x4577a0, 0x45b5c0, 0x4697e0, 0x4695c0, 0x458e00
FILE, FREE, REQUEST, VOLUME, PLAY = 0x4574a0, 0x45b000, 0x457980, 0x457ae0, 0x43e710
CHANNELS, VOICES, LEVEL, CONFIG, MODE = 0x527f20, 0x54f958, 0x601668, 0x5530d0, 0x553068
TRACK, SPATIAL, OPTIONAL, COUNT = 0x553790, 0x5532d0, 0x603ad8, 0x6192f0
PLAYERS, RACERS, GENERAL, PREFIX, NAMES = 0x552ffc, 0x5daffc, 0x497290, 0x494a30, 0x494a70
PEOPLE, CURVES, CARS, OTHER, END = 0x700100, 0x701000, 0x702000, 0x712000, 0x722000

LITERALS = {
    '??_C@_0BO@HIED@Error?5while?5initiating?5sound?6?$AA@': 0x4990c4,
    '??_C@_0BL@JIOB@Error?5while?5loading?5sound?6?$AA@': 0x499098,
    '??_C@_0BI@KCPK@Error?5while?5loading?5?$CFs?6?$AA@': 0x498a3c,
    '??_C@_0N@MMGB@?$CFsSOUND?2ROLL?$AA@': 0x4990b4,
    '??_C@_0N@LJNB@?$CFsSOUND?2SKID?$AA@': 0x499088,
    '??_C@_0N@LMBC@?$CFsSOUND?2COLL?$AA@': 0x499078,
    '??_C@_0O@OJOG@?$CFsSOUND?2BOOST?$AA@': 0x499068,
    '??_C@_0M@FHFF@?$CFsSOUND?2DIV?$AA@': 0x49905c,
    '??_C@_0P@JCBI@LEVELS?2?$CFsSOUND?$AA@': 0x49904c,
    '??_C@_0L@OPJ@?$CFs?$CFs?2SOUND?$AA@': 0x499040,
    '??_C@_0BG@MELC@?$CFs?$CFs?2SOUND?2ENGINE?4INF?$AA@': 0x499028,
}


def string(uc, pointer):
    return bytes(uc.mem_read(pointer, 100)).split(b'\0', 1)[0]


class Sound(OriginalImage):
    def __init__(self, root):
        super().__init__(root, ENTRY, 1193, '156c2f7219d0bed00311bda04ae29a01d7fef85dcebb1cc0323c144c1b1a1fa5',
                         STAGE, 0x418c21, 96, '0e262c486030b369fec444623715996f812baa919ef15c119f30bde95d145ead')
        self.runtime = locked_conversion(root, self.image)
        self.targets = dict(_Audio_InitSoundSystem=INIT, _Log_Printf=LOG, _exit=EXIT, _sprintf=FORMAT,
                            _Audio_LoadSampleGroup=LOAD, _File_LoadToMemory=FILE, _Mem_Free=FREE,
                            _Audio_InitSoundRequest=REQUEST, _Audio_SetMasterVolume=VOLUME,
                            _Race_PlaySpatialSound=PLAY, __ftol=FTOL)
        self.bindings = dict(LITERALS, _g_raceSetting527F20=CHANNELS, _g_raceSetting54F958=VOICES,
                             _g_raceSetting601668=LEVEL, _g_raceSoundInit5530D0=CONFIG,
                             _g_raceOrderingModeFlag553068=MODE, _g_variable553790=TRACK,
                             _g_raceSpatialSoundRequest=SPATIAL, _g_raceOptionalVoice603AD8=OPTIONAL,
                             _g_NumRacers=COUNT, _g_pGamePlayers=PLAYERS, _g_pGameRacerStates=RACERS,
                             _g_raceGeneralAssetDirectory=GENERAL, _g_raceAssetDirectories=PREFIX,
                             _g_raceCarDirectories494A70=NAMES)

    def observe(self, code, mode, count=2, value=1, x=-123.875, z=456.75, cw=0x37f):
        e = self.mapped((), code)
        e.mem_map(0x700000, END-0x700000)
        e.reg_write(UC_X86_REG_FPCW, cw)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for addr, n in ((CHANNELS, 3), (VOICES, 0x21fffe), (LEVEL, 0x81fc0102), (MODE, value),
                        (COUNT, count), (PLAYERS, PEOPLE), (RACERS, CARS), (OPTIONAL, -42)):
            e.mem_write(addr, words(n))
        e.mem_write(CONFIG, words(-2, -7, 0x47290000))
        e.mem_write(TRACK, b'CANADA\\\0')
        curves = bytes((i*43+i//200) & 255 for i in range(800))
        e.mem_write(CURVES, curves)
        for i in range(3):
            e.mem_write(PEOPLE+i*76, words((10, 0, 5)[i]))
            e.mem_write(PEOPLE+512+i*76, words(7))
            e.mem_write(CARS+i*0x484c+0x48, struct.pack('<dd', x, z))
            e.mem_write(OTHER+i*0x484c+0x48, struct.pack('<dd', z, x))

        events, calls = [], []
        groups = plays = files = 0
        path = None
        # Compress each ordered copy trace between service calls, including
        # the global racer-pointer reload for every byte of the four curves.
        stream = hashlib.sha256()
        accesses = 0

        def access(uc, what, addr, size, data, op):
            nonlocal accesses
            if op == 0:
                data = int.from_bytes(uc.mem_read(addr, size), 'little')
            stream.update(struct.pack('<BIBQ', op, addr, size, data & ((1 << (8*size))-1)))
            accesses += 1
            if mode == 'settings' and addr == CONFIG+4 and op:
                uc.mem_write(VOICES, words(9))
            if mode == 'redirect-copy' and addr == CARS+0x720 and op:
                uc.mem_write(RACERS, words(OTHER))

        def external(uc, pc, size, user):
            nonlocal path, groups, plays, files
            sp = uc.reg_read(UC_X86_REG_ESP)

            def arg(i):
                return read_word(uc, sp+4+4*i)

            result = 1
            args = (arg(0),)
            if pc == INIT:
                result = int(mode != 'init')
            elif pc == FORMAT:
                path = arg(0)
                pattern = string(uc, arg(1))
                args = tuple(arg(i) for i in range(1, 2+pattern.count(b'%s')))
                text = pattern % tuple(string(uc, p) for p in args[1:])
                assert len(text) < 100
                uc.mem_write(path, text+b'\0')
                result = len(text)
            elif pc in (LOAD, FILE):
                assert path == arg(0)
                args = (string(uc, path).decode(),)
                if pc == LOAD:
                    args += (arg(1), arg(2))
                    groups += 1
                    result = 0 if mode == 'group' and groups == value else -1
                    if groups == 7 and mode == 'player':
                        uc.mem_write(PLAYERS, words(PEOPLE+512))
                else:
                    files += 1
                    result = 0 if mode == 'file' and files == value else CURVES
            elif pc == FREE:
                args += (arg(1),)
                if mode == 'grow':
                    uc.mem_write(COUNT, words(3))
                elif mode == 'shrink':
                    uc.mem_write(COUNT, words(1))
            elif pc == REQUEST:
                uc.mem_write(arg(0), b'\xab'*32)
                if mode == 'volume':
                    uc.mem_write(LEVEL, words(-1))
            elif pc == VOLUME:
                result = 0
            elif pc == PLAY:
                args = tuple(arg(i) for i in range(9))
                plays += 1
                result = -1 if plays == 2 else 0x40100+plays
                if mode == 'redirect-play':
                    uc.mem_write(RACERS, words(OTHER if plays & 1 else CARS))
                elif mode == 'stop-play':
                    uc.mem_write(COUNT, words(0))
                    uc.mem_write(MODE, words(1))
            elif pc == LOG:
                args = (string(uc, arg(0)).decode(),)
                if arg(0) == 0x498a3c:
                    args += (string(uc, arg(1)).decode(),)
            elif pc == EXIT:
                uc.emu_stop()
            calls.append((pc, args, result))
            events.append((accesses, stream.hexdigest(), pc, args, result))
            uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
            uc.reg_write(UC_X86_REG_ECX, 0xaaaaaaaa)
            uc.reg_write(UC_X86_REG_EDX, 0xbbbbbbbb)

        for pc in self.targets.values():
            if pc != FTOL:
                e.mem_write(pc, b'\xc3')
                e.hook_add(UC_HOOK_CODE, external, begin=pc, end=pc)
        for hook, op in ((UC_HOOK_MEM_READ, 0), (UC_HOOK_MEM_WRITE, 1)):
            e.hook_add(hook, access, op, begin=0x490000, end=END-1)
        entry = ENTRY if code is None else CANDIDATE
        if mode in ('init', 'group', 'file'):
            e.emu_start(entry, 0, count=100000)
            assert e.reg_read(UC_X86_REG_EIP) == EXIT
            faults = []
        else:
            faults = execute(e, entry)
        events.append((accesses, stream.hexdigest()))
        if code is None:
            assert e.mem_read(CONFIG, 12) == words(10, 3, 0x4729fffe)
            if mode in ('init', 'group', 'file'):
                assert calls[-2][0] == LOG and calls[-1][:2] == (EXIT, (1,))
            else:
                assert not faults
                banks = [args for pc, args, result in calls if pc == LOAD]
                assert banks[:5] == [('GENERAL\\SOUND\\'+v, 0, i)
                                     for i, v in enumerate(('ROLL', 'SKID', 'COLL', 'BOOST', 'DIV'))]
                assert banks[5] == ('LEVELS\\CANADA\\SOUND', 1, 0)
                if files and mode != 'redirect-copy':
                    assert e.mem_read(CARS+0x658, 800) == curves
                if mode == 'player':
                    assert [args for pc, args, _ in calls if pc == FILE][0] == ('CARS\\VW\\SOUND\\ENGINE.INF',)
                if mode == 'normal':
                    assert plays == 4*max(count, 0)+(value == 1)
                    if count > 0:
                        assert read_word(e, CARS+0x650) == 0x40101 and read_word(e, CARS+0x654) == 0xffffffff
                        assert read_word(e, CARS+0x978) == 0x40103 and read_word(e, CARS+0x97c) == 0x40104
        return dict(final=dict(faults=faults, calls=calls, shared=digest(e.mem_read(0x490000, 0x1b0000)),
                               racers=digest(e.mem_read(0x700000, END-0x700000)), control=e.reg_read(UC_X86_REG_FPCW),
                               status=e.reg_read(UC_X86_REG_FPSW), tags=e.reg_read(UC_X86_REG_FPTAG)),
                    accesses=events)

    def compare(self, variants):
        cases = [('normal', count, mode) for count in (-1, 0, 1, 3) for mode in (-1, 0, 1, 2)]
        cases.extend(('group', 2, i) for i in range(1, 9))
        cases.extend([('init',), ('file', 2, 1), ('file', 2, 2)])
        cases.extend((mode, 1 if mode == 'grow' else 2, 0) for mode in
                     ('grow', 'shrink', 'redirect-copy', 'redirect-play', 'stop-play', 'player', 'volume', 'settings'))
        cases.extend(('coordinate', 1, 1, x, z, cw) for cw in (0x37f, 0x77f, 0xb7f, 0xf7f)
                     for x, z in ((-0.1, -0.0), (16777219.5, -2147483648.0), (float('inf'), float('nan')),
                                  (-5e35, 1e30)))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {name: self.observe(body, *args) for name, body in variants.items()}) for args in cases]
