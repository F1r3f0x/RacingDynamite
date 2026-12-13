# Windows chase-camera reconstruction

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline35773E1 has364 relocation-aware matches,450 different and2 blocked among
816 reconstructed functions. Owner race_chase_camera, a complete new direct
production unit; original filename unknown. Preflight declares RVA3C910, the
unit/header, module ownership, correspondences and this evidence. No existing
unit is split, original asset altered, assertion removed or extent changed.

## Original body and shared backing

Complete2801-byte RVA3C910 is called by Game_StateDispatcher at41775A. Its only
direct callee is private ftol46950C. Fresh Ghidra identity, metadata,
decompilation, disassembly (500+228 instructions) and caller requests succeed in
build/race-c910-next-ghidra.json and build/race-c910-tail-next-ghidra.json.
The raw complete body/caller inventory is checked separately. Legacy semantic
Ghidra names/comments do not prove source-file ownership or behavior.

Additional evidence in build/chase-correspondence-next-ghidra.json authenticates
the vehicle-config producer41E740 and segment-table producer41B360, and complete
xref lists for5DAFF4 (92),552F60 (77),552E40 (13). Ghidra cannot disassemble the
undefined43D410 function: that one request explicitly fails. Its original FPO
extent/raw instructions remain available; no success is claimed for that request.
The camera's own complete instructions independently reference all three cells.
The road pointer's producer writes552F60 at4163F8.

Reuse existing backing: race-owned200-byte vehicle configurations5DAFF4, racer
pointer5DAFFC with484C stride, active index5285C0, segment-table pointer552E40
and timer552E48; menu-owned road-sequence pointer552F60 with24-byte records;
platform-owned camera-shake flag4949E0. Three newly explicit correspondences
bind existing definitions, rather than creating duplicate storage. Named private
record views assert every accessed offset plus200/24-byte strides. Unchecked
index/address arithmetic wraps as DWORD, including INT_MIN absolute value.
No safe capacity or complete allocation layout is inferred from these views.

26 complete readonly numeric operands47A6E0..47A7AF are emitted from decimal
initializers and checked against original memory operands and data. Their ordered
values are -0.5,0.5,pi,0.98,150,1/30,2pi,-pi,-0.125,-572.957795130822,900,
3600,3599,pi/2,2,1,50,114.59155902616439,-3600,3,1/3,-1/3,-2,200,400,0.1;
pi is the original binary64 initializer3.1415926535898, not a new math constant.
The actual rounded1/30 and thirds are explicit source decimal values. This adds
29 evidenced correspondences in total and no mutable COMMON storage. Final
section ordering, padding and executable layout remain unreconstructed.

## Arithmetic, compiler experiments and preserved bugs

Pinned VC4.2 sin/cos intrinsics emit four target FSIN/FCOS operations and one
lookahead FCOS without narrowing their original extended arguments. A first
2658-byte hardware-expression trial passes2022 component cases. Replacing those
five expressions with C intrinsics reduces assembly to the final ftol expression.
A completely C2431-byte trial fails at seed1027/index5/CW007F/distance7FFFFFFF:
original final distance73333380 versus source73333300. Disassembly proves that
VC4.2 moves the subtraction of old distance ahead of adding400. This changes
24-bit x87 rounding and is not an acceptable arithmetic reassociation.

One small documented assembly expression retains (400 - 2*lookahead) - distance,
then multiplies0.1 and adds the exact FILD distance already on the x87 stack.
The actual source-built private ftol performs conversion. No copied instruction
bytes, naked replacement body, runtime substitute or private helper is added.
The decompiler omits this final input; native43D3BE..43D3F2 supplies the evidence.

Keep high-before-low word copies, pitch-freeze and special-state predicates,
independent terrain adjustment predicates (both may execute after overshoot),
classes>=21 retaining prior pitch contribution, single-step angle wraps,
negative-timer divisor10 versus25, and unchecked distance/height inputs. Native
unordered branch behavior is retained by the pinned compiled predicates; tests
include NaNs. The dead state270 comparison still performs its original live
state reads. Camera-shake overflow clears the shared flag, not the offset.

## Current evidence and unfinished work

The retained complete function is2571 versus2801 original bytes: different.
Its register allocation, merged duplicated target branches and code layout still
need reconstruction. Invalid configuration backing also demonstrates unfinished
fault ordering: original first reads distance at bad_base+54 (4 bytes), while
this C-intrinsic candidate first reads yaw at bad_base+8 (8 bytes). This is an
explicit difference, not fault/ABI equivalence. No match claim is manufactured.

Complete original/source component execution covers337 fixtures across six x87
control words (2022 pairs): all camera modes, indices0/1/3/10, signed road paths,
terrain boundaries, timer signs, pitch freezing, overshoot, signed distance limits,
zero/negative zero, infinities, NaNs, denormals and large finite inputs. Entire
configuration backing, camera-shake flag, ordered writes, read-only racer/road/
segment backing, callee-saved registers, stack, control word, and modeled x87
status/tags agree. Candidate execution cannot enter original executable code and
uses the freshly source-built complete ftol unit, with no service models.

A random-angle native diagnostic cannot use Unicorn as an exact hardware oracle:
hardware transcendental rounding differs in some last bits and Unicorn does not
model the precision flag accurately. The failure is retained in build/chase-
camera-native/f5e92443aeca425aa07ce9b483afb275 and is not reported as a pass.
A separate1536-case native test uses exact sin0/cos0 and lookahead angles rounding
to cos0, across all11 indices, terrain/mode boundaries, signed distance limits
and six control words. Complete output bytes agree with bounded original
execution; an independent Fraction-based x87 rounding oracle also checks every
final distance. Precision flags are captured without claiming a Unicorn PE oracle;
other exception flags remain clear and control words agree. It links complete
camera/ftol objects, /NODEFAULTLIB and actual kernel32; fixture-only shared cells
and unreferenced9875 linkage data do not enter the production link. This proves
bounded native component behavior, not arbitrary-angle native/game acceptance.

Full completion and the actual-index gate must preserve all78 existing units and
817 physical code definitions, as well as every364 established match. Fresh
batch audits bind current numeric objects, full original instructions/callers,
component/native receipts and runtime material to each fresh build. Tests, DB
provenance audit, fidelity and export checks remain required. The production
link diagnostic must show this previously missing dispatcher child resolved
without a new missing callee. Remaining link roots, the two discontiguous-function
blockers and original executable layout remain unfinished; relocation-aware
matches never establish exact executable equality.
