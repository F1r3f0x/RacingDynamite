# Windows voice scheduling and priority frame

Owner: complete decomp/src/audio.c; original source filename unknown.
Target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline dfb6666/run551:715 relocation-aware matches,369 differences,zero blockers,
171350 unique matched code bytes. Scope: processor67180+189 and sorter67240+390.
Shared headers, runtime storage, existing assertions, compiler profiles, address
correspondences, ranges and comparator policy are preserved.

## Authenticated instructions and callers

Identity-first read-only/discard Ghidra evidence is retained in
build/audio-scheduling-ghidra.json. It includes both complete original routines,
full122-byte parent465F20 and incoming caller windows. The parent reclaims,
sorts, clears mixer scratch, processes its active head, then converts outputs.
The processor calls the actual public mixer465DD0 and43-byte cursor465D90;
the sorter calls the real15-byte unsigned high-product465DC0. Original private
mixing callees468EE8/468FDE/469035 are complete previously matched bodies.
Independent original/compiled listings and whole-extent hashes are retained in
build/audio-scheduling-original-compiled.txt.

Processor saves EBX/ESI/EDI, loads the head before pushing EDI and keeps two
original return blocks. Live voices consume the current maximum count, skip
zero frequency and signed-ended samples, call the full mixer with the shared
binding, then clear the left flag. The next pointer is reloaded after the child
and flag publication. Remaining virtual voices always execute cursor advancement,
including zero frequency. The cursor shifts frequency left8 with DWORD wrap
before dividing by the live divisor; fixtures/oracles retain that scale and
low-four-bit fraction truncation. They reload sample/loop fields, wrap using counter14,
and clear frequency on signed end. All32-bit wrap, signed comparisons, zero
length loops, negative repeats, child-visible aliases and unchecked DIV faults
remain original. No successful child replacement or new validation is added.

Sorter allocates exactly80C bytes before saving four registers. The first
four-byte local word is untouched; count and minimum score follow it. The
existing2048-byte AudioVoicePriorityWorkspace begins at post-save ESP+1C:
256 pointer words followed immediately by256 score words at+41C. A checked
private frame view derives all assembler offsets; it creates no second backing
or additional allocation. The original count256 sentinel is the live score0
word. Score stores after swaps can therefore change the later pointer sentinel.
No extended pointer array, bound, padding byte or bug correction is introduced.

Envelope selection uses the real unsigned high product. Only the low BYTE of
the existing32-bit shift field is read; the native shift masks its count. Scores
retain signed SAR and low32 IMUL wrap at every stage. Minimum and maximum
indices read score0 once before the first selection round, and persist between
rounds unless updated. Minimum restarts at INT_MAX and maximum at zero.
The tail scan starts with the index left by the head scan, not a fresh global
maximum reload. Links, scores and pointer slots publish in the original order;
unchecked indices and private-frame aliases stay live.

## Pinned compiler exceptions

build/audio-scheduling-c-trials and build/audio-scheduling-flow-trials retain55
complete production C/flow trials, full sources, compiler commands, object hashes
and logs. There are23 processor forms and32 sorter forms; none matches.
Processor early-return/goto/loop/optimization forms emit179..404 versus189 bytes.
The closest187-byte form shares a null test and changes branch/return placement.
An attempted C inline-return bridge emits253 bytes and is rejected. Sorter forms
vary count initialization, do-loop, scan-index reuse, volatile minimum and shift
expression; they emit351..371 versus390. Byte-cast shift trials are diagnostic
only: their unchecked C counts do not establish the original BYTE access/fault
contract. Pinned inline assembly requires an offsetof byte view for the DWORD
shift field to avoid its operand-size conflict; the named32-bit type remains.

Both final functions use symbolic assembly with checked typed frame/member
offsets. There are no copied instruction arrays, opcode directives, guessed
bindings, compiler/profile changes or discarded ranges. Existing189/390-byte
original extents remain whole. Focused comparisons match both complete bodies.

