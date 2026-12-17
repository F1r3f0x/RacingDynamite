"""Compare serialization bytes, ordered accesses and failure boundaries."""
import struct

import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import (BASE, CANDIDATE, MALLOC, OriginalImage, digest,
                                 execute, read_word, row, words)
from windows_tracking import load_target

SAVE, WRITE, FREE = 0x4127c0, 0x457590, 0x4693b0
TABLE_A, NODES, NODES_CUR, ROWS, WIDTH, CELL_W, A_CUR = range(0x4c53a4, 0x4c53c0, 4)
TABLE_B, B_CUR, CELL_H, COLS, HEIGHT, CELLS = range(0x4c53c0, 0x4c53d8, 4)
GLOBALS = tuple(range(TABLE_A, CELLS + 4, 4))
SOURCE, BUFFER, GUARD = 0x710000, 0x730000, 0x711000
FILENAME, CELL_DATA, NODE_DATA, DATA_A, DATA_B = range(SOURCE, SOURCE + 0x500, 0x100)
OBJECT_BASE = 0xfffffff0
HEADER = (111, 222, 33, 44, 2, 1, 2, 1, 2)
FILE_WORDS = (*HEADER, 4, 0, 0x10001, -DATA_B, 0, 1,
              10, 11, 12, 13, 14, 0x30, 20, 21, 22, 23, 24, 0x70,
              24, 0, 24)


