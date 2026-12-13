# Windows normalized random helper

## Scope and ownership

`random` owns the complete `Random_GetUnitFloat` body at RVA46180,
VA00446180..004461CC (76 bytes). The shared CRT generator remains in
`crt_random`, RVA694E0 (42 bytes), with its existing seed at VA004BB08C.
No caller, public header, other production function, asset or extent changes.
The source names and grouping describe reconstruction ownership; original
translation-unit names and original C object boundaries remain unknown.

Target: authenticated Windows IGN_WIN.EXE, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first, read-only Ghidra inspection used the separate project copy.
The function transcript is `build/normalized-random-function-ghidra.json`;
`build/normalized-random-data-callers-ghidra.json` contains all three xref
pages (100+100+50), two data reads and 250 caller instruction windows.
Every returned data/window byte was checked against the authenticated PE.
All 250 references are direct E8 calls to VA00446180; this is the full
recorded Ghidra xref list, rather than the first page alone.

## Instructions and numeric data

The original calls VA004694E0, masks EAX with3FFF, stores the signed32
word at [ESP], and executes FILD dword[ESP]. That signed conversion is safe
for every masked value0..16383. The former unsigned C value caused the
compiler to use an eight-byte integer conversion and an eight-byte stack
frame. The original uses a four-byte frame and spill.

FMUL reads the binary64 coefficient at VA0047AD50, exactly1/16384;
FCOM reads binary32 zero at VA0047AD58, then FSTP spills the result to
binary32. FNSTSW/TEST AH,1 selects the diagnostic on a negative/unordered
comparison. Otherwise MOV EAX,[ESP] and signed CMP EAX,3F800000/JLE
check the stored binary32 word. This raw-word test is retained explicitly
in vintage C; it is not an integer numeric conversion of the float.
The function reloads the binary32 result into ST0 and returns cdecl.

`g_randomNativeLimits` represents these12 read-only numeric bytes with
asserted double/float sizes and zero offset8. Pack4 makes the reconstructed
view12 bytes, without claiming the adjacent cell belongs to the same
historical object. The next four original bytes at VA0047AD5C are zero,
not a floating-point1.0 constant. They are not referenced or claimed here.
`g_randomRangeMessage` represents the writable14-byte null-terminated
`FLUM SLUMP!!\n` diagnostic at VA004997A0. Initializers express numeric and
text values; no original instruction payload is embedded in source.
Two explicit global correspondences bind the complete compiled operands,
including the actual +8 zero-field addend, to authenticated addresses.
The definitions follow the function and use volatile reads for the native
numeric memory accesses. Read-only/writable section properties are checked.

## Compiler experiments

Pinned VC++4.2, complete production unit, /O2 /Gy /Z7. The complete unit's
/G5 processor candidate emits the explicit MOV EAX,[ESP] then CMP EAX,imm
seen in the original. /G3, /G4 and /GB use CMP [ESP],imm and produce75
bytes. This qualifies only this complete unit, not a historical project-wide
compiler setting. Existing other unit profiles remain unchanged.

Ordinary signed C and explicit raw-word C both reproduce all76 original
bytes under /G5 with the verified relocations. The raw-word version is used
to state the native signed comparison. Tested union versions reserve eight
stack bytes, including under /G5; a code-free assembly barrier did not fix
the default comparison. An inline upper-bound assembly experiment also
reserved eight stack bytes; native conversion plus C comparison produced80
bytes. None of those assembly experiments is retained. Source contains no
assembly, padding, trimming, instruction-copy fallback or comparison change.
Trial reports remain in `build/normalized-random-{trials,more,stack,cpu,plain,
final-trials}.json`; they are experiments, not current matching claims.

## Fresh execution and data checks

`build/normalized-random-focus.json` binds a fresh two-unit build and both
complete relocation-aware matches. `build/normalized-random-probe.json`
binds the actual compiled object hashes and32891 paired emulator cases.
The source side executes both complete production functions, not original
code substituted for a missing callee. The reference side executes their
authenticated original bodies, with direct calls relocated for the probe.

All32768 possible raw CRT outputs are exercised using exact LCG seed
preimages, covering both aliases of every masked14-bit value. An independent
oracle checks the updated seed, binary32 stack result and full ST0 extended
significand/exponent for `(raw & 0x3fff)/16384`. Normal cdecl return, general
registers, flags, IP, all x87 control/status/tag/data and stack bytes agree.
Additional masked rounding/precision controls and mutated negative/doubled
scale, raised/NaN zero exercise the native checks.128 edge cases compare
ordered memory/callee events; three protected-page cases compare partial
fault behavior. No paired state, memory or trace differences were found.

The72 deliberate diagnostic cases use a named Log_Printf service model
that checks the actual address/string and returns a controlled value.
This does not claim native logging execution. No service model is used in
the normal exhaustive domain. Emulator evidence does not certify native
Windows behavior or a complete game executable.

## Completion scope

The full workflow must rebuild all99 complete production units and preserve
every established match. This batch should add one76-byte relocation-aware
function match, while leaving985 reconstructed functions and the existing
single Lisa perspective-row region blocker. That blocker needs an evidenced
split of the source's combined code region; it is not bypassed here.
Production linking and original executable section/layout reconstruction
remain unfinished. A relocation-aware function match is not exact linked
executable equality or release certification.
