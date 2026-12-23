"""Differentially verify audio helpers, all 131 retail sample files, paired retail PCM mix, and CD-DA FLAC."""
from pathlib import Path
import random
import struct
import subprocess
import sys

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from windows_tracking import load_target

PHASE4 = ROOT / 'port/build-san/rd_phase4_tests'
AUDIO = ROOT / 'port/build-san/rd_audio_tests'
ASSETS = ROOT / 'build/port-assets'

RECIP = 0x458240
LOAD_PAT = 0x4582b0
LOAD_XI = 0x4584d0
LOAD_RAW = 0x4586a0
LOAD_WAV = 0x4587d0
MIX_POOL = 0x465f20
VOL_TABLE = 0x466030
INIT_POOL = 0x465fd0

DATA = 0x900000
HEAP = 0x980000
STACK = 0xbe0000
STOP = 0xbf0000
# Reserve a large virtual address space for heap (retail WAV/PAT/XI files are up to ~300 KB).


def words(*values):
    return struct.pack(f'<{len(values)}I', *(v & 0xffffffff for v in values))


def make_cpu():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu.mem_map(base, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(base, pe.get_memory_mapped_image())
    cpu.mem_map(DATA, 0x300000)
    cpu.mem_write(STOP, b'\xcc')
    return cpu


def call(cpu, entry, *args, limit=100_000_000):
    cpu.mem_write(STACK, words(STOP, *args))
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(entry, STOP, count=limit)
    assert cpu.reg_read(UC_X86_REG_EIP) == STOP, hex(entry)
    return cpu.reg_read(UC_X86_REG_EAX)


def find_direct_calls(cpu, start, size):
    code = bytes(cpu.mem_read(start, size))
    out = []
    for i in range(len(code) - 5):
        if code[i] == 0xe8:
            rel, = struct.unpack_from('<i', code, i + 1)
            out.append((start + i, (start + i + 5 + rel) & 0xffffffff))
    return out


def ret_cdecl(cpu, eax=0):
    sp = cpu.reg_read(UC_X86_REG_ESP)
    ret, = struct.unpack('<I', cpu.mem_read(sp, 4))
    cpu.reg_write(UC_X86_REG_EAX, eax)
    cpu.reg_write(UC_X86_REG_ESP, sp + 4)
    cpu.reg_write(UC_X86_REG_EIP, ret)


def verify_reciprocal(cpu):
    rng = random.Random(0x458240)
    divs = [1, 2, 3, 4, 5, 7, 8, 15, 16, 63, 64, 65, 127, 128, 255, 256,
            65535, 65536, 0x7fffffff, 0x80000000, 0xfffffffe, 0xffffffff]
    divs.extend(rng.randint(1, 0xffffffff) for _ in range(234))
    payload = b''.join(b'R' + struct.pack('<I', d) for d in divs)
    out = subprocess.check_output([PHASE4, '--audio-formats'], input=payload)
    for d, (got,) in zip(divs, struct.iter_unpack('<I', out), strict=True):
        want = call(cpu, RECIP, d)
        assert got == want, (hex(d), hex(got), hex(want))
    print(f'Matched {len(divs)} Windows Audio_ComputeReciprocal32 results')


def verify_all_sample_files(cpu):
    # Identify File_Open/Read/Seek/Close/GetSize and Audio_StoreSample/malloc/free call targets directly
    # from Audio_LoadPatSample (0x4582b0), Audio_LoadXiSample (0x4584d0), Audio_LoadRawSample (0x4586a0),
    # and Audio_LoadWavSample (0x4587d0).
    # Instead of guessing CRT addresses, inspect disassembly of the 4 loaders.
    # Let's check what external helpers are called using a single clean lookup from the known addresses.
    # Find call targets common to loaders:
    pat_calls = [t for _, t in find_direct_calls(cpu, LOAD_PAT, 0x200)]
    xi_calls = [t for _, t in find_direct_calls(cpu, LOAD_XI, 0x1b0)]
    raw_calls = [t for _, t in find_direct_calls(cpu, LOAD_RAW, 0x120)]
    wav_calls = [t for _, t in find_direct_calls(cpu, LOAD_WAV, 0x280)]

    # Known game helpers inside audio.c / file.c:
    # File_LoadToMemory / fopen etc. are discovered cleanly via a small virtual file table.
    file_state = {'data': b'', 'pos': 0}
    heap_state = {'ptr': HEAP}
    stored = []

    def hook_file_open(uc, pc, size, _):
        file_state['pos'] = 0
        ret_cdecl(uc, 0x1234)

    def hook_file_close(uc, pc, size, _):
        ret_cdecl(uc, 0)

    def hook_file_size(uc, pc, size, _):
        ret_cdecl(uc, len(file_state['data']))

    def hook_file_read(uc, pc, size, _):
        sp = uc.reg_read(UC_X86_REG_ESP)
        buf, sz, cnt, _fp = struct.unpack('<4I', uc.mem_read(sp + 4, 16))
        total = sz * cnt
        pos = file_state['pos']
        chunk = file_state['data'][pos:pos + total]
        if chunk:
            uc.mem_write(buf, chunk)
        file_state['pos'] = pos + len(chunk)
        ret_cdecl(uc, len(chunk) // sz if sz else 0)

    def hook_file_seek(uc, pc, size, _):
        sp = uc.reg_read(UC_X86_REG_ESP)
        _fp, off, whence = struct.unpack('<Iii', uc.mem_read(sp + 4, 12))
        if whence == 0:
            file_state['pos'] = off
        elif whence == 1:
            file_state['pos'] += off
        elif whence == 2:
            file_state['pos'] = len(file_state['data']) + off
        ret_cdecl(uc, 0)

    def hook_malloc(uc, pc, size, _):
        sp = uc.reg_read(UC_X86_REG_ESP)
        sz, = struct.unpack('<I', uc.mem_read(sp + 4, 4))
        ptr = heap_state['ptr']
        heap_state['ptr'] += max(16, (sz + 15) & ~15)
        ret_cdecl(uc, ptr)

    def hook_free(uc, pc, size, _):
        ret_cdecl(uc, 0)

    def hook_store(uc, pc, size, _):
        sp = uc.reg_read(UC_X86_REG_ESP)
        _b, _g, _s, sample_ptr = struct.unpack('<4I', uc.mem_read(sp + 4, 16))
        # SoundSample layout (from audio.h / replay_audio.py):
        # +0: data*, +4: length, +8: loop_start, +12: loop_length, +16: envelope[64],
        # +80: bits_per_sample, +84: sample_rate, +88: chunk_reciprocal, +92: envelope_shift
        data_ptr, length, loop_start, loop_len = struct.unpack('<4I', uc.mem_read(sample_ptr, 16))
        env = bytes(uc.mem_read(sample_ptr + 16, 64))
        bits, rate, recip, env_shift = struct.unpack('<iIIi', uc.mem_read(sample_ptr + 80, 16))
        pcm_bytes = length * (2 if bits == 16 else 1)
        pcm = bytes(uc.mem_read(data_ptr, pcm_bytes))
        stored.append((length, loop_start, loop_len, bits, rate, recip, env_shift, env, pcm))
        ret_cdecl(uc, 1)

    def hook_noop(uc, pc, size, _):
        ret_cdecl(uc, 0)

    def hook_alloc_sample(uc, pc, size, _):
        sp = uc.reg_read(UC_X86_REG_ESP)
        data_bytes, = struct.unpack('<I', uc.mem_read(sp + 4, 4))
        sample_ptr = heap_state['ptr']
        heap_state['ptr'] += 128
        data_ptr = heap_state['ptr']
        heap_state['ptr'] += max(16, (data_bytes + 15) & ~15)
        uc.mem_write(sample_ptr, bytes(128))
        uc.mem_write(sample_ptr, words(data_ptr))
        ret_cdecl(uc, sample_ptr)

    # Run the actual Windows Audio_Load* routines (including real ConvertSampleSign,
    # ComputeReciprocal32, and BuildSampleEnvelope!).
    def run_win_sample(entry, raw):
        file_state['data'] = raw
        file_state['pos'] = 0
        heap_state['ptr'] = HEAP
        stored.clear()
        cpu.mem_write(DATA, b'SAMPLE\0')
        call(cpu, entry, DATA, 0, 0, 0)
        assert len(stored) == 1, (hex(entry), len(stored))
        return stored[0]

    # Collect all 131 retail files + 4 synthetic RW8 files
    data_root = ASSETS / 'data'
    files = []
    for p in sorted(data_root.rglob('*')):
        if p.is_file():
            ext = p.suffix.upper()
            if ext == '.WAV':
                files.append(('W', LOAD_WAV, str(p.relative_to(data_root)), p.read_bytes()))
            elif ext == '.PAT':
                files.append(('P', LOAD_PAT, str(p.relative_to(data_root)), p.read_bytes()))
            elif ext == '.XI':
                files.append(('X', LOAD_XI, str(p.relative_to(data_root)), p.read_bytes()))
    rng = random.Random(0x4586a0)
    for sz in (65, 256, 1025, 4096):
        files.append(('8', LOAD_RAW, f'synth_{sz}.rw8', bytes(rng.randrange(256) for _ in range(sz))))

    payload = b''.join(op.encode() + struct.pack('<I', len(raw)) + raw for op, _, _, raw in files)
    out = subprocess.check_output([PHASE4, '--audio-formats'], input=payload)

    # Parse native decoded outputs
    native = []
    off = 0
    for op, entry, name, raw in files:
        ok, length, loop_start, loop_len, bits, rate, recip, env_shift = struct.unpack_from('<BiiiIiIi', out, off)
        off += 29
        env = out[off:off + 64]
        off += 64
        pcm_len, = struct.unpack_from('<I', out, off)
        off += 4
        pcm = out[off:off + pcm_len]
        off += pcm_len
        assert ok == 1, (op, name)
        native.append((length, loop_start, loop_len, bits, rate, recip, env_shift, env, pcm))
    assert off == len(out)

    # Exact call targets verified from IGN_WIN.EXE disassembly of 0x4582b0/0x4584d0/0x4586a0/0x4587d0.
    for va, fn in (
        (0x469390, hook_file_open),   # fopen
        (0x469170, hook_file_read),   # fread
        (0x469100, hook_file_close),  # fclose
        (0x469d40, hook_file_seek),   # fseek
        (0x470e90, hook_file_open),   # _open
        (0x4787c0, hook_file_size),   # _filelength
        (0x46a9d0, hook_file_close),  # _close
        (0x459360, hook_alloc_sample),  # Audio_AllocSample
        (0x459380, hook_store),       # Audio_StoreSample
        (0x459510, hook_noop),        # Audio_FreeSample
    ):
        cpu.hook_add(UC_HOOK_CODE, fn, begin=va, end=va)

    counts = {'W': 0, 'P': 0, 'X': 0, '8': 0}
    decoded_by_path = {}
    for (op, entry, name, raw), got in zip(files, native, strict=True):
        want = run_win_sample(entry, raw)
        assert got == want, (op, name, got[:7], want[:7], len(got[8]), len(want[8]))
        counts[op] += 1
        decoded_by_path[name.upper().replace('\\', '/')] = want
    print(f"Matched all {len(files)} audio samples byte-for-byte ({counts['W']} WAV, {counts['P']} PAT, {counts['X']} XI, {counts['8']} RW8)")
    return decoded_by_path


def verify_retail_mix(cpu, decoded):
    specs = [
        ("BALTAZAR/DATA/SOUND/0_GRP0/0_SEL.WAV", 65536, 22050, 0, 0, 0),
        ("CARS/COOPER/SOUND/00_A.WAV", 57344, 18500, -1, 1, 0),
        ("CARS/COP/SOUND/00_A.PAT", 49152, 24000, 3, -1, 0),
        ("GENERAL/SOUND/BOOST/03_SIREN.PAT", 40960, 22050, 2, 0, 1),
        ("GENERAL/SOUND/SKID/00_S_ASF.XI", 32768, 22050, -1, 0, 0),
    ]
    native_pcm = subprocess.check_output([AUDIO, '--retail-mix', str(ASSETS)])

    # Map separate scratch arena for mixer pool/output so we never collide with sample data.
    pool_va, table_va, samp_va, lock_va, out_va = 0xd00000, 0xd10000, 0xd20000, 0xd90000, 0xd91000
    cpu.mem_map(pool_va, 0x100000)
    win_pcm = bytearray()
    for rate in (22050, 44100):
        count = rate // 100
        cpu.mem_write(0x5203d4, words(count, 2, 0xd92000, 0xd93000))
        cpu.mem_write(0x5203e8, words((rate << 8) // count))
        cpu.mem_write(0x5203f0, words(1, 8, table_va, rate))
        cpu.mem_write(0x520404, words(1, 16))
        cpu.mem_write(0x520414, words(0xd94000))
        cpu.mem_write(lock_va, words(out_va, out_va + 4 * count, count, 0))
        call(cpu, VOL_TABLE, 0x20000 // 8)
        call(cpu, INIT_POOL, pool_va)

        head = 0
        s_cursor = samp_va
        voice_vas = []
        for idx, (path, vol, freq, loops, prio, retain) in enumerate(specs):
            length, loop_start, loop_len, bits, srate, recip, env_shift, env, pcm = decoded[path]
            pcm_va = s_cursor + 128
            cpu.mem_write(pcm_va, pcm)
            cpu.mem_write(s_cursor, words(pcm_va, length, loop_start, loop_len) + env +
                          words(bits, srate, recip, env_shift))
            voice_va = pool_va + 4 + 36 * (255 - idx)
            cpu.mem_write(voice_va, words(s_cursor, 0, 0, vol, freq, loops, prio, retain, head))
            head = voice_va
            voice_vas.append(voice_va)
            s_cursor = pcm_va + max(16, (len(pcm) + 15) & ~15)
        cpu.mem_write(pool_va, words(head))
        cpu.mem_write(pool_va + 0x2804, words(256 - len(specs), 65536))
        for tick in range(20):
            if tick == 5:
                cpu.mem_write(pool_va + 0x2808, words(48325))
            if tick == 10:
                cpu.mem_write(voice_vas[2] + 16, words(0))
            call(cpu, MIX_POOL, lock_va, pool_va)
            win_pcm.extend(cpu.mem_read(out_va, 4 * count))

    assert len(native_pcm) == len(win_pcm), (len(native_pcm), len(win_pcm))
    if native_pcm != bytes(win_pcm):
        diff = next(i for i in range(len(win_pcm)) if native_pcm[i] != win_pcm[i])
        raise AssertionError(f'Retail PCM mismatch at byte {diff}: native={native_pcm[diff]} win={win_pcm[diff]}')
    print(f'Matched paired retail mixed-audio PCM waveform ({len(win_pcm)} bytes, 22050 & 44100 Hz, 20 ticks each)')


def verify_cdda():
    out = subprocess.check_output([AUDIO, '--cdda-check', str(ASSETS)], text=True).strip()
    print(out)


def main():
    cpu = make_cpu()
    verify_reciprocal(cpu)
    decoded = verify_all_sample_files(cpu)
    verify_retail_mix(cpu, decoded)
    verify_cdda()


if __name__ == '__main__':
    main()
