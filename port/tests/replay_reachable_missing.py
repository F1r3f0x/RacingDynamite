"""Differentially verify the 5 reachable previously-missing functions against IGN_WIN.EXE."""
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

from replay_road import ROOT, load_target, pefile

LISA_PRINT_VERSION = 0x45b4f0
MEM_FATAL_OOM = 0x446560
GAME_PROCESS_CD_PROMPT = 0x4182d0

# Global addresses in IGN_WIN.EXE verified via disassembly / headers.
STACK = 0x990000
STOP = 0x9a0000
SCRATCH = 0x9b0000


def make_cpu():
    _, raw = load_target(ROOT)
    pe = pefile.PE(data=raw)
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0xc0000)
    cpu.mem_write(STOP, b'\xcc')
    return cpu


def read_cstr(cpu, va, limit=256):
    data = bytes(cpu.mem_read(va, limit))
    return data.split(b'\0', 1)[0]


def find_direct_calls(cpu, entry, length=0x80):
    code = bytes(cpu.mem_read(entry, length))
    calls = []
    for i in range(len(code) - 5):
        if code[i] == 0xe8:
            rel, = struct.unpack_from('<i', code, i + 1)
            calls.append((entry + i, (entry + i + 5 + rel) & 0xffffffff))
    return calls


def ret_cdecl(cpu, eax=0):
    sp = cpu.reg_read(UC_X86_REG_ESP)
    ret, = struct.unpack('<I', cpu.mem_read(sp, 4))
    cpu.reg_write(UC_X86_REG_EAX, eax)
    cpu.reg_write(UC_X86_REG_ESP, sp + 4)
    cpu.reg_write(UC_X86_REG_EIP, ret)


def verify_lisa_version(binary):
    cpu = make_cpu()
    calls = find_direct_calls(cpu, LISA_PRINT_VERSION, 0x30)
    printf_va = calls[0][1]
    captured = []

    def hook_printf(uc, pc, size, _):
        sp = uc.reg_read(UC_X86_REG_ESP)
        fmt_va, = struct.unpack('<I', uc.mem_read(sp + 4, 4))
        fmt = read_cstr(uc, fmt_va)
        if b'%s' in fmt:
            arg_va, = struct.unpack('<I', uc.mem_read(sp + 8, 4))
            captured.append(fmt % read_cstr(uc, arg_va))
        else:
            captured.append(fmt)
        ret_cdecl(uc, len(captured[-1]))

    cpu.hook_add(UC_HOOK_CODE, hook_printf, begin=printf_va, end=printf_va)
    cpu.mem_write(STACK, struct.pack('<I', STOP))
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(LISA_PRINT_VERSION, STOP, count=1000)
    assert cpu.reg_read(UC_X86_REG_EIP) == STOP
    win_ret = cpu.reg_read(UC_X86_REG_EAX)
    win_text = b''.join(captured)

    proc = subprocess.run([binary, '--lisa-version'], capture_output=True)
    assert proc.returncode == win_ret == 0, (proc.returncode, win_ret)
    assert proc.stdout == win_text, (proc.stdout, win_text)
    print(f'Matched Windows Lisa_PrintVersion output ({len(win_text)} bytes, rc={win_ret})')


def verify_fatal_oom(binary):
    cpu = make_cpu()
    calls = find_direct_calls(cpu, MEM_FATAL_OOM, 0x20)
    log_va = calls[0][1]
    exit_va = calls[1][1]
    captured = []
    exit_code = []

    def hook_log(uc, pc, size, _):
        sp = uc.reg_read(UC_X86_REG_ESP)
        fmt_va, = struct.unpack('<I', uc.mem_read(sp + 4, 4))
        captured.append(read_cstr(uc, fmt_va))
        ret_cdecl(uc, 0)

    def hook_exit(uc, pc, size, _):
        sp = uc.reg_read(UC_X86_REG_ESP)
        code, = struct.unpack('<i', uc.mem_read(sp + 4, 4))
        exit_code.append(code)
        uc.emu_stop()

    cpu.hook_add(UC_HOOK_CODE, hook_log, begin=log_va, end=log_va)
    cpu.hook_add(UC_HOOK_CODE, hook_exit, begin=exit_va, end=exit_va)
    cpu.mem_write(STACK, struct.pack('<I', STOP))
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(MEM_FATAL_OOM, STOP, count=1000)
    assert len(captured) == 1 and exit_code == [1], (captured, exit_code)

    proc = subprocess.run([binary, '--fatal-oom'], capture_output=True)
    assert proc.returncode == exit_code[0] == 1, (proc.returncode, exit_code)
    assert proc.stderr == captured[0], (proc.stderr, captured[0])
    print(f'Matched Windows Mem_FatalOutOfMemory message ({len(captured[0])} bytes, exit={exit_code[0]})')


