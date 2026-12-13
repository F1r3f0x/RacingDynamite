# Windows audio scalar loops

Owner: `audio`, complete production `decomp/src/audio.c`. Target SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Baseline commit720f5f5/run533:698 relocation-aware function matches,386 differences,
zero blockers. Source producers change for sample-sign conversion RVA59530+74,
scratch clearing RVA660A0+166 and existing matched pool initialization65FD0+88. Volume-table generation RVA66030+106 was also
preflighted and investigated; it remains different and its production C is intact.
No header, storage, capacity, address correspondence, code mapping, compiler flag,
layout assertion, comparator or retention policy is relaxed.

## Original evidence and interfaces

Identity-first, read-only/discard Ghidra sessions use the separate project copy.
`build/audio-integer-loops-ghidra.json` retains full original bodies and incoming
references. `build/audio-integer-callers-ghidra.json` records mixer initialization
465DF0 and mixing465F20; `build/audio-sample-callers-ghidra.json` records the full
PAT582B0 and WAV587D0 caller windows. Decoded caller listings are retained beside
them. Caller cleanup at458463/458C2B proves the converter's one-pointer cdecl
interface. Calls45845E/458C26 precede real envelope construction; the PAT path
uses its format flag and WAV calls for eight-bit input. Mixer call465F42 passes
no arguments and follows real voice reclamation/prioritization. Initializer465DF0
allocates three adjacent signed-word buffers, publishes sample count/pointers,
and clears three flags. Existing shared-zero labels provide their sole backing.

Converter reads data at sample+0, signed live length at+4 and width once at+80.
It returns zero for unsupported width, one for8/16 even with nonpositive length.
Eight-bit accesses use captured base plus the element counter; sixteen-bit uses
a captured advancing pointer and a genuine WORD XOR8000 RMW. Length is reread
after every write, including when data overlaps the sample descriptor. The
original low byte of each word is physically read and written too: replacing
this with a high-byte XOR changes protected-page and alias observations.
New file-local compile-time conditions at the end of the unit verify those exact field offsets/widths and
word width; the existing96-byte type and all earlier assertions remain.

Clearer visits left, right, surround in that order. A nonzero flag skips its
channel; otherwise signed count<=0 skips stores but still publishes flag=1.
Each iteration reloads its destination pointer, stores a zero WORD, increments
the signed loop index, reloads count and uses CMP register,memory / JL. Count,
pointer and flag aliases remain live. No cached allocation bounds, memset,
early flag publication, normalized flags or null checks are introduced.

## Reproducible pinned-compiler exceptions

All trials compile the entire production audio translation unit using the pinned
CL10.20.6166 with unchanged /TC /O2 /Gy /Z7 and complete headers. Full sources,
objects, command arrays, source hashes and compile logs are retained under:

- `build/audio-integer-loops-c-trials-v2/`: corrected complete-definition trials;
  goto/while scratch forms remain166 bytes but reverse three tail comparisons
  (39 memory,register / JG versus original3B register,memory / JL), six differing
  bytes. Address-expression form is154 bytes. Sign variants remain73 versus74.
- `build/audio-sign-width-trials/`: eight dispatch/volatile-word/pointer variants
  all remain73 bytes; even a volatile uint16_t pointee is narrowed to a byte XOR.
- `build/audio-integer-v3-trials/`: the two symbolic assembly candidates match
  complete74/166-byte extents. Sixteen explicit bulk-offset/cursor/countdown and
  volatile/ordinary table C forms produce128 versus106 original bytes.
  Earlier table forms produce102 or128. The first uncorrected volume trials
  selected an earlier call instead of the definition and failed compilation;
  those failed diagnostics are retained but establish no compiler limitation.

The converter and clearer were retained as symbolic x86 reconstruction
references in that batch, assembled by pinned CL in their complete owner.
Those finite source trials did not establish original assembly. The later
signed C converter recovery below supersedes its assembly reference.
The first full completion rejected a pool65FD0 regression and recorded no run.
Placement, consumed-local name/type/scope, explicit cursor/countdown and scoped
optimization/register trials under audio-{placement,pool-*}-trials did not retain
its88-byte original register assignment in the changed complete unit. Unused
local-declaration diagnostics were also rejected and never installed. The final
pool producer is a third symbolic assembly exception, preserving its already
established88-byte function/reference tuple exactly. New end-of-unit conditions
verify every consumed pool/voice field displacement, total extent and slot span;
all prior assertions remain. Its original256-voice writes, untouched sample/next
members, unchecked pointer, fault prefixes and register restoration are retained.
Original pool body/caller evidence is refreshed in audio-integer-scope-ghidra.json
and audio-integer-scope-callers-ghidra.json. No new pool match is counted.
Original branches, widths, live loads, flags, stack and nonvolatile registers are
explicit. No original instruction bytes, padding, external short-branch tricks,
new helpers or fallback code are emitted. Global operands remain symbolic with
existing authenticated DIR32 references. No new original source-file or compiler
identity claim is made. The table's unresolved C scheduling remains unfinished.

## Validation and limits

Fresh focused comparison checks both complete COMDATs. The paired diagnostic
executes authenticated originals and actual complete source bodies at their
verified correspondence addresses, comparing every GPR/flags, whole mapped
memory, access traces and fault prefixes.361 cases include338 returns,23 faults,
320 independent normal data oracles and19 aliases; all95 instruction starts are
covered across all three routines. Cases include unsupported widths, signed negative/zero lengths, four
alignments, live descriptor aliases, count/flag/pointer aliases, overlapping
channels, read-only/no-access memory, WORD boundary faults, unaligned pools and
pool/stack aliases with the original saved-register/return corruption. There are no
callees to model and no source fallback.

