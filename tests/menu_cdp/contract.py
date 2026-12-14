"""Compare the packed CDP header and a frame through the game's public interface."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from matching_core import Coff
from port_leaf_contract import bind_body, run
from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

OPEN, FRAME, DECODE = 0x412580, 0x412610, 0x499abc
TICK, TABLE, SAVED = 0x402c00, 0x499b95, 0x499f95
STREAM, OTHER, SOURCE, PIXELS, END = 0x710000, 0x710100, 0x710200, 0x711000, 0x722000
CHILD = CANDIDATE + 1024
OFFSETS = [152] * 246 + [28, 40, 49, 58, 67, 76, 92, 111, 130, 161]
HASHES = {
    TICK: 'c29db725ca57cfbf02a44801ac7313c6af0b9dec036b8b966a583f0520f9115e',
    OPEN: '30dd2a5b838aa41cbe5ebf09a7c9c9c8a1e8449de6d9fede5152b4b0fc911da7',
    FRAME: '324150c3378ee12472ca8c8e945d4bf834712d526f2ff1e5db44121685342e77',
    DECODE: '289cb4298058ba41dbf0b927496ffb4832d4652985bc0fffed7f6908547402e7',
}
SYMBOLS = ('_Menu_CdpOpenFile', '_Menu_CdpDecodeFrame', '_Cdp_DecompressRLE')
CALLS = {SYMBOLS[2]: CHILD}
DATA = {SYMBOLS[2]: CHILD, '_g_menuCdpDispatchTable': TABLE, '_g_menuCdpDecodeStream': SAVED}


class CdpOracle(OriginalImage):
    def __init__(self, root, owner, index):
        entry = (OPEN, FRAME, DECODE)[index]
        caller = FRAME if index == 2 else TICK
        super().__init__(root, entry, (131, 48, 217)[index], HASHES[entry], caller,
                         (0x402ec8, 0x402e83, 0x41262f)[index], 48 if index == 2 else 3307, HASHES[caller])
        assert self.image[TABLE - BASE:SAVED - BASE + 4] == words(*(DECODE + x for x in OFFSETS), 0)
        assert digest(self.image[DECODE - BASE:TABLE - BASE]) == HASHES[DECODE]
        self.index = index
        if index:
            self.frame = bind_body(owner.function(SYMBOLS[1]), CANDIDATE, CALLS, {})
            self.child = bind_body(owner.function(SYMBOLS[2]), CHILD, {}, DATA)

    def header(self, code, mode, data, offset):
        stream = END if mode == 'bad-stream' else STREAM
        file = END - len(data) if mode == 'short' else STREAM + offset
        e = self.mapped((stream,), code)
        e.mem_map(STREAM, END - STREAM)
        e.mem_write(STREAM, b'\xa5' * 128)
        e.mem_write(STREAM, words(file, PIXELS))
        if data:
            e.mem_write(file, data)
        accesses = []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little') if address + size <= END else None
            accesses.append((op, address, size, value))
            if mode == 'change' and op == 'w' and address == STREAM + 16:
                uc.mem_write(STREAM, words(END))
                uc.mem_write(file + 8, b'\x33\x77')

        for kind, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
            e.hook_add(kind, access, op, begin=STREAM, end=END - 1)
        faults = execute(e, CANDIDATE if code is not None else OPEN, (stream,))
        result = e.reg_read(UC_X86_REG_EAX) if not faults else None
        if code is None:
            assert bool(faults) == (mode in ('bad-stream', 'short'))
            if mode in ('valid', 'change', 'invalid'):
                assert result == (mode != 'invalid')
                assert [a for op, a, _, _ in accesses if op == 'r'][1:5] == [file + i for i in (1, 2, 3, 0)]
            if mode == 'change':
                assert e.mem_read(STREAM + 10, 2) == b'\x33\x77'
        return dict(final=dict(result=result, faults=faults, memory=digest(e.mem_read(STREAM, END - STREAM))),
                    accesses=accesses)

    def headers(self):
        header = b'CDP\0' + struct.pack('<5H', 100, 3, 1, 320, 200)
        yield 'valid', header, 512
        yield 'valid', header[:6] + b'\xff' * 8, 513
        yield 'change', header, 512
        yield 'bad-stream', header, 512
        for i in range(6):
            yield 'invalid', header[:i] + bytes([header[i] ^ 1]) + header[i+1:], 512
        for n in range(14):
            yield 'short', header[:n], 512
        for offset in range(4, 34):
            yield 'alias', header, offset

    def decode(self, code, mode, payload, current=0, count=3, loop=0):
        stream = END if mode == 'bad-stream' else STREAM
        source = END - len(payload) if mode == 'short' else SOURCE
        dest = {'bad-dest': END - 1, 'alias': SOURCE + 2, 'redirect': SAVED,
                'override': STREAM + 8}.get(mode, PIXELS)
        e = self.mapped((stream,), None if code is None else (code if self.index == 1 else self.frame))
        target = DECODE if code is None else CHILD
        if code is not None:
            e.mem_write(CHILD, self.child if self.index == 1 else code)
            e.mem_write(TABLE, words(*(CHILD + x for x in OFFSETS)))
        e.mem_map(STREAM, END - STREAM)
        e.mem_write(PIXELS, b'\xaa' * (END - PIXELS))
        if payload:
            e.mem_write(source, payload)
        for p in (STREAM, OTHER):
            e.mem_write(p, words(0, dest) + struct.pack('<5H', count, loop, 320, 200, 0) +
                        b'\0\0' + struct.pack('<H', current) +
                        words(0 if mode == 'closed' else -1, SOURCE + 128, source))
        if mode == 'swap':
            e.mem_write(TABLE + 12, words(target + 28))
        accesses = []
        order = hashlib.sha256()
        total = 0

        def access(uc, kind, address, size, value, op):
            nonlocal total
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little') if address + size <= END else None
                if TABLE <= address < SAVED:
                    value -= target  # Compare live handler offsets after relocation.
            # Include every access in the sequence digest, even during a
            # 65,536-pixel fill. Keep a short prefix of pixel stores in JSON.
            order.update(repr((op, address, size, value)).encode())
            if op == 'w' and PIXELS <= address < END:
                total += 1
                if total > 16:
                    return
            accesses.append((op, address, size, value))
            if mode == 'change' and op == 'w' and address == PIXELS:
                uc.mem_write(TABLE + 12, words(target + 28))

        def child(uc, pc, size, data):
            arg = uc.reg_read(UC_X86_REG_EAX) if code is None else read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
            accesses.append(('call', arg))

        e.hook_add(UC_HOOK_CODE, child, begin=target, end=target)
        for begin, end in ((TABLE, SAVED + 3), (STREAM, END - 1)):
            for kind, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
                e.hook_add(kind, access, op, begin=begin, end=end)
        faults = execute(e, FRAME if code is None else CANDIDATE, (stream,))
        result = e.reg_read(UC_X86_REG_EAX) if not faults else None
        accesses.append(('sequence', total, order.hexdigest()))
        saved = read_word(e, SAVED)
        if code is None:
            assert bool(faults) == (mode in ('bad-stream', 'bad-dest', 'short')), (mode, payload, faults)
            if mode == 'closed':
                assert result == 0xffffffff and saved == 0
            if mode == 'wrap':
                assert result == (loop == 1) and read_word(e, STREAM + 30) == SOURCE + 128
            if mode == 'redirect':
                assert saved == OTHER and read_word(e, OTHER + 30) == source + len(payload)
            if mode in ('zero-byte', 'zero-word'):
                assert total == (256 if mode == 'zero-byte' else 65536)
            if mode == 'alias':
                assert read_word(e, STREAM + 30) == source + 3
            if mode == 'swap':
                assert e.mem_read(PIXELS, 2) == bytes([255, 170])
            if mode == 'change':
                assert e.mem_read(PIXELS, 3) == bytes([3, 88, 170])
            if mode == 'literals':
                assert e.mem_read(PIXELS, 246) == bytes(range(246))
        return dict(final=dict(result=result, faults=faults, saved=saved,
                               memory=digest(e.mem_read(STREAM, END - STREAM))), accesses=accesses)

    def frames(self):
        yield 'closed', b''
        yield 'bad-stream', b''
        yield 'bad-dest', bytes([253, 3, 8, 255])
        yield 'literals', bytes(range(246)) + b'\xff'
        yield 'zero-byte', bytes([253, 0, 77, 255])
        yield 'zero-word', bytes([254, 0, 0, 66, 255])
        yield 'alias', bytes([246, 255, 2, 255])
        yield 'override', bytes([1, 0, 255])
        yield 'redirect', words(OTHER) + b'\xff'
        yield 'change', bytes([3, 3, 88, 255])
        yield 'swap', bytes([3, 255, 255])
        for current in (0, 1, 32767, 65535):
            for loop in (0, 1, 2, 65535):
                yield 'wrap', bytes([2, 255]), current, (current + 1) & 65535, loop
        for count in (1, 2, 4, 127, 255):
            for op in (246, 251, 252, 253, 254):
                operands = {246: [count], 251: [count], 252: [count, 1],
                            253: [count, 55], 254: [count, 1, 88]}
                yield 'command', bytes([op, *operands[op], 11, 255])
        for op in range(247, 251):
            yield 'skip', bytes([op, 14, 255])
        for tail in ([], [5], [246], [251], [252, 1], [253, 4], [254, 7], [254, 4, 0]):
            yield 'short', bytes(tail)

    def compare(self, variants):
        inputs, observe = (self.frames, self.decode) if self.index else (self.headers, self.header)
        return [row(f'{args[0]}-{i}', observe(None, *args),
                    {name: observe(code, *args) for name, code in variants.items()})
                for i, args in enumerate(inputs())]


def run_cdp(root, index):
    parser = argparse.ArgumentParser(add_help=False)
    parser.add_argument('--production-link', type=Path, required=True)
    args, _ = parser.parse_known_args()
    report = json.loads(args.production_link.read_bytes())
    obj = Path(report['image']).parent / 'menu.obj'
    data = obj.read_bytes()
    assert digest(data) == report['artifact_hashes'][str(obj)]
    oracle = CdpOracle(root, Coff(data), index)
    owner = 'decomp/src/menu.c'
    key = ('open', 'frame', 'rle')[index]
    mutations = (
        ('stream->is_open = 1;', '1', '2'),
        ('if (!cdp->is_open)', '!cdp', 'cdp'),
        ('*destination++ = opcode;', 'opcode', '0'),
    )
    run('menu-cdp-' + key + '-v1', owner, owner, SYMBOLS[1] if index == 2 else '_Menu_Tick',
        root / 'tests/menu_cdp/caller.c', oracle, {'negative': mutations[index]},
        emulated_entry=CHILD if index == 2 else CANDIDATE,
        targets=CALLS if index == 1 else {}, data_targets=DATA if index == 2 else {})
