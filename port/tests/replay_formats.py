"""Differentially verify ChunkInput_*, Gfx_MeshRead*, and text-mesh parsing against Windows."""
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

from replay_road import ROOT, load_target, pefile

CHUNK_ENTER = 0x468b50
CHUNK_LEAVE = 0x468bb0
CHUNK_REM = 0x468c00
CHUNK_U16 = 0x468c40
CHUNK_U32 = 0x468c50
CHUNK_F32 = 0x468c60
CHUNK_CURSOR = 0x52560c
CHUNK_HEAD = 0x525bec

MESH_U8 = 0x463210
MESH_U16 = 0x463220
MESH_U32 = 0x463230
MESH_F32 = 0x463240
MESH_CURSOR = 0x51fcd4

TEXT_NEXT_LINE = 0x4620d0

DATA = 0x900000
HEAP = 0x920000
STACK = 0x990000
STOP = 0x9a0000
RESULT = 0x9a0100


def make_vm():
    _, raw = load_target(ROOT)
    pe = pefile.PE(data=raw)
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0xb0000)
    cpu.mem_write(STOP, b'\xcc')
    cpu.mem_write(STOP + 0x10, b'\xd9\x1d' + struct.pack('<I', RESULT))  # fstp dword ptr [RESULT]

    heap_ptr = [HEAP]

    # Resolve calloc/free calls directly from ChunkInput_Enter/Leave disassembly.
    def find_call(addr):
        code = bytes(cpu.mem_read(addr, 0x70))
        calls = []
        for i in range(len(code) - 5):
            if code[i] == 0xe8:
                rel, = struct.unpack_from('<i', code, i + 1)
                target = (addr + i + 5 + rel) & 0xffffffff
                if 0x468d00 <= target < 0x475000:
                    calls.append(target)
        return calls

    calloc_va = find_call(CHUNK_ENTER)[0]
    free_va = find_call(CHUNK_LEAVE)[0]

    def hook_calloc(uc, pc, size, _):
        sp = uc.reg_read(UC_X86_REG_ESP)
        ret, n, sz = struct.unpack('<3I', uc.mem_read(sp, 12))
        ptr = heap_ptr[0]
        total = n * sz
        heap_ptr[0] += max(16, (total + 15) & ~15)
        uc.mem_write(ptr, bytes(total))
        uc.reg_write(UC_X86_REG_EAX, ptr)
        uc.reg_write(UC_X86_REG_ESP, sp + 4)
        uc.reg_write(UC_X86_REG_EIP, ret)

    def hook_free(uc, pc, size, _):
        sp = uc.reg_read(UC_X86_REG_ESP)
        ret, = struct.unpack('<I', uc.mem_read(sp, 4))
        uc.reg_write(UC_X86_REG_ESP, sp + 4)
        uc.reg_write(UC_X86_REG_EIP, ret)

    cpu.hook_add(UC_HOOK_CODE, hook_calloc, begin=calloc_va, end=calloc_va)
    cpu.hook_add(UC_HOOK_CODE, hook_free, begin=free_va, end=free_va)

    def call(entry, *args, fp32=False):
        cpu.mem_write(STACK, struct.pack('<' + 'I' * (1 + len(args)), STOP + (0x10 if fp32 else 0), *args))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        end = STOP + (0x16 if fp32 else 0)
        cpu.emu_start(entry, end, count=200000)
        assert cpu.reg_read(UC_X86_REG_EIP) == end, hex(entry)
        if fp32:
            return struct.unpack('<I', cpu.mem_read(RESULT, 4))[0]
        return cpu.reg_read(UC_X86_REG_EAX)

    return cpu, call


def verify_chunk_input(binary, cpu, call):
    # Nested chunk stream with empty-stack R/L, u16/u32/f32 reads, unread trailing bytes skipped on leave, and empty inner chunk.
    inner_payload = struct.pack('<HIff', 0xbeef, 0xdeadcafe, 1.5, -3.25) + b'\xaa\xbb\xcc'
    inner = struct.pack('<HI', 0x1234, 6 + len(inner_payload)) + inner_payload
    empty = struct.pack('<HI', 0x5678, 6)
    outer = struct.pack('<HI', 0x4d4d, 6 + len(inner) + len(empty)) + inner + empty
    ops = b'RLERERWDFRLRERLR'
    payload = struct.pack('<I', len(outer)) + outer + struct.pack('<I', len(ops)) + ops
    out = subprocess.check_output([binary, '--chunk-readers'], input=payload)

    cpu.mem_write(DATA, outer)
    cpu.mem_write(CHUNK_CURSOR, struct.pack('<I', DATA))
    cpu.mem_write(CHUNK_HEAD, struct.pack('<I', 0))
    for i, op in enumerate(ops.decode()):
        ok, got_val, got_cur = struct.unpack_from('<BII', out, i * 9)
        assert ok == 1 or (op in ('R', 'L') and ok == 0), (i, op, ok)
        if i == 1:
            assert op == 'L' and ok == 0
        if op == 'E':
            want_val = call(CHUNK_ENTER) & 0xffff
        elif op == 'L':
            call(CHUNK_LEAVE)
            want_val = 0
        elif op == 'R':
            want_val = call(CHUNK_REM)
        elif op == 'W':
            want_val = call(CHUNK_U16) & 0xffff
        elif op == 'D':
            want_val = call(CHUNK_U32)
        elif op == 'F':
            want_val = call(CHUNK_F32, fp32=True)
        want_cur, = struct.unpack('<I', cpu.mem_read(CHUNK_CURSOR, 4))
        assert (got_val, got_cur) == (want_val, want_cur - DATA), (i, op, (got_val, got_cur), (want_val, want_cur - DATA))
    print(f'Matched {len(ops)} Windows ChunkInput_Enter/Leave/HasRemaining/ReadU16/ReadU32/ReadF32 operations')