The native diagnostic links actual complete production objects with pinned LINK
and the established strict support/import recipe. A separate authenticated PE
input supplies only original diagnostic execution, loaded with HIGHLOW relocation
and RWX probe pages. It does not supply source instructions. Normal cases compare
independent integer data oracles, all GPR/flags, the complete8192-byte arena,
96-byte descriptor,10256-byte pool arena and1634848-byte shared-zero region. Fault observation records
actual access errors/partial state and redirects solely to observer stack
restoration; it never repairs or resumes a routine. This observer adaptation
is not acceptance of original loader protection, startup or the whole game.

Full workflow completion and the literal actual-index gate rebuild all owners,
both numeric producers and code-free support; preserve every earlier match;
export SQLite tracking and both dashboards; and retain fresh proofs. Source
function/reference tuples and runtime data/COMMON are compared with720f5f5.
All698 earlier matches remain protected. Ten unchanged C siblings compile
differently in this complete-unit context; all remain explicitly different:

| RVA | Function | Previous/current rebuilt bytes |
|---|---|---:|
|57DA0|Audio_InitCDTracks|269/269|
|584D0|Audio_LoadXiSample|437/437|
|587D0|Audio_LoadWavSample|1115/1115|
|59580|Audio_BuildSampleEnvelope|283/283|
|66030|Audio_BuildMixerVolumeTable|102/102|
|66150|Audio_ConvertScratchToOutput|619/619|
|67240|Audio_SortVoicesByPriority|371/371|
|673D0|Audio_SilenceDirectSoundBuffer|163/163|
|67920|Audio_InitDirectSound|964/964|
|68EE8|Audio_MixVoiceKernel|569/569|

Expanded preflights declare these RVAs; fresh identity-first scope/collateral
Ghidra reads inspect their originals and callers. Their C bodies are unchanged;
this is no private-register/fault-parity or equality claim for different code.
The other1075 function/reference tuples, including the pool match, all runtime
data/COMMON and the118 other code owners remain identical to the baseline.
Required unit/fidelity/database/export checks and strict final production-link
layout/import/source-retention audits accompany the batch. Build receipts retain
the actual commands, fresh inputs and results, including native/paired probes.

Relocation-aware function equality does not establish original section ordering,
absolute placement, two clean identical builds, complete native game acceptance
or exact executable equality. Volume generation and all other differing or
unreviewed functions remain unfinished reconstruction.


## Signed PCM converter in the current complete audio owner

The source hypothesis at RVA `0x59530` uses byte-wise unsigned XOR for
eight-bit input and signed 16-bit XOR with `-32768` for sixteen-bit input.
The signed operand keeps a genuine word read/modify/write with VC4.2, while
both loops retain the descriptor length read after every store. Unsupported
widths, nonpositive lengths, unaligned pointers and descriptor aliases retain
the original behavior. All field and pool assertions remain.

The complete-unit control with only this source change emits the original
74 converter bytes but changes the protected table builder at `0x66030`.
That control is rejected. Moving the existing table builder, with its body
unchanged, immediately before its caller at `0x65DF0` preserves every
previously matching audio function. A copied-source baseline reproduces all
67 current physical audio functions and their frame records before the trial.
The current context controls and identity-first original/caller reads are
retained in `build/pcm-sign-current-context`. The first copied-path compile
control lacked the source-local include directory and failed before code
generation; the corrected control records both actual include paths.

The converter also emits those 74 bytes using the C++ frontend, under both
explicit C linkage and natural decorated linkage. The explicit C-linkage
complete owner changes four protected sibling functions; natural linkage
changes the game symbol identities. Neither is adopted. The current C
frontend, original compiland language and original file boundaries remain
separate questions; the original language is unknown. No added assembly or
compiler-option change supports this recovery.

Two already-differing functions change compilation without changing their
source bodies: scratch conversion at `0x66150` is 4,312 rather than 4,300
bytes, and DirectSound initialization at `0x67920` is 1,456 rather than
1,460 bytes. Their full original extents stay compared; neither is certified
as reconstructed. The frame records retain the same locals, parameters and
saved-register fields, with the emitted size updated.

Fresh paired execution of the source-built converter covers 450 cases,
including 45 faults, 48 descriptor-alias cases and 48 cases observing word
accesses. The complete scratch-converter diagnostic covers 4,929 cases with
identical baseline/candidate public effects and global-read traces. Both
retain 16 differences from the original and 4,285 original global-read-trace
differences; only 640 cases also agree with the original read trace. These
limits remain unfinished work, rather than acceptance of those routines.

The source-form change replaces one assembly-backed match with C/C++ without
assembly. Total function matches and differences are unchanged. Complete
owner code/data/public/frame audits and production linking remain required;
function equality does not establish literal executable equality.

## Pool reference superseded by current C recovery

The historical pool assembly reference described above is now replaced by ordinary
C in the qualified complete owner. Its definition follows silence and its real
cursor precedes the counter. All65 accepted audio matches remain protected; the
new natural pool frame matches the original0x20B record. The already-different
PCM compiler-context effects and fresh diagnostic limitations are documented in
[the current pool recovery](windows_audio_pool_c_recovery.md). The older failed
trials did not establish original assembly. Prior reference code remains in Git.
