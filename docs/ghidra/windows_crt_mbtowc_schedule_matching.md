# Native mbtowc instruction schedule

Baseline c086316 has 636 relocation-aware function matches, 428 differences
and one blocker among 1065 reconstructed functions. Owner crt_locale retains
its complete translation unit and all existing header assertions. Scope is the
complete 259-byte mbtowc at RVA73060; no address, range or layout is changed.
Target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first, read-only Ghidra evidence in
build/crt-mbtowc-schedule-ghidra.json authenticates all 259 instructions bytes,
the _input caller at47028F and its argument window. Existing locale, class-table,
maximum-width, code-page, errno and MultiByteToWideChar correspondences suffice.
The original caller uses the cdecl three-argument interface and WORD output.

## Documented assembly exception

The prior C implementation emitted259 bytes with four differing bytes: signed
and unsigned comparisons of EDI with the maximum-width global use the opposite
CMP operand direction and inverse conditional jumps. Nine complete-unit C
condition trials retained that result. Ordinary inline assembly trials emitted
264 or263 bytes because of compiler register preservation. Symbolic naked
assembly emits the complete259-byte original schedule and preserves all four
other established locale matches. Complete trial sources, commands, hashes and
strict results are retained in build/crt-mbtowc-schedule-candidates/result.json.
There are no copied instruction arrays, opcode escapes, patched relocations,
synthetic padding, new globals or helper replacements.

The schedule retains NULL/count-zero bypasses, optional WORD writes, unsigned
C-locale byte conversion, lead-byte classification, signed prechecks followed by
unsigned failure checks, reloading the live maximum after the actual stdcall6
API, and errno42 only on the original error paths. In particular an API failure
with sufficient count and a nonzero second byte still returns the live maximum.
That original behavior is preserved rather than repaired.

The retained paired probe /tmp/probe-crt-mbtowc-schedule.py executes original
and freshly relocated source code separately. Its906 cases include888 complete
returns and18 expected faults,154 modeled API calls and12 mutating API calls.
All94 original instruction starts execute. Full GPRs, flags, x87 state, stack,
ordered accesses, destination/global state and fault events agree;888 independent
return/errno oracles pass. Only MultiByteToWideChar is modeled, with independent
argument checks; no original-code fallback is available to source execution.
Fresh reports bind their manifest, object and probe hashes. This is component
emulation, not native NLS or complete-game acceptance.

The complete source COMDAT is a relocation-aware function match, adding259
matched bytes. All previous636 matches must survive full workflow and staged
checks. This result does not establish final section placement, a complete
production link, or byte-for-byte executable equality.