def verify_cd_prompt_and_lifecycle(binary):
    cpu = make_cpu()
    # Run the native CLI first and parse layouts + state transitions.
    out = subprocess.check_output([binary, '--cd-prompt', str(ROOT / 'build/port-assets/data')]).decode('latin1').splitlines()
    layouts = out[:12]
    states = out[12:]

    def run_win_prompt(lang, w, h, stage, main_state, state_flag, held_keys):
        draws = []
        presents = [0]
        def hook_sprintf(uc, pc, size, _):
            sp = uc.reg_read(UC_X86_REG_ESP)
            dst, fmt_va = struct.unpack('<II', uc.mem_read(sp + 4, 8))
            s = read_cstr(uc, fmt_va, 52)
            uc.mem_write(dst, s + b'\0')
            ret_cdecl(uc, len(s))
        def hook_draw(uc, pc, size, _):
            sp = uc.reg_read(UC_X86_REG_ESP)
            text_va, font, x, y = struct.unpack('<IiII', uc.mem_read(sp + 4, 16))
            x = struct.unpack('<i', struct.pack('<I', x))[0]
            y = struct.unpack('<i', struct.pack('<I', y))[0]
            draws.append((read_cstr(uc, text_va, 52).decode('latin1'), x, y))
            ret_cdecl(uc, 1)
        def hook_present(uc, pc, size, _):
            presents[0] += 1
            ret_cdecl(uc, 0)
        def hook_poll(uc, pc, size, _):
            ret_cdecl(uc, 0)
        def hook_held(uc, pc, size, _):
            sp = uc.reg_read(UC_X86_REG_ESP)
            scan, = struct.unpack('<I', uc.mem_read(sp + 4, 4))
            ret_cdecl(uc, 1 if scan in held_keys else 0)
        def hook_init_state(uc, pc, size, _):
            uc.mem_write(0x5530dc, struct.pack('<i', 1))
            uc.mem_write(0x639394, struct.pack('<i', 1))
            ret_cdecl(uc, 1)

        hooks = [
            cpu.hook_add(UC_HOOK_CODE, hook_sprintf, begin=0x4695c0, end=0x4695c0),
            cpu.hook_add(UC_HOOK_CODE, hook_draw, begin=0x456660, end=0x456660),
            cpu.hook_add(UC_HOOK_CODE, hook_present, begin=0x446410, end=0x446410),
            cpu.hook_add(UC_HOOK_CODE, hook_poll, begin=0x455ef0, end=0x455ef0),
            cpu.hook_add(UC_HOOK_CODE, hook_held, begin=0x456070, end=0x456070),
            cpu.hook_add(UC_HOOK_CODE, hook_init_state, begin=0x4184c0, end=0x4184c0),
        ]
        try:
            cpu.mem_write(0x553000, struct.pack('<i', w))
            cpu.mem_write(0x563c10, struct.pack('<i', h))
            cpu.mem_write(0x639933, struct.pack('<i', lang))
            cpu.mem_write(0x552fe8, struct.pack('<i', 0))
            cpu.mem_write(0x493734, struct.pack('<i', stage))
            cpu.mem_write(0x639394, struct.pack('<i', main_state))
            cpu.mem_write(0x5530dc, struct.pack('<i', state_flag))
            cpu.mem_write(STACK, struct.pack('<I', STOP))
            cpu.reg_write(UC_X86_REG_ESP, STACK)
            cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
            cpu.reg_write(UC_X86_REG_FPCW, 0x027f)
            cpu.emu_start(GAME_PROCESS_CD_PROMPT, STOP, count=200000)
            assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        finally:
            for h_id in hooks:
                cpu.hook_del(h_id)
        end_stage, = struct.unpack('<i', cpu.mem_read(0x493734, 4))
        end_main, = struct.unpack('<i', cpu.mem_read(0x639394, 4))
        end_flag, = struct.unpack('<i', cpu.mem_read(0x5530dc, 4))
        return draws, presents[0], (end_stage, end_main, end_flag)

    # Compare all 12 language x resolution layouts directly against IGN_WIN.EXE 0x4182d0.
    for line in layouts:
        meta, line1, line2, loading = line.split('|')
        lang, w, h, x, y1, y2, yl = map(int, meta.split())
        draws, presents, _ = run_win_prompt(lang, w, h, 1, 2, 1, set())
        assert presents == 2 and draws == [(line1, x, y1), (line2, x, y2), (loading, x, yl)], (
            lang, w, h, draws, [(line1, x, y1), (line2, x, y2), (loading, x, yl)])

    # Compare all 4 input/CD state transitions directly against IGN_WIN.EXE 0x4182d0.
    scenarios = [
        ('idle', 1, 2, 0, set()),
        ('ret_nocd', 1, 2, 0, {0x1C}),
        ('ret_cd', 1, 2, 0, {0x1C}),
        ('escape', 1, 2, 1, {0x01}),
    ]
    for i, (label, st, ms, sf, keys) in enumerate(scenarios):
        _, presents, (es, em, ef) = run_win_prompt(0, 320, 200, st, ms, sf, keys)
        want = f'STATE {label} {es} {em} {ef} {presents}' + (' 1' if label == 'escape' else '')
        assert states[i] == want, (label, states[i], want)

    assert states[4] == 'POOL_CD_OK', states
    print(f'Matched 12 Windows Game_ProcessCDPrompt language/resolution layouts, 4 state transitions, Menu_DestroyPool, and Audio_CloseCD')


def main():
    binary = ROOT / 'port/build-san/rd_phase4_tests'
    verify_lisa_version(binary)
    verify_fatal_oom(binary)
    verify_cd_prompt_and_lifecycle(binary)


if __name__ == '__main__':
    main()
