# Audio integer volume table schedule

Baseline3fdd04aa:861 relocation-aware matches,249 differences,zero blockers,
32 unreviewed. Owner audio;complete original RVA66030/106 at VA466030.

The original fills128 rows of256 signed16-bit cells through the one live mixer
volume-table pointer at5203F8. Each row writes128 nonnegative-sample values then
128 negative-sample values,using wrapped32-bit accumulators,SAR16 truncation
and unbounded stores. The original reloads the caller's step word once per row;
no validation,clamp or corrected overflow behavior is introduced.

Fresh identity-first discard-only Ghidra inspection authenticates the entire
106-byte function and callers. The C implementation retains an indexed output
cursor and two original half-row loops. Unsigned accumulator/level fields make
32-bit wrap explicit;casting to int32_t before shifting retains the original SAR.
The top-level volatile parameter preserves the live per-row argument read and
has the same cdecl ABI as the existing header declaration. Declaration order
recovers the original register schedule and one stack counter.

Sixteen cursor-form C diagnostics,eight indexed forms,six symbolic-assembly/
stack-form diagnostics and sixteen declaration-order forms are retained. The
ordinary C candidate now matches all106 bytes and its one verified global
reference. Symbolic assembly's105-byte minimal zero-displacement store is not
adopted. No new address,profile,helper,storage,type assertion or comparator change
is needed. All other production function bodies remain unchanged.

The full queue records862 relocation-aware matches,248 differences,zero blockers
and32 unreviewed. All861 prior matches remain. Unique matched code grows204141
to204247 bytes. Of the1112 other physical code/reference tuples,1111 remain unchanged. The one
already-different initializer,Audio_InitDirectSound67920,keeps its
unchanged C body and964-byte compiled extent against1531 original bytes,but its
register schedule changes. Its entire original range and callers were inspected.
All457 non-debug non-code contributions remain unchanged,including every byte,
flag,size,reference and storage relationship. No header,profile,global address,
code-order row or verification tool changes.

The native observer calls the actual producer1536 times through a measured
forwarding frame. Sixteen step bit patterns cover normal values,negative/extreme
values and32-bit wrap. Twelve masked x87 controls,two DF states,two stack seeds
and both word alignments are tested. An independent closed-form modulo32 product
checks all50331648 output cells,plus surrounding canaries,unchanged binding fields,
callee-saved registers,return/pointer state,ESP,caller argument words,CW,DF and a
seeded x87 tail. No production helper is modeled. This does not claim deliberate
stack/output aliasing,unmasked traps or audio-device/game acceptance.

Fresh actual-index builds retain all1113 complete bodies,122 code owners,126
translation units,four numeric producers,five metadata objects and114 imports.
Layout checks keep every prior assertion and add the original112-byte table
prefix:106 C bytes and six natural CC alignment bytes before the real scratch
clearer. All349 repository tests pass. The final receipt binds the fresh hook
objects,link/layout audits and cumulative native regression run:17304973 normal
cases and750 retained terminal scenarios. No new terminal scenario is claimed.
Relocation-aware identity is separate from original absolute layout,two clean
identical executables,complete metadata and full native game acceptance.
