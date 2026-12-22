"""Live memory scanner and symbol watcher for IGN_WIN.EXE, C89 builds, and future port/core."""
import argparse
import json
import os
from pathlib import Path
import socket
import struct
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_PREFIX = ROOT / 'build/play-wine'
DEFAULT_GAME_DIR = ROOT / 'build/play-original'

MEMHELPER_C = r'''
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HANDLE g_proc = NULL;
static DWORD g_pid = 0;
static int g_launched = 0;

static void reply_hex(const unsigned char *buf, DWORD len) {
    static const char hex[] = "0123456789abcdef";
    DWORD i;
    fputs("OK ", stdout);
    for (i = 0; i < len; ++i) {
        putchar(hex[(buf[i] >> 4) & 0xF]);
        putchar(hex[buf[i] & 0xF]);
    }
    putchar('\n');
    fflush(stdout);
}

static void list_writable_regions(void) {
    MEMORY_BASIC_INFORMATION mbi;
    DWORD addr = 0x00010000;
    while (addr < 0x7FFF0000) {
        DWORD prot;
        if (!VirtualQueryEx(g_proc, (LPCVOID)addr, &mbi, sizeof(mbi))) {
            break;
        }
        prot = mbi.Protect & 0xFF;
        if (mbi.State == MEM_COMMIT && !(mbi.Protect & PAGE_GUARD) &&
            (prot == PAGE_READWRITE || prot == PAGE_WRITECOPY ||
             prot == PAGE_EXECUTE_READWRITE || prot == PAGE_EXECUTE_WRITECOPY)) {
            printf("REG %08lx %08lx\n", (unsigned long)mbi.BaseAddress, (unsigned long)mbi.RegionSize);
        }
        if ((DWORD)mbi.BaseAddress + mbi.RegionSize <= addr) {
            break;
        }
        addr = (DWORD)mbi.BaseAddress + mbi.RegionSize;
    }
    puts("END");
    fflush(stdout);
}

static BOOL attach_window(void) {
    HWND hwnd = FindWindowA("Ignition", NULL);
    DWORD pid = 0;
    if (!hwnd) return FALSE;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!pid) return FALSE;
    g_proc = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
    if (!g_proc) return FALSE;
    g_pid = pid;
    return TRUE;
}

static BOOL attach_pid(DWORD pid) {
    g_proc = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
    if (!g_proc) return FALSE;
    g_pid = pid;
    return TRUE;
}

static BOOL launch_exe(const char *exe_path) {
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    char cmdline[MAX_PATH];
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    strncpy(cmdline, exe_path, sizeof(cmdline) - 1);
    cmdline[sizeof(cmdline) - 1] = '\0';
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (!CreateProcessA(exe_path, cmdline, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        return FALSE;
    }
    CloseHandle(pi.hThread);
    g_proc = pi.hProcess;
    g_pid = pi.dwProcessId;
    g_launched = 1;
    return TRUE;
}

int main(int argc, char **argv) {
    char line[512];
    unsigned char *buf;
    DWORD buf_cap = 65536;
    if (argc < 2) {
        puts("ERR usage: memhelper <window|pid:N|launch:PATH>");
        return 10;
    }
    if (strcmp(argv[1], "window") == 0) {
        if (!attach_window()) {
            puts("ERR window-not-found");
            return 11;
        }
    } else if (strncmp(argv[1], "pid:", 4) == 0) {
        if (!attach_pid((DWORD)strtoul(argv[1] + 4, NULL, 10))) {
            puts("ERR open-process-failed");
            return 12;
        }
    } else if (strncmp(argv[1], "launch:", 7) == 0) {
        if (!launch_exe(argv[1] + 7)) {
            printf("ERR launch-failed %lu\n", (unsigned long)GetLastError());
            return 13;
        }
    } else {
        puts("ERR bad-mode");
        return 14;
    }

    buf = (unsigned char *)malloc(buf_cap);
    if (!buf) return 15;
    printf("READY %lu\n", (unsigned long)g_pid);
    fflush(stdout);

    while (fgets(line, sizeof(line), stdin)) {
        if (strncmp(line, "QUIT", 4) == 0) {
            puts("BYE");
            fflush(stdout);
            break;
        } else if (strncmp(line, "SCAN_REGIONS", 12) == 0) {
            list_writable_regions();
        } else if (strncmp(line, "READ ", 5) == 0) {
            DWORD addr = 0, len = 0, got = 0;
            if (sscanf(line + 5, "%lx %lu", &addr, &len) != 2 || len == 0 || len > 1048576) {
                puts("ERR bad-read-args");
                fflush(stdout);
                continue;
            }
            if (len > buf_cap) {
                unsigned char *nb = (unsigned char *)realloc(buf, len);
                if (!nb) {
                    puts("ERR oom");
                    fflush(stdout);
                    continue;
                }
                buf = nb;
                buf_cap = len;
            }
            if (!ReadProcessMemory(g_proc, (LPCVOID)addr, buf, len, &got) || got != len) {
                printf("ERR rpm %lu %lu\n", (unsigned long)GetLastError(), (unsigned long)got);
                fflush(stdout);
                continue;
            }
            reply_hex(buf, got);
        } else {
            puts("ERR unknown-cmd");
            fflush(stdout);
        }
    }
    free(buf);
    if (g_launched && g_proc) {
        TerminateProcess(g_proc, 0);
    }
    if (g_proc) CloseHandle(g_proc);
    return 0;
}
'''


