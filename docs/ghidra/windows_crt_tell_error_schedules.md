# Buffered tell, system-error and commit schedules

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline8b0af63:630 relocation-aware function matches,433 differences,1 blocked,
1064 reconstructed functions/1130 candidates. All101 complete units compile.
Baseline complete objects: build/matching/538840a772344f59b5e731b58f57d1b8.

## Owner, scope and authenticated evidence

Keep the complete existing crt_stdio owner decomp/src/crt_stdio.c. New matches:
ftell RVA69DE0/431, Crt_Tell64724D0/476, Crt_MapSystemError6F8E0/105 and
_commit6FAE0/111. Preserve six established matches through their original native
schedules: _fcloseall6FB50/115, Crt_SeekFile64723E0/230, _alloc_osfhnd70B40/186,
_filelength787C0/138, _set_osfhnd70C00/163 and _free_osfhnd70CB0/144. No new unit,
source movement, address binding, data owner, signature or layout assertion.

Preflight logs and identity-first read-only Ghidra records use build prefixes
crt-file-error-closure, crt-tell-schedule, crt-tell-context, crt-tell-allocation,
crt-tell-length and crt-tell-handle. They cover the ten entries above, preserved
C _lseek6F820/188 and rejected getter70D40/67. Every complete original extent,
every xref and48-byte caller window is inspected. Caller counts respectively:
getter7,mapper8,commit1; tell3/1; seek16,closeall0,seek64:4; allocation1;
length35; adoption1,release1. Zero static closeall xrefs does not prove no indirect
runtime use. Complete original instructions are also retained in the candidate
instructions.json records. Ghidra closes without saving analysis.

The mutable45-entry error table4BC210/360 and error cells4BB0B0/8 are freshly read.
The source's existing semantic table and size/offset assertions remain. Actual
source/import references are reused; no original executable instructions are
read into production storage. Raw stack words and the existing C prototype
establish the four-DWORD file/low/high/origin seek64 interface. Ghidra's incorrect
64-bit pseudocode argument attribution is not used as an ABI specification.

## Complete-unit compiler evidence and accepted exception

Pinned CL10.20.6166 /TC /O2 /Gy /Z7 builds the complete production unit in every
valid trial. Current C emits425/475/102/110 bytes versus431/476/105/111 originals.
Earlier pointer/flags/integer/ordering experiments remain in windows_crt_tell_matching.md
and windows_crt_error_commit_refinement.md. Getter's two CMP/Jcc differences and
all previous rejected context attempts remain unfinished historical evidence.

Retain every full candidate, object, compiler command, hash and protected-match
comparison in these build candidate directories:

- crt-file-error-closure:7 native getter/mapper/commit subsets, all regressing old
  matches. None is installed as an isolated fix.
- crt-tell-schedule:6 C spill-view experiments (no match) and3 native tell subsets.
  The native schedules match locally but regress other stdio functions.
- crt-tell-error-groups:21 mixed tell/error/commit subsets. The four-function
  tell/mapper/commit group leaves three old-match regressions: seek,closeall,seek64.
- crt-tell-context:9 C capacity/live-count forms and7 native helper subsets. C
  fails preservation. The native closeall/seek64 pair leaves only allocation
  different, at184 versus186 bytes; the unedited C _lseek is restored.
- crt-tell-allocation-scope:6 actual C declaration/hint trials plus1 native trial;
  crt-tell-allocation-c:13 real result-type/expression/search-end forms;
  crt-tell-allocation-induction:48 explicit used induction-variable/order forms.
  None preserves all old matches. An earlier forward-declaration generator
  failure is separately retained under crt-tell-allocation-candidates; it does
  not establish a compiler limitation or matching result.
- crt-tell-length:2 bounded length/allocation combinations. The combined native
  pair leaves only adoption/release different.
- crt-tell-handle:28 real existing-variable declaration orders and3 native
  adoption/release subsets. Only the combined native pair preserves all old
  matches and the four new roots. This is the accepted source candidate.

Use complete symbolic native schedules for these ten functions. Retain all
original instruction/field widths, private frames, control/arithmetic, real C/API
callee references and publications. The six support COMDATs retain precisely
their established complete bytes and references. Their C producer forms do not
preserve those matches in the coupled context, as the reproducible trials show.
No dummy/unused context variables, opcode arrays, _emit payloads, fabricated
padding or comparison exceptions are added. Existing types/assertions remain,
including the eight-byte seek union and its high-word offset. The exact internal
compiler-context mechanism is unproved; no historical source layout is inferred.

