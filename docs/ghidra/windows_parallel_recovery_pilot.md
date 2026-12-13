# Bounded parallel C recovery pilot

Baseline: `be2693377b8623ec46629dc8c216cc6b437b74df`, snapshot
`624c79efbb653723dbb434d5a6b0691a3e355372142cfd9814109e3f84cd30c5`.
This research batch adopts no production source, type, option, address or metadata
change. All candidates remain unfinished. The configured roles are Sol/high for
difficult recovery and Terra/high for bounded recovery and evidence; model token
usage is unavailable. Project defaults do not prove the running integrator model.

## Scope and authenticated evidence

| Complete owner | Root RVA / bytes | Hypothesis |
| --- | --- | --- |
| `audio.c` | `57DA0` / 267 | Cached MCI callable and a persistent track-length cursor |
| `graphics_resources.c` | `61530` / 350 | Real predecessor/node pointer homes and native copy operations |
| `math3d.c` | `64C00` / 996 | Mixed-width blue-sample word and shared phase lifetimes |

Identity-first, discarded Ghidra sessions used the separate analysis project.
Every recorded instruction/caller read agrees independently with the authenticated
PE (`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`).
Receipts under `build/parallel-recovery-evidence/` are:

- `original.json`, SHA256 `8040f9fd7dc1235f8631e040a81b647c73b8d3420582f5ef63e34253f5617b26`:
  modulation, raw sample loader, and their sole recorded direct callers.
- `cd-original.json`, SHA256 `1fcb7bb6a1682c9ea1e6d5c40e5bc10b82f0d55b62ec52a85e2131df11d7ce40`:
  complete CD-track root and incoming call windows.
- `packing-original.json`, SHA256 `1490a06b59ebccf476d218d63945f78ebef6cdf82d4a1f5c1712faf31b1a0627`:
  packing root, image-operation caller, gap helper and template.

The template's 24 zero bytes are authenticated PE zero-fill, not file payload.
The first inspection script incorrectly used `pefile.get_data` for that virtual
tail and rejected it. The retained second read derives file-backed versus
zero-fill lengths from the containing PE section before comparing memory.

Several historical `build/modulate-*`, `audio-raw-*` and packing-candidate paths
cited in older documents are absent. Their unavailable objects/control sources
were not treated as current proof. Historical C was recovered read-only from
reachable Git or the preserved pre-squash backup; fresh reads and unchanged
canonical controls establish this packet's context. Historical descriptions alone
do not establish the first mismatch of an unavailable candidate.

## Actual trials and exclusions

The common runner performed ten trials: three unchanged complete-owner controls
and seven C proposals. Every control preserves the owner. All seven proposals
fail strict adoption. Canonical source and index are restored; no failed result
is recorded as source progress. C is the experimental frontend; original language
and original source boundaries remain unknown.

CD-track cursor trials emit 269 then 267 bytes. Direct MCI references restore the
native initial import-load schedule. The 267-byte form first differs at `+AD`,
in the query-loop comparison direction; protected pool, volume-table and silence
matches also regress. Equal extent does not establish matching flags, operands
or a qualified owner. The unchecked count/table overlap remains required.

Packing trials emit 362 bytes for historical C, 384 with a volatile predecessor
pointer object, and 386 for the combined lifetime/copy proposal. Historical C
first differs in its 68-byte local allocation versus the native 72. Qualifying a
pointer object alone adds reloads; it does not recover the native schedule.
The final proposal retains real assignment values in the gap condition and
allocation/copy expression, uses separate branch allocations and `memcpy`, and
removes the artificial volatile width home. It still fails the whole extent
and protected siblings. Source syntax alone cannot certify REP, DF, alias or
partial-fault behavior. A missing parenthesis was corrected before compilation;
the uncompiled draft remains explicitly separate from the tested source.

Modulation emits 996 bytes with 84 local bytes, then 995 with the native 76.
The phase-union hypothesis correctly removes eight local bytes: texture width
becomes a lightmap-row pointer; texture height becomes a pixel offset, texture
pointer and finally the byte-written blue word. Exact integer denominators remain
in x87 across compiler conversions. Nevertheless the second candidate first
differs at instruction `+5` in parameter capture/register allocation and has
prologue flags `1407` versus original `1415`.

The first modulation trial's ApplyLight blocker is only renamed private literal
identities with identical raw instructions, full constant backing and frames.
The second trial also changes 13 actual ApplyLight bytes and 14 setup bytes;
these are genuine sibling regressions, beyond literal identity changes. Storage,
publics and sibling frames remain intact. No new address alias is adopted.

Rotate these packets pending substantive new compiler/type/context evidence.
The unused portion of an eight-trial allowance is not a reason to run register,
name or comparison permutations. These failures do not prove original assembly.

## Retention and validation boundary

`build/parallel-recovery-pilot/trials.json` binds every real terminal receipt,
target result, timing and preservation-loss count. Actual elapsed time is separate
from charged equivalent allocation. There are zero accepted C bytes. No new native
game acceptance is claimed.

Seven complete candidate source trees are reachable under
`refs/reconstruction-candidates/20261128-pilot/`; exact refs, trees, source hashes
and baseline context are in `build/parallel-recovery-pilot/candidate-trees.json`.
They are experimental trees, not production commits. A temporary index under the
workspace launcher creates them without changing HEAD or the production index.
No expanded checkout, SQL dump or Wine installation is retained per trial.
Referenced objects, sources and receipts remain at their recorded build paths.

Fresh full preservation, calibration, required tests, audits, exports, production
linking and the normal actual-index commit gate must qualify this evidence batch.
The baseline remains 733 relocation-aware matches, 70 differences and zero
production comparison blockers: 352 C/C++-only, 19 hybrid and 362 assembly matches,
with respective matched byte unions 33,853, 2,475 and 232,776. These counts and
269,104 total matched bytes do not establish literal executable equality.
Final receipts belong under `build/parallel-recovery-pilot/`; no historical gate
success substitutes for current verification. Continue independent recovery.