class WineMemBackend:
    """Line-oriented wrapper around build/diag-bin/memhelper.exe."""
    def __init__(self, mode, *, prefix=DEFAULT_PREFIX, cwd=DEFAULT_GAME_DIR):
        sys.path.insert(0, str(ROOT / 'tools'))
        from port_cd import compile_win32_helper
        exe = compile_win32_helper('memhelper', MEMHELPER_C, ['KERNEL32.LIB', 'USER32.LIB'])
        env = dict(os.environ, WINEPREFIX=str(Path(prefix).resolve()), WINEDEBUG='-all')
        env.pop('WAYLAND_DISPLAY', None)
        self.proc = subprocess.Popen(
            ['wine', str(exe), mode],
            cwd=str(Path(cwd).resolve()),
            env=env,
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
        )
        ready = self.proc.stdout.readline().strip()
        if not ready.startswith('READY '):
            err = self.proc.stderr.read()
            self.close()
            raise RuntimeError(f'memhelper failed: {ready!r} {err}')
        self.pid = int(ready.split()[1])

    def read(self, addr, length):
        self.proc.stdin.write(f'READ {addr:x} {length}\n')
        self.proc.stdin.flush()
        resp = self.proc.stdout.readline().strip()
        if not resp.startswith('OK '):
            raise IOError(f'READ 0x{addr:08x} ({length}) failed: {resp}')
        return bytes.fromhex(resp[3:])

    def regions(self):
        self.proc.stdin.write('SCAN_REGIONS\n')
        self.proc.stdin.flush()
        out = []
        while True:
            line = self.proc.stdout.readline().strip()
            if not line or line == 'END':
                break
            if line.startswith('REG '):
                _, base, size = line.split()
                out.append((int(base, 16), int(size, 16)))
        return out

    def close(self):
        if self.proc.poll() is None:
            try:
                self.proc.stdin.write('QUIT\n')
                self.proc.stdin.flush()
                self.proc.wait(timeout=3)
            except Exception:
                self.proc.kill()
                self.proc.wait()


class UnixSocketMemBackend:
    """Client protocol for future C++ port/core debug Unix-domain socket (Phase 3+)."""
    def __init__(self, socket_path):
        self.sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self.sock.connect(str(socket_path))
        self.rfile = self.sock.makefile('r', encoding='utf-8')
        self.wfile = self.sock.makefile('w', encoding='utf-8')

    def read(self, addr, length):
        self.wfile.write(f'READ {addr:x} {length}\n')
        self.wfile.flush()
        resp = self.rfile.readline().strip()
        if not resp.startswith('OK '):
            raise IOError(f'Socket READ failed: {resp}')
        return bytes.fromhex(resp[3:])

    def snapshot(self):
        """Get one native engine snapshot from the frame serving the request."""
        self.wfile.write('SNAPSHOT\n')
        self.wfile.flush()
        resp = self.rfile.readline().strip()
        if not resp.startswith('OK '):
            raise IOError(f'Socket SNAPSHOT failed: {resp}')
        return json.loads(resp[3:])

    def regions(self):
        self.wfile.write('SCAN_REGIONS\n')
        self.wfile.flush()
        out = []
        while True:
            line = self.rfile.readline().strip()
            if not line or line == 'END':
                break
            if line.startswith('REG '):
                _, base, size = line.split()
                out.append((int(base, 16), int(size, 16)))
        return out

    def close(self):
        try:
            self.wfile.write('QUIT\n')
            self.wfile.flush()
        except OSError:
            pass
        self.sock.close()


