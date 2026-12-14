# Native named-resource default initialization

## Reviewed C behavior

At startup [Mem_InitSystem](../../decomp/src/mem.c) calls
[Gfx_InitPrimitiveState](../../decomp/src/graphics_resources.c), whose last
instruction at `0x45E751` jumps to `Gfx_InitNamedPrimitiveDefault`. The
[linked caller check](../../tests/named_init/run.py) verifies that terminal
transfer and resolves both helper calls and all four data references in the
tested initializer. The [native fixture](../../tests/named_init/caller.c)
checks the real CRT allocations through the caller and then rebuilds the
default directly, checking the return pointer and both prior allocations.

The [original comparison](../../tests/named_init/contract.py) covers the
37-byte packed prefix, untouched bytes in the 77-byte backing, pair storage,
ordered stores and the returned packet. The unchecked packet pointer goes
to offset 33 **before** the four words `12, 0, 4095, 0` are written. A null
or short packet therefore leaves the published pointer and any earlier words
in place, without setting the named control to 1. The fixture also covers
failure of the earlier pair allocation, read-only state, an unaligned packet
and one overlap. These faults use a modeled allocator in emulation. The
[acceptance](../../tracking/behavior/0x60b50.json) excludes exception recovery,
fault-time registers and rendered output.

## Historical byte-matching work

Authenticated standard IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline4a80c49/run593 has754 relocation-aware matches,330 different,zero blocked.
The existing graphics_resources owner retains its complete production unit and
unchanged geputget.h. Selected root60B50/130; full contextual scope is all78
reconstructed owner functions in build/gfx-named-init-declared-scope.json and
build/gfx-named-init-preflight.log. Original Windows source filename is unknown.

Fresh identity-first, read-only Ghidra evidence is build/gfx-named-init-ghidra.json/log.
The independent authentication file checks all528 original root/callee/caller bytes
against the locked PE. The complete130-byte original,72-byte pair initializer
and caller are inspected; no guessed caller, boundary, object mapping or global
correspondence is added. Original/current decoding is
build/gfx-named-init-disassembly.txt. Full original extent and existing bindings
remain unchanged.

The original saves EBX and calls the real pair-storage initializer before two
named-default writes: canonical name pointer then binary32 1.0 at+12. Only after
those stores does it remove the outgoing argument and clear EBX. It writes zero
at+28 and+4, pushes the16-byte allocation size, clears the byte flag+32, then
writes binary32 0.4/0.5/0.1 at+24/+20/+16. Those are numeric initializer fields,
not floating instruction encodings or a replacement arithmetic operation.

The genuine allocator result is published at unaligned pointer+33 before the
four-word packet is initialized to12,0,4095,0. There is no allocation-success
check. POP EBX precedes the final named-control prefix0=1 store; EAX returns the
packet. The four opaque bytes+8 and the remaining default backing+37..76 stay
untouched. Pair storage/packet replacement does not free previous allocations.
Every live store, width, pending caller argument, partial failure and unchecked
allocation behavior remains. Existing pair/packed37/field12/28/32/33 and all
other original assertions, named types and qualifiers remain unchanged.

## Pinned complete-owner compiler evidence

build/gfx-named-init-candidates retains seven C forms including the control and
one symbolic fallback; build/gfx-named-init-barrier-candidates retains three C
refinements. Every trial compiles the entire actual owner with pinned CL10.20.6166
and unchanged production flags, retains sources/commands/objects/logs and strictly
compares all78 owner functions, including every established match.

The C control has130 bytes but29 differences: it clears EBX before the first real
call, changing the callee's incoming register/fault state. One instruction-free
barrier restores that timing but lifts PUSH16 ahead of two original DWORD writes,
leaving14 differences. A second legitimate barrier changes the extent to133;
other placements produce127/134 or differently ordered130-byte bodies. No C
trial matches. All ten C forms remain rejected, not represented as completion.

The documented symbolic producer emits all130 original bytes after existing
verified relocations and preserves every established owner match without another
preservation producer. It uses mnemonics, real global/field references, semantic
numeric immediates, actual callees and normal labels; no raw code payload, opcode
directive, padding, helper replacement, alternate compiler or comparator exception.
The borrowed growth frame and previously preserved72/117-byte consumers remain
unchanged, as do every other source function body, header and old layout check.

Six physical function/reference tuples change among1087: this root, three
unchanged-C already-different bodies (60150,604D0,61530), and two same-offset local
LABEL renamings (5FE30,60060). The other1081 tuples are identical. All runtime data,
COMMON/public offsets, compiler profile, original regions and address bindings
are preserved. The three context-sensitive functions remain unfinished; no prior
match is downgraded and no extra match is counted for preserved consumers.

## Fresh validation and limits

Focused full-owner comparisons report63 matches/15 different. Full completion,
all284 tests, fidelity/database/provenance/export audits, material preservation,
normal actual-index rebuild gate and fresh full production-link checks bind the
final batch. SQLite remains authoritative; notes/runs are append-only and SQL,
inventory and both dashboards export one consistent snapshot.

The native observer uses the actual complete production inputs under Wine with
NODEFAULTLIB and real source CRT heap initialization, malloc/free and resource
helpers. It adds512 initializer cases to the previous pointer-growth, string and
named-descriptor probe. Independent raw-offset oracles check the entire77-byte
backing including preserved poison, all32 zero pair words, four packet words,
other control fields, return value and nonvolatile-register/DF ABI. Each case
uses actual allocations and explicit observer cleanup; no allocator/API model,
original-code fallback or production behavior fixture is linked. Probe code and
input mutations stay outside the production executable.

This bounded successful-allocation component probe does not certify allocation
failure, arbitrary pointer aliases/faults, the three differing siblings, full
original native game execution or final image placement. Linked diagnostics retain
all1087 complete functions/fragments,120 code owners/three numeric data producers,
four code-free metadata objects, original source order, private numeric proof and
114 original imports. Original absolute layout, unmatched/unreviewed code/data,
two clean identical builds, native game acceptance and exact EXE equality remain
unfinished.
