# Native font glyph-release loop

The current implementation is matching ordinary C. See
[the C recovery](windows_font_release_c_recovery.md) for the complete-owner
placement controls and compiler-generated original frame fields. The assembly
preservation and counts below describe the earlier batch.

Owner `font`, complete production `decomp/src/font.c`. Affected function is
Font_Unload at RVA56470/88. The existing registry is48000 bytes at VA63f2e0;
there is no duplicate backing, new address mapping, helper or changed header.
The complete source-built isolated COMDAT now agrees with all88 original bytes.
This is a relocation-aware function match, not exact executable equality.

## Authenticated instructions and callers

Identity-first read-only Ghidra evidence is retained in
build/font-release-native-ghidra.json and font-release-native-callers-ghidra.json.
The original SHA256 is7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782;
the complete function SHA256 is
d398726038e727ae65ae4041981d9970b581fa2078b75d4e946c1dc0147a4009.
The complete273-byte20870 parent and83-byte Font_Shutdown56210 authenticate nine
teardown calls4208ca..42093a and the shutdown loop call456244. Full original
instructions and call/argument windows are independently decoded in
build/font-release-native-original.json. Ghidra's old20870 analysis name is not
used as a source identity. The actual graphics dispatch56d40/20 is inspected
in full and remains a strict match; it performs a live indirect callback read.

The88-byte loop clears in_use once, computes the unchecked slot offset as wrapped
32-bit arithmetic, visits224 live tag bytes and calls the actual graphics wrapper
only when a tag is exactly1. Each selected handle is reloaded live. Tags/handles
are not cleared after release; callbacks may change future tags, handles, in_use,
the argument word or the callback pointer. There is no font-ID validation, bounds
repair, NULL-handle filter, ownership check or early error return. EAX returns1;
EBX/ESI/EDI/EBP and cdecl stack cleanup retain their native behavior.

## Compiler limitation and complete owner preservation

The previous C body has the exact88-byte extent but commutes EDI/EBP in the SIB
at offset33. Earlier complete-unit C expression/subscript trials in
build/font-raw-leaf-trials.json and font-slope-c-order-trials-next.json do not
recover the original address encoding. This is a limitation of those tested
pinned C forms, not proof that all C is impossible.

The documented exception consists of symbolic arithmetic, typed FontSlot member
addresses, native branches/stack saves and the real graphics call. It has no
copied instruction blob, emit directive, instruction padding, address guess or
comparison change. Four added source assertions require the consumed1600-byte
slot, tag offset30, handle offset256 and count224; existing assertions remain.

Two complete-TU assembly trials and three C-label boundary variants are retained
in build/font-release-native-candidates with commands, source/object hashes and
strict comparisons. Every variant matches. The installed form retains the
existing index declaration without stack allocation. All six sibling instruction
byte arrays, canonical data and COMMON extents remain unchanged. Width/draw use
compiler-private names $T1081/$T1083 in place of $T1084/$T1086; each still denotes
the same immutable section, payload and offsets16/24. No original-address binding
for those literals is inferred. The strict comparator is untouched and both
width/draw routines remain different by complete extent length.

## Fresh scoped evidence and limitations

/tmp/probe-font-release-native.py executes the original and source88-byte loop
and the actual20-byte graphics wrapper across467 paired observations:453 returns,
14 access faults and8,235 callback entries. Every one of their38 instruction
starts executes. All453 normal cases have an independent live release-list and
full registry-memory oracle; nine exercise unchecked out-of-range/wrapped slot
aliases. Cases cover all30 ordinary slots, empty/sparse/full/non-1 tags, all256
byte tags, randomized handles, NULL handles, live callback redirection, future
tag/handle changes, in_use restoration and argument mutation after capture.

An external sprite-operation callback is a documented guarded service boundary;
its first instruction never executes. Explicit ordinary cdecl return/clobber and
mutation policies expose the loop's live behavior. The real production dispatch
is executed; there is no source-lane original-code fallback or replacement
production helper. Initial writes, tag/handle/dispatch loads, all four stack saves,
callback return, invalid slot writes and invalid callback fetches have fault cases.
Both lanes agree on every executed instruction's GPR/flags, ordered accesses,
fault address/state, final full stack/data and physical x87 state. This is not
execution of the underlying graphics resource destructor or native game behavior.

Full completion preserves572 prior matches and all98 unrelated runtime units.
Counts become573 relocation_match,461 different and1 blocked among1,035 sourced
functions, with59,927 matched bytes and95 unreviewed inventory entries. All171
tests, fidelity, audits and export checks pass; SQLite and both dashboards use
the new full comparison.

The99-unit native observer archives complete production objects and invokes
pinned LINK with eight authenticated import libraries and one code-free SEH
metadata object, no default CRT and no substitute helpers/globals. Like the full
production-link diagnostic, it remains blocked on12 genuine game definitions;
no native observer execution is claimed. The LISA disjoint-region blocker,
stdio bounds routines, original section layout, native game acceptance and exact
executable equality remain unfinished. The rejected stdio label experiments are
recorded separately in windows_crt_descriptor_bounds_refinement.md.
