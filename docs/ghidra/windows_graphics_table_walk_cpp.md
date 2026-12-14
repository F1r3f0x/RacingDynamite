> Current port: both routines compile in `graphics_table_walk.c` as C. [Behavioral contracts and coverage limits](../ports/gfx-table-walk.md) qualify the current bodies. The C++ selection and byte comparisons below describe historical work.

# C++ table-walk core with a preserved C parent

The current [live-input and name-order follow-up](windows_graphics_live_inputs_and_name_order.md)
records the selected graphics C fidelity improvements and bounded exclusions.
Both complete functions remain different; earlier source figures below are
historical and add no match credit.

Baseline `eda21b11f5d40e29777792de9750480a47f95006` has 733 relocation-aware
source matches, 70 differences and zero blockers among 803 functions. Matching
forms are 332 C/C++ without assembly, 21 hybrid and 380 assembly bodies. This
recovery replaces the tracked-free assembly body with ordinary high-level source.
The reconstruction selects C++ for a two-function table-walk owner and keeps the
remaining graphics resource owner in C. Historical languages and translation-unit
boundaries remain unknown; neither frontend success establishes original language.

## Ownership, native code and callers

| RVA / bytes | Function | Complete reconstruction owner |
| --- | --- | --- |
| 0x5F5F0 /79 | Gfx_FreeTrackedBytes | graphics_table_walk.cpp |
| 0x5F770 /61 | Gfx_NextOccupiedResourceId | graphics_table_walk.cpp |
| 0x5F6F0, 0x5F710, 0x5F730, 0x5F750 /19 each | Table-specific enumeration callers | graphics_resources.c |
| 0x5EFA0 /125 | Gfx_ProjectResourcePoint | graphics_resources.c |
| 0x5EA20 /282 | Gfx_BuildResourceRotation, preservation scope | graphics_resources.c |
| 0x63CD0 /3760 | Gfx_BakeResourceLightmaps, unfinished preservation scope | graphics_resources.c |

All table state retains its canonical owners and existing typed declarations.
The primitive-record control is the same 16-byte view at VA 0x51FC88. The new
C++ owner defines no runtime data, wrapper helper or replacement runtime routine.
It uses the existing public header and C linkage/caller-cleanup ABI. The four
C wrappers retain their real calls and canonical controls. The pinned default
C runtime still supplies free; it contributes no source reconstruction credit.

Fresh identity-first Ghidra sessions inspected complete original instructions and
reported callers. Every memory response was checked independently against the
authenticated PE, and all unsaved changes were discarded. The evidence under
`build/graphics-tracked-free-current-context/` is:

| File | Responses | SHA-256 |
| --- | --- | --- |
| original-evidence.json | 3 | 1b935fa5b2e4ac1c2327a923c71c3504481754c51e3cfccdda2c23c092aeae4d |
| family-original-evidence.json | 21 | bca2e968d76f07a096e866c19bd4f5d632379e1bee2b48ad225dc917b03c03cc |
| baker-original-evidence.json | 4 | 010f1143d8ac516d66326744472303e359103cfdf0ea36aae78625a020288872 |

The target remains SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
No direct reported caller of tracked-free is invented; unseen indirect use and
historical names remain unknown. Original enumeration callers and the baker's
reported caller are retained in the complete capture.

## Source behaviour and controlled hypotheses

The historical high-level free implementation is recovered directly from Git
commit `1624757e`. It ignores NULL and unknown pointers, scans against live signed
capacity, clears only the first matching slot before free, then reads the live
cursor and lowers it if necessary. Duplicate entries, unchecked addresses and
callback mutations retain their original behaviour. The generic iterator reads
capacity before rejecting a negative/exhausted ID and fetches records only if a
following slot exists. Its signed cached limit, volatile slot reads and -1 result
remain unchanged. No extra guard, allocation or scan is introduced.

Fifteen complete-unit controls compare C/C++ frontends, actual owner boundaries,
existing declaration order and a sequenced projection load. The C restoration in
the original owner remains four bytes different and regresses siblings. A whole
C++ switch matches free but changes other accepted code/public identities and is
rejected. The separate C++ core matches both complete 79/61-byte ranges. Removing
only free from the C parent changes two floating-point routines and enumeration;
a six-function boundary instead disturbs the mesh-file wrapper. Neither is adopted.

The chosen boundary moves free and generic enumeration together. One existing
projection multiplication needs its original matrix-F32 read before the input-F64
read. A real float snapshot expresses that sequence; it adds no emitted storage
or instruction. Moving the existing live triangle counter to the front of its
integer declaration group restores the baker's complete previous source-generated
code. No unused declaration, empty assembly barrier or padding is introduced.

