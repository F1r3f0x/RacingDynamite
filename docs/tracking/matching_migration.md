# Matching workflow migration — 2026-11-06

Baseline: `migration/bytematching-baseline-20261106`, commit `f37a089`.
Original target hash remains
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

The installed compiler candidate reports Microsoft C/C++ 10.20.6166. Its source is
https://github.com/itsmattkc/msvc420 at revision
`df2c13aad74c094988c6c7e784234c2e778a0e91`; component hashes are tracked in
`decomp/toolchain.lock.json`. The LEGO Island project links this distribution in
https://github.com/isledecomp/isle#prerequisites. This identifies our experiment's
compiler, not necessarily every compiler/library used by Ignition.

The first complete new-workflow pass compiled 20 of 27 production modules and
compared all 588 previously reconstructed functions:

| Result | Functions |
|---|---:|
| Complete relocation-aware match | 32 |
| Different complete function bytes/extent | 161 |
| Blocked by compilation, missing correspondence or unsupported mapping | 395 |

The remaining 492 inventoried candidates are unreviewed. The 32 matches cover
942 unique code bytes: 30 game functions, one CRT function and one thunk.
This includes Mem_InitHandles, Vec3d_CrossProduct and several arithmetic/wrapper
routines. No source function was rewritten in this infrastructure migration.

Seven complete modules currently fail under the vintage compiler: crt_startup,
input, joystick, lisa3d, menu, network and race. Logs retain the actual diagnostics;
GNU-only declarations and incompatible layout assertions require source review.
Other blockers include missing global symbol correspondence and code-region mapping.
Do not bypass layout assertions or guess addresses to increase the count.

SQLite snapshot:
`e17fb77cddc699197e0632f39e38b64927151e8a8d3a2b8fe518a64a6cbde538`.
Local immutable build/comparison evidence:
`build/matching/e29b4ee6900a4e2c9b60aa67cf8f66f9/`.
The database binds source/toolchain/checker inputs and object/log artifacts.
Generated artifacts are not committed; rebuild to refresh evidence on another host.

Validation: 67 tests passed, covering strict byte comparison, relocations,
multi-range regions, malformed objects, shared-range counting, stale evidence,
compiler hash rejection, migration, original asset guards and index isolation.
The target doctor and inventory audit pass; generated outputs are synchronized.
The staged gate additionally performs a fresh complete compile/comparison.

Cleanup removes 350 tracked files listed in `docs/matching_cleanup.json`, including
the SDL2 port, port-only build/tests, disabled DOS tools and behavioral harnesses.
Original assets, Ghidra projects, historical analysis and proof artifacts, and the
sibling checkout were preserved. Historical verification records remain in SQLite
but are excluded from current matching claims.

The profile remains an unqualified compiler candidate. A production executable
link, recovered metadata/layout, exact full-file reproducibility and native game
smoke validation are still outstanding. `--image` is diagnostic and cannot certify
build provenance or publish a release result.
