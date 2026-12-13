# Mantissa rounding and right-shift schedules

Owner: crt_float_convert, complete production decomp/src/crt_float_convert.c.
Declared scope: Crt_RoundMantissa RVA71720/172 and
Crt_ShiftMantissaRight71820/173. Original source filenames/TU boundaries unknown.
Authenticated original SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first readonly Ghidra memory/xrefs are retained in
build/crt-mantissa-round-shift-ghidra.json. Complete instruction/caller evidence
is independently decoded in build/crt-mantissa-round-shift-original.json.
The rounder has three inventoried direct callers: two in conversion core718D0/459,
one in long-double wrapper71AE0/129. Four direct shift calls are in718D0.
The audit reauthenticates every decoded byte and all56-byte caller windows.

Previously the rounder emitted155 bytes and shift171. Rounder differences include
native argument/predecessor preparation, repeated mantissa argument reloads,
selected-pointer stack spill, mask/REP tail scheduling and registers. Shift
requires a16-byte frame with words+16, mask+20, part+24, left byte+28 after saves,
three fixed iterations using EBX/EBP/EDI/EDX, two ordered DWORD stores per word,
and a signed backward whole-word pass. Reversed compares and intermediate-store
scheduling affect flags and partial state at faults, even when outputs agree.

Complete-TU C trials are retained in
build/crt-mantissa-round-shift-candidates-v2 (32 round,64 shift),
build/crt-mantissa-round-refine-candidates (32 round) and
build/crt-mantissa-shift-refine-candidates (64 shift). Forms cover predecessor/
argument lifetimes, signed masks, volatile parameters/selected pointers, local
ordering, cursor loops, explicit intermediate values, volatile stack temporaries,
carry scheduling and compare branches. All192 remain different. Some extents
agree, but no equal-length result is accepted merely on length. An earlier trial
generator incorrectly placed C declarations after statements; its rejected compile
artifacts remain separate and are not counted among the192 successful C trials.
No trial modifies production headers, flags, original extents or correspondences.

The selected two symbolic assembly exceptions retain original types, real named
callee references and complete schedules, with no padding, byte arrays/directives,
original-code fallback, guessed address or relaxed comparison. Both selected
complete function regions match in full under existing verified reference rules.
Rounding preserves the excluded following sticky bit, signed division/remainder,
bit0 predecessor's masked negative shift quirk, native tail REP stores and return
carry. Shift preserves signed division/remainder, hardware-masked shift counts,
all intermediate stores and unchecked argument semantics. No range/sign repair,
clamp or replacement rounding rule is introduced. DF-clear ABI remains required.

Fresh /tmp/probe-crt-mantissa-round-shift.py executes7368 paired original/source
states:7292 normal returns,76 faults,7168 independent arbitrary-width integer
result/untouched-byte oracles. The source lane loads five complete actual source
functions only: both roots, tail test, increment and35-byte carry helper; no
callee stubs or original-code fallback. It checks ordered accesses, faults, all
GPRs/EIP/EFLAGS, physical x87 registers/control/status/tag, complete stack and
surrounding data. Inputs cover every valid round bit0..94, shift0..128,
representative/random96-bit mantissas, signed extreme/out-of-range arguments,
page crossings and readonly/inaccessible storage. Invalid arguments are compared
without pretending that the ordinary96-bit oracle defines them. The prior C has
7366 binary-state differences including76 fault differences but no normal output
byte differences; these are not claims of7366 numerical bugs. Emulated paired
state agreement is distinct from native exception delivery or game execution.

Fresh /tmp/native-crt-mantissa-round-shift.py rebuilds a pinned CL/LINK observer
in a unique directory and links the complete actual production unit with
/NODEFAULTLIB and only KERNEL32. Independent arbitrary-width integer oracles pass
9692 extended inputs through38768 real conversions (19384 ordinary/19384 aliases),
and51072 direct operations (29412 shifts/21660 rounds), totaling469004 checks.
Direct cases check all output words, carry and five surrounding canaries. Real
conversion wrappers/core/helpers execute without substitutes. Both complete
172/173-byte linked bodies are resolved through actual linker-map public addresses
and compared in executable sections. The receipt binds current inputs, full object,
observer, vectors, direct vectors, checks, link map and actual native executable.
This is actual source-component execution under Wine, not original-binary
execution, native fault-state certification, core instruction equality or game
acceptance. No historical behavioral receipt establishes this batch's validation.

Full and actual-index gates preserve all546 previous matches and add only71720
and71820:548 relocation-aware matches/480 differences/one blocker among1029
reconstructed, with1130 inventory entries/101 unreviewed. This adds345 matched
bytes, for52389. All99 complete units compile. The98 unrelated runtime objects,
all nine previous owner function tuples, still-differing459-byte core,48 immutable
descriptor bytes, headers, assertions, mappings and original ranges are audited.
Actual staged objects receive fresh comparisons, paired/native execution and audit;
all99 runtime section records must equal the final tested build. DB and both
dashboards are exported. No compilation or mapping blocker is resolved by these
two function matches. Production link remains12 unresolved definitions; original
layout, non-code metadata and exact source-built executable equality are unfinished.
