# Windows network player polling

Target standard IGN_WIN.EXE SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner complete decomp/src/network.c; original source filename unknown. Baseline
d4e6196:750 relocation-aware matches,334 differences,zero blockers. Complete
poll59E80/683. Controller5A3C0 remains different. Preflight and fresh identity-first
read-only Ghidra bodies/callers are build/network-poll-preflight.log and
build/network-poll-ghidra.json/-ghidra.log. Whole callers are read in4096-byte
chunks. No Ghidra changes are retained.

Eight complete-owner CPU/source trials test G3/G4/G5/GB and the original/closest
controller C. G3/G4/GB retain its six scratch-register differences; G5 differs
further and regresses four established owner matches. Restore source/configuration;
no profile or controller change is adopted. Retain build/network-controller-processor-trials.json.

Polling first clears enum count,23 enum-active and23 enum-ID words without CLD,
then first name byte/five caps DWORDs in each of23 enum records. The SDK context
word in the48-byte local area is unwritten, correcting the unsupported old C
initialization. Preserve one live session per call and actual enum callback.
Any nonzero enumeration/caps/player-caps status maps respectivelyBB8/BC2/BCC;
SDK output writes still survive failures. Local caps are cleared with REP STOSD
without CLD; incoming DF can overwrite saved/local words. No repair is introduced.
Flags publication writes1 first, then0 when bit2 is absent, before the remaining
four capability fields in native order.

Pruning caches the outer player count, retains live enum-count reads and clears
active only; it never decreases player count. Equality23 sets the limit flag and
returnsCB2 even after stale slots are deactivated. Other counts are not rejected.
Merging reads player count twice for destination/index, tests the signed scaled
index, snapshots pending enum count and retains live player-count searches. New
IDs/active markers precede the full100-byte direction-sensitive record copy and
count increment. No per-insertion capacity gate is added: crossing slot23 retains
original aliases into adjacent count/state fields. Existing arrays are views,
not newly inferred original allocation ends. Each player-cap query uses the live
session and count; successful earlier publications survive later failures.

Sixteen complete-unit C forms remove context initialization and vary session
caching/barriers, typed bulk record copy and two-write flag publication. Complete
sizes665..724 (including differing683 forms) fail strict comparison. Retain
build/network-poll-c-trials.json with real commands/objects/results. Document a
symbolic exception preserving whole register/load/store/fault ordering. Checked
nonbacking48-byte locals retain pending0/caps4/context44 before saved-register
adjustment. Counts, offsets, word counts, record stride and methods derive from
existing named types; original headers/qualifiers/assertions/backing stay intact.

Require full completion protecting all750 matches, tests/fidelity/db/exports,
normal actual-index gate, preservation and fresh production link/layout audits.
Compiled external COM input scripts are diagnostic and never enter production or
establish native DirectPlay/game acceptance. No instruction copies, directives,
filler, truncation, guessed addresses or policy/bounds repairs. Controller, original
absolute layout and exact executable equality remain unfinished.
