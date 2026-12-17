"""Compare LISA's scene sequencing and signed-byte memory sampler to the PE."""
from collections import deque
from hashlib import sha256
import json
from random import Random
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_INTR,
                     UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE,
                     UC_PROT_NONE, UC_PROT_READ)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                              UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP,
                              UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

from memory_digest import memory_digest
from table_init.contract import (BASE, STACK, STOP, CANDIDATE, PRESERVED, VALUES,
                                 digest, read_word, row, words)
from windows_tracking import load_target

SCENE, TOUCH, RNG, SEED = 0x4466d0, 0x448910, 0x4694e0, 0x4bb08c
SAMPLER = CANDIDATE + 0x2000
CONTEXT, CLIP, CAMERA, BUCKETS, DRAW = 0x498730, 0x49ca2c, 0x63c5f0, 0x63b5e8, 0x63c5bc
ITERATION, REGION, COUNT, CHECKSUM = 0x49c9bc, 0x63b610, 0x63c5b0, 0x50dd4c
RAM, END = 0x760000, 0x770000
EYE, HEADS, NODES, OUTPUT, SAMPLES = 0x760100, 0x761000, 0x767000, 0x768000, 0x76b000
PASSES = {'_Lisa_UpdateCameraOrientation': 0x448990, '_Lisa_CollectVisibleObjects': 0x448e70,
          '_Lisa_TransformVertices': 0x449e70, '_Lisa_RenderVisibleSubmeshes': 0x44c1f0}
SCENE_CALLS = {**PASSES, '_Lisa_TouchRandomMemory': SAMPLER}
SCENE_DATA = {'_g_menuRasterContext': CONTEXT, '_g_lisaRasterClipLeftFixed': CLIP,
              '_g_lisaRasterClipTopBound': CLIP + 4, '_g_lisaRasterClipRightBound': CLIP + 8,
              '_g_lisaRasterClipBottomBound': CLIP + 12, '_g_lisaCamera': CAMERA,
              '_g_lisaDepthBuckets': BUCKETS, '_g_lisaDrawCommands': DRAW,
              '_g_lisaMemoryTouchIteration': ITERATION}
TOUCH_CALLS = {'_Crt_Random': RNG}
TOUCH_DATA = {'_g_lisaMemoryTouchRegions': REGION, '_g_lisaMemoryTouchWordCount': COUNT,
              '_g_lisaMemoryTouchChecksum': CHECKSUM}
MASK = 0xffffffff
SAMPLE_BYTES = bytes((i * 73 + (i >> 3) + 129) & 255 for i in range(4096))


def advance(seed):
    return (seed * 214013 + 2531011) & MASK


def sequence(seed, regions, span, iterations, checksum):
    """Independent real CRT stream and signed-byte oracle, no emulated code."""
    for _ in range(iterations if regions > 0 else 0):
        seed = advance(seed)
        index = ((seed >> 16) & 32767) % regions
        for _ in range(3):
            seed = advance(seed)
            offset = (((seed >> 16) & 32767) << 10) % abs(span)
            byte = SAMPLE_BYTES[(index % 7) * 400 + offset]
            checksum = (checksum + (byte if byte < 128 else byte - 256)) & MASK
    return seed, checksum


def sample_guard(which):
    # Put just the selected sample at the first inaccessible address.
    for seed in range(200):
        state = advance(seed)
        offsets = []
        for _ in range(3):
            state = advance(state)
            offsets.append((((state >> 16) & 32767) << 10) % 257)
        if all(v < offsets[which] for v in offsets[:which]):
            return dict(seed=seed, address=END - offsets[which], span=257,
                        fault='sample', samples_before_fault=which)
    raise AssertionError('no guard input')


