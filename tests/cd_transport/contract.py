"""Replay authenticated CD-state roots with deterministic WinMM responses."""
from hashlib import sha256
import re
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_INVALID,
                     UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_WRITE)
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP
from port_records import read_rows
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, read_word, row, words
from windows_tracking import load_target

MCI_SLOT, MCI_FIRST, MCI_SECOND = 0x64c468, 0x760000, 0x760010
REPLY, COUNT, STARTS, LENGTHS = 0x50ef70, 0x50f070, 0x50f074, 0x50f2cc
MEDIA, CHANGED, FRAME, ELAPSED, CURRENT, PLAYING = 0x50ef4c, 0x50ef50, 0x50ef54, 0x50ef58, 0x50ef5c, 0x50ef60
RAW_LENGTH, POSITION_FIRST, POSITION_NEXT = 0x4ba7b4, 0x4ba7b8, 0x4ba800
MEDIA_COMMAND, LENGTH_COMMAND, POSITION_COMMAND, CURRENT_COMMAND, COUNT_COMMAND = (
    0x4ba8bc, 0x4ba8a4, 0x4ba88c, 0x4ba86c, 0x4ba914)
ATOI, ITOA, STRSTR, IS_PLAYING, PARSE, PACKED, SEEK = (
    0x46a0c0, 0x478850, 0x469ca0, 0x457b10, 0x4580e0, 0x458160, 0x457d60)
FUNCTIONS = {'Audio_SeekCDTrack': 0x57d30, 'Audio_CheckCDMediaPresent': 0x57b50, 'Audio_InitCDTracks': 0x57da0}
NAMES = dict(_Audio_SeekCDFrame=SEEK, _Audio_IsCDPlaying=IS_PLAYING, _Audio_ParseMSFFrames=PARSE,
             _Audio_ParseMSFPacked=PACKED, _atoi=ATOI, __itoa=ITOA)
DATA = {'__imp__mciSendStringA@16': MCI_SLOT, '_g_cdAudioReturnString': REPLY, '_g_cdTrackCount': COUNT,
        '_g_cdTrackStartFrames': STARTS, '_g_cdTrackLengths': LENGTHS, '_g_cdAudioMediaPresent': MEDIA,
        '_g_cdDiscChanged': CHANGED, '_g_cdCurrentFrame': FRAME, '_g_cdTrackElapsedFrames': ELAPSED,
        '_g_cdCurrentTrack': CURRENT, '_g_cdIsPlaying': PLAYING, '_g_cdLastLengthRaw': RAW_LENGTH,
        '_g_cdTrackPosCommandA': POSITION_FIRST, '_g_cdTrackPosCommandB': POSITION_NEXT,
        '_g_cdStatusMediaPresent': MEDIA_COMMAND, '_g_cdStatusLength': LENGTH_COMMAND,
        '_g_cdStatusPosition': POSITION_COMMAND, '_g_cdStatusCurrentTrack': CURRENT_COMMAND,
        '_g_cdStatusTrackCount': COUNT_COMMAND,
        '_g_cdTrackElapsedMinutes': 0x50ef64, '_g_cdTrackElapsedSeconds': 0x50ef65,
        '_g_cdTrackElapsedFramePart': 0x50ef66, '_g_cdTotalMinutes': 0x50ef67,
        '_g_cdTotalSeconds': 0x50ef68, '_g_cdTotalFramePart': 0x50ef69}


def string(engine, address, limit=256):
    data = bytearray()
    for offset in range(limit):
        value, = engine.mem_read(address + offset, 1)
        if value == 0:
            return bytes(data)
        data.append(value)
    raise ValueError('Fixture service received an unterminated value')