def _open_backend(args):
    if args.socket:
        return UnixSocketMemBackend(args.socket)
    if args.pid is not None:
        mode = f'pid:{args.pid}'
    elif args.launch:
        mode = f'launch:{args.launch}'
    else:
        mode = 'window'
    return WineMemBackend(mode, prefix=args.prefix, cwd=args.game_dir)


def _read_snapshot(backend, schema, *, racer_count=2):
    from port_state_schema import DYNAMIC_ARRAYS, STRUCT_DEFS, TYPE_FORMATS, decode_struct, decode_value
    scalars = {}
    dyn_bases = {}
    for name, va, dtype in schema.scalar_specs():
        _, sz = TYPE_FORMATS[dtype]
        try:
            raw = backend.read(va, sz)
            val = decode_value(raw, 0, dtype)
        except IOError:
            val = None
        if dtype == 'ptr32' and val is not None:
            scalars[name] = f'0x{val:08x}'
            dyn_bases[name] = val
        else:
            scalars[name] = val

    surface = None
    surf_va = schema.symbol_va('g_nativePrimarySurface')
    if surf_va is not None:
        try:
            surface = decode_struct(backend.read(surf_va, STRUCT_DEFS['GfxSurfaceRecord']['size']), 'GfxSurfaceRecord')
        except IOError:
            surface = None

    racers = []
    num_racers = scalars.get('g_NumRacers') or 0
    limit = min(max(num_racers, 0), racer_count) if num_racers else 0
    for idx in range(limit):
        item = {'index': idx}
        for ptr_name, struct_name, max_c in DYNAMIC_ARRAYS:
            if idx >= max_c:
                continue
            base = dyn_bases.get(ptr_name)
            if not base:
                continue
            sz = STRUCT_DEFS[struct_name]['size']
            try:
                item[struct_name] = decode_struct(backend.read(base + idx * sz, sz), struct_name)
            except IOError:
                pass
        racers.append(item)

    return {'scalars': scalars, 'primary_surface': surface, 'racers': racers}, dyn_bases


def _scan_memory(backend, dtype, target_val, start, end, prev_hits=None):
    from port_state_schema import TYPE_FORMATS
    fmt, sz = TYPE_FORMATS[dtype]
    hits = {}
    if prev_hits is None:
        step = 1 if sz == 1 else sz
        if target_val is None:
            needle = None
        else:
            needle = struct.pack(fmt, target_val)
        addr = start
        while addr < end:
            chunk_len = min(65536, end - addr)
            try:
                data = backend.read(addr, chunk_len)
            except IOError:
                addr += chunk_len
                continue
            for off in range(0, len(data) - sz + 1, step):
                if needle is None or data[off:off + sz] == needle:
                    hits[addr + off] = struct.unpack_from(fmt, data, off)[0]
            addr += chunk_len
        return hits

    for addr, old_val in prev_hits.items():
        try:
            raw = backend.read(addr, sz)
        except IOError:
            continue
        cur = struct.unpack(fmt, raw)[0]
        if target_val == 'changed' and cur != old_val:
            hits[addr] = cur
        elif target_val == 'unchanged' and cur == old_val:
            hits[addr] = cur
        elif target_val == 'increased' and cur > old_val:
            hits[addr] = cur
        elif target_val == 'decreased' and cur < old_val:
            hits[addr] = cur
        elif isinstance(target_val, (int, float)) and cur == target_val:
            hits[addr] = cur
    return hits


def _parse_scalar(text, dtype):
    if dtype in ('f32', 'f64'):
        return float(text)
    return int(text, 0)


