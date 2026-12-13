# VC4.2 compilation recovery, 2026-11-06

Target: IGN_WIN.EXE, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The documented local Ghidra launcher returned this identity before inspection.
The fresh baseline is 32 relocation matches, 161 differences and 395 blockers
among 588 reconstructed functions (build/matching/05f7e46d486a4677b9fc139a374ed7c1).

## Ownership and evidence

- Menu owns RVA 0x2970 (initializer thunk), 0xE0A0 (race-state sender) and
  the shared MenuTextBacking declaration. The existing menu frame evidence
  establishes its 1400-byte backing and legacy pointer table at offset 184.
  VC4.2 rejects nested-member offsetof in an integer constant expression.
  Naming the legacy structure and adding its member offset to the union member
  offset preserves the same assertion, extent, members and pointer table.
- The original thunk at VA 0x402970 is `jmp 0x402980` (five bytes), and its
  original startup-table entry is VA 0x47C004; see
  windows_menu_init_model_data_thunk.md. Ghidra has no defined function here;
  authenticated objdump disassembly confirms the jump. Existing startup and
  menu-frame evidence covers the caller and text-pointer overlap respectively.
- Joystick owns RVA 0x596A0. Ghidra disassembly shows the original WinMM call
  at VA 0x45973D with a 32-bit device argument pushed at 0x45973C, following
  the 404-byte capability extent and VA 0x50F5A8 buffer. Its caller is
  VA 0x4180FA in the subsystem initializer. The pinned SDK declares UINT;
  replacing the later UINT_PTR spelling preserves that 32-bit argument.
- Network owns RVA 0x5A3C0. Ghidra reports FUNCTION_NOT_FOUND for this existing
  undefined label; this is not decompiler evidence. Authenticated objdump
  inspection over its 580-byte FPO extent shows the four stack arguments,
  EAX return and `ret 0x10` at VA 0x45A3DF and 0x45A5E2. The BOOL CALLBACK
  declaration matches the pinned SDK DLGPROC ABI. windows_network_dialog.md
  records its parent RVA 0x59D40 and the DialogBoxParamA callback argument.
- CRT startup owns RVA 0x6BBD0. Ghidra identifies its caller __fpmath at
  VA 0x46954F. The full body is PUSH 0x30000 at 0x46BBD0,
  PUSH 0x10000 at 0x46BBD5, CALL 0x471360 at 0x46BBDA,
  ADD ESP,8 at 0x46BBDF, RET at 0x46BBE2.
  The callee at VA 0x471360 reads the mask and value arguments, clears mask
  bit 0x80000 with AND EAX,0xFFF7FFFF, calls VA 0x471310, and returns EAX.
  This is the _controlfp wrapper excluding the denormal-control mask bit;
  its only Ghidra call xref is the verified startup call at VA 0x46BBDA.
  Consequently COFF symbol __controlfp maps to VA 0x471360. This is an
  address correspondence, not a claim that the callee has been reconstructed.

## Compiler limitations and boundaries

GNU section attributes are replaced by VC4.2 data_seg pragmas. Startup
registrations use initialized writable function-pointer objects because this
compiler ignores const_seg and places const pointers in ordinary .rdata.
The complete CRT startup object was inspected: .CRT$XCT and .CRT$XCU each
contain a four-byte relocated entry; the menu object contains .mntxt.
No code bytes are copied. The retained initializer bridge is provisional;
original CRT tables, precision initialization through __fpmath, section
retention, extra-text alignment and the final executable layout still require
production linking work. Compilation does not establish those properties.

Focused compilation covers entire production modules. The first comparison
finds the menu thunk relocation match, differing joystick initialization and
race-state sender extents, a decorated stdcall symbol lookup blocker for the
network callback, and the startup callee correspondence blocker resolved above.
Input remains blocked on missing dinput.h. Lisa and race retain their extended
precision guards; those must be reconstructed with x87 evidence rather than
removed. The existing function comparison and all layout assertions remain strict.
