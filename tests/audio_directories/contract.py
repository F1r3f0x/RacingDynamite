"""Compare the sample directory walk, numeric prefixes, dispatch and handle lifetime."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, STACK, digest, execute, read_word, row, words

GROUP, LOAD_BANK = 0x458e00, 0x459140
GROUP_SHA = '71a02956737f12f0658f713c7f8dce6a6ba73e7356edf34d4efef80d1bd4bba4'
BANK_SHA = '85b40b330460d4ae00783e470be3e6407edc119f4625a797c0448f32c755c0f4'
BANKS, SEARCH, XI, RAW, PAT, WAV = 0x50f528, 0x4ba9dc, 0x4ba9c0, 0x4ba9c4, 0x4ba9cc, 0x4ba9d4
PAGE, BANK, LIST, SAMPLE = 0x710000, 0x710200, 0x710500, 0x710600
FIRST, NEXT, CLOSE, UPPER, FREE = 0x46a1b0, 0x46a300, 0x46a440, 0x478a40, 0x4693b0
LOADERS = {0x4587d0: 'Wav', 0x4582b0: 'Pat', 0x4586a0: 'Raw', 0x4584d0: 'Xi'}
EXTENSIONS = b'.XI\0.RW8\0\0\0\0.PAT\0\0\0\0.WAV\0\0\0\0\\*.*\0\0\0\0'


def string(uc, address):
    return bytes(uc.mem_read(address, 256)).split(b'\0', 1)[0]


class GroupOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, GROUP, 832, GROUP_SHA, LOAD_BANK, 0x4592da, 481, BANK_SHA)
        assert self.image[XI - BASE:XI - BASE + len(EXTENSIONS)] == EXTENSIONS
        assert self.image[BANKS - BASE:BANKS - BASE + 32] == bytes(32)
        self.targets = dict(__findfirst=FIRST, __findnext=NEXT, __findclose=CLOSE, __strupr=UPPER,
                            _Audio_FreeSampleBankGroup=0x458d20)
        self.targets.update({'_Audio_Load' + name + 'Sample': address for address, name in LOADERS.items()})
        self.bindings = dict(_g_soundSearchAll=SEARCH, _g_soundExtensionWav=WAV, _g_soundExtensionPat=PAT,
                             _g_soundExtensionRw8=RAW, _g_soundExtensionXi=XI)

    def observe(self, code, mode, name='12-car.wAv', bank=1, group=2, status=1):
        caller = mode.startswith('bank')
        args = (PAGE, bank) if caller else (PAGE, bank, group)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, 4096)
        base = {'trailing': b'x.y\\', 'empty': b'', 'preceding': b''}.get(mode, b'folder')
        if mode == 'preceding':
            e.mem_write(STACK - 1024, b'\\' * 1024)
        e.mem_write(PAGE, base + b'\0')
        if mode in ('occupied', 'invalid', 'snapshot'):
            e.mem_write(BANKS + 4, words(BANK))
            e.mem_write(BANK + 8, words(LIST))
            e.mem_write(LIST, words(SAMPLE))
            e.mem_write(LIST + 60, words(SAMPLE + 100))
        entries = [(name, 0)]
        if mode == 'missing':
            entries = []
        elif mode == 'filter':
            entries = [('1.wav', a) for a in (2, 4, 16, 18, 1, 32)] + [
                ('dot.3.XI', 0), ('.', 16), ('', 0), ('0', 0), ('12.a.wav', 0),
                ('12.wav1', 0), ('003xyz.Rw8', 0), ('14.paT', 0), ('15.xi', 0)]
        elif mode == 'failed':
            entries.append(('3.wav', 0))
        elif mode == 'rename':
            entries = [('12.WAV', 0), ('13.snd', 0)]
        trace, events, loads = [], [], []
        scans = {}
        child_status = status

        def record(uc, dest, entry):
            filename, flags = entry
            uc.mem_write(dest, words(flags) + bytes(16) + filename.encode('ascii') + b'\0')

        def service(uc, address, size, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            arg = read_word(uc, sp + 4)
            result = 0
            if address == FIRST:
                path = string(uc, arg).decode('ascii')
                outer = caller and not scans
                files = [('2-a', 16)] if outer else list(entries)
                handle = 31 if outer else 0 if mode == 'zero' else 7
                result = handle if files else -1
                if files:
                    scans[handle] = files
                    record(uc, read_word(uc, sp + 8), files.pop(0))
                event = ('first', path, result)
            elif address == NEXT:
                event = ('next', arg)
                if scans[arg]:
                    record(uc, read_word(uc, sp + 8), scans[arg].pop(0))
                else:
                    result = -1
            elif address == CLOSE:
                event = ('close', arg)
                scans.pop(arg, None)
                result = -1
            elif address == UPPER:
                text = string(uc, arg)
                event = ('upper', text.decode('ascii'))
                uc.mem_write(arg, text.upper() + b'\0')
                if mode == 'rename':
                    uc.mem_write(WAV, b'.SND\0')
                result = arg
            elif address == FREE:
                event = ('free', arg)
                if mode == 'snapshot':
                    uc.mem_write(SEARCH, b'xxxx')
                    uc.mem_write(PAGE, b'new\0')
            else:
                params = struct.unpack('<III', uc.mem_read(sp + 8, 12))
                event = (LOADERS[address], string(uc, arg).decode('ascii'), *params)
                loads.append(event)
                result = child_status
            trace.append(event)
            events.append(event)
            uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

        def access(uc, kind, address, size, value, op):
            if PAGE <= address < PAGE + 4096 or BANKS <= address < BANKS + 32 or XI <= address < SEARCH + 8:
                if op == 'read':
                    value = int.from_bytes(uc.mem_read(address, size), 'little')
                trace.append((op, address, size, value & ((1 << (8 * size)) - 1)))

        for address in (FIRST, NEXT, CLOSE, UPPER, FREE, *LOADERS):
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        entry = LOAD_BANK if caller else CANDIDATE if code is not None else GROUP
        faults = execute(e, entry, args)
        assert not faults
        result = e.reg_read(UC_X86_REG_EAX)
        if code is None:
            if mode == 'invalid':
                assert not events and result == 0
            elif mode == 'missing':
                assert events == [('first', 'folder\\*.*', -1), ('close', 0xffffffff)] and result == 1
            elif mode == 'failed':
                assert result == 0 and len(loads) == 1 and 7 in scans and events[-1] == loads[0]
            else:
                assert result == 1
                if mode == 'filter':
                    assert [(x[0], x[-1]) for x in loads] == [('Wav', 1), ('Wav', 1), ('Raw', 3),
                                                              ('Pat', 14), ('Xi', 15)]
                elif mode == 'snapshot':
                    assert events[3] == ('first', 'new\\*.*', 7)
                elif mode == 'occupied':
                    assert events[:3] == [('free', SAMPLE), ('free', SAMPLE + 100), ('free', LIST)]
                    assert not read_word(e, BANK + 8)
                elif mode == 'rename':
                    assert loads == [('Wav', 'folder\\13.snd', 1, 2, 13)]
                elif mode == 'prefix':
                    assert loads[0][-1] == (int(name.split('.')[0]) & 0xffffffff)
                elif caller:
                    assert loads == [('Wav', 'folder\\2-a\\12-car.wAv', 1, 2, 12)]
                    assert list(scans) == ([] if status == 1 else [7])
                elif mode in ('empty', 'preceding'):
                    assert events[0][1] == ('\\*.*' if mode == 'empty' else '*.*')
        return dict(final=dict(result=result, events=events, handles=list(scans), banks=e.mem_read(BANKS, 32).hex(),
                               arena=digest(e.mem_read(PAGE, 4096)), text=e.mem_read(XI, len(EXTENSIONS)).hex()),
                    accesses=trace)

    def compare(self, variants):
        cases = [(mode,) for mode in ('normal', 'filter', 'zero', 'trailing', 'missing', 'occupied',
                                       'snapshot', 'rename', 'empty', 'preceding', 'bank')]
        cases += [('bank-fail', '12-car.wAv', 1, 2, 0)]
        cases += [('invalid', '3.wav', b, g) for b, g in ((-1, 2), (8, 2), (1, -1), (1, 128))]
        cases += [('prefix', str(n) + '.RW8', 7, 127) for n in (0, 15, 16, 4294967295, 4294967308)]
        cases += [('failed', '12.' + ext, 1, 2, status)
                  for ext in ('wav', 'pat', 'rw8', 'xi') for status in (0, 2, -1)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]


MENU, BANK_PATH = 0x403bc0, 0x47e964
MENU_SHA = 'aa4666d92a5f2b44d59bbd75c5ebe417dd43118e7f461b85c07fca5713067b08'


class BankOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, LOAD_BANK, 481, BANK_SHA, MENU, 0x403d1a, 382, MENU_SHA)
        assert self.image[SEARCH - BASE:SEARCH - BASE + 5] == b'\\*.*\0'
        assert self.image[BANK_PATH - BASE:BANK_PATH - BASE + 21] == b'baltazar\\data\\sound\\\0'
        assert self.image[0xba7a4:0xba7a8] == words(-1)
        self.targets = dict(__findfirst=FIRST, __findnext=NEXT, __findclose=CLOSE,
                            _Audio_FreeSampleBank=0x458cb0, _Audio_LoadSampleGroup=GROUP)
        self.bindings = {'_g_soundSearchAll': SEARCH}

    def observe(self, code, mode, bank=1):
        caller = mode == 'menu'
        args = () if caller else (PAGE, bank)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, 4096)
        if caller:
            e.mem_write(0x4bad4c, words(1))
        if mode == 'preceding':
            e.mem_write(STACK - 1024, b'\\' * 1024)
        base = {'trailing': b'x.y\\', 'empty': b'', 'preceding': b''}.get(mode, b'sounds')
        e.mem_write(PAGE, base + b'\0')
        if mode in ('occupied', 'invalid', 'snapshot'):
            e.mem_write(BANKS + 4, words(BANK))
            e.mem_write(BANK + 8, words(LIST))
            e.mem_write(LIST, words(SAMPLE))
        files = [('12-cars', 16)]
        if mode == 'missing':
            files = []
        elif mode == 'filter':
            files = [('.', 16), ('..', 16), ('.hide', 16), ('13.WAV', 32), ('engine', 16),
                     ('00025xx', 18), ('4294967308', 20), ('999', 16), ('-3', 16)]
        trace, events, groups = [], [], []
        handle = 0 if mode == 'zero' else 9

        def service(uc, address, size, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            arg = read_word(uc, sp + 4)
            result = 0
            if address in (FIRST, NEXT):
                if address == FIRST:
                    result = handle if files else -1
                    event = ('first', string(uc, arg).decode('ascii'), result)
                else:
                    event = ('next', arg)
                    assert arg == handle
                    result = 0 if files else -1
                if files:
                    name, flags = files.pop(0)
                    uc.mem_write(read_word(uc, sp + 8), words(flags) + bytes(16) + name.encode('ascii') + b'\0')
            elif address == CLOSE:
                event = ('close', arg)
                result = -1
            elif address == FREE:
                event = ('free', arg)
                if mode == 'snapshot':
                    uc.mem_write(SEARCH, b'xxxx')
                    uc.mem_write(PAGE, b'new\0')
            else:
                dest, index = struct.unpack('<II', uc.mem_read(sp + 8, 8))
                event = ('group', string(uc, arg).decode('ascii'), dest, index)
                groups.append(event)
                result = int(mode != 'filter')
            trace.append(event)
            events.append(event)
            uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

        def access(uc, kind, address, size, value, op):
            if (PAGE <= address < PAGE + 4096 or BANKS <= address < BANKS + 32
                    or SEARCH <= address < SEARCH + 8 or BANK_PATH <= address < BANK_PATH + 21):
                if op == 'read':
                    value = int.from_bytes(uc.mem_read(address, size), 'little')
                trace.append((op, address, size, value & ((1 << (8 * size)) - 1)))

        for address in (FIRST, NEXT, CLOSE, FREE, GROUP):
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        entry = MENU if caller else CANDIDATE if code is not None else LOAD_BANK
        faults = execute(e, entry, args)
        assert not faults
        result = None if caller else e.reg_read(UC_X86_REG_EAX)
        menu = [read_word(e, addr) for addr in (0x50ed40, 0x4be5f0, 0x4be874, 0x4be590)]
        if code is None:
            if mode == 'invalid':
                assert result == 0 and not events
            elif caller:
                assert menu == [1, 1, 1, 65535]
                assert groups == [('group', 'baltazar\\data\\sound\\12-cars', 0, 12)]
            else:
                assert result == 1 and events[-1] == ('close', 0xffffffff if mode == 'missing' else handle)
                if mode == 'filter':
                    assert [t[-1] for t in groups] == [0, 25, 12, 999, 0]
                elif mode == 'snapshot':
                    assert events[3] == ('first', 'new\\*.*', handle)
                elif mode == 'occupied':
                    assert events[:3] == [('free', SAMPLE), ('free', LIST), ('free', BANK)]
                    assert read_word(e, BANKS + 4) == 0
                elif mode in ('empty', 'preceding'):
                    assert events[0][1] == ('\\*.*' if mode == 'empty' else '*.*')
        return dict(final=dict(result=result, events=events, menu=menu, banks=e.mem_read(BANKS, 32).hex(),
                               arena=digest(e.mem_read(PAGE, 4096)), text=e.mem_read(SEARCH, 8).hex()),
                    accesses=trace)

    def compare(self, variants):
        cases = [(mode,) for mode in ('normal', 'filter', 'zero', 'trailing', 'missing', 'occupied',
                                       'snapshot', 'empty', 'preceding', 'menu')]
        cases += [('invalid', -1), ('invalid', 8), ('last', 7), ('first', 0)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
