# Input queue, cheat and file loader reference recovery

Target: IGN_WIN.EXE SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782,
image base VA0x400000. The local Ghidra launcher authenticated identity
before instruction/caller inspection. Original code/data operands were also
read directly from the authenticated PE; no binary or asset was modified.

## Input ownership, RVAs 0x560E0 / 0x56120

QueueCharacterNative uses the translation-table base VA0x4BA660 at
instruction VA0x4560E9 and queue-cursor slot VA0x50DE10 at 0x4560EF,
0x4560F6, 0x4560FE and 0x456104. The compare at 0x456104 uses ring base
VA0x50DE18 plus32; the cursor reset at 0x456110 stores VA0x50DE18.
These establish _g_nativeCharacterMap, _g_nativeCharacterQueueCursor and
_g_nativeCharacterQueue. All84 C translation bytes were independently
compared to original file-backed bytes at VA0x4BA660 and agree.
Ghidra identifies the caller at VA0x456015 in Input_PollNative.
The existing windows_input_polling.md retains the original queue behavior
and boundaries, including mirrored32-byte writes and signed index handling.

MatchCheatCode calls VA0x478A40 at 0x456126, pushes queue VA0x50DE18
at 0x45612F and calls VA0x469CA0 at 0x456134. A successful search clears
16 DWORDs beginning at that queue. This establishes COFF __strupr and
_strstr correspondences. The fresh callee inspection at 0x478A40 shows
the locale guard and the lowercase ASCII range/subtract32 path; existing
windows_input_cheat_matcher.md identifies both CRT routines. Its caller is
Menu_UpdateCheatCodes at VA0x409EFA. A callee address correspondence does
not reconstruct or qualify the complete original CRT implementation.

## DirectInput setup callee

The ordinary/timed setup calls at VA0x455B1A / 0x455CBA target the
six-byte import veneer VA0x478778. Ghidra confirms JMP [0x64C2A4].
Authenticated PE import parsing identifies that slot as
DINPUT.dll!DirectInputCreateA. Thus _DirectInputCreateA@16 maps to the
veneer, with four DWORD stdcall arguments as documented in the input ABI
recovery. This is distinct from mapping a dllimport pointer to its IAT slot.
The two setup functions still differ in their full instruction extents.

## File loader and existing font-owned shared error word

File_LoadToMemory at RVA0x574A0 has a230-byte original extent. Stores at
VA0x4574BB, 0x4574DD, 0x457501, 0x457528 and 0x457564 all target
shared error word VA0x4BAB34. Its existing backing remains defined in font.c;
only the _g_fileErrorLine correspondence is added. Callers include system
resource/font loading at 0x41813A/67/A6, track loading at 0x418F52,
Surface_LoadSRF at 0x41267C, sound loading at 0x41FC25 and resource loading
at 0x456427. Ownership and production definitions remain unchanged.

The binary-mode literal push at VA0x457511 uses VA0x47C040, whose original
bytes are72 62 00 (rb, NUL). The complete file.obj relocation names that
literal ??_C@_02JKAF@rb?$AA@. File_ReadAt also pushes the same address.
The loader calls fsetpos at VA0x457548 -> VA0x469D20 and fread at
VA0x457555 -> VA0x469170, establishing _fsetpos and _fread correspondences.
Existing windows_file_load.md and windows_file_read_write.md retain the
argument, error and leaked-stream behavior; no guard or cleanup was added.

The source bodies are unchanged. Full production translation units and all
original code ranges must still pass strict comparison. These mappings do
not establish a production link or whole-executable equality. Failed/different
functions remain unfinished even when their references are now resolved.
