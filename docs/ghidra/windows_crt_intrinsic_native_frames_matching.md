# Native x87 frame descriptions and branch schedule

Existing owner `crt_intrinsic_dispatch`, complete
`decomp/src/crt_intrinsic_dispatch.c`. Scope: _cintrindisp2 RVA6ce60/62,
_cintrindisp1 RVA6ce9e/54 and _fload RVA6d071/60. All three complete bodies now
match, adding176 bytes. The existing44/103/140-byte matches are preserved; six
owner functions cover463 matched bytes. The369-byte shared _ctrandisp2 remains
different with its unchanged424-byte source body and actual internal entries58/65.
No complete intrinsic operation or executable identity follows from these matches.

Identity-first read-only Ghidra evidence is retained in
`build/crt-loader-frame-ghidra.json` and
`build/crt-intrinsic-frame-schedule-ghidra.json`. Target SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
`build/crt-intrinsic-native-frames-original.json` independently decodes the full
seven authenticated ranges and13 inventoried direct calls/tail jumps. Existing
pinned archive boundary evidence remains in the foundation document. No range,
callee/global address, source filename or calling convention is guessed.

| RVA | Bytes | Instructions | Original SHA-256 |
| --- | ---: | ---: | --- |
|6ce60|62|20|72e8ff9a74908073033af48c07b6c117cdd886a9a791864ac053886b561f6a5e|
|6ce9e|54|16|1aeb650ac461783208704a7db9b140a77f930bf8c327a5006166f8b622288659|
|6d071|60|22|b146371d2e644aa9a70ff0395feabad7b737b1b7e7e3672fd6c565d6a7bb689e|

## Actual frame, not an extra allocation

These are the documented original private EDX/x87/EBP assembly interfaces, not
ordinary void C calls. The source already constructs672-byte intrinsic frames
and a12-byte loader frame with explicit native instructions. The new uninitialized
C arrays describe precisely those existing stack regions. Every referenced array
slot corresponds to an original word/DWORD/qword field; no initialization, extra
storage, prologue, argument or runtime operation is added to a naked entry.

With global optimization disabled, VC4.2 keeps LEAVE but widens the original short
conditional branches, even with explicit short annotations. Enabling it without a
compiler-visible frame shortens branches but removes LEAVE. Describing the actual
frame lets local global optimization retain both the native LEAVE and short branch.
Only the three selected entries change optimization scope. The shared dispatcher
and stack wrapper retain their existing scope; both classifiers were already
optimized and are byte-identical. Pinned command-line flags, compiler lock and
all shared headers/ABI assertions remain unchanged.

The loader's two unused frame bytes stay untouched. Its two DWORD significand
stores and sign/exponent WORD store retain original ordering. Exponent7ff operands
use the native constructed extended payload, including the unusual unchanged low
DWORD; other inputs use real FLD binary64. EBX/EBP, stack, flags and live x87 state
are preserved according to the original body, without host floating conversion.

The intrinsic entries retain real FSTCW/FWAIT, policy-dependent partial argument
publication, classifier calls, intrinsic marker store, common+65 call and native
restores. Incoming EDX remains the actual descriptor pointer. Original classification,
control words and uninitialized frame contents are not replaced with modern policy.

## Whole-unit experiments and rejected shared-core changes

Twelve complete loader trials in `build/crt-loader-frame-candidates/` vary real
frame views, a C restore label and frame-pointer optimization: four without a frame
emit59 bytes; eight frame descriptions match60. All six siblings are unchanged.
Sixteen complete owner trials in `build/crt-dispatch-frames-candidates/` extend
frame descriptions and local optimization to both intrinsic entries, optionally
the shared dispatcher, and selected C labels. All preserve three established
matches and recover the three selected bodies. The shared dispatcher is424 bytes
when unchanged, or402/403 when optimized; neither optimized body matches369.
Six further complete-unit C-label schedules in `build/crt-core-anchors-candidates/`
emit401/412-byte shared bodies, still different. None is installed.

The selected source is the fully named frame form of frames-001, with explanatory
comments; redundant optimization directives are removed without changing any
emitted tuple. All four other function tuples, actual shared entry offsets58/65,
48 immutable numeric bytes,16 writable class bytes, nine zero-fill bytes and all
COMMON extents stay unchanged. No opcode emission, copied archive code, padding,
range slicing, comparator exception or toolchain fallback is used.


## Fresh bounded source-only observations

`/tmp/probe-crt-intrinsic-native-frames.py` maps only six complete matched original
or actual source-built bodies, plus five authenticated source-owned data records
(77 bytes) from two fresh complete production objects. It supplies caller-owned
descriptor/frame/argument fixtures and unmapped callback destinations. No original
image/code/data fallback, success callback, CRT callee/service model or invented
production global is present. The differing shared core is not mapped or executed.

All4,620 original/source observations agree in ordered accesses, fault events,
full stack/caller data, globals, GPRs, flags and physical x87/environment state:
3,324 complete loader returns,512 complete classifier tail transfers,768 entry
prefixes through the real loader/classifier to a guarded descriptor tail, and16
protected-memory faults. No callback executes or returns a fabricated result.
Normal callback targets are observed as unmapped fetch boundaries, distinct from
complete wrapper returns and the16 extra protected-memory faults.

There are3,114 independent exact finite/infinite loader-value oracles,313 native
extended-frame construction oracles and368 independent FXAM category oracles.
All1,280 tail observations check control-word and descriptor/error-frame fields;
policy-zero finite argument publications and untouched fields are also checked.
The144 unsupported-encoding/binary-empty-stack classifier observations have no
hardware oracle because Unicorn does not faithfully implement every such case.
Paired observations are not native hardware certification or arbitrary asynchronous
state equivalence. Faults include loader arguments/save/frame/return, entry policy/
control/argument publication, and classifier descriptor/control/table accesses.

Executed instruction starts are22/22 for the complete loader,30/30 and45/45 for
the classifiers,15/20 and11/16 for the changed intrinsic prefixes, and11/15 for
the unchanged stack-entry prefix:134 of148 starts in the six compared bodies.
The14 unexecuted starts are after the guarded classifier tail; they include calls
to the still-different shared dispatcher. Strict whole-function comparison still
checks every byte/reference of both complete62/54-byte entries. These bounded
prefix observations do not establish complete intrinsic operations or shared-core
fault/return equality. The shared58/65 entries and its entire424-byte source tuple
remain exactly the previous implementation.

`/tmp/native-crt-intrinsic-native-frames.py` attempts a real x87 loader observer
using an archive of all99 complete production objects, pinned LIB/LINK, eight
actual import libraries, code-free absolute SEH metadata and `/NODEFAULTLIB`.
It remains blocked_link at the same12 game/data definitions and does not execute.
Unique source/object/support/archive/log receipts are retained under
`build/crt-intrinsic-native-frames-native/`. No stubs or default CRT force a run.

Full/staged regression gates preserve all565 earlier matches and all98 other
runtime units. Three differences become matches:568 relocation-aware matches,
465 differences and the unchanged LISA region blocker among1,034 reconstructed
functions, with58,893 matched code bytes. All four sibling tuples, canonical data,
COMMON extents, shared headers/assertions, mappings and ranges stay unchanged.
All163 tests, fidelity, preservation and export checks pass; the authoritative DB
and both dashboards are synchronized. memmove, the shared dispatcher, production
linking/layout, native game acceptance and exact EXE equality remain unfinished.
