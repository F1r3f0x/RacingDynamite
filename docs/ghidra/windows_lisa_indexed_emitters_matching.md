# Native indexed triangle emitters and entry spacing

The current implementations are complete C with reviewed
[behavioral and native-caller contracts](../ports/lisa-indexed-triangles.md).
The sections below retain historical imported assembly/matching evidence; their
private frame and instruction-layout constraints are not current C acceptance
criteria. Current packet layout and observable-order checks remain mandatory.

`decomp/src/lisa3d.c` owns the complete emitters at RVAs0x4B770 and0x4B980.
The native extents are513 and527 bytes, with original SHA-256 values
`7f2a02cd171d5238b049fc23d64fe1a0f5da0407471169a88e24c5d6962bdf99`
and `b65f0fa68db91ea872ea0ef8571d05bf4a8cb264d352445c99f53e974bc5351c`.
The authenticated target remains the915968-byte Windows executable, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

## Instruction, caller and state evidence

The identity-first read-only Ghidra session authenticates1503 bytes: both complete
emitters, the239-byte `Lisa_RenderVisibleSubmeshes` caller, the96-byte writable
scene dispatch table and both incoming pointer neighborhoods. Its nine responses
are retained in `build/lisa-indexed-native/original-evidence.json`, SHA-256
`de6156b2c2b34ac01c44b2a4f90d407bac83e908bf28506a950a15f50940d72d`.
Ghidra reports the original data references at49C91C/49C920, table slots15/16.
The caller sign-extends the polygon opcode byte and performs the existing indexed
indirect call. No argument, wrapper, dispatch-table change or new backing is added.

The originals decode completely to156 and158 instructions. Each reserves20 local
bytes, saves EBX/ESI/EDI/EBP, uses no incoming arguments or calls, and has two RET
paths. Both paths advance the live polygon cursor by20, restore the four saves
in the original interleaved order and discard20 local bytes. The original FPO
rows are `(0x4B770,513,5,0,0x1407)` and `(0x4B980,527,5,0,0x1407)`; the prologues
end at+7 after PUSH EBP. Neither function touches x87 or DF.

Each has nineteen DIR32 operands using ten existing canonical identities:
polygon50DDDC, vertices50DD8C, clip bounds49CA2C/34/30/38, orientation49C9A8,
command cursor4CDC84, active object50DD28 and depth buckets63B5E8. Whole-function
comparisons verify every operand and actual addend. No address was inferred from
a candidate relocation site or added to the correspondence map.

The signed bounds tests precede wrapped32-bit winding products, orientation XOR,
and wrapped depth sum. Depth at most600 or nonpositive winding rejects the input.
The output opcode is the live polygon's low16 bits. Packet writes retain their
native order, live reloads, aliases and fault exposure. The first emitter advances
packet storage by48; the second by56. Three intervening DWORDs in each packet are
untouched. The first clears only+44; the second clears+16/+32/+48. The source's
named packet views retain those distinctions rather than initializing the whole
record. Signed object option+30 at least100 selects depth shift-right-four,
subtract92 and lower clamp; otherwise depth is only shifted. Both upper-clamp to
5999 and publish the new command cursor before the bucket link writes. Their one
interior NOP follows the upper-depth CMP; the later MOV/LEA preserve its flags for
the original conditional branch. Unchecked pointers and both consuming exits remain.

## Documented assembly exception

Five complete-owner pinned VC4.2 C controls cover the current source, disabled
global optimization, ordinary vertex views, register indices and declaration
order. The first emitter remains443/843/427/443/443 bytes; the second remains
453/860/424/453/453. No complete C control matches the native extent or schedule.
The ignored trial records are in `build/lisa-shadow-native/next-trials/results.json`.
The adopted complete symbolic assembly uses named globals, labels, a borrowed
stack view and semantic packet strides. It contains no `_emit`, instruction array,
original-code payload, comparison trimming or size padding. Superseded C bodies
are removed; the existing shared C helpers and all old assertions remain.

Forty new compile-time assertions bind the two packet sizes, every packet field,
the borrowed stack fields and20-byte local extent. The types allocate no storage.
A fresh complete-owner comparison with those types/constants preserved all91
previous LISA function matches, including both whole perspective-row regions.
Global full-queue and actual-index verification remain required.

## Mandatory frame and layout checks

`tools/lisa_scene_packet_frames.py` includes both functions in the existing
mandatory registry. Each requires the complete native body, canonical entry,
both full exits, complete decode, exact original row and unbound compiler FPO
placeholder. The production link binds only qualified debug local-count/flag
fields on a complete-owner copy. Code, data, symbols and relocations are unchanged.
Every prior scene frame remains mandatory; linked game-code/debug checks verify
the actual retained bodies, nineteen operands each and native frames.

`tools/lisa_scene_placement.py` extends two existing groups:4B5E0..4B980 now
contains four entries, and4CF00..4F070 contains eleven. Together with the four
unchanged groups,56 entries and400 inter-entry INT3 bytes are authenticated.
The newly included gaps are14 bytes after4B690,15 after4B770 and4 after4CF00.
Both full new emitters and the previously matched492-byte shadow emitter must
match before their isolated code contributions can request16-byte alignment.
Only COFF section alignment flags change; pinned LINK produces the padding.
There is no extra code producer, padding payload or executable instruction patch.

The pre-batch production image put the shadow entry at44D1AF and the next emitter
at44D3A0, a497-byte displacement rather than the original496. Qualifying the shadow
entry's alignment restores that relative spacing. The linked gate checks every
entry's actual alignment, original relative displacement and all gap contents in
all six groups. Tests damage every original inter-entry gap and corresponding
linked bytes, remove either indexed emitter or the shadow entry, change map entries,
frames, either restore sequence, returns, original FPO and compiler placeholders.

This recovers bounded relative entry layout, not original absolute RVAs, the
historical source order, full game acceptance or exact executable equality.
Other differing polygon producers and adapted triangle parents remain unfinished.
