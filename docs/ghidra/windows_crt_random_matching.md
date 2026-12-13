# Windows CRT random address and instruction recovery

Owner: existing `crt_random` module, complete production `crt_random.c`.
RVAs: `0x694d0`, `0x694e0`; shared game random/menu/AI/LISA call consumers
are covered by full completion. The authenticated Windows PE SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

The separate project-local Ghidra session first called `get_program_info` and
verified that identity, then disassembled both entries and obtained their xrefs.
Authenticated PE disassembly independently confirms the complete FPO extents.
The 10-byte setter at VA `004694d0` loads `[ESP+4]` into EAX, stores EAX to
`004bb08c` and returns. The 42-byte generator at `004694e0` reads and writes
that same DWORD. Its file-backed initializer is `01000000`. These observations
bind uint32_t `g_crtRandomState` to VA `004bb08c`. Its original address,
initializer and four-byte extent remain unchanged by the qualifier refinement
described below.

At `004150bf`, track loading pushes a sign-extended integer seed, calls the
setter, then removes four bytes. At `00446183`, the game scalar helper calls
the generator without arguments, masks EAX to 14 bits and converts it through
x87. Ghidra also identifies Menu_Tick calls `00403330`, `00403658`, AI call
`004136a8` and eight scene-render calls `004467e1` through `0044688a`.
These establish the original cdecl interfaces and shared stream use.

The generator keeps the original state in EAX and forms its product in ECX:
5*state, then 25*state, 26*state, 209*state, a left shift by eight, subtraction
of state, and finally state + four times that intermediate + 0x269ec3. Thus
its unsigned recurrence is state * 214013 + 2531011 modulo 2^32. It stores the
result once and returns bits 16 through 30. The original masks before shifting.
The initial pinned VC42 C expression generated the same LEA-based multiplication
with an extra MOV and a third temporary register (44 bytes versus 42).

The tracking-history merge retains the shared checkout's genuine prior full
comparison report verbatim, with its timestamp and verified artifact hashes.
It is historical evidence for the older source snapshot; it cannot establish a
current match. No comparison result is invented or upgraded during the merge.
Current claims require the subsequent full completion and staged rebuild.

Relocation-aware function matches do not establish an exact linked executable,
completed CRT/startup/data layout, two clean executable builds or native smoke
certification. Old behavioral harness results in windows_crt_random.md remain
historical and are not reused as instruction-equality evidence.

## Focused result and retained generator limitation

The seed binding resolves the sole relocation in the unchanged 10-byte setter;
the entire COMDAT matches. The 42-byte generator remains different from its
44-byte output. Explicit unsigned multiplication stages, an assignment-expression
return, a separate const input/local result, and mask-before-shift C trials all
retain the extra MOV/register allocation. The original generator source body
was restored. No assembly, compiler-flag change, extent trimming or relocation
mask is used to hide the difference. The source edit is therefore only the
verified address correspondence in matching.json; CRT production C is unchanged.

A later register-allocation probe is retained in
`build/crt-random-register-next-ghidra.json` (fresh authenticated identity,
instructions and callers), `build/crt-random-register-trials-next.json` and
`build/crt-random-processor-trials-next.json`. Six equivalent C arithmetic forms
and all four /G3, /G4, /G5, /GB processor candidates still emit44 bytes for the
complete42-byte routine. The extra register move remains; no source change or
processor override is retained, and the existing seed helper match is preserved.

## Complete generator match from storage qualification

The retained generator now matches all42 original bytes. Its original SHA256 is
`4753eabb56f8986ef3ff152dc1af200e0f907aed1d56fc257744c96ad2fd441a`.
Fresh authenticated identity, full instructions and all12 direct caller operands
are checked from `build/crt-random-storage-types-next-ghidra.json`. The original
keeps the input seed in EAX, accumulates the multiplied value in ECX, writes the
new seed once and returns bits16 through30. No padding or region map is involved.

Six further unsigned-int/unsigned-long arithmetic variants in
`build/crt-random-storage-types-next.json` still emitted44 bytes while the shared
storage was volatile. The first qualifier trial in
`build/crt-random-qualifier-trials-next.json` removes only that unnecessary
qualifier from the definition and its matching header declaration. The unchanged
C arithmetic then emits the original42-byte sequence, without the extra move.
No processor override, assembly, algorithm rewrite or data correspondence changes.
This does not identify the original source declaration or imply thread safety;
the verified one-read/one-write machine behavior is the evidence.

The complete10-byte seed setter is unchanged and remains matched. The complete
four-byte file-backed initializer remains one, with no added data or COMMON.
The generator's source file is the only direct production C user of the seed
object; other consumers call its unchanged public functions. The material audit
checks every other complete unit and every other code definition against the
pre-batch objects, in addition to the full generator/setter comparisons and data
initializer check. The shared-header change therefore must preserve all345 prior
matches. This is a relocation-aware function match, not an executable-equality,
link-layout or whole-game certification claim.