def verify_mesh_readers(binary, cpu, call):
    # Test aligned and intentionally unaligned u8/u16/u32/f32 reads including negative/subnormal floats.
    buf = (struct.pack('<BHIf', 0xab, 0xcdef, 0x12345678, -42.75) +
           struct.pack('<BHII', 0x55, 0x0102, 0x80000000, 0x00000001) +
           struct.pack('<ff', 0.0, 3.1415925))
    ops = b'BWDFBWDFFF'
    payload = struct.pack('<I', len(buf)) + buf + struct.pack('<I', len(ops)) + ops
    out = subprocess.check_output([binary, '--chunk-readers'], input=payload)

    cpu.mem_write(DATA, buf)
    cpu.mem_write(MESH_CURSOR, struct.pack('<I', DATA))
    for i, op in enumerate(ops.decode()):
        ok, got_val, got_cur = struct.unpack_from('<BII', out, i * 9)
        assert ok == 1
        if op == 'B':
            want_val = call(MESH_U8) & 0xff
        elif op == 'W':
            want_val = call(MESH_U16) & 0xffff
        elif op == 'D':
            want_val = call(MESH_U32)
        elif op == 'F':
            want_val = call(MESH_F32, fp32=True)
        want_cur, = struct.unpack('<I', cpu.mem_read(MESH_CURSOR, 4))
        assert (got_val, got_cur) == (want_val, want_cur - DATA), (i, op, (got_val, got_cur), (want_val, want_cur - DATA))
    print(f'Matched {len(ops)} Windows Gfx_MeshReadU8/U16/U32/F32 reads (aligned and unaligned)')


def verify_text_mesh(binary, cpu, call):
    # Compare Gfx_TextMeshNextLine directly against native text_mesh_next_line on LF, CRLF, CR, blank lines, EOF, and mixed runs.
    samples = [
        b'hdr\n3\n0 0 0\n',
        b'hdr\r\n\r\n3\r\n',
        b'hdr\r3\r',
        b'hdr\n\n',
        b'hdr\n\r\n\r3\n',
        b'\r\nfirst',
        b'\n\r\n',
    ]
    # Native also safely returns npos on inputs with no CR/LF; IGN_WIN.EXE 0x4620d0
    # loops on (c != 10 && c != 13) before a dead (c == 0) check (see graphics_text_mesh.c).
    native_only = [b'no_newline_at_all', b'']
    all_samples = samples + native_only
    nl_payload = b''.join(struct.pack('<I', len(s)) + s for s in all_samples)
    nl_out = subprocess.check_output([binary, '--text-next-line'], input=nl_payload)
    for i, s in enumerate(samples):
        cpu.mem_write(DATA, s + b'\0' * 16)
        ptr = call(TEXT_NEXT_LINE, DATA)
        want_off = 0xffffffff if ptr == 0 else (ptr - DATA)
        got_off, = struct.unpack_from('<I', nl_out, i * 4)
        assert got_off == want_off, (i, s, got_off, want_off)
    for j, s in enumerate(native_only):
        got_off, = struct.unpack_from('<I', nl_out, (len(samples) + j) * 4)
        assert got_off == 0xffffffff, (s, got_off)
    # Check parse_text_mesh handles 4-int face lines ("ignored i0 i1 i2"), 1000.0f scale, and partial vertex line reuse.
    tm = b'header\r\n3\r\n1.5 -2.25 0.5\r\n0 1 0\r\n0.25 0.5\r\n3 0 1 2\n3 2 1 0\n'
    out = subprocess.check_output([binary, '--text-mesh'], input=struct.pack('<I', len(tm)) + tm)
    ok, vc, fc = struct.unpack_from('<BII', out, 0)
    assert (ok, vc, fc) == (1, 3, 2), (ok, vc, fc)
    v0 = struct.unpack_from('<fff', out, 9)
    v2 = struct.unpack_from('<fff', out, 9 + 24)
    f0 = struct.unpack_from('<III', out, 9 + 36)
    f1 = struct.unpack_from('<III', out, 9 + 48)
    assert v0 == (1500.0, -2250.0, 500.0), v0
    assert v2 == (250.0, 500.0, 0.0), v2
    assert (f0, f1) == ((0, 1, 2), (2, 1, 0)), (f0, f1)
    print(f'Matched {len(samples)} Windows Gfx_TextMeshNextLine cases, {len(native_only)} safe no-newline EOF cases, and 4-int face line + partial vertex text-mesh parse')


def main():
    binary = ROOT / 'port/build-san/rd_phase4_tests'
    cpu, call = make_vm()
    verify_chunk_input(binary, cpu, call)
    verify_mesh_readers(binary, cpu, call)
    verify_text_mesh(binary, cpu, call)


if __name__ == '__main__':
    main()
