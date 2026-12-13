# Windows menu timer storage

The standard `IGN_WIN.EXE` has SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
and image base `0x00400000`. Ghidra 12.2 MCP identity, xrefs and the Windows
instructions were inspected; original source filenames and compiler remain
unknown. MenuTick is RVA `0x2C00` / VA `0x00402C00` and remains unreconstructed.

Four eight-byte cells at VA `0x004BE560`, `0x004BE598`, `0x004BE5A8` and
`0x004BE850` are read and written as x87 qwords by MenuTick. It also tests or
writes their individual DWORDs. The initialized PE image contains zero for each
cell. The existing initializer `Menu_InitAssets`, RVA `0x3E80` / VA `0x00403E80`,
clears both words. Its 1,165-byte FPO extent has SHA-256
`ab185e980a65a1874eb05df561d71a2cc81e94ea4977fa076c9f5d2178650417`.
Other original callers use these cells too; their semantic names and units are
not yet established.

The menu module now owns one eight-byte `MenuStoredDouble` per cell. The eight
previous DWORD identities bind to the corresponding low or high words of those
objects, preserving existing initializer stores while making the original qword
layout available to future consumers. The validation symbol map checks those
bindings; it does not manufacture additional production storage.

`uv run python tools/verify_menu.py` compiles the complete C89 menu module and
compares the real original and reconstructed `Menu_InitAssets` under emulation
in five asset fixtures. The test seeds both words, requires the two addresses to
be four bytes apart, and compares all eight bytes after the original initializer;
the existing file, allocation, ABI and other menu assertions remain in force.
This is an initializer/component check, not a MenuTick execution. The original
compiler, native game behavior, interactive menus, rendering, music and races
remain unproven.