`joint-owner-proof.json` checks all 105 physical functions and 20,716 code bytes
across the complete C parent and C++ core. Every instruction byte, code flag,
public identity and runtime data contribution is retained. Twenty-one compiler
local-label names change, but every complete section-relative target offset and
relocation kind/site agrees. They are not new global address aliases or relaxed
comparisons. The unfinished baker retains its entire 3,271-byte prior producer;
its authenticated original extent stays 3,760 bytes and remains different.

The only raw compiler FPO change is free: `(79,0,1,0)` becomes `(79,0,1,0x105)`.
The latter is the original frame: zero locals, one argument word, one saved ESI,
five-byte prologue. The iterator retains its original zero-local/two-argument
frame. Every other raw frame is unchanged. Final production binding and linked
original-frame checks remain mandatory.

## Calibration and adoption limits

The existing twenty calibration cases are retained. Free and signed enumeration
add two fingerprinted high-level cases in the new complete C++ owner: 22 cases
across fourteen owners. The bounded maximum grows to 22; a 23rd otherwise valid
case fails closed. Two fresh production baselines and both explicit frontend
controls retain actual per-owner flags and linkage. The C-compatible conditional
linkage wrapper also permits a genuine unchanged-source C diagnostic control.
No profile is declared historically qualified.

Full preservation, compiler calibration, required tests, audits, exports,
production linking, fresh native smoke checks, independent reproduction and the
normal actual-index/commit gates must qualify the production files. The expected
source-form change is C/C++ 332 to333 and assembly380 to379, with hybrid21 and total
733 unchanged. Blocked/different work stays unfinished. Original executable
layout, all 70 differences and literal executable equality remain open. This is
high-level source recovery, not a claim of a complete decompilation.

## Typed parent interface and C++ data linkage

Follow-up baseline `aa10ab857b43` has733 source matches,70 differences and
zero blockers, with336 C/C++-only,21 hybrid and376 assembly-backed matches.
The parent remains C and the two-function core remains C++ with C linkage.
Original source language and unit boundaries remain unknown.

The parent had called the iterator through C89's implicit declaration; the same
complete source failed in the C++ frontend after the core was extracted. Declare
the genuinely used interface before the four wrappers:
`int32_t Gfx_NextOccupiedResourceId(int32_t, const volatile GfxPointerTable *);`.
The current core definition supplies that exact signature. Original callers push
the canonical table pointer and current ID, call5F770/61 and release8 bytes;
the callee's signed bounds and-1 result agree. Seven identity-first original
responses and independent PE checks are retained at
build/graphics-iterator-prototype-current-context/original-evidence.json,
SHA256744e03a63af371cd6ae03933e786b7032f62422ea02f01d13abcd9e9d018ee7c.

A named-parameter declaration preserves the wrappers but changes one protected
mesh-loader SIB byte. An ordinary full prototype without optional parameter names
retains every existing body. This is an empirical VC4.2 context result, with no
claim about the original spelling or compiler bookkeeping mechanism. Production
header paths are retained; unchanged complete-owner controls distinguish source
changes from include context. No dummy declaration, padding, alias, flag or
comparison change is introduced.

The C++ control also made the existing const-volatile lightmap view private.
An explicit extern definition retains the selected C object interface. Its six
numeric fields,40-byte extent, read-only flags and zero word at+4 are unchanged.
The authenticated original view at47AF88 and all17 direct field operands in the
complete3760-byte baker are recorded in lightmap-constant-authentication.json;
the full payload SHA256 is
e18472ce005d8f78ff6246cbc8f21e05d7cf07ff176bf7b3e0d4b42ae3a59916.
This reconstructed aggregate and its public spelling do not establish original
source declarations. No new original address correspondence is needed.

prototype-and-linkage-joint-proof.json checks all103 parent functions and20576
instruction bytes, including already-different functions, all relocations, entire
non-code contributions, public identities and every raw frame. All are retained.
Both frontends compile the same complete candidate text. C keeps97 matches and6
differences in this owner; C++ has91 matches and12 differences. C++ retains data
and public identities but regresses six previously matching functions, so it is
not adopted. cpp-full-owner-qualification-audit.json corrects the inherited
allocator-excluding sibling field; the allocator is included in that six-count.
The protected hybrid allocator remains unchanged and unfinished high-level debt.

The25-case corpus and existing frontend/profile controls are retained. Canonical
complete-owner comparisons, fresh calibration, full preservation, required tests,
audits/exports, production linking, independent clean reproduction, fresh smoke
and the normal staged/commit gate qualify adoption. This interface correction
adds no function match or assembly-free body. All70 differences, original layout,
physical Windows acceptance and literal executable equality remain unfinished.
