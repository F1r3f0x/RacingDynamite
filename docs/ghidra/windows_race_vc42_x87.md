# Race extended-arithmetic reconstruction for VC4.2

Authenticated target IGN_WIN.EXE: SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782,
image base VA 0x400000. The documented local Ghidra launcher returned this
identity before instructions and callers were inspected. Existing settings,
vehicle-config and spatial-sound evidence retains the full original contracts.
This batch starts from 64 relocation matches, 281 differences, 243 blockers,
snapshot 4d3129f16375. Race's complete production translation unit was blocked
by its C extended-precision guard, preventing comparison of 46 reconstructed
functions. LISA's separate 89-function compilation blocker is unchanged.

## Declared assembly exceptions and original callers

| Routine / race owner | RVA | Full original extent | Original callers inspected |
| --- | --- | ---: | --- |
| Race_LoadSavedSettings | 0x19260 | 1080 | VA 0x418BD2, loader at 0x418B70 |
| Race_InitVehicleConfigs | 0x1E740 | 589 | VA 0x418C12, loading stage at 0x418BE0 |
| Race_PlaySpatialSound | 0x3E710 | 673 | VA 0x41BF08,0x41D145/169, sound setup and collision/event callers |

The pinned C compiler uses eight-byte C long double. The prior GNU long-double
builtins and per-function math attributes cannot express the required register
behavior in this compiler. Explicit x87 instruction blocks preserve the
observed extended exponent/intermediates, hardware trigonometric behavior,
status-word tests, spill locations in the computation and signed64 conversion.
The allocation, initialization loops, selection logic, request construction,
external calls and return behavior remain C except where the original x87
sequence crosses an ordered integer store. No compiler flags are changed.
No code byte arrays, numeric callee addresses or hand-encoded jumps/prologues
are inserted. Assembly references named C objects, locals and field offsets
which are checked against the retained C record layout assertions.

The old LDBL_MANT_DIG requirement applied to an abandoned C representation;
there are now no C long-double expressions or long-double builtins in race.c.
It is replaced by an x86 VC assembler backend guard and assertions for actual
binary64, binary32 and signed32 memory operands. Every existing record size and
offset assertion remains, with additional checks for the assembler's heading,
racer-position and spatial-union operands. A smaller C floating type is not
substituted for any extended operation: intermediate values reside in ST registers
until the original computation's binary64 store or conversion call.

## Random track conversion

Original VA 0x419458 calls Random_GetUnitFloat at 0x446180. FILD [0x50F070]
at 0x41945D reads the signed CD count after that call, FMULP at 0x419463
multiplies the ST return, FADD binary64 at 0x419465 adds1, and the call at
0x41946B converts through VA 0x46950C. The new block retains that exact floating
sequence without an intermediate C spill, host-math call or invented range
clamp. The final low EAX result is assigned to the same CD-track global.

## Vehicle camera intermediates

At VA 0x41E7F0..7FA, the original loads racer Y as binary64, adds binary64
1400 and stores config Y. Camera X at 0x41E878..88E uses FILD distance54,
FLD heading, FCOS, the original extra integer distance read, FMULP,
FMUL binary64 -0.5, FADD racer X and FSTP binary64 camera X. Camera Z at
0x41E8B8..8D8 substitutes FSIN and racer Z. The racer pointer reload for Z
occurs after FSIN, as observed. The new blocks retain instruction order and
memory widths, including out-of-range FCOS/FSIN behavior; libc cos/sin and
errno handling are not replacements. The C struct views remain 200 bytes for
config and retain the racer 0x484C stride, field copies, untouched spans,
wrapped accounting, fatal-allocation path and final camera resets.

## Spatial arithmetic and original status semantics

The first distance selection at VA 0x43E764..7CA loads source X then source Z,
subtracts listener Z then X, takes absolute values and stores X then Z. The
second listener at 0x43E885..8AE has its own FABS/FXCH and Z-then-X store order;
the two blocks preserve that distinction. Cinematic indexing remains the
original modular20*(3*track+camera) address; racer indexing remains modular
0x484C*leader. No index clamp or bounds check is introduced.

Scaling at 0x43E7F0..80A and0x43E8D4..8EE loads/scales both coordinates before
storing either. Attenuation at 0x43E80E..84F and0x43E8F2..933 squares the two
binary64 distances in extended registers, adds, FCOMs zero, then stores the
sum as binary64 before examining C3 from FNSTSW. Zero/unordered takes the
original subtraction path. Ordered nonzero reloads that binary64 spill and
executes FSQRT, FSUBR1500, FMUL attenuation and a binary64 result store.
The X-distance slot is reused for the sum and for the second listener's result.
The macro has separate compiler-resolved labels for each invocation.

The first factor clamp retains FLDZ/FCOMP/FNSTSW and test AH,0x41 at
0x43E853..866. Second-factor selection retains test AH,1 and high-word then
low-word copies at 0x43E937..952, including unordered selection. Volume FILD
at 0x43E956 precedes the first request store; multiplication is between the
first and remaining stores, and the call at 0x43E985 consumes ST(0). This
avoids an extra binary64 rounding before signed64-to-low32 conversion.
The eighth request word remains untouched and Audio_PlaySoundRequest remains
the real production dependency.

## _ftol callee correspondence and pinned-library ABI

Both conversion calls target VA 0x46950C. Authenticated instructions there save
CW, OR its rounding bits with 0x0C00, FLDCW, FISTP signed64, restore CW, load
EDX:EAX from that result and return. Its 39-byte extent ends with RET at
0x469532. The source declaration describes the ST(0) input and EDX:EAX result;
ordinary C calls emit COFF __ftol. matching.json binds that name to VA 0x46950C.
Only the low result is consumed, retaining the indefinite-integer low word for
masked invalid conversions and the helper's actual unmasked behavior.

The locked LIBCMT.LIB member ../build/intel/mt_obj/ftol.obj exports __ftol at
offset 0 of a 39-byte code section. Its inspected instructions use the same
control-word/FISTP/result ABI. It was read from the pinned compiler distribution,
not copied from the original executable. This library inspection is callee ABI
evidence; no reconstructed-function match or release certification is recorded
for that library member.

## Validation and limits

Complete race.c compiles under the pinned compiler. Inspection of the emitted
object confirms FCOS, FSIN, FSQRT, the intended FCOM/FNSTSW tests, binary32/64
operand widths, and the two edited __ftol call sites without intermediate C floating
spills. All seven new/reused scalar constant objects were compared against their
original eight bytes: 1 at VA 0x479828, 1400 at 0x479960, -0.5 at 0x479978,
zero at 0x47A868, 0.8 at 0x47A870, 1500 at 0x47A878 and attenuation at 0x47A880.
They agree byte for byte. Inspection artifacts are under build/race-x87-*.

The changed routines remain different in complete extent: settings 1053 vs 1080,
vehicle 752 vs 589, spatial 658 vs 673 in the reviewed candidate. Integer register
allocation, pointer/field scheduling and final layout still require reconstruction.
This is not whole-function behavioral certification, native race acceptance or
executable equality. Historical component receipts are not reused. Compilation
only permits the strict byte comparator to assess the complete race queue;
all differing/unresolved results remain unfinished.

The final conversion calls use the declared C helper ABI, allowing the compiler
to manage caller-clobbered registers and retain EAX directly. Object inspection
confirms that ST(0) is not rounded/spilled before either call. This removes two
artificial converted-local store/reload pairs from the earlier inline-call
experiment; the corresponding routines remain different as recorded above.
