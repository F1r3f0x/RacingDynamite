# Windows font lifecycle global correspondences

Owner: existing font module and unchanged production font.c/geputget.h.
Preflight RVAs: 0x56180, 0x56210, 0x56270, 0x56420, 0x56470, 0x564d0,
0x56660. Four new global correspondences affect the shared font consumers;
all reconstructed translation units are rebuilt. Authenticated target SHA-256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

The separate project-local Ghidra session verified program identity with
get_program_info before inspecting lifecycle instructions and xrefs. Initializer
and unload disassembly/xrefs succeed. Shutdown is undefined in that project;
both requests fail with FUNCTION_NOT_FOUND. Its complete authenticated 83-byte
FPO extent is independently decoded from the PE. No project changes are made.

## Original storage and operands

| Existing source symbol | Original VA | Evidence |
| --- | --- | --- |
| g_fontSystemInitialized | 004ba6c4 | Initializer compares with 1 and stores 1; shutdown compares with 0 and clears; four file bytes are 00000000. |
| g_fontExitContext | 004ba6c8 | Initializer stores this address to pending context 0063c690. All 11 bytes equal fontExit() followed by NUL. |
| g_fontSubsystemHandle | 0050e680 | Initializer stores the handle-ID result; shutdown reads it and passes it to Mem_ReleaseHandleId. Loader-zeroed DWORD in .data. |
| g_fonts | 0063f2e0 | Initializer/shutdown use this slot-table base and end 0064ae60, with 0x640-byte stride. All 48000 bytes fit the loader-zeroed virtual tail of .data. |

There are 30 slots of 1600 bytes. Initializer starts at 0063f2e0, stores zero to
in_use, increments by 0x640, compares the pointer with 0064ae60, stores zero to
old-slot offsets 4/8/12 and one to offsets 16/20, and branches back while below
the end. Its COFF relocations to g_fonts include a genuine +0xbb80 end-pointer
addend. The strict comparator retains and resolves this addend; it is not a
separate guessed global or a masked operand.

Unload corroborates the same table base. It clears in_use, scans all 224 glyph
presence bytes at slot offset 0x1e, and for each byte exactly equal to 1 dispatches
the pointer at slot offset 0x100 + glyph*4 with a null descriptor. Multiplication
by 1600 and the recorded field offsets match the existing FontSlot definition.
No type, stride, count, assertion, callback guard or source body is changed.

## Callers and dispatch interface

Initializer calls Mem_NextHandleId at 004561a0, pushes its EAX result, stores the
same result in 0050e680, sets pending context to 004ba6c8, callback to 00456210,
and parameter to zero, then calls primary handle registration at 004561c5.
It removes four argument bytes afterward. This uses the handle-table mappings
recovered in windows_handle_table_matching.md; no target callee is synthesized.

Ghidra records initialization's direct caller at 00456280 inside Font_Parse.
Unload is called at 00456244 by the authenticated shutdown extent and at nine
sites 004208ca through 0042093a in track loading. Original caller extents are
independently decoded from their authenticated starts to verify argument cleanup
and returned values. Shutdown itself is installed as the callback address, not
claimed to have a direct-call xref in Ghidra. The handle dispatcher supplies one
cdecl raw parameter and ignores the callback result; shutdown ignores that extra
parameter and uses an ordinary caller-cleanup RET. No new prototype inference
is made from the absence of a used argument.

## Matching scope and limits

Focused comparisons use the complete 134-byte initializer, 83-byte shutdown and
88-byte unload COMDATs from the pinned VC++ 4.2 production translation unit.
All address substitutions require these original operand correspondences; entire
lengths, relocation addends and every other byte remain subject to comparison.
The remaining font parser/loader/width/draw differences are unfinished and retain
their existing source bodies. A function match does not establish completed font
asset behavior, original linked data placement or exact executable equality.

## Focused results and retained unload difference

The unchanged initializer and shutdown match their full 134/83 bytes with these
correspondences. Unload resolves its global-address blocker, but remains different
in one byte at offset 0x21 of its 88-byte extent. At VA0045648f the original CMP
uses EDI as base and EBP as scale-one index (SIB 0x2f); the compiler uses EBP as
base and EDI as scale-one index (SIB 0x3d). Equal effective addresses do not make
the instruction bytes identical. The comparison does not normalize that byte.
Reversed C subscript/addition forms retain the one-byte difference; an explicit
flat-address expression changes additional operands. These trials were discarded,
and the original production font.c body was restored byte for byte. No assembly
exception is introduced. Parser, loader, width and drawing bodies remain unchanged.
