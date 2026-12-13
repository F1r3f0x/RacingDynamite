# Runtime exit declarations under C++

Four existing declarations in `decomp/include/crt_exit.h` receive one guarded C
linkage block: exit, _exit, _cexit and _c_exit. SDK ABI determines their linkage;
historical game source language remains unknown. Production retains its current
frontends, signatures and default libraries. No runtime implementation is added
or counted as source reconstruction.

## Authenticated scope

The eight direct source consumers occupy seven complete owners:

| Owner | Original source-function RVAs |
| --- | --- |
| race_hud_load | 1AC40,1AF70 |
| race_scene_init | 1B470 |
| weather_init | 1CEA0 |
| race_vehicle_setup | 1D190 |
| race_sound_init | 1F9B0 |
| race_ghost_save | 222B0 |
| race_physics_tick | 24570 |

The code-free production windows_runtime_abi.c unit also consumes the header
through windows_runtime_layouts.h. Its retained assertions still compile.
Full ownership/preflight records are in build/crt-exit-c-linkage-controls/scope.json.

The pinned STDLIB.H and PROCESS.H declare these functions within C linkage;
PROCESS.H lines130..133 provide all four void/cdecl signatures. The locked LIBC
archive independently exports _exit, __exit, __cexit and __c_exit once each.
The archive SHA256 is
2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370.
Retained vendor-symbols.json records SDK header hashes, member offsets/hashes and
public identities. It contains provenance metadata; no archive instructions are
extracted into a reconstruction or linked as a checkpoint.

Identity-first discard-only Ghidra reads inspect the complete802/997-byte HUD
callers, incoming caller windows and four complete external runtime entries.
The eleven responses in original-evidence.json have SHA256
b8441d8a4875ee8df3e171aeacf8e226122753ed6ff25e8acd050c221d05125f.
Each memory response is independently checked against authenticated target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The runtime provider inventory authenticates exit697E0/18, _exit69800/18,
_cexit69820/15 and _c_exit69830/15 as external cdecl routines. Caller cleanup and
normal exit versus quick exit remain distinct. No address mapping changes.

## Complete-owner and ABI qualification

Natural C++ compilation of the complete unchanged HUD owner emits
?exit@@YAXH@Z from the old header. Its eighteen exit relocations cannot resolve to
the pinned runtime C entry. An SDK-first include can mask this defect by supplying
the C declaration first; declarations-first instead produces six C2732 diagnostics
for the four functions across STDLIB.H/PROCESS.H. This is a declaration/include-order
problem, not evidence of original game language.

Eleven complete-owner controls retain exact sources, actual compiler commands,
headers, objects, logs and full comparisons under build/crt-exit-c-linkage-controls.
An unchanged copied-header control separates include context from the correction.
Both physical functions and all raw code/reference tuples, frames, complete
storage and public identities are identical between canonical C, copied old C
and copied selected C. The paired explicit-game-C-interface C++ controls also
retain both raw bodies/references, frames and storage. The font loader still
emits801 versus802 original bytes; the protected997-byte overlay still matches.

In the raw C++ context, only the eighteen exit relocation identities change from
?exit@@YAXH@Z to _exit. Instruction bytes, physical definitions, public identities,
frames and storage remain identical. Reconstructed game names remain decorated in
that control; no guessed decorated-name address aliases are introduced and no
production frontend switch follows. Both selected SDK include orders compile.

Six complete data-only ABI translation units take the four runtime addresses,
never execute them. Old declarations-only produces four C++ names; old
SDK-first supplies four canonical C names; old declarations-first fails with six
C2732 diagnostics. All three selected orders compile with exactly four DIR32
references to _exit, __exit, __cexit and __c_exit, and zero executable code bytes.
The independent audit recomputes source/object hashes, code/reference/frame/data
preservation, all expected negative cases and original/provider fingerprints.
No unused declaration or pointer table is added to production to shape code.

## Production preservation and limits

Canonical-path and full-production checks are retained in
build/crt-exit-c-linkage-adoption. The required preservation is all804 complete
game bodies/reference tuples,791 frames,1909 public identities,425670 code bytes,
all storage, assertions and733 existing matches. Calibration, required tests,
audits/exports, production linking, review and the normal actual-index/commit
gates determine acceptance. This declaration correction supplies no new source
function match and resolves no production comparison blocker. Runtime routines
remain external library provenance. Original executable equality remains false.
