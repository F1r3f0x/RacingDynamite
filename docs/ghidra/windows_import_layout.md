# Original Windows imports and non-code layout recovery

Ownership: shared Win32 boundaries in audio, input, joystick, menu, network, platform and surface. The broad preflight declares all 27 production TUs and 588 reconstructed functions because global correspondence and provenance tooling change. All production C/C++ bodies, compiler flags, function extents and layout assertions are unchanged.

Authenticated target SHA-256: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`. The checked-in semantic recipe is `decomp/imports.json`; `tools/windows_imports.py` derives/checks it and renders only the non-executable `.idata` section.

## Original metadata and section reconstruction

The PE declares eight DLL descriptors with 114 procedures: 112 named and DPLAYX ordinals 2 and 1. No names are guessed for the ordinal imports. Descriptor order, separate lookup/IAT RVAs, hint/name locations, hints, DLL spelling, forwarder/timestamp fields, terminators, section extent and zero padding are retained as semantic fields. There is no opaque raw-byte payload.

The renderer reconstructs all 3584 file-backed `.idata` bytes at RVA `0x24c000`, virtual size `0xc54`, raw size `0xe00`, characteristics `0xc0000040`. Full section SHA-256 is `c37d27486eda33ace9879d2e599000943d7c3e9bfc917ad6fb34c34b5a70e23d`. This proves this non-code component, not an executable or production-link equality claim. The renderer rejects executable sections, writes outside its section and conflicting semantic spans.

Normal workflow completion and staged validation require the exact recipe to agree with authenticated target metadata and its rendered section bytes. The recipe is included in input hashes, so edits invalidate old comparisons. New adversarial tests cover recipe changes, ambiguous API names, adjacent/code addresses mistaken for IAT slots, out-of-section writes and executable-section refusal.

## IAT address evidence and original transfers

The 53 new source symbols below are unresolved imports present in complete VC42 production objects from the preceding full build. Each undecorated API name has exactly one named original PE import. The source COFF stdcall decoration supplies the header calling convention; it is not inferred from the PE name. Mappings point to IAT slot storage, never the runtime DLL address or a code thunk. Original ordinal imports remain unbound by name.

Authenticated instruction scans from inventoried range starts find direct indirect calls/jumps. A separate HIGHLOW relocation scan confirms standard six-byte indirect transfers in executable `.text`, including thunks outside recorded function ranges. Those unowned transfers are evidence for the pointer slot, not new invented function boundaries. In total the new slots have 119 observed transfer instructions.

Project-local Ghidra get_program_info verifies the target identity before caller inspection. Audio_OpenCD (RVA58040) and application entry (RVA120a0) disassemble successfully; requests at RVA122d0 and RVA12330 return FUNCTION_NOT_FOUND, recorded honestly. The independent authenticated PE/relocation/range scans cover the listed references despite those project gaps.

| COFF symbol | DLL | IAT VA | Original transfer examples (VA) |
| --- | --- | --- | --- |
| `__imp__AdjustWindowRectEx@16` | USER32.dll | `0x0064c420` | 0x0045b8ed (call), 0x00477720 (jmp) |
| `__imp__ClientToScreen@8` | USER32.dll | `0x0064c3d4` | 0x00446694 (jmp) |
| `__imp__CreateWindowExA@48` | USER32.dll | `0x0064c440` | 0x0045b783 (call), 0x00477750 (jmp) |
| `__imp__DefWindowProcA@16` | USER32.dll | `0x0064c448` | 0x0041243f (call), 0x00446688 (jmp) |
| `__imp__DestroyWindow@4` | USER32.dll | `0x0064c434` | 0x00412405 (call), 0x00446658 (jmp) |
| `__imp__DialogBoxParamA@20` | USER32.dll | `0x0064c3f4` | 0x00459e00 (call), 0x004776de (jmp) |
| `__imp__DirectSoundCreate@12` | DSOUND.dll | `0x0064c2b8` | 0x004787a2 (jmp) |
| `__imp__DispatchMessageA@4` | USER32.dll | `0x0064c3f0` | 0x00446664 (jmp) |
| `__imp__EnableWindow@8` | USER32.dll | `0x0064c400` | 0x0045a706 (call), 0x004776f0 (jmp) |
| `__imp__EndDialog@8` | USER32.dll | `0x0064c3f8` | 0x0045a3ff (call), 0x0045a47d (call), 0x0045a4b2 (call) |
| `__imp__GetClientRect@8` | USER32.dll | `0x0064c3d8` | 0x0041236e (call), 0x0044669a (jmp) |
| `__imp__GetDC@4` | USER32.dll | `0x0064c3e8` | 0x0045b84d (call), 0x0047773e (jmp) |
| `__imp__GetDeviceCaps@8` | GDI32.dll | `0x0064c2c0` | 0x00477756 (jmp) |
| `__imp__GetDlgItem@8` | USER32.dll | `0x0064c404` | 0x0045a6ff (call), 0x004776f6 (jmp) |
| `__imp__GetDlgItemTextA@16` | USER32.dll | `0x0064c408` | 0x0045a93f (call), 0x004776fc (jmp) |
| `__imp__GetMenu@4` | USER32.dll | `0x0064c424` | 0x0045b8cf (call), 0x00477726 (jmp) |
| `__imp__GetMessageA@16` | USER32.dll | `0x0064c450` | 0x0044666a (jmp) |
| `__imp__GetStockObject@4` | GDI32.dll | `0x0064c2c4` | 0x0041210c (call), 0x004466b8 (jmp) |
| `__imp__GetSystemMetrics@4` | USER32.dll | `0x0064c3e0` | 0x004466a6 (jmp) |
| `__imp__GetWindowLongA@8` | USER32.dll | `0x0064c42c` | 0x00477732 (jmp) |
| `__imp__GetWindowRect@8` | USER32.dll | `0x0064c414` | 0x0045b94d (call), 0x0047770e (jmp) |
| `__imp__GlobalAlloc@8` | KERNEL32.dll | `0x0064c310` | 0x0045a7d9 (call), 0x0045ac80 (call), 0x00477588 (jmp) |
| `__imp__GlobalFree@4` | KERNEL32.dll | `0x0064c300` | 0x0045a74e (call), 0x0045a786 (call), 0x00477570 (jmp) |
| `__imp__GlobalHandle@4` | KERNEL32.dll | `0x0064c308` | 0x0047757c (jmp) |
| `__imp__GlobalLock@4` | KERNEL32.dll | `0x0064c30c` | 0x0045a7e0 (call), 0x0045ac87 (call), 0x00477582 (jmp) |
| `__imp__GlobalUnlock@4` | KERNEL32.dll | `0x0064c304` | 0x0045a744 (call), 0x0045a77c (call), 0x00477576 (jmp) |
| `__imp__LoadCursorA@8` | USER32.dll | `0x0064c430` | 0x004120c2 (call), 0x00446682 (jmp) |
| `__imp__LoadIconA@8` | USER32.dll | `0x0064c454` | 0x0044667c (jmp) |
| `__imp__MessageBoxA@16` | USER32.dll | `0x0064c410` | 0x0045ba39 (call), 0x0045bb79 (call), 0x0045bc34 (call) |
| `__imp__PeekMessageA@20` | USER32.dll | `0x0064c44c` | 0x00446670 (jmp) |
| `__imp__PostMessageA@16` | USER32.dll | `0x0064c3dc` | 0x0041253d (call), 0x004466b2 (jmp) |
| `__imp__PostQuitMessage@4` | USER32.dll | `0x0064c3cc` | 0x00412329 (call), 0x004466ac (jmp) |
| `__imp__QueryPerformanceCounter@4` | KERNEL32.dll | `0x0064c38c` | 0x00412160 (call), 0x00412471 (call), 0x0044664c (jmp) |
| `__imp__QueryPerformanceFrequency@4` | KERNEL32.dll | `0x0064c2cc` | 0x00412145 (call), 0x00446652 (jmp) |
| `__imp__RegisterClassA@4` | USER32.dll | `0x0064c458` | 0x00412127 (call), 0x00446676 (jmp) |
| `__imp__ReleaseDC@8` | USER32.dll | `0x0064c3e4` | 0x0045b873 (call), 0x00477738 (jmp) |
| `__imp__SendDlgItemMessageA@20` | USER32.dll | `0x0064c3fc` | 0x0045a6aa (call), 0x0045a72e (call), 0x0045a766 (call) |
| `__imp__SetCursor@4` | USER32.dll | `0x0064c444` | 0x004123a8 (call), 0x004123bf (call), 0x0044668e (jmp) |
| `__imp__SetFocus@4` | USER32.dll | `0x0064c438` | 0x0045b7b7 (call), 0x00477744 (jmp) |
| `__imp__SetRect@20` | USER32.dll | `0x0064c3d0` | 0x00412359 (call), 0x0045b8b6 (call), 0x004466a0 (jmp) |
| `__imp__SetWindowLongA@12` | USER32.dll | `0x0064c428` | 0x0045b89d (call), 0x0047772c (jmp) |
| `__imp__SetWindowPos@28` | USER32.dll | `0x0064c41c` | 0x0047771a (jmp) |
| `__imp__ShowWindow@8` | USER32.dll | `0x0064c40c` | 0x0045bd51 (call), 0x0045c046 (call), 0x00477702 (jmp) |
| `__imp__SystemParametersInfoA@16` | USER32.dll | `0x0064c418` | 0x0045b93c (call), 0x00477714 (jmp) |
| `__imp__TranslateMessage@4` | USER32.dll | `0x0064c3ec` | 0x0044665e (jmp) |
| `__imp__UpdateWindow@4` | USER32.dll | `0x0064c43c` | 0x0045b7aa (call), 0x0047774a (jmp) |
| `__imp__joyGetDevCapsA@12` | WINMM.dll | `0x0064c464` | 0x00478790 (jmp) |
| `__imp__joyGetPosEx@8` | WINMM.dll | `0x0064c460` | 0x00459a7a (call), 0x00478796 (jmp) |
| `__imp__mciSendStringA@16` | WINMM.dll | `0x0064c468` | 0x00457b21 (call), 0x00457d1b (call), 0x00457d83 (call) |
| `__imp__timeBeginPeriod@4` | WINMM.dll | `0x0064c470` | 0x0041216a (call), 0x004466be (jmp) |
| `__imp__timeEndPeriod@4` | WINMM.dll | `0x0064c478` | 0x004122b7 (call), 0x004466c4 (jmp) |
| `__imp__timeGetTime@0` | WINMM.dll | `0x0064c47c` | 0x004124b7 (call), 0x004466ca (jmp) |
| `__imp__timeSetEvent@20` | WINMM.dll | `0x0064c474` | 0x00455dfe (call), 0x0047877e (jmp) |

The existing `__imp__timeKillEvent@4` correspondence is retained and checked against its named original slot too. Explicit validation checks every configured `__imp__` stdcall pointer against unique PE names and exact IAT VAs. It does not relax the complete-function comparator, normalize instruction choices, remove addends or treat an address recovery as a function match.

## Remaining link work

The recipe can render this section independently from its semantic JSON, but it is not integrated into a complete production linker. Other PE sections/directories, original code/data placement, source completion, two clean reproducible full links and native startup/menu/input/audio/race/shutdown checks remain unfinished. Import thunks and DLL implementations are not certified by an IAT mapping. Blocked/different source functions stay unfinished; all established matches must survive fresh full and staged comparisons.

## Focused comparison results

Complete-TU focused comparisons cover the 28 reconstructed functions whose COFF
code references these new IAT symbols: nine remain blocked and nineteen remain
different. No function is upgraded merely because its import is now known.
Remaining blocked results identify the next actual data/literal operand; those
concrete reasons are appended to tracking notes. The normal full comparison will
reassess all 588 reconstructed functions and protect all 100 prior matches.

## Production import slot order

The original import directory starts at RVA 0x24C000. The separate lookup
arrays begin at section offset 0xB4 and the IAT begins at 0x29C. Each
occupies 488 bytes including the eight terminating cells. The named
imports carry 112 hints. The two DPLAYX imports use ordinals 2 and 1,
with calls at RVAs 0x5A696 and 0x5A851 through thunks 0x787A8 and 0x787AE.

The production link at 13fb5a91 retained the import set but only nine
procedures occupied their original section-relative slots. Requesting the
members in a different order recovered all slots but left the strings at
different offsets. Combining the eight libraries with LIB 4.20 and
requesting procedures and descriptors in their original hint/name and DLL
string order independently recovered all 112 hint/name records.

LINK orders the lookup and IAT contributions by archive member filename.
For each DLL the first member keeps its bare DLL name, which lets the
descriptor resolve the beginning of both tables. Subsequent members have
a numeric sort suffix derived from their original slot index. The empty
terminator member sorts last. The librarian's combined index and every
COFF payload, including every SDK thunk, remain intact. Only the fixed
16-byte archive filename fields change. Ordinal members need no string
record and are requested together before their DLL name.

LINK resolves every RVA and emits the complete section. The production
check renders the authenticated PE fields at the candidate section RVA and
compares all 3,584 file-backed bytes, including padding, after checking the
two PE data directories and section header extents and characteristics.
Absolute IAT placement still depends on the sizes of preceding sections.
The public map must also place each of the 114 decorated COFF IAT symbols
at the verified slot for that procedure.