Three unchanged C siblings change compiler scheduling: XI loader584D0 stays
437/461 bytes, WAV loader587D0 stays1115/1236, converter66150 stays619/4036.
They remain different. Their complete originals/callers are retained in
build/audio-scheduling-collateral-ghidra.json. Every unrelated source statement
and all storage flags/bytes/public offsets remain subject to the full audit.

## Validation and remaining scope

Full queue completion reports717 relocation-aware matches,367 differences and
zero blockers: two new matches/579 unique code bytes,171929 matched bytes total.
All715 previous matches remain.1082 other raw function/reference tuples are
unchanged. The three declared C siblings retain all source statements and
reference target multisets, but remain different after compiler scheduling.
Runtime storage bytes/flags/public offsets, COMMONs, every header, prior layout
assertion, owner, address correspondence, range and compiler setting are unchanged.
Matching/behavioral history stays append-only; only these two function records
receive the new evidence/fidelity note, and both dashboards/database exports renew.

Fresh complete production objects and all eight actual closure bodies pass:

- 384 original/source Unicorn pairs:357 returns,22 access/divide faults and five
  bounded prefixes for original cycles/zero-length negative-loop behavior. All
  388 instruction starts are covered;240 independent score, pointer, partition
  and fixed-point/output oracles pass. Six alias cases include child-overwritten
  next pointers and private frame views. GP registers, flags, complete mapped
  RAM/stack, ordered memory accesses and fault prefixes compare exactly. The five
  non-returning prefixes are diagnostic agreement, not successful termination. A257-voice diagnostic separately verifies the
  actual score store over the return address and the resulting fetch fault; it
  does not stop before reaching that overflow.
- 320 normal original/source native pairs plus30 fault pairs,700 executions,
  using pinned CL/LINK,120 complete code owners, /OPT:NOREF and /NODEFAULTLIB.
  Native compares the full262144-byte external arena,72 global mixer bytes,
  32-byte scratch and all2060 local frame bytes for the sorter, including the
  untouched first word and256-pointer/score sentinel alias. Independent wrapped
  score/pointer oracles and a real mixer-written next-pointer witness pass.
  Both DF states, BYTE-at-page-end access, real zero/overflow DIV and partial
  access-fault state are observed. No successful callee substitute is present.
- Native address identity is normalized only for the independently known owned
  mixer binding in scratch member12 and fault EDI while inside the register
  bridge/kernel/chunk. All other values remain raw. Source/original share the
  external fixtures; original and linked globals have separately known addresses.
  The Unicorn comparisons require raw canonical registers/stack/access equality.
- 253 repository tests, full workflow, provenance/fidelity and preservation audits,
  export checks and the normal literal actual-index rebuild gate are required.
  Production linking retains/verifies all1087 bodies and114 original import
  lookups, with zero unresolved/duplicate definitions. All666 shared-zero labels
  and17 renderer views remain relative-layout verified. The separate observer
  retains1087 bodies with six unrelated private operands unbound; all eight
  exercised roots verify. Main production evidence verifies all1087 with none.

Scripts/hashed receipts under build/audio-scheduling-retained-tools regenerate
paired/native execution, original/caller evidence, all-owner storage/preservation
and linked layout audits, literal actual-index capture and the final receipt.
The original PE is authenticated and used only for separate diagnostic execution
with HIGHLOW relocations and RWX probe pages, not production code/data patches.
A fixture oracle was corrected to include the actual cursor's SHL8 and to read
only the valid shift byte in its page-boundary fixture; no production code was
changed to accommodate an oracle. Legacy modern-compiler receipts are not reused.

The106-byte volume-table constructor remains102 bytes with its zero-disp8
encoding gap; device/output/loaders and all other differences remain unfinished.
Full callback/device/asset lifetime acceptance, original absolute executable
layout/metadata, two clean identical builds and native whole-game
startup/menu/input/audio/race/shutdown acceptance remain open. These are
relocation-aware function matches, not exact executable equality.
