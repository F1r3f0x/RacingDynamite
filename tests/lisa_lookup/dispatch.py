"""Bind the reviewed command bodies and check the actual writable dispatch table."""
from collections import Counter
import json
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile

import lisa_command_tables as tables
from matching_core import Coff
from port_behavior import tracked_functions
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, digest, words
from vendor_runtime import game_map
from windows_tracking import load_target

POINT, LOOKUP, CLEAR = 0x50630, 0x53790, 0x54548
TRIANGLE, ROWS, LEFT, RIGHT = 0x54604, 0x547c8, 0x548c0, 0x54926
MENU, RACE, HUB = 0xc720, 0x38030, tables.HUB_RVA
COMMANDS = {0: CLEAR, 1: POINT, 2: LOOKUP, 19: TRIANGLE}
CHILDREN = (LEFT, RIGHT, ROWS)
ROOTS = (*COMMANDS.values(), *CHILDREN)
OWNER = 'decomp/src/lisa3d.c'
ORIGINAL_TABLE = BASE + tables.TABLE_RVA
CONTROL_TABLE = 0x750000
ENTRIES = {rva: CANDIDATE + i * 4096 for i, rva in enumerate((*ROOTS, HUB, MENU, RACE))}


def check_routes(body, hub, entries, addresses):
    """Trace all 23 linked slots, including the siblings shifted by the new adapters."""
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    covered = set(range(tables.FIRST_WRAPPER))
    assert entries[20] == entries[21]
    for op, (role, address) in enumerate(zip(tables.ROLES, entries, strict=True)):
        if role == tables.INVALID:
            assert address == hub + 0xb1
            continue
        dest = addresses['_Lisa_' + role]
        if op in (11, 12, 13):
            assert address == dest
            continue
        if op == 0:
            setup = ['push edi', 'sub esp, 0x10', 'push esi', 'push esp']
            cleanup = ['pop eax', 'pop esi', 'pop eax', 'pop ebx', 'pop edx', 'pop ecx', 'pop edi']
        elif op in (1, 2):
            setup = ['push edx', 'push ecx', 'push esi']
            cleanup = ['pop esi', 'pop ecx', 'pop edx']
        elif op in (15, 16, 19):
            setup, cleanup = ['push esi'], ['pop eax']
        elif op == 7:
            setup, cleanup = [], []
        else:
            assert op in (17, 18, 20, 21, 22)
            setup, cleanup = ['push edi', 'mov eax, esi', 'push esi'], ['pop eax', 'pop edi']
        expected = setup + [f'call {dest:#x}'] + cleanup + [f'jmp {hub + tables.LOOP:#x}']
        at = address - hub
        assert tables.FIRST_WRAPPER <= at < len(body)
        ins = list(md.disasm(body[at:], address, count=len(expected)))
        assert [f'{i.mnemonic} {i.op_str}' for i in ins] == expected, (op, role)
        covered.update(range(at, at + sum(i.size for i in ins)))
    assert covered == set(range(len(body)))


def check_link(image, map_file, symbols):
    """Authenticate the full hub, callers, seven targets and table in this PE."""
    pe = pefile.PE(str(image))
    names = game_map(map_file.read_text())
    base = pe.OPTIONAL_HEADER.ImageBase
    addresses = {name: value['address'] for name, value in names.items()}
    hub = addresses[tables.HUB]
    table = addresses[tables.TABLE]
    assert all(addresses[n] == table + offset for n, offset in tables.VIEWS.items())
    slots = tables.read_table(pe, table - base)
    assert slots[23:32] == tuple(addresses[n] for n in tables.CALLBACKS)
    objects, providers = {}, {}
    loop_addr = None
    for rva, symbol in symbols.items():
        owner = names[symbol]['owner']
        assert owner == {MENU: 'menu.obj', RACE: 'race.obj'}.get(rva, 'lisa3d.obj')
        if owner not in objects:
            objects[owner] = Coff((image.parent / owner).read_bytes())
        fn = objects[owner].function(symbol)
        calls = {n: addresses[n] for _, n, k in fn[1] if k == 20}
        labels = objects[owner].code_labels(symbol, addresses[symbol]) if rva == HUB else {}
        data = {n: addresses[n] if n in addresses else labels[n] for _, n, k in fn[1] if k == 6}
        body = bind_body(fn, addresses[symbol], calls, data)
        assert pe.get_data(addresses[symbol] - base, len(body)) == body
        providers[symbol] = dict(address=addresses[symbol], size=len(body), sha256=digest(body))
        if rva == HUB:
            if '_g_lisaRasterCommandDispatch' in data:
                assert addresses['_Lisa_RasterPacketLoop'] == hub + tables.LOOP
                loop_addr = hub + tables.LOOP
                check_routes(body, hub, slots[:23], addresses)
            else:
                # Pure C switch dispatcher: verify all 14 typed command handlers are called.
                expected_handlers = {
                    '_Lisa_' + role for role in tables.ROLES if role != tables.INVALID
                }
                assert set(calls) == expected_handlers, (set(calls), expected_handlers)
        if rva in (MENU, RACE):
            assert calls == {tables.HUB: hub}
        if rva == TRIANGLE:
            assert Counter(n for _, n, k in fn[1] if k == 20) == {symbols[k]: 2 for k in CHILDREN}
    return dict(providers=providers, table=table, slots=slots, loop=loop_addr)


