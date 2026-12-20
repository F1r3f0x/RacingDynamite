"""Run the private Windows entries and the complete C owner with identical data."""
from itertools import zip_longest
import struct

from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_INTR,
                     UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                              UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_ESP, UC_X86_REG_EBP,
                              UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_FPCW, UC_X86_REG_FPSW,
                              UC_X86_REG_FPTAG, UC_X86_REG_FP6, UC_X86_REG_FP7)

from cases import (ARENA, END, CONTEXT, LIST, PACKET, FRAME, PALETTE, WORK, CLEAR_WORK, RECT,
                   PITCH, OFFSETS, VIEW, MASK, cases, frame_byte, lookup_byte, signed, slope)
from dispatch import (CLEAR, POINT, LOOKUP, TRIANGLE, LEFT, RIGHT, ROWS, ROOTS, MENU, HUB,
                      ENTRIES, CONTROL_TABLE, ORIGINAL_TABLE, tables)
from memory_digest import memory_digest
from table_init.contract import BASE, STACK, STOP, PRESERVED, VALUES, digest, read_word, row, words

CURSOR = 0x902000
FRAME_SEED = bytes(frame_byte(i) for i in range(640 * 480))
LOOKUP_SEED = bytes(lookup_byte(i) for i in range(131072))
CLEAR_REGS = (UC_X86_REG_ESI, UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_EDX,
              UC_X86_REG_ECX, UC_X86_REG_EDI)
POINT_REGS = (UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP, UC_X86_REG_ECX, UC_X86_REG_EDX)
ACCESS = struct.Struct('<BBII')


def first_difference(a, b):
    return next(((i, left, right) for i, (left, right) in enumerate(
        zip_longest(ACCESS.iter_unpack(a), ACCESS.iter_unpack(b))) if left != right), None)


def prepare(e, c, rva):
    clip, pitch = c.get('clip', VIEW), c.get('pitch', 64)
    left, top, right, bottom = clip
    frame = c.get('frame', FRAME)
    packet = c.get('at', PACKET)
    e.mem_map(ARENA, END - ARENA)
    e.mem_write(FRAME, FRAME_SEED)
    e.mem_write(PALETTE, LOOKUP_SEED)
    e.mem_write(CLEAR_WORK, b'\x66' * 72)
    e.mem_write(0x49c9f0, words(frame, 0x55555555, PALETTE))
    e.mem_write(RECT, words(*clip))
    e.mem_write(0x49ca14, words(right + 1, bottom + 1))
    e.mem_write(0x49ca1c, words(left << 8, top << 8, ((right + 1) << 8) - 1, ((bottom + 1) << 8) - 1))
    e.mem_write(PITCH, words(pitch))
    e.mem_write(OFFSETS, words(*(i * pitch for i in range(600))))
    if 'offset' in c:
        y, offset = c['offset']
        e.mem_write(OFFSETS + 4 * y, words(offset))
    if 'caller' in c:
        e.mem_write(CONTEXT, words(LIST, frame, 0x12345678, PALETTE, *clip))
        pointers = [PACKET + 64 * i for i in range(len(c['packets']))]
        e.mem_write(LIST, words(*pointers, 0))
        for pointer, command in zip(pointers, c['packets'], strict=True):
            e.mem_write(pointer, words(*command))
        args = (CONTEXT,)
    elif rva == ROWS:
        e.mem_write(WORK, words(*c['rows']))
        args = ()
    else:
        raw = words(*c['packet'])
        e.mem_write(packet, raw[:min(END - packet, len(raw))])
        if rva == CLEAR:
            e.mem_map(CURSOR, 4096)
            e.mem_write(CURSOR, words(packet, 1, 2, 3, 4, LIST))
            args = (CURSOR,)
        elif rva in (LEFT, RIGHT):
            args = (packet, packet + 8)
        else:
            args = (packet,)
    for key in ('protect', 'also_protect'):
        if key in c:
            address, perm = c[key]
            e.mem_protect(address & ~4095, 4096, perm)
    return args