def cases(scene):
    if scene:
        for mask in range(32):
            yield dict(mask=mask, iteration=0, switch=True)
        for iteration in (-2147483648, -1, 0, 1, 9, 10, 11, 98, 99, 100, 101, 2147483647):
            yield dict(iteration=iteration, seed=(iteration * 19) & MASK, count=5)
        for alias in ('empty', 'queue-root', 'first-next', 'buckets', 'iteration'):
            yield dict(mask=16, alias=alias, iteration=0)
        for fault in ('camera', 'camera-change', 'heads', 'node', 'next', 'output', 'clear'):
            yield dict(mask=31, fault=fault)
        yield dict(mask=31, switch=True, iteration=99, count=7)
        yield dict(mask=15, iteration=1, count=0)
        yield dict(mask=31, iteration=-2, count=-1, clip=(MASK, 0x80000000, 0x7fffffff, MASK))
    else:
        for n in (-2147483648, -1, 0, 1, 2, 3, 40):
            yield dict(iterations=n, seed=0)
    for count in (-2147483648, -3, -1, 0, 1, 2, 3, 4, 5, 999, 1000):
        yield dict(count=count)
    for address in (CHECKSUM, SEED, REGION, COUNT):
        yield dict(address=address, span=1)
    for which in range(3):
        yield sample_guard(which)
    yield dict(span=0, fault='divide')
    yield dict(address=0, span=1, fault='null')
    yield dict(fault='region')
    yield dict(fault='checksum')
    random = Random(SCENE if scene else TOUCH)
    for i in range(45):
        yield dict(seed=random.getrandbits(32), count=random.randint(2, 1000),
                   span=random.choice((-301, -257, -1, 1, 7, 128, 319)),
                   checksum=random.getrandbits(32), iterations=random.randint(1, 11),
                   iteration=random.choice((-12, 1, 9, 10, 47, 99)),
                   mask=i % 16, switch=bool(i & 1),
                   clip=tuple(random.getrandbits(32) for _ in range(4)))


class Trace:
    """Hash every ordered access, including reads and all 6,000 bucket clears."""
    def __init__(self):
        self.h = sha256()
        self.first = []
        self.last = deque(maxlen=8)
        self.events = 0

    def add(self, operation, address, size, value):
        entry = operation, address, size, value & MASK
        self.h.update(struct.pack('<cIII', operation.encode(), address, size, value & MASK))
        if self.events < 12:
            self.first.append(entry)
        self.last.append(entry)
        self.events += 1

    def result(self):
        return dict(events=self.events, sha256=self.h.hexdigest(),
                    first=self.first, last=list(self.last))


