# Windows 3DS scalar cursor readers

Owner `graphics_mesh_reader`: new complete direct production source/header for
this previously unsourced parser subsystem. No existing translation unit is split.
Four complete leaves: RVA63210/14 bytes,63220/16,63230/15,63240/15; one shared
cursor DWORD VA51FCD4. Original source filename and symbol names are unknown;
Gfx_MeshReadU8/U16/U32/F32 are semantic reconstruction names.

Authenticated Windows EXE SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first Ghidra metadata/instructions/decompilation/xrefs:
`build/native-conversion-leaves-ghidra-next.json` (17 successful requests).
Complete raw leaf/caller/cursor reads and xrefs:
`build/graphics-mesh-reader-raw-next.json` (13 successful requests, no gaps or
xref pagination). The full3280-byte caller RVA62540 is retained:3237 executable bytes through RET,
three alignment bytes, five DWORD branch targets and a20-byte selector table.
The two original indexed references and bounded selector range authenticate that
suffix as switch data, not additional instructions. Its partial default Ghidra
instruction display is not treated as complete evidence.

The caller parses 3DS chunk IDs4D4D/3D3D/4000/4110/4120/4160 and supplies no stack
arguments to these leaves. All31 direct calls are in that parser:3 byte,11 word,
1 DWORD,16 float calls. Byte/word consumers explicitly use AL/AX (or extend them
at the call site); DWORD uses EAX and float consumers use ST0. The narrow leaves
retain the cursor address in EAX's upper24/16 bits, not zero-extension. The C
return types and pinned compiler reproduce those complete original register forms.

Each leaf reads through the cursor before incrementing the global cursor by1/2/4/4.
The source uses one volatile cursor and matching volatile input views to preserve
fault/update ordering and ordinary cursor aliases. The original unaligned access,
no bounds/null checks, modular32-bit advancement and load-before-write faults are
retained. No input-buffer extent is guessed. Pointer/byte/word/DWORD/float widths
have explicit assertions. No existing assertion, header or unrelated source changes.

Ordinary C compiles to four complete relocation-aware matches,60 bytes total,
with all eight DIR32 cursor operands authenticated. There is no assembly, copied
instruction blob, padding, trimming, artificial region or comparator change.
The cursor is one loader-zeroed original cell; the full initialized source word is
zero. This scalar correspondence does not recover its final BSS/data placement.
Compiler metadata references real startup-owned __fltused; no duplicate definition
is added to production or to the attempted native probe.

Fresh paired receipt `graphics-mesh-reader-paired.json` accompanies the focus build.
2836 normal cases:319 each for byte/word/DWORD,1879 float, including24 cursor aliases
and four wrapped advances. Complete GPRs,flags,stack,x87 registers/control/status/
tags and ordered memory traces agree. An independent integer oracle verifies full
EAX, including narrow upper bits, cursor advancement and untouched neighboring
bytes. Six masked x87 controls cover signed zero, subnormals, normal extremes,
infinities, quiet/signaling NaNs and random bits. Sixteen protection/unmapped/cross-
page fault cases agree on address/access/width, instruction offset and pre-fault
GPR/flag/FP state. Original and source code execute separately, with no callee
models or source fallback into original code. This does not establish emulator
accuracy for native unmasked FP traps or asynchronous inputs.

A native no-default-CRT probe using the actual complete new object was attempted:
`build/graphics-mesh-reader-native/6ab96754ac6e41f583553cb2aa5bbe5f/link.log`.
Pinned LINK reports unresolved __fltused, whose actual definition remains in the
complete crt_startup.c production owner. No fixture replacement, force-unresolved
image, library fallback or copied startup data is introduced. Native leaf execution
is unproven by that failed link; the normal full-production diagnostic includes
the actual startup object. Full native parser/game acceptance remains unfinished.

Full workflow completion,163 tests, provenance/DB/export checks and the fresh actual-
index gate must preserve all457 prior matches and record these four real matches.
All98 previous complete units and their runtime data/code are audited unchanged.
The new99th complete unit is built in the full queue. SQLite and both dashboards
receive the same current snapshot. Parent 3DS chunk parsing, remaining production
link symbols, complete original image layout and exact executable equality remain
unfinished; function relocation matches are not whole-image certification.