def observe(image, size, rva, code, case):
    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    uc.mem_map(BASE, size)
    uc.mem_write(BASE, image)
    uc.mem_map(MCI_FIRST, 4096)
    uc.mem_map(STACK & ~4095, 4096)
    uc.reg_write(UC_X86_REG_ESP, STACK)
    uc.reg_write(UC_X86_REG_EFLAGS, 0x202 | (0x400 if case.get('backward') else 0))
    uc.mem_write(STACK, words(STOP, case.get('track', 1)))
    uc.mem_write(MCI_SLOT, words(MCI_FIRST))
    uc.mem_write(COUNT, words(case.get('initial_count', 4)))
    uc.mem_write(STARTS, words(7, 150, 600, 0x7fffffff, 0x80000000))
    uc.mem_write(MEDIA, words(8, 9, case.get('frame', 11), 12, 13, 14))
    uc.mem_write(RAW_LENGTH, words(case.get('initial_raw', -444)))
    for reg, value in zip(PRESERVED, VALUES):
        uc.reg_write(reg, value)
    if code:
        uc.mem_map(CANDIDATE, 4096)
        uc.mem_write(CANDIDATE, code)
    trace, faults = [], []
    command_counter = 0
    next_elapsed = None
    watched = ((MCI_SLOT, 4), (MEDIA, 30), (COUNT, 1600), (RAW_LENGTH, 156))
    watched_with_reply = (*watched, (REPLY, 256))

    def mci(engine, address, _length, _data):
        nonlocal command_counter
        sp = engine.reg_read(UC_X86_REG_ESP)
        command, reply_pointer, limit, callback = [read_word(engine, sp + 4 * i) for i in range(1, 5)]
        assert reply_pointer == REPLY and limit == 256 and callback == 0
        command_text = string(engine, command).decode('latin-1')
        command_counter += 1
        status = 277 if case.get('fail') == command_counter else 0
        fixture_count = str(case.get('count', 4))
        by_command = {
            'status cdaudio media present': 'false' if case.get('false_text') else 'true',
            'status cdaudio length': case.get('length', '03:14:02'),
            'status cdaudio position': case.get('position', '01:00:01'),
            'status cdaudio current track': str(case.get('current', 2)),
            'status cdaudio mode': 'stopped' if case.get('stopped') else 'playing',
            'status cdaudio number of tracks': fixture_count,
        }
        text = by_command.get(command_text)
        if text is None:
            if command_text.startswith('status cdaudio position track '):
                track = int(command_text[30:])
                text = f'{(track & 255) // 3:02}:55:04'
            elif command_text.startswith('seek cdaudio'):
                text = 'ok'
            else:
                raise ValueError(f'Unknown CD request {command_text!r}')
        trace.append(('mci', address, command, command_text, status, text))
        if not status:
            engine.mem_write(REPLY, text.encode() + b'\0')
        if case.get('swap_import') and command_counter == 1:
            engine.mem_write(MCI_SLOT, words(MCI_SECOND))
        if case.get('rewrite_current') and command_text == 'status cdaudio mode':
            engine.mem_write(CURRENT, words(-4))
        if case.get('change_frame') and 'position track' in command_text:
            engine.mem_write(FRAME, words(case['change_frame']))
        if case.get('live_count') is not None and command_text == 'status cdaudio position track 2':
            engine.mem_write(COUNT, words(case['live_count']))
        engine.reg_write(UC_X86_REG_EAX, status)

    def crt(engine, address, _length, _data):
        sp = engine.reg_read(UC_X86_REG_ESP)
        arg1, arg2, arg3 = [read_word(engine, sp + 4 * i) for i in range(1, 4)]
        if address == ATOI:
            if not REPLY <= arg1 < REPLY + 256:
                raise ValueError('atoi must read the active response')
            match = re.match(rb'\s*[+-]?\d+', string(engine, arg1))
            result = int(match[0]) if match else 0
            trace.append(('atoi', arg1, result))
        elif address == ITOA:
            assert arg3 == 10
            signed, = struct.unpack('<i', words(arg1))
            engine.mem_write(arg2, str(signed).encode() + b'\0')
            trace.append(('itoa', signed, arg2, arg3))
            result = arg2
        else:
            found = string(engine, arg1).find(string(engine, arg2))
            result = arg1 + found if found >= 0 else 0
        engine.reg_write(UC_X86_REG_EAX, result & 0xffffffff)

    def apply_live_elapsed(engine, _address, _length, _data):
        nonlocal next_elapsed
        if next_elapsed is not None:
            engine.mem_write(ELAPSED, words(next_elapsed))
            next_elapsed = None

    def access(engine, _kind, addr, length, value, op):
        nonlocal next_elapsed
        if op == 'w' and case.get('live_elapsed') and addr in (0x50ef64, 0x50ef65):
            next_elapsed = {0x50ef64: 4501, 0x50ef65: 4502}[addr]
        if any(base <= addr < base + extent for base, extent in watched_with_reply):
            if op == 'r':
                value = int.from_bytes(engine.mem_read(addr, length), 'little')
            trace.append((op, addr, length, value))

    def invalid(_engine, kind, addr, length, _value, _data):
        faults.append((kind, addr, length))
        return False

    for address in (MCI_FIRST, MCI_SECOND):
        uc.mem_write(address, b'\xc2\x10\x00')
        uc.hook_add(UC_HOOK_CODE, mci, begin=address, end=address)
    for address in (ATOI, ITOA, STRSTR):
        uc.mem_write(address, b'\xc3')
        uc.hook_add(UC_HOOK_CODE, crt, begin=address, end=address)
    if case.get('live_elapsed'):
        uc.hook_add(UC_HOOK_CODE, apply_live_elapsed)
    if case.get('protect_count'):
        uc.mem_protect(COUNT & ~4095, 4096, UC_PROT_WRITE)
    uc.hook_add(UC_HOOK_MEM_READ, access, 'r')
    uc.hook_add(UC_HOOK_MEM_WRITE, access, 'w')
    uc.hook_add(UC_HOOK_MEM_INVALID, invalid)
    try:
        uc.emu_start(CANDIDATE if code else BASE + rva, STOP, count=100000)
    except UcError:
        if not faults:
            raise
    success = uc.reg_read(UC_X86_REG_EIP) == STOP
    if success:
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
    elif not faults:
        raise ValueError(f'Instruction budget exceeded in {case}')
    return {'return': uc.reg_read(UC_X86_REG_EAX) if success else None, 'faults': faults,
            'bytes': [sha256(uc.mem_read(addr, length)).hexdigest() for addr, length in watched_with_reply],
            'df': uc.reg_read(UC_X86_REG_EFLAGS) & 0x400}, trace


