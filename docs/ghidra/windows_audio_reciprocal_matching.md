# Windows audio reciprocal division primitive

These byte-matching trials are historical. The current C port is covered by the [reviewed reciprocal contract](../ports/audio-reciprocal.md).

Authenticated Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline7fd1d08:360 relocation-aware matches,453 different,2 blockers among815
reconstructed functions. Owner: audio, complete production audio.c. Edited RVAs:
ComputeReciprocal3258240 and declaration ordering only in FreeSampleBank58cb0.
Additional declared compiler-affected differing RVAs:57b50,57da0,59580,65fd0,
66030,67240,67920,68ee8. The expanded ownership preflight includes all ten entries.
No layout assertion, original range, global/callee mapping or compiler flag changes.

## Authenticated original operation and caller

Fresh read-only Ghidra get_program_info precedes inspection of the complete
primitive, its caller Audio_BuildSampleEnvelope459580 and bank releaser458cb0.
All15 requests succeed in build/audio-reciprocal-next-ghidra.json,
build/audio-reciprocal-caller-next-ghidra.json and
build/audio-reciprocal-bank-next-ghidra.json. Each program identity agrees with
the authenticated target.

The primitive loads its one cdecl DWORD divisor into ECX. First DIV computes
0:1 divided by ECX. It then clears EAX and divides the retained remainder in
EDX:0 by ECX. Its result is zero for divisor1; for every divisor greater than1
it is floor(2^32/divisor). EDX retains the second remainder. The second quotient
always fits a DWORD for nonzero input, because the first remainder is smaller
than the divisor. A zero divisor faults at the first DIV with EAX1/EDX0 before
any store. An unreadable argument faults at the initial load. The routine does
not access globals, heap, floating-point state or return-result storage.

Original call45959e follows computation of (sample length-1)/64 and passes that
chunk length. The caller consumes EAX as its envelope reciprocal, then continues
through the original sample-width branches. No new zero-length guard, saturation,
rounding or fallback result is introduced. The independent complete-original
instruction/caller scan in every audited build records all ten declared entries
and their inventoried direct callers. This is not a census of indirect calls.

## Documented assembly exception and match preservation

The prior quotient/remainder C reconstruction emits46 bytes, including a
special case for divisor1 and division of FFFFFFFF followed by correction.
A fresh unsigned __int64 division C experiment emits17 bytes and references
__aulldiv, rather than reproducing the native two-DIV sequence; it is discarded.
The retained inline assembly expresses the two hardware divisions directly.
VC42 supplies parameter addressing and RET; it emits the complete original18-byte
isolated COMDAT with no relocations. No naked opcode blobs, copied instruction
bytes, artificial padding, dummy local variables or comparator changes are used.
EAX remains the native return value under the existing uint32_t interface.

Changing the earlier function alters VC42 register allocation in the later
previously matched bank releaser. The straightforward candidate is rejected for
that regression. Reorder its four existing local declarations to cursor, bank,
slot, remaining; its entire97-byte code and relocations again equal the prior
matched object. No bank-release statement or behavior changes. Sixteen complete
unit declaration-order trials are retained in
build/audio-reciprocal-bank-order-trials-next.json. This is a demonstrated compiler
constraint, not an assertion about historical source order. All41 established
audio matches survive and the reciprocal adds one in focused complete build
27fbcf0042a94895b3e64a2ea0561be6. Its full native byte SHA256 is
d8eee9bc4e5497d3cd1d69cec6a12fe3c6c1f452319e1579eee4f6c96ca177f4.

Eight unedited, already-different functions change compiler register allocation
or scheduling. BuildSampleEnvelope283/283, CheckCDMediaPresent401/401,
InitCDTracks269/269, InitVoicePool88/88 and BuildMixerVolumeTable102/102 retain
length; SortVoicesByPriority371/366, MixVoiceKernel569/567 and
InitDirectSound964/971 change length. Before/after decoded instruction reviews
are retained as audio-reciprocal-code-diff.txt. These functions remain unfinished;
none acquires a native integration or byte-match claim. All62 other audio code
definitions, all runtime data/directives/COMMON and all77 other production units
retain identical runtime material to the previous actual-index build.

## Verification scope

The audit executes the complete original and complete source-built18-byte function
in separate emulators for10,200 boundary/seeded random nonzero divisors. An
independent arbitrary-width division model verifies quotient and remainder.
Every pair checks all general registers, cdecl stack cleanup, EFLAGS and complete
stack read/write traces. The routine only reads the argument and return address.
Five paired fault cases cover divisor0, inaccessible argument storage and
inaccessible return-address storage. Fault instruction/state, preserved registers,
stack bytes and access traces agree. The zero-divisor case stops at offset11
with EAX1, ECX0, EDX0. Component emulation is not native audio or game execution;
undefined hardware DIV flags are not assigned portable semantic meanings.

Full workflow completion, required tests/fidelity/DB/export checks and the fresh
actual-index gate must preserve all360 prior matches and export the genuine new
result to SQLite and both dashboards. Exact executable equality, original layout,
complete production linking and native whole-game acceptance remain unfinished.
The existing two code-region blockers and28 unresolved link symbols are unrelated
to this independent matched arithmetic primitive.