class Oracle:
    def __init__(self, root, scene):
        self.scene = scene
        self.target, raw = load_target(root)
        assert digest(raw) == self.target['sha256'].lower() == (
            '7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782')
        pe = pefile.PE(data=raw)
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        self.image = pe.get_memory_mapped_image()
        assert pe.OPTIONAL_HEADER.ImageBase == BASE and self.size == 0x26e000
        for at, size, expected in (
            (SCENE, 502, 'c7285c31d959dd649a4898d05b15a6c777d9b11bfb02f76e48c78ad53e5e53c8'),
            (TOUCH, 121, 'cc16a2a74c00f324986a90bba35cd45614a80aa42905f9a271fe4dffa5a4f3ca'),
            (RNG, 42, '4753eabb56f8986ef3ff152dc1af200e0f907aed1d56fc257744c96ad2fd441a'),
            (RNG - 16, 10, '29fc5f1e9f1544181748996e6278460644e4c4c6c3b5691ac06408ddd38ba54f'),
            (0x40c5a0, 370, 'b01a86f592280414a196c8b82ae98eb8a7cf6fd48a402f9dab906de38867861e'),
            (0x436990, 5784, '0d38d70605aef2b37d3ba6193ad2b757f68cf56027a13d4fbca01519de91496f')):
            assert digest(pe.get_data(at - BASE, size)) == expected
        assert pe.get_data(SEED - BASE, 4) == words(1)
        for site, target in ([(site, SCENE) for site in (0x40c6f9, 0x437b41, 0x437db0)]
                             + list(zip((0x446716, 0x446727, 0x446738, 0x446749), PASSES.values()))):
            opcode, displacement = struct.unpack('<Bi', pe.get_data(site - BASE, 5))
            assert opcode == 0xe8 and site + 5 + displacement == target
        symbols = json.loads((root / 'decomp/matching.json').read_bytes())['global_symbols']
        for name, address in {**SCENE_DATA, **TOUCH_DATA}.items():
            assert symbols[name]['va'] == address

    def observe(self, variant, case):
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        e.mem_map(BASE, self.size)
        e.mem_write(BASE, self.image)
        e.mem_map(RAM, END - RAM)
        e.mem_write(RAM, b'\xa5' * (END - RAM))
        e.mem_map(STACK & ~4095, 4096)
        iterations = case.get('iterations', 2)
        args = [] if self.scene else [iterations]
        e.mem_write(STACK, words(STOP, *args, 0xabcddcba))
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202)
        e.reg_write(UC_X86_REG_FPCW, 0x37f)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            e.reg_write(reg, value)
        if variant is not None:
            for address, body in variant.items():
                assert 0 < len(body) < 4096
                e.mem_map(address, 4096)
                e.mem_write(address, body)
        mask = case.get('mask', 0)
        fault = case.get('fault')
        alias = case.get('alias')
        seed = case.get('seed', 0x10304)
        checksum = case.get('checksum', 0xfffffffc)
        count = case.get('count', 2)
        span = case.get('span', 257)
        iteration = case.get('iteration', 10)
        clip = case.get('clip', (2, -7, 319, 199))
        e.mem_write(SEED, words(seed))
        e.mem_write(CHECKSUM, words(checksum))
        e.mem_write(COUNT, words(count))
        e.mem_write(ITERATION, words(iteration))
        e.mem_write(SAMPLES, SAMPLE_BYTES)
        for i in range(500):
            base = case.get('address', SAMPLES + (i % 7) * 400)
            e.mem_write(REGION + i * 8, words(base, span))

        # A returning child can clear the previous camera and install a fresh one.
        e.mem_write(CONTEXT + 16, words(*clip))
        e.mem_write(CAMERA, words(0 if fault == 'camera' else EYE))
        for stage in range(5):
            for bit, offset in enumerate((0x38, 0x3c, 0x40, 0x50, 0x54)):
                enabled = mask & (1 << bit)
                e.mem_write(EYE + 256 * stage + offset, words(-1 if enabled else 0))
        e.mem_write(BUCKETS, words(END - 5999 * 4 if fault == 'heads' else HEADS))
        e.mem_write(HEADS, bytes(6000 * 4))
        draw = {'queue-root': DRAW, 'first-next': NODES + 4, 'buckets': HEADS + 5998 * 4,
                'iteration': ITERATION}.get(alias, OUTPUT)
        e.mem_write(DRAW, words(END if fault == 'output' else draw))
        if alias != 'empty':
            e.mem_write(HEADS + 5999 * 4, words(END if fault == 'node' else NODES))
            packet = {'queue-root': OUTPUT, 'first-next': 0, 'buckets': 0,
                      'iteration': 99}.get(alias, 0x12340001)
            link = 0 if alias in ('buckets', 'iteration') else NODES + 8
            e.mem_write(NODES, words(packet, END if fault == 'next' else link,
                                     0x12340002, NODES + 16, 0x12340003, 0))
            if alias not in ('first-next', 'buckets', 'iteration'):
                e.mem_write(HEADS + 4 * 3119, words(NODES + 24))
                e.mem_write(HEADS, words(NODES + 32))
                e.mem_write(NODES + 24, words(0x12340004, 0, 0x12340005, 0))
        if fault == 'clear':
            e.mem_protect(HEADS, 6 * 4096, UC_PROT_READ)
        if fault == 'checksum':
            e.mem_protect(CHECKSUM & ~4095, 4096, UC_PROT_READ)
        if fault == 'region':
            e.mem_protect(REGION & ~4095, 4096, UC_PROT_NONE)

        calls, faults, trace = [], [], Trace()

        def observe_access(uc, _kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.add(op, address, size, value)

        def child(uc, address, _size, index):
            calls.append(address)
            trace.add('c', address, 0, 0)
            if case.get('switch'):
                old_camera = read_word(uc, CAMERA)
                uc.mem_write(old_camera + 0x38, b'\x00' * 32)
                uc.mem_write(CAMERA, words(EYE + (index + 1) * 256))
            if fault == 'camera-change':
                uc.mem_write(CAMERA, words(0))
            for reg, value in ((UC_X86_REG_EAX, 0xcccccccc), (UC_X86_REG_ECX, 0x12345678),
                               (UC_X86_REG_EDX, 0x87654321)):
                uc.reg_write(reg, value)
            sp = uc.reg_read(UC_X86_REG_ESP)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        def invalid(_uc, kind, address, size, _value, _data):
            faults.append(('memory', kind, address, size))
            return False

        def interrupt(uc, number, _data):
            assert number == 0
            faults.append(('divide', number))
            uc.emu_stop()

        for i, address in enumerate(PASSES.values()):
            e.hook_add(UC_HOOK_CODE, child, i, begin=address, end=address)
        for lo, hi in ((BASE, BASE + self.size - 1), (RAM, END - 1)):
            e.hook_add(UC_HOOK_MEM_READ, observe_access, 'r', begin=lo, end=hi)
            e.hook_add(UC_HOOK_MEM_WRITE, observe_access, 'w', begin=lo, end=hi)
        e.hook_add(UC_HOOK_MEM_INVALID, invalid)
        e.hook_add(UC_HOOK_INTR, interrupt)
        try:
            if self.scene:
                entry = SCENE if variant is None else CANDIDATE
            else:
                entry = TOUCH if variant is None else SAMPLER
            e.emu_start(entry, STOP, count=250000)
        except UcError:
            if not faults:
                raise
        returned = e.reg_read(UC_X86_REG_EIP) == STOP
        assert e.reg_read(UC_X86_REG_FPCW) == 0x37f and e.reg_read(UC_X86_REG_FPTAG) == 0xffff
        if returned:
            assert not faults and e.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert e.mem_read(STACK, 8 + len(args) * 4) == words(STOP, *args, 0xabcddcba)
        else:
            assert len(faults) == 1, 'instruction budget exhausted'
        result = e.reg_read(UC_X86_REG_EAX) if returned and self.scene else None
        final = dict(returned=returned, result=result, faults=faults, calls=calls,
                     seed=read_word(e, SEED), checksum=read_word(e, CHECKSUM),
                     iteration=read_word(e, ITERATION),
                     image=memory_digest(e, BASE, self.size), ram=memory_digest(e, RAM, END - RAM))
        if variant is None:
            assert returned == (fault is None), (case, final)
            if fault == 'divide':
                assert faults == [('divide', 0)] and final['seed'] == advance(advance(seed))
            elif fault == 'sample':
                assert faults[0][2:] == (END, 1)
                for _ in range(2 + case['samples_before_fault']):
                    seed = advance(seed)
                assert seed == final['seed']
            if returned:
                if self.scene:
                    assert result == read_word(e, DRAW)
                    assert calls == [address for i, address in enumerate(PASSES.values()) if mask & (1 << i)]
                    expected = tuple((v + (i >= 2)) << 8 for i, v in enumerate(clip))
                    assert e.mem_read(CLIP, 16) == words(*expected)
                    if mask & 16:
                        assert not any(e.mem_read(HEADS, 6000 * 4))
                        if not alias:
                            assert e.mem_read(OUTPUT, 24) == words(*range(0x12340001, 0x12340006), 0)
                    if alias == 'iteration':
                        iteration = 99
                    iterations = (40 if iteration < 10 else 2) if iteration else 0
                    updated = (iteration + bool(iteration)) & MASK
                    assert final['iteration'] == (0 if updated == 100 else updated)
                if 'address' not in case:
                    expected = sequence(seed, max(count, 0) // 2, span, iterations, checksum)
                    assert (final['seed'], final['checksum']) == expected, (case, final, expected)
        return dict(final=final, accesses=trace.result())

    def compare(self, variants):
        results = []
        for number, case in enumerate(cases(self.scene)):
            original = self.observe(None, case)
            outcomes = {key: self.observe(value, case) for key, value in variants.items()}
            label = str(number) + ':' + json.dumps(case, sort_keys=True)
            result = row(label, original, outcomes)
            results.append(result)
            comparison = result['comparisons']['candidate']
            if not comparison['final_equal'] or not comparison['ordered_writes_equal']:
                print('Difference:', label, original, comparison, flush=True)
                raise ValueError('first divergent scene/sampler observation')
        return results
