# Windows CRT random state and scalar caller

The standard Windows `IGN_WIN.EXE` has SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782` and
image base `0x00400000`. The local Ghidra 12.2 MCP program identity, instructions,
callers and seed-cell references were checked, together with PE bytes and FPO.
Original source filename and compiler remain unknown.

| Reconstructed function | RVA / VA | Bytes / FPO | SHA-256 |
| --- | --- | --- | --- |
| Crt_SeedRandom | 0x694D0 / 0x004694D0 | 10 / (10, 0, 1, 0) | `29fc5f1e9f1544181748996e6278460644e4c4c6c3b5691ac06408ddd38ba54f` |
| Crt_Random | 0x694E0 / 0x004694E0 | 42 / (42, 0, 0, 0) | `4753eabb56f8986ef3ff152dc1af200e0f907aed1d56fc257744c96ad2fd441a` |

Both use public cdecl. The seed setter stores its DWORD argument at VA
`0x004BB08C`, whose file initializer is 1. The generator updates that single
DWORD with unsigned modulo-2^32 arithmetic `state * 0x343FD + 0x269EC3` and
returns bits 16..30. The seed setter is called from VA `0x004150BF`; MenuTick
calls the generator at `0x00403330` and `0x00403658`, alongside other AI and
Lisa callers. The existing game scalar helper at RVA `0x46180` now calls the
recovered generator instead of a host CRT stream. No concurrent access policy
or original source translation unit is inferred.

`uv run python tools/verify_crt_random.py --record` compiles the full C89 CRT
and scalar modules into a focused PE32 DLL. Unicorn executes the original and
rebuilt seed and generator for 128 seed pairs and 2,048 sequential step pairs,
including 512 actual scalar-caller pairs. An independent integer/float oracle,
state after every call, cdecl stack and saved registers and x87 control word are
checked. The scalar-only contract retains modeled boundary cases and its full
arithmetic sweep. The focused DLL is not a playable game. Native Windows
execution, concurrency, original compiler, instruction equality and whole-game
startup, menus, audio and races remain unproven.