class Dispatch:
    def __init__(self, root, owner, metadata, wrappers):
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        functions = tracked_functions(root)
        self.names = {rva: '_' + functions[rva]['symbol_name'] for rva in ENTRIES}
        original = {'_' + f['symbol_name']: BASE + rva for rva, f in functions.items()}
        for rva in ENTRIES:
            f = functions[rva]
            assert digest(pe.get_data(rva, f['byte_size'])) == f['routine_sha256']
        slots = tables.read_table(pe, tables.TABLE_RVA)
        tables.verify_entries(pe.get_data(HUB, 250), BASE + HUB, slots[:23], original, original=True)
        assert slots[23:32] == tuple(original[k] for k in tables.CALLBACKS)
        for va, child in ((0x44f1cf, TRIANGLE), (0x4546ea, LEFT), (0x45475d, LEFT),
                          (0x4546f9, RIGHT), (0x45476c, RIGHT), (0x45472e, ROWS), (0x4547c1, ROWS)):
            op, displacement = struct.unpack('<Bi', pe.get_data(va - BASE, 5))
            assert op == 0xe8 and va + 5 + displacement == BASE + child

        # Place only code and the corresponding instruction pointers elsewhere.
        # The emulator uses the same game globals and caller memory on both sides.
        targets = original | {name: ENTRIES[rva] for rva, name in self.names.items()}
        config = json.loads((root / 'decomp/matching.json').read_bytes())['global_symbols']
        self.code, self.calls, self.data = {}, {}, {}
        self.pure_c_hub = False
        for rva, symbol in self.names.items():
            src_coff = wrappers.get(rva, owner)
            fn = src_coff.function(symbol)
            calls = self.calls[rva] = {n: targets[n] for _, n, k in fn[1] if k == 20}
            labels = src_coff.code_labels(symbol, ENTRIES[rva]) if rva == HUB else {}
            data = self.data[rva] = {
                n: config[n]['va'] if n in config else labels[n]
                for _, n, k in fn[1] if k == 6
            }
            if rva == HUB:
                if '_g_lisaRasterCommandDispatch' in data:
                    assert data['_g_lisaRasterCommandDispatch'] == ORIGINAL_TABLE
                    data['_g_lisaRasterCommandDispatch'] = CONTROL_TABLE
                else:
                    self.pure_c_hub = True
            if rva in ROOTS:
                assert set(calls) == ({self.names[k] for k in CHILDREN} if rva == TRIANGLE else set())
            self.code[rva] = bind_body(fn, ENTRIES[rva], calls, data)
            assert len(self.code[rva]) < 4096

        section = metadata.sections[2]
        assert section['size'] == tables.TABLE_BYTES
        addends = struct.unpack('<33I', section['data'])
        refs = section['relocations']
        assert [(at, kind) for at, n, kind in refs] == [(4 * i, 6) for i in range(32)]
        self.table = tuple(targets[n] + addends[at // 4] for at, n, kind in refs) + (0,)
        assert self.table[23:] == slots[23:]
        if not self.pure_c_hub:
            check_routes(self.code[HUB], ENTRIES[HUB], self.table[:23], targets)

    @classmethod
    def production(cls, root, manifest, report):
        owner = json.loads(manifest.read_bytes())['objects'][OWNER]
        raw = (root / owner['object']).read_bytes()
        assert digest(raw) == owner['sha256']
        image = Path(report['image'])
        assert digest(image.read_bytes()) == report['image_sha256']

        def product(name):
            path = image.parent / name
            data = path.read_bytes()
            assert digest(data) == report['artifact_hashes'][str(path)]
            return data

        compiled = Coff(raw)
        dispatch = cls(root, compiled, Coff(product('lisa_command_tables.obj')),
                       {MENU: Coff(product('menu.obj')), RACE: Coff(product('race.obj'))})
        linked = Coff(product('lisa3d.obj'))
        for rva in (*ROOTS, HUB):
            symbol = dispatch.names[rva]
            assert linked.function(symbol) == compiled.function(symbol)
        product('link.map')
        dispatch.production_check = check_link(image, image.with_name('link.map'), dispatch.names)
        return dispatch

    def install(self, cpu, root, body):
        cpu.mem_map(CANDIDATE, 0x11000)
        for rva, start in ENTRIES.items():
            cpu.mem_write(start, body if rva == root else self.code[rva])
        cpu.mem_write(CONTROL_TABLE, words(*self.table))