def check_original(root, name, case, outcome, events, cpu, pure_c_hub=False):
    final = outcome['final']
    assert final['fault'] == case.get('fault'), (name, final['fault'], case.get('fault'))
    if case.get('arithmetic') and not final['fault']:
        step, start = slope(case['packet'])
        at = WORK + (16 if root == LEFT else 20)
        assert (read_word(cpu, at), read_word(cpu, at - 8)) == (step, start)
    if case.get('pixel'):
        p = case['packet']
        x, y = map(signed, p[1:3])
        l, t, r, b = case.get('clip', VIEW)
        visible = l * 256 <= x < (r + 1) * 256 and t * 256 <= y < (b + 1) * 256
        writes = [(a, size, v) for op, size, a, v in ACCESS.iter_unpack(events) if op == 1]
        if visible:
            offset = y // 256 * case.get('pitch', 64) + x // 256
            lookup = ((p[4] & 255) << 8 | ((p[5] >> 8) & 255)) if root == POINT else (
                (p[3] & 255) << 8 | frame_byte(offset))
            assert writes == [(FRAME + offset, 1, lookup_byte(lookup))], (name, writes)
        else:
            assert not writes
    if case.get('rectangle'):
        _, color, shade = case['packet']
        pixel = lookup_byte(((shade >> 8) & 0xffff00ff) | ((color & 255) << 8))
        l, t, r, b = case['clip']
        pitch, width = case['pitch'], r - l + 1
        assert cpu.mem_read(CLEAR_WORK, 16) == words(width // 16, width % 16, 0, pitch - width)
        for y in range(t, b + 1):
            assert cpu.mem_read(FRAME + pitch * y + l, width) == bytes([pixel]) * width
        assert final['cursor'][1:4] == [FRAME + pitch * (b + 1) + l, pixel * 0x01010101, 0]
    if name == 'changing-shade':
        assert final['cursor'][2] == 0x22114433 and cpu.mem_read(FRAME + 16, 1) == b'\x33'
    if name == 'pipeline':
        pixels = [(op, a - FRAME) for op, size, a, v in ACCESS.iter_unpack(events) if FRAME <= a < FRAME + 4]
        assert pixels == [(0, 3), (0, 2), (1, 3), (0, 1), (1, 2), (0, 0), (1, 1), (1, 0)]
    if 'caller' in case:
        opcodes = [p[0] for p in case['packets']]
        invalid = 14 in opcodes
        assert final['status'] == (MASK if invalid else 0)
        assert final['active'] == (PACKET + opcodes.index(14) * 64 if invalid else 0)
        if not pure_c_hub:
            assert final['slots'] == (opcodes[:opcodes.index(14) + 1] if invalid else opcodes)
        if name.endswith('shape-0'):
            assert final['visits'] == [TRIANGLE, LEFT, RIGHT, ROWS, LEFT, RIGHT, ROWS]


class Oracle:
    def __init__(self, dispatch, root):
        self.dispatch, self.root = dispatch, root
        self.target = dispatch.target
        self.native_inputs = []

    def capture(self, body, name, c, *, collect=False):
        root, d = self.root, self.dispatch
        original = body is None
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        e.mem_map(BASE, d.size)
        e.mem_write(BASE, d.image)
        if not original:
            d.install(e, root, body)
        args = prepare(e, c, root)
        entry = c.get('caller', root)
        direct = 'caller' not in c
        threaded = direct and root in (CLEAR, POINT, LOOKUP)
        addresses = {rva: BASE + rva if original else address for rva, address in ENTRIES.items()}
        resume = addresses[HUB] + tables.LOOP
        stop = resume if threaded and original else STOP
        packet = c.get('at', PACKET)
        table = ORIGINAL_TABLE if original else CONTROL_TABLE
        stack = words(STOP, *args) + b'\xad' * 64
        e.mem_map(STACK & ~4095, 4096)
        e.mem_write(STACK, stack)
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202 | (c.get('df', 0) << 10))
        for reg, value in zip(PRESERVED, VALUES):
            e.reg_write(reg, value)
        e.reg_write(UC_X86_REG_ECX, 0x97531eca)
        e.reg_write(UC_X86_REG_EDX, 0x13572468)
        if direct and original and root != ROWS:
            e.reg_write(UC_X86_REG_ESI, packet)
            e.reg_write(UC_X86_REG_EDI, packet + 8 if root in (LEFT, RIGHT) else LIST)

        fp = [UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG]
        e.reg_write(UC_X86_REG_FPCW, 0x37f)
        e.reg_write(UC_X86_REG_FPSW, 0)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        if c.get('depth'):
            e.reg_write(UC_X86_REG_FP7, (0xc000000000000000, 16383))
            e.reg_write(UC_X86_REG_FP6, (0xc000000000000000, 16384))
            e.reg_write(UC_X86_REG_FPTAG, 0x0fff)
            e.reg_write(UC_X86_REG_FPSW, 6 << 11)
            fp.extend([UC_X86_REG_FP7, UC_X86_REG_FP6])

        def registers(regs):
            return [e.reg_read(reg) for reg in regs]

        fp_before = registers(fp)
        preserved = registers(PRESERVED)
        point_before = registers(POINT_REGS)
        events = bytearray()
        visits, slots, cursors, faults = [], [], [], []
        pending = None
        replacements = 0
        change = c.get('replace')

        def access(uc, kind, address, width, value, write):
            nonlocal replacements, pending
            if table <= address < table + 92:
                assert not write and width == 4 and (address - table) % 4 == 0
                op = (address - table) // 4
                if not d.pure_c_hub:
                    slots.append(op)
                    # Only the relocated code address differs. The two PE tables
                    # and each route to the packet loop are checked independently.
                    events.extend(ACCESS.pack(2, 4, ORIGINAL_TABLE + 4 * op, op))
                if op in (1, 2):
                    pending = registers(POINT_REGS)
                return
            if not write:
                if change and address == change[0]:
                    replacements += 1
                    if replacements == change[1]:
                        uc.mem_write(address, words(change[2]))
                if c.get('four_reads') and address == PALETTE + 0x5f7:
                    replacements += 1
                    uc.mem_write(address, bytes([17 * replacements]))
                value = int.from_bytes(uc.mem_read(address, width), 'little')
            events.extend(ACCESS.pack(write, width, address, value & MASK))

        def boundary(uc, pc, size, rva):
            nonlocal pending
            if pc == resume:
                if not d.pure_c_hub:
                    if pending is not None:
                        assert registers(POINT_REGS) == pending
                        pending = None
                    if slots and slots[-1] == 0:
                        cursors.append(registers(CLEAR_REGS))
            else:
                visits.append(rva)

        def fault(uc, kind, address, width, value, _):
            faults.append((kind, address, width))
            return False

        def interrupt(uc, number, _):
            assert number == 0
            faults.append(('divide', number))
            uc.emu_stop()

        for start, end in ((BASE, BASE + d.size), (ARENA, END)):
            e.hook_add(UC_HOOK_MEM_READ, access, 0, start, end - 1)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 1, start, end - 1)
        if not original:
            e.hook_add(UC_HOOK_MEM_READ, access, 0, CONTROL_TABLE, CONTROL_TABLE + 91)
        for rva in ROOTS:
            address = addresses[rva]
            e.hook_add(UC_HOOK_CODE, boundary, rva, address, address)
        if not direct:
            e.hook_add(UC_HOOK_CODE, boundary, 0, resume, resume)
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        e.hook_add(UC_HOOK_INTR, interrupt)
        try:
            e.emu_start(addresses[entry], stop, count=6000000)
        except UcError:
            if not faults:
                raise
        cursor = status = None
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == stop, (name, hex(e.reg_read(UC_X86_REG_EIP)))
            assert e.reg_read(UC_X86_REG_ESP) == STACK + (0 if original and threaded else 4)
            assert e.mem_read(STACK, len(stack)) == stack
            assert e.reg_read(UC_X86_REG_EFLAGS) & 0x400 == c.get('df', 0) << 10
            assert registers(fp) == fp_before
            if not direct or not original or root in (LEFT, RIGHT):
                assert registers(PRESERVED) == preserved
            elif root in (POINT, LOOKUP):
                assert registers(POINT_REGS) == point_before
            elif root == TRIANGLE:
                assert e.reg_read(UC_X86_REG_EDI) == LIST
            if direct and root == CLEAR:
                cursor = registers(CLEAR_REGS) if original else list(struct.unpack('<6I', e.mem_read(CURSOR, 24)))
                assert cursor[-1] == LIST
            if not direct:
                status = e.reg_read(UC_X86_REG_EAX)
                if not d.pure_c_hub:
                    assert pending is None
        assert len(faults) <= 1
        work = bytes(e.mem_read(CLEAR_WORK, 72))
        result = dict(final=dict(fault=faults[0] if faults else None, visits=visits, slots=slots,
                                 status=status, cursor=cursor, resumes=cursors, active=read_word(e, 0x49c9ec),
                                 work=work.hex(), image=memory_digest(e, BASE, d.size),
                                 arena=memory_digest(e, ARENA, END - ARENA)),
                      accesses=dict(count=len(events) // ACCESS.size, sha256=digest(events)))
        if not direct and d.pure_c_hub:
            # Pure C switch dispatcher uses its own separate ordered-call contract (lisa-raster-dispatcher-v1).
            result['accesses'] = dict(count=0, sha256=digest(b''))
        if original:
            check_original(root, name, c, result, events, e, pure_c_hub=d.pure_c_hub)
            if collect and c.get('caller') == MENU:
                self.native_inputs.append((c, status, work, bytes(e.mem_read(FRAME, 4096))))
        return result, events

    def compare(self, bodies):
        results = []
        for name, c in cases(self.root):
            original, events = self.capture(None, name, c, collect=True)
            assert (original, events) == self.capture(None, name, c), name
            variants = {key: self.capture(body, name, c) for key, body in bodies.items()}
            record = row(name, original, {k: v[0] for k, v in variants.items()})
            for key, (_, trace) in variants.items():
                comparison = record['comparisons'][key]
                if 'caller' in c and self.dispatch.pure_c_hub:
                    events_cmp = b''
                    trace_cmp = b''
                else:
                    events_cmp = events
                    trace_cmp = trace
                assert (trace_cmp == events_cmp) == comparison['ordered_writes_equal']
                if trace_cmp != events_cmp:
                    comparison['first_access_difference'] = first_difference(events_cmp, trace_cmp)
            results.append(record)
        assert self.native_inputs and len({r['case'] for r in results}) == len(results)
        return results
