# Complete vehicle setup root

The direct `race_vehicle_setup` owner covers the complete5552-byte entry at
RVA1D190, without splitting an existing translation unit. Baseline298231c has
640 relocation-aware matches,427 differences and one LISA mapping blocker among
1068 reconstructed functions. All105 complete code owners compile. A source
implementation is still subject to the entire original range comparison; partial
behavioral agreement does not establish a relocation-aware or executable match.

## Binary evidence

The identity-first read-only session `build/race-vehicle-setup-root-ghidra.json`
authenticates SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
It reads the full entry in4096+1456-byte windows, its caller418BE0, the11 mass
DWORDs at4923B8, numeric operands479890..47994F and three error strings starting
498FCC. Every read agrees with the pinned PE. The complete1333-instruction
decode is `build/race-setup-producer-original.json`. The reported caller418C03
invokes this root between progress22h and28h.

Fourteen new data correspondences have direct instruction operands:

| Original VA | Source view and value |
| --- | --- |
| 4923B8 | `g_raceSetupModelMass[11]`:500,570,750,570,600,1000,1000,500,1000,600,500 |
| 479890 | `g_raceSetupHalfPi`:1.5707963267949 |
| 479898 | `g_raceSetupGridDistance`:-200.0 |
| 4798A8 | `g_raceSetupAngleScale`:10.0 |
| 4798F8 | `g_raceSetupSectionScale`:4.0 |
| 479900 | `g_raceSetupDegrees`:57.295779513082195 |
| 479920 | `g_raceSetupWorldScale`:0.04596 |
| 479928 | `g_raceSetupFrontScale`:1.5 |
| 479930 | `g_raceSetupRearScale`:2.0 |
| 479940 | `g_raceSetupBoundsScale`:1.1 |
| 479948 | `g_raceSetupCameraBoundsScale`:0.050556000000000004 |
| 498FCC | `g_raceSetupMissingCar`:original missing-car format, including two exclamation marks and newline |
| 498FE4 | `g_raceSetupMissingWheel`:original wheel/car format, including two exclamation marks and newline |
| 499008 | `g_raceSetupWheelMemory`:original insufficient-wheel-memory format, including two exclamation marks and newline |

These are numeric/string C initializers, not copied instructions. The existing
mutable1152-byte `g_racePowertrainParameters[12][3][8]` remains owned by `race.c`;
alternate parameters492988 are row11, not a new array. The shared590-label
zero-region recipe remains intact; setup adds no physical global storage there.

## Behavior and original quirks

The three allocation requests are live-count*484Ch, fixed210h and live-count*1D0h.
The fixed allocation is nevertheless accounted as live-count*30h. Publish each
pointer and accounting update before its fatal-memory check, then call the real
AI setup once. All eleven model tags0..100 are scanned independently of live
racer count. Duplicate PLC matches are processed, model Y coordinates are
normalized in place and flag54F920 element0==1 triples them. No bounds or missing
data guard is inserted.

Each model scans all four wheels. The mesh limit uses the wrapped signed DWORD
expression vertices*3+polygons*11+2 and compares it with520. The maximum wheel
component reads mesh DWORD4 and then every third DWORD: this is Z in the existing
XYZ view, not the Y value suggested by old prose. Wheel geometry and local extents
are published before the missing-wheel error. The missing-wheel format receives
the wheel index and the player model at the current model slot; the missing-car
format also receives that player model. All exits call normal4697E0 `exit`, with
the subsequent cleanup/control flow retained if it returns.

The three real torque-builder calls select alternate row11 when the player kind
at the MODEL slot is1, including slots beyond the live racer count. Each final
ordinate is sign-extended from the low WORD. Copy full wheel header/vertex/polygon
DWORDs to the existing scratch view and add the model wheel X/Z offsets. Source
counts are reloaded and neither duplicate placements nor unchecked indexing is
repaired.

Final live-racer setup initializes world/grid placement, normalized heading,
state fields, camera fields, model7 projection, converted first-racer coordinates,
body bounds and shadow quads. Initial front/rear point calculations index local
model extents by RACER, while later extent fields use the selected model; retain
both operations. State378h converts `((state568h+4)/TrackSplineCount)*4` through
the real `_ftol`. Projection stride200, wheel stride2080h and shadow stride120
are observed walks, not allocation capacities. Original publication ordering and
split DWORD representations remain explicit where the binary uses them.

## Targeted x87 source exceptions

VC4.2's eight-byte `long double` cannot represent the retained80-bit trigonometric
values. A compile-time assertion records that compiler limitation. The original
41D9A9..41DAA8 raw-angle subtraction, hardware FCOS/FSIN and grid expressions are
kept as symbolic x87 operations with ten-byte LOCAL numeric spill views. They
preserve the extended intermediates without truncating them to C doubles.
The same mechanism preserves heading-based front/rear points and the absolute
camera scale products. No whole-function assembly or copied byte blob is used.

Calls to compiler-private `_ftol` explicitly provide ST(0), retain its signed64
EDX:EAX result convention and publish low DWORDs. Initial XYZ, heading and other
paired stores preserve the observed high/low order through named C views. The
implementation and full-range comparison remain unfinished whenever code length,
instructions, relocations, fault behavior or float-stack lifetimes disagree.

Validation artifacts use `build/race-vehicle-setup-root-`. Required work includes
complete pinned translation-unit builds, source-data authentication, paired actual
original/source component observations with explicit heap/log/process boundaries,
the full regression comparison, all tests/audits/exports and the normal actual-index
gate. Native component observations do not certify the original or complete game.
Final original section placement, the other missing roots, differing functions,
LISA mapping, native game acceptance and exact executable equality remain open.

The initial complete seven-unit component comparison passes53 paired cases,
covering1330 of1333 original root instruction starts, all236 torque-builder
starts and all16 `_ftol` starts. The three unobserved root starts are the
ADD ESP cleanup instructions after normal non-returning `exit` calls. Cases
compare all writable original-image bytes, the complete fixture heap, allocation/
logging/formatting/process-boundary calls, fault addresses, control word and
normal-return preserved registers. Read ordering, every intermediate x87 tag/
status transition and the original native game are outside that receipt.

The reviewed candidate is5695 bytes against the original5552 bytes.
That complete-extent difference remains unresolved; no bytes are trimmed or
masked. The data proof authenticates28 source-owned records/2657 bytes across
the parent and actual dependencies, including the existing parameter/tuning
owners. These component observations are partial evidence, not a function match.
