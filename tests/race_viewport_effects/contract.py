"""Compare the selected race HUD and menu preview candidates."""
from hashlib import sha256
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_INTR,
                     UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_READ)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from port_records import read_rows
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, read_word, row, words
from windows_tracking import load_target

NOTICES, LAYOUT, SYSTEM_FONTS, FONTS = 0x552F24, 0x527F2C, 0x552FD0, 0x63F2E0
PLAYERS, WIDTH, BUFFER = 0x552FFC, 0x553000, 0x563DB0
MENU_TOGGLE, TOGGLE_RESET_CALL, DESTROY_SLOT = 0x404610, 0x404727, 0x64C434
DESTROY_WINDOW = 0x760010
WIDGETS, SELECTED, CAR_OTHER, TRANSLATION, OLD_RECORD = 0x63A470, 0x63A45C, 0x63A458, 0x63A464, 0x63A3DC
FONT_DRAW, FMOD = 0x456660, 0x46991A
A, B, P, Q = 0x760100, 0x761100, 0x762100, 0x763100
RACE = {
    'Race_DrawNotifications': (
        0x41250, {'_Font_DrawText': FONT_DRAW, '__CIfmod': FMOD},
        {'_g_pRaceNotifications': NOTICES, '_g_raceHudFontLayoutIndex': LAYOUT, '_g_SystemFonts': SYSTEM_FONTS,
         '_g_fonts': FONTS, '_g_pGamePlayers': PLAYERS, '_g_gameWidth': WIDTH}),
    'Race_MirrorViewportH': (0x38180, {}, {
        '_g_pGamePlayers': PLAYERS, '_g_gameWidth': WIDTH, '_g_gameSurfaceBuffer': BUFFER}),
    'Menu_ResetCarPreviewState': (0xCE90, {}, {
        '_g_menuCarModelActiveSlots': WIDGETS, '_g_menuSelectedCarPreviewIndex': SELECTED,
        '_g_menuNetworkLobbyTickCounter': CAR_OTHER, '_g_menuNetworkReadyRetryTicks': TRANSLATION, '_g_menuNetworkHostPeerSlot': OLD_RECORD})
}
SIGN_MASK = 0x80000000


def element(engine, address, active, offset, elapsed, target):
    engine.mem_write(address, words(active) + b'AY\0')
    engine.mem_write(address + 0x6c, words(offset, elapsed, target))


def setup_notifications(engine, case):
    engine.mem_write(NOTICES, words(A))
    engine.mem_write(PLAYERS, words(P))
    engine.mem_write(WIDTH, words(case.get('width', 641)))
    engine.mem_write(LAYOUT, words(case.get('layout', 6)))
    engine.mem_write(SYSTEM_FONTS, words(1, 2, 3, 5, 7, 4, 8, 9))
    for viewport, dims in ((P, (-10, 12, 18, 200)), (P + 76, (84, 23, 113, 301)), (Q, (-113, 40, 76, 201))):
        engine.mem_write(viewport + 0x2c, words(*dims))
    for address, active, offset, elapsed, target in (
        (A, case.get('active', 1), case.get('offset', 5), case.get('elapsed', 5), case.get('target', -1)),
        (A + 120, 1, 2, 3, 0),
        (A + 240, 1, 5, 12, 1),
        (A + 360, 5, 3, 2, -1),
        (A + 480, 1, -5, -8, -1),
        (B + 120, 1, 3, 0, 0),
    ):
        element(engine, address, active, offset, elapsed, target)
    if case.get('memory') == 'guard':
        engine.mem_write(PLAYERS, words(0x7a0000))
    return [(NOTICES, 4), (LAYOUT, 4), (PLAYERS, 4), (WIDTH, 4), (SYSTEM_FONTS, 8 * 4),
            (FONTS, 12 * 1600), (0x760000, 0x4000)]


def setup_mirror(engine, case):
    index = case.get('index', 0)
    position = (BUFFER - 0x34) if case.get('alias') else P + index * 76
    if case.get('guard'):
        position = 0x7a0000
    root = position - index * 76
    engine.mem_write(PLAYERS, words(root))
    engine.mem_write(WIDTH, words(case.get('width', 16)))
    engine.mem_write(BUFFER, bytes((i * 53 + 9) & 255 for i in range(512)))
    if not case.get('guard'):
        engine.mem_write(position + 0x2c, words(*case.get('viewport', (0, 0, 12, 3))))
    if case.get('protected'):
        engine.mem_protect(BUFFER & ~4095, 4096, UC_PROT_READ)
    return [(PLAYERS, 4), (WIDTH, 4), (BUFFER - 64, 648), (0x760000, 0x4000), (0x400000, 64)]


