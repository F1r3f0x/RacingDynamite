# Racer-attached sprite particle32BB0

## Full original scope and ownership

The authenticated Windows image has base00400000 and SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The reconstruction race module owns the complete880-byte FPO extent atVA00432BB0.
Original source filename unknown. Identity-first read-only disassembly,
decompilation and callers are retained in `build/fading-quad-ghidra.json`; the
independent full listing is `build/fading-quad-original.txt`. The session closes
without saving analysis changes.

Gateway34190 calls at43420D, pushing slot then particle pointer. The observed ABI
is ordinary cdecl void(SceneryParticle *, signed32 slot). The full source uses
actual Lisa mesh replacement47070, mover46EB0, grid updater46F30, visibility
removal47150, Log_Printf5B5C0 and CRT conversion6950C. It is not a partial parent,
stub, DOS body or copied instruction payload.

## Existing state and observed layout

Reuse the canonical56-byte sprite prefix within each800-byte scenery record,
32-byte descriptors,100-byte particle records, projection width/height552D80/
552F5C and existing diagnostic4993B4. Racer positions come from the canonical
5DAFFC pointer with unchecked index*0x484C and three double coordinates0/8/10.
There is no new mutable or readonly backing and no new address correspondence.
All previous headers and layout assertions remain unchanged; the new private
header additionally binds index4, angles8 and age/lifetime20/24 offsets.

This particle interprets04 as racer index,08/0C/10 as angular values,14/18/1C as
angular steps,20 as age and24 as lifetime. It does not use the motion layout of
the other handlers. Snapshot order is08,04,0C,10,1C,14,18,20,24 before callbacks.

Age zero initializes counts1/1, zero vertex, field14=7, field18=0, fixed rectangle
words2100/5400/4200/7500 and field2C=0. Width and height are their respective signed
projection DWORD multiplied by150 with low32-bit wrap. The seven replacement
arguments are descriptor,mesh,2,200,0,20,0. No texture/geometry arena is enlarged.

## Integer and floating behavior

Publish the raw low32-bit value250-(age<<3) at mesh+8, then publish50 separately
when its signed value is below50. This preserves both store order and overflow;
negative/wrapped ages are not clamped before the calculation.

Normalize all three cached angles with the original two phases. For each signed
angle above59C00, compute unsigned(angle+1023)/5A000 and subtract the low32-bit
quotient*5A000. Then, for each negative result, compute unsigned(59FFF-angle)/5A000
and add that low32-bit product. Signed comparison, unsigned DIV and wrap are
intentional, including INT_MIN. No guessed angle bounds or signed division replaces
the native path. The independent tests use mathematical modulo368640 as an oracle.

Cache the racer offset once, but reload the racer base before each double read.
Convert each live coordinate using the actual VC4.2 `_ftol` path, keeping its low
DWORD; reload the descriptor base for the corresponding store. Ordinary vintage
C emits these three native conversion calls, so this handler adds no assembly
exception. Descriptor angles use signed truncation of the wrapped angle*10/1024.

A nonzero descriptor state calls the real grid updater and logs its nonzero
result; zero state calls the actual mover. Add the cached angular steps and
increment cached age with wrap. On signed age>=lifetime, invoke actual visibility
removal and clear type; finally publish all three angular fields and age. Callbacks
do not replace cached index, angles, steps, age or lifetime. Racer-base reloads
between conversions remain live. Faults and unchecked index/slot behavior remain.

## Validation and byte limitations

Pinned VC4.2 compiles the whole production race unit. The handler emits832 bytes
versus880 original and remains **different**. Complete COMDAT extents and verified
relocation operands remain strict; no padding trim, region split, patched bytes,
forced-register assembly or relaxed comparison manufactures a match.

`/tmp/probe-fading-quad.py` loads six actual compiled functions from four complete
units (race, Lisa, visibility and CRT conversion). All six are entered, original
executable sections are erased in the source engine, and original-code execution
is rejected. There are no successful service models. Two error cases stop at
Log_Printf without a simulated return and are explicitly diagnostic prefixes.

The305 paired cases cover slots0/1/7/199/-1/200; all descriptor states; signed
angle/step/age/lifetime extremes; wrap/clamp thresholds; racer indices including
negative/out-of-range; finite, NaN and infinite racer coordinates; projection
overflow; six masked x87 control words; populated x87 stacks; protected memory,
malformed grid lists, mesh/particle aliasing and mutations at actual callee entries.
There are281 independent modulo, state, fade and initializer oracles, ten fault
cases and two diagnostic prefixes. Ordered game writes, actual calls/arguments,
fault points, final observed data and all measured x87 registers agree. Cdecl stack
and saved GPRs agree on normal returns. Full scratch-register/flag state differs
in289 cases; this is not full processor-state, exhaustive alias/concurrency,
unmasked exception, native hardware or whole-game acceptance.

All68 earlier race bodies and98 other runtime units must remain unchanged, along
with all495 established relocation-aware matches. Full workflow, tests, audits,
append-only SQLite evidence, both dashboards and actual-index comparisons are
renewed. Gateway34190 still lacks five particle handlers and five other game
callees (ten bodies). The Lisa code-region blocker, different functions, complete
production linking, original layout and exact executable equality remain open.

The later [attached particle/burst/voice native evidence](windows_attached_burst_voice_native.md)
supersedes the corresponding differing schedule and earlier private numeric names.
It preserves the complete3532-byte readonly contribution, all earlier assertions
and all existing checks, and extends the mandatory particle frame registry to nine.
Earlier measurements remain historical.