Allocator's pointer limit is symbolic g_crtIoBlocks+256, the proved end of64
four-byte slots, rather than a neighboring object's address. Mapper uses the
actual table+4 result field and table+360 end. These are verified addends to
existing owners, with no extra storage or guessed capacity. The only still
unmatched handle lookup remains C, with its honest two-byte difference.

Focused current-source comparison:
build/matching/c3b7f94ed45c4a469dad1d3b6835b26e/comparison.json passes all ten
complete extents. Full101-unit completion/actual-index gates preserve630 previous
matches and add4/1123 bytes:634 matches,429 differences,1 blocked;86,321 matched
bytes, game327/library306/shared1. The six preserved schedules add no match count.
DB, SQL, inventory, registry and both dashboards are refreshed together. Required
171 tests, fidelity, provenance/history/data/ownership/export and diff checks apply.

## Preserved tell/error/file semantics

Tell clamps negative FILE count before seeking, rejects any negative signed
position, preserves unbuffered count subtraction and raw/adjusted buffer offsets,
and scans preceding LF bytes only for text descriptors with read/write FILE bits.
Update-only streams and invalid mode flags retain their original branches. The
64-bit zero-position path zero-extends its32-bit adjusted offset. Read mode with
zero unread count discards that adjustment. EOF-equal text scans retain a fixed
original endpoint while increasing the physical count; flag2000h contributes one.
The other EOF path restores without checking status, applies the original512-byte
buffer rule or live size, and adds descriptor bit4. Native wrapping/carry/borrow,
negative fields, failed seek side effects and flag reload phases remain unchanged.

Mapper writes doserrno before scanning the mutable table, takes the first equal
entry, and retains fallback19..36=>13,188..202=>8,else22. Do not replace the mutable
array with an immutable host map. Commit checks capacity/active state, invokes
real handle lookup and FlushFileBuffers, forces errno9/doserrno=nonzero API error,
and leaves doserrno untouched on invalid descriptors. A false API result with
LastError0 still succeeds. Preserved helper details remain in their original
close/length, descriptor-allocation, file-seek and handle-adoption evidence docs.

## Execution and data/code audits

/tmp/probe-crt-tell-error.py binds fresh manifest, actual complete stdio object
and script hashes; each validated build retains crt-tell-error-paired.json.
1020 paired cases agree:1001 returns,19 processor/memory faults and no modeled
service faults. All790 instruction starts in all eleven actual source functions
execute: the four new roots, six preserved schedules and still-C _lseek. Compare
all instruction states, memory traces, complete fixture/private-frame/global
bytes, calls and returns; there is no original-code fallback.

990 independent oracles cover218 tell cases,239 original/mutated-map lookups,
216 commit,216 adoption/release,36 allocation,24 stream close,39 length and2
invalid-handle cases. They cover32/64-bit sign boundaries and carry, EOF equality,
LF accounting, ignored restores, buffer-size rules, table first-match mutation,
error ranges and ordering, zero LastError failure, descriptor31/32 boundaries,
all64 allocation slots/32 records, growth/failure/capacity wrap, preserved reserved
bytes, standard handles and readonly/malformed/private frames. All360 writable
compiled table bytes are authenticated independently against the original.

Eight explicit modeled boundaries remain: the different handle lookup, allocation,
free,fclose,GetLastError,SetFilePointer,FlushFileBuffers,SetStdHandle. Seek values,
heap/close outcomes and API responses are fixtures, not native Windows acceptance.
Actual source mapper and both seeks execute; neither is replaced by a model.

All100 other runtime units, every data/COMMON owner, header and configuration are
preserved. Fifty-four other stdio payloads are byte-identical; two have only renamed
own-COMDAT compiler LABELs at unchanged offsets. The existing DIFFERENT _output
body changes2442->2446 bytes under the same unedited C source. A separate static
audit /tmp/check-crt-tell-output.py checks all592 code instructions under the
ESI/EBP body binding swap, complete control targets/references and all266 inline
table bytes/36 relocations. Its changed compiler alignment is NOP versus LEA ECX,[ECX];
no source padding was inserted. The same uninitialized private-word loads remain.
This audit does not modify the matching comparator, establish an _output match
(original2466 bytes), or certify all fault/register behavior. Old matching reports
and notes remain append-only, with superseding evidence linked here.

No blocked mapping is resolved. Getter, stdio init and formatter remain different;
LISA's537DC discontiguous mapping remains blocked. Missing game/data definitions,
production linking, native OS/game acceptance, original executable layout and
byte-identical source-built IGN_WIN.EXE remain unfinished.

## Superseding low-IO initialization and lookup evidence

windows_crt_lowio_init_lookup_matching.md records the accepted coupled complete-unit
schedules, two additional matches and five preserved helper outputs. Earlier C,
rejected context and matching results above remain historical and unaltered.