def setup_menu(engine, case):
    engine.mem_write(OLD_RECORD - 4, b'\xa5' * (WIDGETS - OLD_RECORD + 4 + 23 * 4 + 16))
    if case.get('protected'):
        engine.mem_protect(WIDGETS & ~4095, 4096, UC_PROT_READ)
    return [(OLD_RECORD - 4, WIDGETS - OLD_RECORD + 4 + 23 * 4 + 16)]


def observe(image, size, entry, code, name, case, menu_services):
    engine = Uc(UC_ARCH_X86, UC_MODE_32)
    engine.mem_map(BASE, size)
    engine.mem_write(BASE, image)
    engine.mem_map(0x760000, 0x4000)
    engine.mem_map(STACK & ~4095, 4096)
    engine.reg_write(UC_X86_REG_ESP, STACK)
    engine.reg_write(UC_X86_REG_FPCW, case.get('fpcw', 0x37f))
    engine.reg_write(UC_X86_REG_FPTAG, 0xffff)
    engine.reg_write(UC_X86_REG_EFLAGS, 0x202 | (0x400 if case.get('backward') else 0))
    args = (0x1234, case['event']) if 'event' in case else (case.get('index', 0),)
    engine.mem_write(STACK, words(STOP, *args))
    for reg, value in zip(PRESERVED, VALUES):
        engine.reg_write(reg, value)
    if code:
        engine.mem_map(CANDIDATE, 4096)
        engine.mem_write(CANDIDATE, code)
    regions = {
        'Race_DrawNotifications': setup_notifications,
        'Race_MirrorViewportH': setup_mirror,
        'Menu_ResetCarPreviewState': setup_menu,
    }[name](engine, case)
    trace, faults = [], []
    next_read = None
    start = CANDIDATE if code else entry

    def toggle_service(uc, address, _length, _data):
        trace.append(('display-call', address))
        uc.reg_write(UC_X86_REG_EAX, 1)

    if 'event' in case:
        # The production caller executes with modeled display and sound boundaries.
        # Swap only its local emulated reset edge for the differential variant.
        start = MENU_TOGGLE
        if code:
            engine.mem_write(TOGGLE_RESET_CALL + 1, struct.pack('<i', CANDIDATE - TOGGLE_RESET_CALL - 5))
        engine.mem_write(DESTROY_SLOT, words(DESTROY_WINDOW))
        engine.mem_write(DESTROY_WINDOW, b'\xc2\x04\x00')
        for endpoint in menu_services:
            engine.mem_write(endpoint, b'\xc3')
        for endpoint in (*menu_services, DESTROY_WINDOW):
            engine.hook_add(UC_HOOK_CODE, toggle_service, begin=endpoint, end=endpoint)

    def font(uc, address, _length, _data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        text, font_id, x, y = [read_word(uc, sp + 4 + i * 4) for i in range(4)]
        trace.append(('draw', text, font_id, x, y, read_word(uc, FONTS + 1600 * font_id + 4)))
        if case.get('during_draw') and not any(event[0] == 'draw-rewire' for event in trace):
            trace.append(('draw-rewire',))
            uc.mem_write(LAYOUT, words(7))
            uc.mem_write(SYSTEM_FONTS + 28, words(10))
            uc.mem_write(PLAYERS, words(Q))
            uc.mem_write(NOTICES, words(B))
        uc.reg_write(UC_X86_REG_EAX, 0xABCDEF01)

    def apply_pending(uc, _address, _length, _data):
        nonlocal next_read
        if next_read:
            addr, value = next_read
            uc.mem_write(addr, words(value))
            next_read = None

    def access(uc, _kind, address, length, value, operation):
        nonlocal next_read
        if not any(base <= address < base + extent for base, extent in regions):
            return
        if operation == 'read':
            value = int.from_bytes(uc.mem_read(address, length), 'little')
        trace.append((operation, address, length, value))
        if case.get('change_layout') and address == SYSTEM_FONTS + 24 and operation == 'read' and value == 8:
            next_read = LAYOUT, 5

    def unmapped(_uc, kind, address, length, _value, _data):
        faults.append(('memory', kind, address, length))
        return False

    def interrupt(uc, vector, _data):
        faults.append(('interrupt', vector))
        uc.emu_stop()

    if name == 'Race_DrawNotifications':
        engine.mem_write(FONT_DRAW, b'\xc3')
        engine.hook_add(UC_HOOK_CODE, font, begin=FONT_DRAW, end=FONT_DRAW)
        if case.get('change_layout'):
            engine.hook_add(UC_HOOK_CODE, apply_pending)
    engine.hook_add(UC_HOOK_MEM_READ, access, 'read')
    engine.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
    engine.hook_add(UC_HOOK_MEM_INVALID, unmapped)
    engine.hook_add(UC_HOOK_INTR, interrupt)
    try:
        engine.emu_start(start, STOP, count=15000)
    except UcError:
        if not faults:
            raise
    finished = engine.reg_read(UC_X86_REG_EIP) == STOP
    if finished:
        assert engine.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(engine.reg_read(reg) for reg in PRESERVED) == VALUES
    if not (finished or faults):
        raise ValueError(f'No return or fault within budget: {case}')
    state = dict(returns=finished, faults=faults, direction=engine.reg_read(UC_X86_REG_EFLAGS) & 0x400,
                 fpcw=engine.reg_read(UC_X86_REG_FPCW), depth=engine.reg_read(UC_X86_REG_FPSW) & 0x3800,
                 memory=[sha256(engine.mem_read(base, extent)).hexdigest() for base, extent in regions])
    return state, trace


CASES = {
    'Race_DrawNotifications': [{}, {'target': 1}, {'target': 1, 'memory': 'guard'},
                               {'layout': 7, 'width': -111}, {'offset': 0}, {'offset': SIGN_MASK},
                               {'offset': -3, 'elapsed': -16}, {'active': 2}, {'target': 0, 'during_draw': True},
                               {'change_layout': True}, {'offset': 1, 'elapsed': 2}, {'offset': 1, 'elapsed': 1},
                               {'offset': 0x7fffffff, 'elapsed': -33}, {'offset': 0, 'target': 1, 'memory': 'guard'},
                               {'offset': 0, 'fpcw': 0x0b7f}, {'offset': 1, 'elapsed': -8, 'fpcw': 0x077f}],
    'Race_MirrorViewportH': [{}, {'index': 1}, {'index': -1}, {'guard': True}, {'viewport': (3, 2, 12, 4)},
                             {'viewport': (12, 0, 5, 3)}, {'viewport': (1, 3, 12, 3)},
                             {'viewport': (5, 0, 6, 4)}, {'width': 0}, {'width': -10},
                             {'viewport': (4, 0, 12, 1), 'alias': True},
                             {'viewport': (0, 0, 2, 1), 'alias': True}, {'protected': True},
                             {'viewport': (0, 0, 0x7a0000 - BUFFER + 1, 1)},
                             {'viewport': (0x3ff000 - BUFFER, 0, 12, 1)}],
    'Menu_ResetCarPreviewState': [
        {}, {'backward': True}, {'protected': True}, {'backward': True, 'protected': True},
        {'event': 6}, {'event': 5}, {'event': 0x206},
    ],
}


class ViewportOracle:
    def __init__(self, root, name):
        self.name = name
        rva, self.targets, self.data_targets = RACE[name]
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        self.entry = BASE + rva
        self.image = pe.get_memory_mapped_image()
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        records = {item['rva']: item for item in read_rows(root/'tracking/baseline.jsonl')}

        def body(address):
            record = records[address - BASE]
            code = pe.get_data(address - BASE, record['ranges'][0]['byte_size'])
            assert sha256(code).hexdigest() == record['original_sha256']
            return code

        body(self.entry)
        self.menu_services = ()
        if name == 'Race_DrawNotifications':
            hud = 0x43EF30
            call = 0x4407AC
            code = body(hud)
            opcode, rel = struct.unpack_from('<Bi', code, call - hud)
            assert opcode == 0xe8 and call + 5 + rel == self.entry
        if name == 'Menu_ResetCarPreviewState':
            code = body(MENU_TOGGLE)
            opcode, rel = struct.unpack_from('<Bi', code, TOGGLE_RESET_CALL - MENU_TOGGLE)
            assert opcode == 0xe8 and TOGGLE_RESET_CALL + 5 + rel == self.entry
            calls = Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, MENU_TOGGLE)
            self.menu_services = tuple(dict.fromkeys(
                int(i.op_str, 16) for i in calls if i.mnemonic == 'call' and
                i.address != TOGGLE_RESET_CALL and i.op_str.startswith('0x')))

    def compare(self, bodies):
        def record(case, body):
            final, accesses = observe(self.image, self.size, self.entry, body, self.name, case,
                                      self.menu_services)
            return dict(final=final, accesses=accesses)
        return [row(str(case), record(case, None), {name: record(case, body) for name, body in bodies.items()})
                for case in CASES[self.name]]
