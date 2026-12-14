"""Compare the original and linked Win32 callbacks with controlled services."""

from itertools import product
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_MODE_32
from unicorn.x86_const import (
    UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDI,
    UC_X86_REG_EDX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP,
)

from lisa_port_contract import digest
from port_leaf_contract import bind_body
from vendor_runtime import game_map
from windows_tracking import load_target

CALLBACK = '_Game_WindowProc@16'
ORIGINAL_RVA = 0x122D0
ORIGINAL_SIZE = 400
ORIGINAL_HASH = '461e5b4afef4dd9642c7ce031556749db188c41ea06480eab871723b337452e0'
ORIGINAL_REGISTRATION = 0x120F6
STACK, STOP, SERVICE = 0x900800, 0x920000, 0x790000
MESSAGE_WINDOW, GAME_WINDOW, CURSOR = 0x680000, 0x680004, 0x112358
NONVOLATILE = (UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP)
SAVED = (0x11223344, 0x55667788, 0x99AABBCC, 0xDDEEFF00)
ORIGINAL_CELLS = {
    '_g_nativeIsChangingDisplayMode': 0x49372C,
    '_g_nativeFullscreen': 0x493728,
    '_g_nativeInitialized': 0x4C5390,
    '_g_nativeWindow': 0x4C539C,
    '_g_nativeCursor': 0x4C5360,
    '_g_nativeIsAppActive': 0x4C5384,
    '_g_nativeWindowRect': 0x4C5350,
}
ORIGINAL_GAME_CALLS = {
    '_Game_ShutdownSubsystems': 0x412550,
    '_Input_ShutdownNative': 0x455E20,
    '_Gfx_Shutdown': 0x456BF0,
    '_Gfx_Open': 0x456BC0,
    '_Input_InitNative': 0x455AC0,
}
# Argument counts for stdcall service stubs. The engine call below uses cdecl.
IMPORTS = {
    'PostQuitMessage': 1,
    'DestroyWindow': 1,
    'DefWindowProcA': 4,
    'GetSystemMetrics': 1,
    'SetRect': 5,
    'GetClientRect': 2,
    'ClientToScreen': 2,
    'SetCursor': 1,
}
MESSAGES = {
    'WM_NULL': (0, 0),
    'WM_CREATE': (1, 0),
    'WM_DESTROY': (2, 0),
    'WM_MOVE': (3, 0),
    'WM_SIZE': (5, 0),
    'WM_ACTIVATEAPP_TRUE': (0x1C, 1),
    'WM_ACTIVATEAPP_RAW': (0x1C, 0x87654321),
    'WM_SETCURSOR': (0x20, 0),
    'WM_KEYDOWN': (0x100, 13),
    'WM_SYSKEYDOWN': (0x104, 13),
    'WM_SYSKEYUP_RETURN': (0x105, 13),
    'WM_SYSKEYUP_SPACE': (0x105, 32),
    'WM_MOUSEMOVE': (0x200, 0),
    'UNKNOWN_MESSAGE': (0xFFFFFFFF, 0),
}
SERVICE_OUTCOMES = {
    'success': (True, True, True),
    'failure': (False, False, False),
    'failed_rect': (False, True, True),
    'failed_second_point': (True, True, False),
}


def words(*values):
    return struct.pack('<' + 'I' * len(values), *(value & 0xFFFFFFFF for value in values))


def imports(pe):
    return {item.name.decode(): item.address
            for descriptor in pe.DIRECTORY_ENTRY_IMPORT for item in descriptor.imports if item.name}