def main():
    sys.path.insert(0, str(ROOT / 'tools'))
    from port_state_schema import load_schema, parse_address_expr

    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--target', choices=('original', 'build'), default='original')
    cli.add_argument('--prefix', type=Path, default=DEFAULT_PREFIX)
    cli.add_argument('--game-dir', type=Path, default=DEFAULT_GAME_DIR)
    cli.add_argument('--pid', type=int, default=None)
    cli.add_argument('--launch', type=str, default=None, help='Launch exe path inside game-dir instead of attaching')
    cli.add_argument('--socket', type=Path, default=None, help='Unix socket for future C++ port/core backend')

    sub = cli.add_subparsers(dest='cmd', required=True)
    sub.add_parser('native-snapshot', help='Read the native engine state for one frame via --socket')

    p_lookup = sub.add_parser('lookup', help='Search symbol names or resolve a VA/expression')
    p_lookup.add_argument('query')
    p_lookup.add_argument('--limit', type=int, default=25)

    p_snap = sub.add_parser('snapshot', help='Read one decoded snapshot of scalars, surface, and racers')
    p_snap.add_argument('--racers', type=int, default=2)

    p_watch = sub.add_parser('watch', help='Stream decoded state snapshots periodically')
    p_watch.add_argument('--interval', type=float, default=0.5)
    p_watch.add_argument('--count', type=int, default=0, help='0 = run until Ctrl+C')
    p_watch.add_argument('--racers', type=int, default=1)

    p_scan = sub.add_parser('scan', help='Interactive or scripted value/delta memory scanner')
    p_scan.add_argument('--type', dest='dtype', choices=('i8', 'u8', 'i16', 'u16', 'i32', 'u32', 'f32', 'f64'), default='i32')
    p_scan.add_argument('--start', type=lambda s: int(s, 0), default=0x00470000)
    p_scan.add_argument('--end', type=lambda s: int(s, 0), default=0x00650000)
    p_scan.add_argument('--value', type=str, default=None, help='Initial value to scan for (omit for interactive)')
    p_scan.add_argument('--limit', type=int, default=30)

    args = cli.parse_args()
    if args.cmd == 'native-snapshot':
        if args.socket is None:
            cli.error('native-snapshot requires --socket')
        backend = UnixSocketMemBackend(args.socket)
        try:
            print(json.dumps(backend.snapshot(), indent=2))
        finally:
            backend.close()
        return 0
    schema = load_schema(target=args.target)

    if args.cmd == 'lookup':
        q = args.query.strip()
        if q.lower().startswith('0x') or '+' in q or '-' in q:
            try:
                va = parse_address_expr(q, schema)
                print(json.dumps({'query': q, 'va': f'0x{va:08x}', 'resolved': schema.resolve_address(va)}, indent=2))
                return 0
            except ValueError:
                pass
        print(json.dumps({'query': q, 'hits': schema.search(q, limit=args.limit)}, indent=2))
        return 0

    backend = _open_backend(args)
    try:
        if args.cmd == 'snapshot':
            snap, _ = _read_snapshot(backend, schema, racer_count=args.racers)
            print(json.dumps(snap, indent=2))
            return 0
        if args.cmd == 'watch':
            i = 0
            while args.count == 0 or i < args.count:
                snap, _ = _read_snapshot(backend, schema, racer_count=args.racers)
                print(json.dumps(snap), flush=True)
                i += 1
                if args.count == 0 or i < args.count:
                    time.sleep(args.interval)
            return 0
        if args.cmd == 'scan':
            _, dyn_bases = _read_snapshot(backend, schema, racer_count=0)
            if args.value is not None:
                val = _parse_scalar(args.value, args.dtype)
                hits = _scan_memory(backend, args.dtype, val, args.start, args.end)
                items = [
                    {'va': f'0x{a:08x}', 'symbol': schema.resolve_address(a, dyn_bases), 'value': v}
                    for a, v in list(sorted(hits.items()))[:args.limit]
                ]
                print(json.dumps({'total_hits': len(hits), 'shown': len(items), 'hits': items}, indent=2))
                return 0
            hits = None
            print(f'Interactive scan [{args.dtype}] 0x{args.start:08x}..0x{args.end:08x}')
            print('Commands: <value> | changed | unchanged | increased | decreased | list | reset | quit')
            while True:
                try:
                    cmd = input('scan> ').strip()
                except EOFError:
                    break
                if not cmd or cmd in ('q', 'quit'):
                    break
                if cmd == 'reset':
                    hits = None
                    print('Reset.')
                    continue
                if cmd == 'list':
                    if not hits:
                        print('No hits.')
                        continue
                    for a, v in list(sorted(hits.items()))[:args.limit]:
                        print(f'  0x{a:08x}  {schema.resolve_address(a, dyn_bases):40s}  = {v}')
                    continue
                if cmd in ('changed', 'unchanged', 'increased', 'decreased'):
                    if hits is None:
                        print('Run an initial value scan first.')
                        continue
                    hits = _scan_memory(backend, args.dtype, cmd, args.start, args.end, prev_hits=hits)
                else:
                    try:
                        val = _parse_scalar(cmd, args.dtype)
                    except ValueError:
                        print(f'Unrecognized command/value: {cmd!r}')
                        continue
                    hits = _scan_memory(backend, args.dtype, val, args.start, args.end, prev_hits=hits)
                print(f'Hits: {len(hits)}')
                for a, v in list(sorted(hits.items()))[:min(args.limit, 10)]:
                    print(f'  0x{a:08x}  {schema.resolve_address(a, dyn_bases):40s}  = {v}')
            return 0
    finally:
        backend.close()
    return 1


if __name__ == '__main__':
    sys.exit(main())
