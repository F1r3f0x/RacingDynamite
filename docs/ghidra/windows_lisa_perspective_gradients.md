# Windows perspective-gradient initialization

The parent integration adds same-backing `real`/`bits` views for the lower
coefficients and copied upper cells. Their original4-byte offsets and total
layouts are unchanged; this preserves the parent's raw MOV operations without
quieting signaling NaNs. The gradient still computes/stores their real values.
See [the parent contract](windows_lisa_perspective_parents.md).

Authentic target: `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
image base `0x400000`. The authentic active Ghidra program remains the
user-provided assumption. Reachability passed; bounded address/decompile
queries found no function and xrefs were empty. They do not establish this
extent. Local PE bytes, complete CFG, FPO and the real caller provide evidence.
Original compiler and source filenames remain unknown.

## Complete routine and ABI

`Lisa_InitPerspectiveGradients`: RVA `0x50F90`, VA `0x450F90`, 847 bytes and
221 instructions, exclusive end VA `0x4512DF`; RET is at `0x4512DE`.
SHA256: `6ac0f7dcc83bb64e445d026730e6c2321cd3d1a85d33e944395effba7fc21b0c`.
FPO tuple `(847, 12, 0, 5152)` agrees with48 stack-local bytes, no stack
arguments and EBX/ESI/EDI/EBP preservation. The verifier authenticates complete
contiguous bytes, all direct CFG edges and the absence of calls/indirect edges.

The actual perspective wrapper calls the committed sorter at `0x45171E`,
then this zero-argument helper at `0x451726`, and jumps into `0x451470`.
The parent reloads EAX before using it. DEV-007 represents this as typed C89
void/global state, without claiming incidental EAX/flags/FP-status equality.
The current phase driver still calls assembly row code.

## Shared layout and arithmetic

Reuse the committed84-byte `g_lisaPerspectiveSortWork` at `0x63B580..5D3`.
Three20-byte records contain raw X8.8/Y8.8, signed integer depth words and U/V
words. Six integer X/Y words follow. The current20-byte vertex at `0x4B63D0`
is reused as a guard/real-sorter output, not duplicated. Original field units
beyond the observed conversions/ratios are not inferred from DOS findings.

New owned views are52 bytes at `0x4B6390..C3` (six float coefficients,
six wrapped integer U/V/depth differences and upper-is-left selector),32 bytes
at `0x63B558..577` (lower depth/UV differences, raw Y differences and row counts,
with the DWORD at+12 untouched),16 lower-gradient bytes at `0x63B5D4..E3`,
and float edge scales at `0x4B6364/6370`. The immutable float at `0x47AEC0`
is verified1.0f, bytes `00 00 80 3F`. Original initialized/virtual-tail zeros
and the constant's bytes are independently checked. Existing perspective
reciprocal/step tables at `0x4B6448/6498` and saved control words at
`0x4B6334/6336` are separate backing; none is duplicated or modified here.

Let vertex0/1/2 be the input records, `dXij/dYij/dZij` wrapped32-bit
integer differences and `Lij=max_signed(abs_wrapped(dXij),abs_wrapped(dYij))`.
INT_MIN negation keeps its wrapped negative value; this is not an unsigned
magnitude calculation. U/V/depth difference publications retain original order.
Upper row count uses the existing integer Y words. Lower row count is
`SAR8(Y2)-SAR8(Y1-1)`, including original wrapping and inclusive boundary.

The reciprocal of depth0 is explicitly stored as binary64 before reuse;
the reciprocal of depth1 stays in x87 extended precision. Operations retain
the original order, including these float publications:

| Original address | Ordered expression before final float store |
| --- | --- |
| `0x4B63A0` | `(L01 * invZ0_binary64) * Z1` |
| `0x4B639C` | `(-wrapped_dZ02) * invZ0_binary64` |
| `0x4B6398` | `(L02 * invZ0_binary64) * Z2` |
| `0x4B63A4` | `(-wrapped_dZ01) * invZ0_binary64` |
| `0x63B5E0` | `Z2 * (L12 * invZ1_extended)` |
| `0x63B5DC` | `(-wrapped_dZ12) * invZ1_extended` |

Each non-horizontal edge computes X slope and length scale using a freshly
loaded1.0f divided by its signed raw Y difference. Slopes are initialized+0;
if Y difference is zero, the paired length-scale field remains stale. The
selector is1 when upper slope is less/equal to the long slope or unordered;
when raw upper Y difference is zero, signed middle-X < first-X overrides it.
No division/degenerate success guard or bug fix is introduced.

## Windows C review

The [contract](../../tracking/behavior/0x50f90.json) compares ordered DWORD
stores and guarded state at the original wrapper call. The [fixture](../../tests/lisa_perspective_gradient/run.py)
includes a rounding boundary at 53-bit precision. With lower length and middle
depth both 49 and bottom depth 16777219, multiplying the two integers before
applying the reciprocal gave `0x4b800002` at `0x63b5e0`. The original writes
`0x4b800001`. Computing the scaled length separately keeps the original order
in the pinned VC4.2 build. Recheck this case after compiler or expression changes.

The [native wrapper](../../tests/lisa_perspective_gradient/caller.c) sorts a
flat top, retains a stale upper scale and reaches the phase driver with zero
rows. Using the top reciprocal for the lower depth delta fails that control.
The C review covers masked nearest rounding at 53 and 64 bits in emulation.
It does not establish trap timing, pixel output or race completion.

## Historical validation and limits

`uv run tools/verify_lisa_perspective_gradients.py --record` compiles the full
production C89 Lisa module.481 original/C differential roots pass with41,698
ordered data/shared-state events and one first-publication write fault. All
module-image data accesses outside the explicitly verified fields are rejected.
Whole1MiB caller RAM and all216 selected state bytes compare. Original NaN
bit patterns are compared exactly; they are not normalized or accepted by tolerance.

Native Windows passes the same481 pairs across12 x87 control modes:24/53/64-bit
precision and all four rounding modes, with masked exceptions and an initially
empty x87 stack.84 cases execute the real original/C89 sorter first, including
all permutations and its authentic equal-Y prefix behavior. Other cases cover
raw signed/wrapping extremes, deterministic random words, horizontal/stale
fields and zero/negative/extreme depths. A real read-only page checks the first
shared-state store fault; only its verified field address is normalized.

The original PE executes HIGHLOW relocation and the rebuilt DLL is forced away
from its preferred base. Cdecl registers/stack, control word and successful
empty-stack tag compare. Private fault FP-stack/GPR/flags/stack and incidental
FP status are outside the contract. The compiler/commands and immutable native
artifacts are recorded. There are no modeled child functions or initializers.

The provisional GCC i386 build uses real x87 extended `long double` temporaries
and an explicit compile-time guard against an inadequate representation. This
is not proof of the original compiler or support for compilers whose `long double`
is binary64. Raw/instruction/linked equality remains unestablished. Unmasked
floating trap timing, initially nonempty x87 stacks, arbitrary module aliases
and concurrency remain unverified. Complete perspective rows/parent, dispatcher,
scene/game integration and native whole-game startup, menus, presentation, input,
audio and representative races remain open.

## Shared zero-filled storage

The edge setup begins at VA `0x63B558` and occupies 32 bytes. The two clip distances at `0x63B578` occupy eight bytes. The sorted vertices and integer coordinates begin at `0x63B580` and occupy 84 bytes. The lower gradients at `0x63B5D4` occupy the last 16 bytes before the scene depth quarter at `0x63B5E4`. These four declarations share one contiguous 140-byte span in the original writable zero-filled region.

The complete gradient initializer, triangle sorter and phase driver emit 55, 31 and 42 absolute references respectively to these four structures. Each referenced field offset has a corresponding operand in the original function. Their instruction sequences still differ.
