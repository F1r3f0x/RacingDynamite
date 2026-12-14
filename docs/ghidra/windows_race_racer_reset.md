# Windows race timing reset

`IGN_WIN.EXE` SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`, preferred image base `0x00400000`. RVA `0x1F8F0` / VA `0x0041F8F0` has 189 bytes, FPO `(189, 0, 0, 5133)`, and SHA-256 `5660167fa0befbb29bd35480ab10bacd92fa892330fa444502d10f707ad5f4fb`. Ghidra MCP program identity, decompilation, and original instructions were inspected.

Stage three calls this cdecl void routine after `Timer_GetDeltaTime`. For each signed-positive racer count it loads the high and low DWORD of the current track result at VA `0x006395AF + track * 0x78`, stores them high-first at VA `0x0054F9B0`, and clears ten DWORDs in each `0x484C`-byte racer at offsets `0x3B4`, `0x3B8`, `0x3A4`, `0x3A8`, `0x3BC`, `0x3C0`, `0x3C4`, `0x3C8`, `0x3CC`, `0x3D0`. It finally copies the frame timestamp VA `0x0049373C` into pause time VA `0x00525E48`, even for a nonpositive count.

## Original read and store order

Ghidra reports three call sites at 0x417BD3, 0x418DB8 and 0x420D96.
The saved time comes from the first time in the second 60-byte record for
the current track. Its low word is at offset 0x20F in g_gameSavedSettings.
The routine reads its high word first, then its low word, then the racer
base before publishing either word. It reloads the base before clearing
each subsequent pair. After the final pair it rereads the signed racer
count. Even the zero-count path publishes the current frame timestamp.

## Timing reset in the C port

The [C implementation](../../decomp/src/race.c) preserves the eight bytes
at offsets 0x3AC through 0x3B3. It treats saved times as two words, so even
a nonnumeric bit pattern survives the copy. Publication is inside the racer
loop. When there are no racers, both saved words stay untouched.

[The comparison](../../tests/race_setup/setup_cases.py) checks seven track
indices and signed counts from minus one to six, including empty races,
redirected writes, partial faults and a timestamp overwritten by an earlier
store. [The native fixture](../../tests/race_setup/caller.c) checks two
records, their untouched bytes and then a second reset with no racers.
It does not verify the meaning of every time field, exception recovery,
arbitrary saved files or later race scoring.
