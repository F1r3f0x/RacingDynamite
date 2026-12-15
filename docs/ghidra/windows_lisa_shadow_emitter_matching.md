# Native shadow polygon emitter

The byte-matching work below is historical. The complete function now has an
assembly-free C [behavioral contract and coverage limits](../ports/lisa-shadow-triangle.md).
Use `python tools/port_status.py` for qualified live progress.

The complete LISA owner in `decomp/src/lisa3d.c` produces the492-byte shadow
triangle emitter at RVA0x4CF00. Its original SHA-256 is
`819ac3bbe9db248df899ec99e297079579fa6c070767aca79a015d7239d1fa5f`.
The target remains the authenticated915968-byte Windows executable with SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

## Original and caller evidence

An identity-first, read-only Ghidra session authenticated the entire492-byte
emitter,239-byte `Lisa_RenderVisibleSubmeshes` caller and96-byte writable dispatch
table at VA49C8E0 against the PE. The table's slot20,VA49C930, is a relocated
pointer to44CF00; Ghidra reports that data reference. The caller sign-extends the
polygon's opcode byte into EBP and performs the indexed indirect call. The source
retains that existing caller, table and no-argument function interface. It adds
no bridge, wrapper, runtime storage, public alias or new address correspondence.
The existing dispatch-table audit continues to check every original slot.

The original has150 decoded instructions and no calls. It subtracts12 local
bytes and saves EBX,ESI,EDI,EBP in the observed interleaved load order. The FPO
prologue ends at+18, following the first vertex-index LEA. Both RET paths restore
all four registers, discard12 local bytes and advance the live polygon cursor by20.
The original FPO row is `(0x4CF00,492,3,0,0x1412)`. Neither EBP's saved value nor
x87/DF is modified beyond the native register/instruction schedule.

The nineteen DIR32 operands use eleven existing canonical identities: polygon
50DDDC, vertices50DD8C, clip bounds49CA2C/34/30/38, orientation49C9A8, command
cursor4CDC84, active shade63B5F0, active object50DD28 and depth buckets63B5E8.
Original incoming addresses and relocation addends are verified in the complete
function comparison; they are not inferred from candidate operand locations.

## Native behavior and compiler exception

The emitter rejects signed X bounds, then Y bounds, in the original load order.
It reloads shared vertex components rather than substituting cached values. The
winding products and depth sum wrap as32-bit operations; winding is XORed with
the live orientation mask. Depth at most600 or nonpositive winding rejects the
triangle. Bounds rejection has its separate native cursor-consuming epilogue.

Accepted input emits opcode0x13 with three coordinate pairs, polygon payload
and the active shade pointer. Packet writes retain their original order and
alias/fault exposure. Signed object option+30 at least100 selects an arithmetic
shift right by four, subtract76 and a lower clamp to zero; otherwise depth
is only shifted by four. The upper clamp is5999. The command cursor is published
before linking the previous bucket head and replacing it with the record.
Unchecked pointers, signed conditions, live reloads, both interior NOPs and both
restore sequences remain. Existing layout assertions are retained; seven added
assertions bind every coordinate/opcode field in the36-byte packet.

Eight complete-owner pinned VC4.2 C diagnostics cover the current volatile body,
global/size optimization, register declarations, ordinary vertex/local views and
declaration order. The current and five other controls remain904 bytes; enabling
global optimization or selecting size optimization yields407 bytes. None agrees
with the492-byte original. The adopted documented assembly exception spells all
instructions, branches, globals and arithmetic symbolically. No `_emit`, original
instruction arrays, copied executable payload, modern compiler, function-size
padding or comparison trimming is used. The superseded C body and its local
optimization pragmas are removed; all shared helpers still used elsewhere remain.

## Required checks and limitations

`tools/lisa_scene_packet_frames.py` now includes the complete shadow emitter in
its existing mandatory registry. It requires the entire relocation-aware body,
complete decoded extent, original entry, both complete exits, exact original FPO
row and the compiler's isolated zero-local debug placeholder. Production binding
changes only the qualified FPO local-count/flag bytes on a complete-owner copy.
Code, data, symbols and relocations remain intact; every previous scene frame
remains mandatory. Linked game-code and debug audits check actual retained body,
operands and frame placement. Tests reject changed entry, either exit, stride,
locals, saved registers, extra/missing returns, foreign addresses, partial frame
sets, altered original rows and already-bound/compiler metadata.

Ignored evidence is under `build/lisa-shadow-native/`: `original-evidence.json`
(SHA-256 `245b17df0855e29a60924787516894376f8a5034116393d200997b4ed1737a1c`),
`trials/results.json` and final build/link proof artifacts. The native trial
preserved all90 previously matching LISA functions, including both complete
perspective-row regions. Full-queue and actual-index gates remain required.

A relocation-aware function match does not establish original absolute placement,
full scene/game acceptance or byte-for-byte executable equality. Other differing
emitters and the adapted triangle parents remain unfinished.
