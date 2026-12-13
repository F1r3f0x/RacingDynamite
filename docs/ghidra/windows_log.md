# Windows diagnostic logging

Reviewed 2026-10-15 against authentic standard `IGN_WIN.EXE`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Local file fingerprint, routine hashes and FPO records are checked by
`uv run python tools/verify_log.py`. Live Ghidra disassembly at the three VAs
corroborates the local bytes under the user-provided selected-program assumption.
Names are analysis names; original source filenames remain unknown.

| Routine | RVA / preferred VA | Bytes | SHA-256 |
| --- | --- | --- | --- |
| Log_SetFileName | 0x5B520 / 0x0045B520 | 43 | 0ced653f17494c89ba0179d90e54df8fca98b5dfc3ee8e74b23a9be0301d4831 |
| Log_Init | 0x5B550 / 0x0045B550 | 62 | fa9718fee030d8e51b6b988ba62f368bff1af42d1feb01ee05137e76d2c017de |
| Log_Shutdown | 0x5B590 / 0x0045B590 | 38 | b1d5978cb0ce8ecfb07d88147511116f1dd43b7f2c2d6c5112bf6c484ad91644 |
| Log_Printf | 0x5B5C0 / 0x0045B5C0 | 206 | 9ba145a520d92bf8a4d193cde2a2f75fc5c03cf6d3b13f77cd6b357e03aaf661 |

All four use x86 cdecl. SetFileName takes a `const char *filename` pointer and
copies it into `g_logFileName` (`0x004BAB88`) via inline `repne scasb`,
`rep movsd`, and `rep movsb` (leaving `strlen(filename) + 1` in `EAX`). Printf
receives a format pointer followed by stack varargs and reserves a 200-byte local
formatting buffer. The `log` module owns production source/header, flags and
stream state. It compiles directly in C89 mode. EXACT annotations describe
intended behavior, not proven instruction equality.

## State and recovered behavior

The filename starts at VA `0x004BAB88` with `Default.fil` and zero padding.
`Log_SetFileName` (`0x0045B520`, FPO `(43, 0, 1, 0x209)`, relocation `0x5B53B` ->
`0x004BAB88`) overwrites `g_logFileName` with the caller's NUL-terminated string
using 32-bit dword stores followed by `0..3` trailing byte stores.
One-byte active/echo/file flags at `0x004BAC88/89/8A` initially contain zero.
The stream pointer at `0x0063C688` is loader-zeroed state.

Init sets active=1 and clears the stream before testing file flag ==1. Only that
exact byte value enables fopen(name,"wb"). Failed open returns zero while active
remains set. Reinitializing does not close an existing stream.

Shutdown clears active first, captures the stream once and calls fclose when
nonzero. Nonzero close result returns zero; otherwise one. It does not clear the
stored stream pointer, even on successful close.

Printf returns zero immediately only when active is zero. Otherwise it calls
vsprintf into the 200-byte local buffer. Echo requires flag ==1 and calls
printf("%s",buffer), then fflush(stdout). It then reads the file flag and always
captures the stream, even when disabled. If enabled and null, it opens the file,
stores the result and returns zero on failure. It rereads the file flag, writes
the captured stream back unconditionally, and conditionally calls fprintf on that
captured stream. The subsequent fflush reads the live global stream again.
The usual return is one; formatting, print and flush return values are ignored.
Unbounded vsprintf and dangling stream behavior are preserved, not fixed.

CRT targets: fopen VA0x00469390; fclose VA0x00469100; vsprintf VA0x0046A790;
printf VA0x0046A500; fprintf VA0x00469770; fflush VA0x0046A540.
Original stdout is VA0x004BB190, 32 bytes after `_iob` VA0x004BB170. The
provisional i386 compiler's FILE size is asserted as 32 bytes. This does not
establish compatibility with every host CRT or identify the original compiler.

## Verification and review corrections

The pending draft omitted Printf's unconditional captured-stream writeback and
reported a constant 20 cases for every routine. The reviewed implementation
preserves that writeback and single-load shutdown capture; records now count
actual paired original/C calls: 16 Init, 4 Shutdown and 283 Printf executions.
The original basic format cases are retained. Expanded tests cover active/echo/
file bytes 0/1/2/255, null/existing streams, open failure, and deliberate file flag/
stream mutations at vsprintf, printf, fflush, fopen and fprintf boundaries.
These mutations are diagnostic perturbations, not claims about normal CRT behavior.

The verifier compares return values, ordered nonstack global writes and CRT call
arguments, checks caller stack integrity, cdecl preserved registers and actual
return/stack position with a bounded instruction count. Unrecognized nonstack
writes fail. CRT calls are intercepted using an explicit restricted formatting/
I/O model; dormant boundary bodies loop instead of inventing successful results.
Compiler/linker command vectors and source/artifact hashes are persisted.

Shared-builder provenance now includes audio/menu/log source and headers, plus
existing platform dependencies. Regression tests mutate each new source/header
and require recorded evidence to become stale. Existing file/font boundary
changes remove duplicate fopen/fclose definitions now provided by the shared
CRT boundary; no native I/O fidelity follows from those link changes.

Native CRT/file execution, full format grammar, oversized formatted messages,
stack overflow effects, file lifecycle in the running game, native startup/menu/
audio/races and original compiler/code generation remain unvalidated. The focused
DLL is not a playable game. Final workflow snapshot and staged gates are pending.