CASES = {
    'Audio_SeekCDTrack': [{'track': n} for n in (-1, 0, 1, 3, 4, 5)] +
        [{'track': 2, 'fail': 1}, {'track': 150, 'initial_count': 150},
         {'track': 0x7fffffff, 'initial_count': 0x7fffffff},
         {'track': 0x18000000, 'initial_count': 0x18000000}, {'track': 0, 'protect_count': True},
         {'track': 1, 'protect_count': True}],
    'Audio_CheckCDMediaPresent': [{}, {'false_text': True}, {'initial_raw': 3}, {'stopped': True},
        {'position': '00:00:00'}, {'current': -4}, {'current': 12345}, {'swap_import': True},
        {'rewrite_current': True}, {'change_frame': 0x80000000}, {'live_elapsed': True}] +
        [{'fail': n} for n in range(1, 7)],
    'Audio_InitCDTracks': [{'count': n} for n in (-4, 0, 1, 4, 149, 150, 151)] +
        [{'fail': n} for n in range(1, 8)] +
        [{'live_count': 2}, {'live_count': -1}, {'count': 2, 'live_count': 5}, {'swap_import': True}],
}


CALLS = {
    'Audio_SeekCDTrack': ('_Audio_SeekCDFrame',),
    'Audio_CheckCDMediaPresent': ('_Audio_IsCDPlaying', '_Audio_ParseMSFFrames',
                                  '_Audio_ParseMSFPacked', '_atoi', '__itoa'),
    'Audio_InitCDTracks': ('_Audio_ParseMSFFrames', '_atoi', '__itoa'),
}
GLOBALS = {
    'Audio_SeekCDTrack': ('_g_cdTrackCount', '_g_cdTrackStartFrames'),
    'Audio_CheckCDMediaPresent': (
        '__imp__mciSendStringA@16', '_g_cdAudioReturnString', '_g_cdAudioMediaPresent',
        '_g_cdDiscChanged', '_g_cdCurrentFrame', '_g_cdTrackElapsedFrames', '_g_cdCurrentTrack',
        '_g_cdIsPlaying', '_g_cdLastLengthRaw', '_g_cdTrackPosCommandA', '_g_cdStatusMediaPresent',
        '_g_cdStatusLength', '_g_cdStatusPosition', '_g_cdStatusCurrentTrack', '_g_cdTrackElapsedMinutes',
        '_g_cdTrackElapsedSeconds', '_g_cdTrackElapsedFramePart', '_g_cdTotalMinutes',
        '_g_cdTotalSeconds', '_g_cdTotalFramePart',
    ),
    'Audio_InitCDTracks': (
        '__imp__mciSendStringA@16', '_g_cdAudioReturnString', '_g_cdTrackCount', '_g_cdTrackStartFrames',
        '_g_cdTrackLengths', '_g_cdTrackPosCommandB', '_g_cdStatusLength', '_g_cdStatusTrackCount',
    ),
}


class CdOracle:
    def __init__(self, root, name):
        self.name = name
        self.rva = FUNCTIONS[name]
        self.targets = {symbol: NAMES[symbol] for symbol in CALLS[name]}
        self.data_targets = {symbol: DATA[symbol] for symbol in GLOBALS[name]}
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        self.image = pe.get_memory_mapped_image()
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        original_import, = [entry for dll in pe.DIRECTORY_ENTRY_IMPORT for entry in dll.imports
                            if entry.name == b'mciSendStringA']
        assert original_import.address == MCI_SLOT
        records = {item['rva']: item for item in read_rows(root / 'tracking/baseline.jsonl')}

        def authenticate(rva):
            record = records[rva]
            data = pe.get_data(rva, record['ranges'][0]['byte_size'])
            assert sha256(data).hexdigest() == record['original_sha256']
            return data

        authenticate(self.rva)
        if name != 'Audio_SeekCDTrack':
            caller = 0x184c0
            code = authenticate(caller)
            [site] = [offset for offset in range(len(code) - 4)
                      if code[offset] == 0xe8 and caller + offset + 5 +
                      struct.unpack_from('<i', code, offset + 1)[0] == self.rva]
            assert site < len(code)

    def compare(self, bodies):
        def result(body, case):
            final, trace = observe(self.image, self.size, self.rva, body, case)
            return dict(final=final, accesses=trace)

        return [row(str(case), result(None, case), {name: result(body, case) for name, body in bodies.items()})
                for case in CASES[self.name]]
