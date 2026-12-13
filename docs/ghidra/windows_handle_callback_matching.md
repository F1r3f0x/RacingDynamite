# Handle cursor and callback object mappings

Target: IGN_WIN.EXE SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The local Ghidra launcher confirmed identity before inspecting instructions
and caller references. Authenticated PE disassembly covers undefined labels.

## Memory: Mem_NextHandleId, RVA 0x5B1B0

Complete original extent58. Original VA 0x45B1BF loads the cursor as a
16-bit AX value from VA 0x512040. MOVSX ECX,AX at 0x45B1C5 preserves
the old signed index. LEA EDX,[ECX+1] and the signed compare against200
reject exhaustion. The successful path increments AX at 0x45B1D3,
stores AX back to the cursor at 0x45B1D5 and sign-loads the old-index ID
from VA 0x511230 at 0x45B1DB. Disabled/exhausted return -1.
Ghidra identifies its direct caller at VA 0x4561A0, in function VA 0x456180.

The C implementation keeps the short cursor and signed old index distinct,
uses the successful-path branch form, and expresses the cursor read/write
as volatile 16-bit operations. This prevents folding the store into a memory
increment. The unsigned modular address calculation still retains negative
cursor indexing into caller-supplied readable words before the ID table.
All multiplication is in range because index is a sign-extended short.
The complete pinned C translation unit produces a58-byte relocation match.
No assembly or flag/profile changes are needed for this function.

## Platform/network: complete decorated COMDAT mappings

Each function has exactly one authenticated original range. Each mapping
selects the unique complete isolated VC4.2 COMDAT, with no section trimming.
The same decorated names have verified callee correspondences for references
from other production functions. All lengths remain subject to comparison.

| Owner | RVA | COFF symbol | Original bytes | Candidate bytes | Original cleanup example |
| --- | --- | --- | ---: | ---: | --- |
| platform | 0x120A0 | _WinMain@16 | 390 | 396 | RET 0x10 at VA0x412223 |
| platform | 0x122D0 | _Game_WindowProc@16 | 400 | 464 | RET 0x10 at VA0x412448 |
| network | 0x5A3C0 | _Network_DialogProcedure@16 | 580 | 572 | RET 0x10 at VA0x45A5E2 |
| network | 0x5A7A0 | _Network_DialogProviderCallback@20 | 140 | 133 | RET 0x14 at VA0x45A829 |
| network | 0x5AC40 | _Network_DialogSessionCallback@16 | 134 | 133 | RET 0x10 at VA0x45ACC3 |
| network | 0x5ACD0 | _Network_EnumPlayersCallback@20 | 125 | 136 | RET 0x14 at VA0x45AD4A |

The existing windows_platform_main.md and windows_platform.md identify
WinMain and the window procedure registration. The Windows startup calls
WinMain, which registers VA0x4122D0 as its WNDCLASS procedure. Existing
windows_network_dialog.md records the dialog callback argument to
DialogBoxParamA, provider enumeration callback and session enumeration
callback. windows_network_shutdown.md identifies registration of the player
callback by Network_PollPlayers through vtable+0x30. Actual callback cleanup
instructions above agree with four/five stdcall argument DWORDs, and the
production definitions and unique object symbols agree with those ABIs.
Fresh Ghidra instruction/xref output is retained in
build/stdcall-callback-evidence.json; FUNCTION_NOT_FOUND is not decompilation
evidence. Original instructions are independently checked in authenticated PE
ranges including every RET listed above.

These six mappings remove name-lookup blockers but all six functions remain
different in complete extent length. No matched state is claimed for them.
Original compiler/link layout, production game linking, LISA/race extended
precision and whole-executable equality remain unresolved.