class SaveOracle(OriginalImage):
    targets = {'_malloc': MALLOC, '_File_Write': WRITE, '_free': FREE}
    bindings = dict(zip(('_g_menuSpatialGrid' + suffix for suffix in (
        'PtrsA', 'Nodes', 'NodesCur', 'Rows', 'Width', 'CellW', 'PtrsACur', 'PtrsB',
        'PtrsBCur', 'CellH', 'Cols', 'Height', 'Cells')), GLOBALS))

    def __init__(self, root):
        # No located retail caller. Bind the authenticated body and its three
        # outgoing calls before using the direct cdecl entry on both sides.
        self.target, data = load_target(root)
        pe = pefile.PE(data=data)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        self.image = pe.get_memory_mapped_image()
        assert digest(pe.get_data(SAVE - BASE, 524)) == '67a3e8a810105adb3413c7f45ec50965077f635c9128ad3b5bfb917f99988049'
        for site, target in zip((0x4127cc, 0x4129ae, 0x4129b7), self.targets.values()):
            opcode, delta = struct.unpack('<Bi', pe.get_data(site - BASE, 5))
            assert opcode == 0xe8 and site + 5 + delta == target

    def observe(self, code, mode):
        args = (FILENAME, OBJECT_BASE)
        e = self.mapped(args, code)
        e.mem_map(SOURCE, 4096)
        e.mem_map(BUFFER, 4096)
        e.mem_write(BUFFER, b'\xa5' * 4096)
        e.mem_write(FILENAME, b'grid.bin\0')
        e.mem_write(CELL_DATA, words(DATA_B + 4, DATA_A, 0x10001, 0, DATA_A, 1))
        e.mem_write(NODE_DATA, words(10, 11, 12, 13, 14, 0x20, 20, 21, 22, 23, 24, 0x60))
        e.mem_write(DATA_A, words(NODE_DATA + 24, NODE_DATA))
        e.mem_write(DATA_B, words(NODE_DATA, NODE_DATA + 24))
        state = dict(zip(GLOBALS, (DATA_A, NODE_DATA, NODE_DATA + 48, 1, 111, 44, DATA_A + 4,
                                   DATA_B, DATA_B + 8, 33, 2, 222, CELL_DATA)))
        if mode == 'empty':
            state.update({COLS: 0, NODES_CUR: NODE_DATA, A_CUR: DATA_A, B_CUR: DATA_B})
        elif mode == 'signed-counts':
            # Node difference -25 truncates to -1, A difference -1 shifts
            # to -1 and B copies two words. Only one B word is rebased/written.
            state.update({COLS: 0x80000000, NODES_CUR: NODE_DATA - 25, A_CUR: DATA_A - 1})
        elif mode == 'wrapped-cell-product':
            state.update({COLS: 0x80000001, ROWS: 2})
        elif mode == 'live':
            state[COLS] = 1
        elif mode == 'cell-read-fault':
            state[CELLS] = GUARD - 4
            e.mem_write(GUARD - 4, words(0x13579bdf))
        elif mode == 'node-read-fault':
            state.update({NODES: GUARD - 8, NODES_CUR: GUARD + 16})
            e.mem_write(GUARD - 8, words(0x12345678, 0x9abcdef0))
        elif mode == 'list-read-fault':
            state.update({TABLE_B: GUARD - 4, B_CUR: GUARD + 4})
            e.mem_write(GUARD - 4, words(NODE_DATA))
        e.mem_write(TABLE_A, words(*(state[address] for address in GLOBALS)))

        accesses, calls = [], []
        written = None
        copying_cells = True

        def access(uc, _, address, size, value, op):
            nonlocal copying_cells
            if op == 'read':
                value = read_word(uc, address)
            accesses.append((op, address, size, value & 0xffffffff))
            if mode == 'live' and op == 'write':
                if address == BUFFER + 36 and copying_cells:
                    uc.mem_write(COLS, words(2))
                elif address == BUFFER + 108:
                    # After copying two cells, two nodes and the first list
                    # word, reduce the cell count for the rebase pass.
                    uc.mem_write(COLS, words(1))
                    copying_cells = False

        def stub(uc, address, _size, argc):
            nonlocal written
            stack = uc.reg_read(UC_X86_REG_ESP)
            params = tuple(read_word(uc, stack + 4 + 4 * i) for i in range(argc))
            calls.append((address, params))
            accesses.append(('call', address, params))
            if address == MALLOC:
                uc.reg_write(UC_X86_REG_EAX, 0 if mode == 'allocation-fault' else BUFFER)
            elif address == WRITE:
                written = bytes(uc.mem_read(params[1], params[2])).hex()
                uc.reg_write(UC_X86_REG_EAX, {'open-failure': 2000, 'short-write': 2020}.get(mode, 1))

        for addr in self.targets.values():
            e.mem_write(addr, b'\xc3')
            e.hook_add(UC_HOOK_CODE, stub, 3 if addr == WRITE else 1, begin=addr, end=addr)
        for lo, hi in ((TABLE_A, CELLS + 3), (SOURCE, GUARD - 1), (BUFFER, BUFFER + 4095)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=lo, end=hi)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=lo, end=hi)
        faults = execute(e, SAVE if code is None else CANDIDATE, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert calls[0] == (MALLOC, (2000000,))
            if mode.endswith('-fault'):
                assert len(faults) == 1 and faults[0][1:] == (0 if mode == 'allocation-fault' else GUARD, 4)
                assert len(calls) == 1 and written is None
            else:
                assert not faults and result == 1
                assert calls[-1] == (FREE, (BUFFER,))
                expected = {
                    'empty': (*HEADER[:4], 0, 1, 0, 0, 0),
                    'signed-counts': (*HEADER[:4], 0x80000000, 1, -1, -1, 2, 0),
                    'wrapped-cell-product': (*HEADER[:4], 0x80000001, 2, *FILE_WORDS[6:]),
                    'live': (*HEADER[:4], 1, *HEADER[5:], 4, 0, 0x10001,
                             0, DATA_A, 1, 10, 11, 28, 13, 14, 0x20,
                             20, 21, 38, 23 - NODE_DATA, 24 - NODE_DATA, 0x60 - NODE_DATA),
                }.get(mode, FILE_WORDS)
                assert calls[1] == (WRITE, (FILENAME, BUFFER, 4 * len(expected)))
                assert written == words(*expected).hex()
        return dict(final=dict(result=result, faults=faults, calls=calls, written=written,
                               buffer_sha256=digest(e.mem_read(BUFFER, 4096)),
                               source_sha256=digest(e.mem_read(SOURCE, 4096)),
                               globals=[read_word(e, address) for address in GLOBALS]), accesses=accesses)

    def compare(self, variants):
        modes = ('ordinary', 'open-failure', 'short-write', 'empty', 'signed-counts',
                 'wrapped-cell-product', 'live', 'allocation-fault', 'cell-read-fault',
                 'node-read-fault', 'list-read-fault')
        return [row(mode, self.observe(None, mode),
                    {name: self.observe(body, mode) for name, body in variants.items()})
                for mode in modes]