class Callback:
    def __init__(self, pe, entry, cells, game_calls):
        self.pe = pe
        self.entry = entry
        self.cells = cells
        self.game_calls = game_calls
        self.iat = imports(pe)
        self.image = pe.get_memory_mapped_image()

    @classmethod
    def original(cls, root):
        target, data = load_target(root)
        pe = pefile.PE(data=data)
        original = pe.get_data(ORIGINAL_RVA, ORIGINAL_SIZE)
        entry = pe.OPTIONAL_HEADER.ImageBase + ORIGINAL_RVA
        if (digest(original) != ORIGINAL_HASH
                or pe.get_data(ORIGINAL_REGISTRATION - 4, 8) != b'\xc7\x44\x24\x38' + words(entry)):
            raise ValueError('Original callback or WinMain registration differs')
        return target['sha256'].lower(), cls(pe, entry, ORIGINAL_CELLS, ORIGINAL_GAME_CALLS)

    @classmethod
    def linked(cls, image, map_path):
        pe = pefile.PE(str(image))
        names = game_map(map_path.read_text())
        return cls(pe, names[CALLBACK]['address'],
                   {name: names[name]['address'] for name in ORIGINAL_CELLS},
                   {name: names[name]['address'] for name in ORIGINAL_GAME_CALLS})

    def linked_pointer(self, map_path, coff, registrant):
        code, refs = coff.function(registrant)
        offset, = [offset for offset, name, kind in refs if (name, kind) == (CALLBACK, 6)]
        names = game_map(map_path.read_text())
        address = names[registrant]['address']
        linked = self.pe.get_data(address - self.pe.OPTIONAL_HEADER.ImageBase + offset, 4)
        if linked != words(self.entry) or offset + 4 > len(code):
            raise ValueError('Registered pointer does not name the checked callback')
        return address - self.pe.OPTIONAL_HEADER.ImageBase + offset

    def verify_body(self, coff):
        function = coff.function(CALLBACK)
        local_labels = coff.code_labels(CALLBACK, self.entry)
        data = {f'__imp__{name}@{4 * count}': self.iat[name] for name, count in IMPORTS.items()}
        bound = bind_body(function, self.entry, self.game_calls, self.cells | data | local_labels)
        rva = self.entry - self.pe.OPTIONAL_HEADER.ImageBase
        if bound != self.pe.get_data(rva, len(bound)):
            raise ValueError('Linked callback, jump table or external bindings differ from the measured owner')
        return dict(body_rva=rva, body_sha256=digest(bound), relocations=len(function[1]),
                    jump_table_labels=len(local_labels))

    def observe(self, fullscreen, initialized, guard, message, wparam, lparam, service_outcome):
        engine = Uc(UC_ARCH_X86, UC_MODE_32)
        base = self.pe.OPTIONAL_HEADER.ImageBase
        engine.mem_map(base, self.pe.OPTIONAL_HEADER.SizeOfImage)
        engine.mem_write(base, self.image)
        engine.mem_map(SERVICE, 4096)
        engine.mem_map(STACK & ~4095, 4096)
        frame = words(STOP, MESSAGE_WINDOW, message, wparam, lparam)
        engine.mem_write(STACK, frame)
        engine.reg_write(UC_X86_REG_ESP, STACK)
        engine.reg_write(UC_X86_REG_EFLAGS, 0x202)
        for register, value in zip(NONVOLATILE, SAVED):
            engine.reg_write(register, value)

        initial = dict(_g_nativeWindow=GAME_WINDOW, _g_nativeCursor=CURSOR, _g_nativeIsAppActive=-1,
                       _g_nativeFullscreen=fullscreen, _g_nativeInitialized=initialized,
                       _g_nativeIsChangingDisplayMode=guard)
        for name, value in initial.items():
            engine.mem_write(self.cells[name], words(value))
        rect = self.cells['_g_nativeWindowRect']
        engine.mem_write(rect, words(-22, -30, 80, 70))
        normalized = {address: name for name, address in self.cells.items()}
        normalized.update({rect + part: f'_g_nativeWindowRect+{part}' for part in (4, 8, 12)})

        services = {}
        for index, (name, count) in enumerate(IMPORTS.items()):
            stub = SERVICE + index * 16
            engine.mem_write(self.iat[name], words(stub))
            engine.mem_write(stub, b'\xc2' + struct.pack('<H', count * 4))
            services[stub] = (name, count)
        for name, address in self.game_calls.items():
            engine.mem_write(address, b'\xc3')
            # The callback pushes no arguments. The real callee reads two
            # inherited slots, so record the words at its normal cdecl positions.
            services[address] = (name, 2 if name == '_Input_InitNative' else 0)

        events = []
        rect_ok, first_point_ok, second_point_ok = SERVICE_OUTCOMES[service_outcome]

        def observe_write(_, access, address, width, value, user_data):
            if address in normalized:
                events.append(('store', normalized[address], width, value & 0xFFFFFFFF))

        def service_write(address, *values):
            engine.mem_write(address, words(*values))
            for index, value in enumerate(values):
                events.append(('service-store', normalized[address + 4 * index], value & 0xFFFFFFFF))

        def dispatch(uc, address, size, user_data):
            name, count = services[address]
            sp = uc.reg_read(UC_X86_REG_ESP)
            slots = struct.unpack('<' + 'I' * count, uc.mem_read(sp + 4, count * 4))
            if name in ('SetRect', 'GetClientRect', 'ClientToScreen'):
                args = tuple(normalized.get(value, value) for value in slots)
            else:
                args = slots
            events.append(('call', name, args))
            result = int(rect_ok)
            if name == 'GetSystemMetrics':
                result = ((1280, 720) if rect_ok else (0, 0))[slots[0]]
            elif name == 'SetRect':
                service_write(slots[0], *slots[1:])
                result = 1
            elif name == 'GetClientRect' and rect_ok:
                service_write(slots[1], 0, 0, 480, 360)
            elif name == 'ClientToScreen':
                result = int(first_point_ok if slots[1] == rect else second_point_ok)
                if result:
                    x, y = struct.unpack('<ii', uc.mem_read(slots[1], 8))
                    service_write(slots[1], x + 17, y + 23)
            elif name == 'DefWindowProcA':
                result = 0x25525171
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0xA1010101)
            uc.reg_write(UC_X86_REG_EDX, 0xA2020202)

        for address in services:
            engine.hook_add(UC_HOOK_CODE, dispatch, begin=address, end=address)
        engine.hook_add(UC_HOOK_MEM_WRITE, observe_write)
        engine.emu_start(self.entry, STOP, count=2000)
        assert engine.reg_read(UC_X86_REG_EIP) == STOP
        assert engine.reg_read(UC_X86_REG_ESP) == STACK + len(frame)
        assert tuple(engine.reg_read(register) for register in NONVOLATILE) == SAVED
        assert engine.mem_read(STACK, len(frame)) == frame
        assert engine.reg_read(UC_X86_REG_EFLAGS) & 0x400 == 0
        state = {name: struct.unpack('<I', engine.mem_read(self.cells[name], 4))[0] for name in initial}
        state['rect'] = struct.unpack('<iiii', engine.mem_read(rect, 16))
        return dict(eax=engine.reg_read(UC_X86_REG_EAX), state=state, events=events)


def compare(original, variants):
    cases = []
    inputs = product((0, 1, 2, -1), (0, 1, 2), (0, -1), MESSAGES.items(), SERVICE_OUTCOMES)
    for fullscreen, initialized, guard, (label, (message, key)), services in inputs:
        lparam = 0xE2345678 if label == 'WM_SYSKEYUP_RETURN' else 0x12345678
        args = fullscreen, initialized, guard, message, key, lparam, services
        expected = original.observe(*args)
        outcomes = {}
        for role, callback in variants.items():
            seen = callback.observe(*args)
            outcomes[role] = dict(final_equal=(expected['state'], expected['eax']) == (seen['state'], seen['eax']),
                                  ordered_writes_equal=expected['events'] == seen['events'],
                                  observation=seen)
        case = f'{label}:fullscreen={fullscreen}:initialized={initialized}:guard={guard}:{services}'
        cases.append(dict(case=case, inputs=args, original=expected, comparisons=outcomes))
    return cases
