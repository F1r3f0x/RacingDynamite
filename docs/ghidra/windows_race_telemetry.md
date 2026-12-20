# Race telemetry at RVA 0x3E9C0

The 679-byte Windows FPO extent contains nine calls each to sprintf and
Menu_DrawHUDText. The function reads the DWORD at VA 0x4949B4 to enable
the FPS line for any nonzero value. The recording line requires the DWORD
at VA 0x4949DC to equal one. Both words are initially zero in the PE.
The nine writable, four-byte-aligned format strings occupy 116 bytes from
VA 0x4995EC. Each immediate format pointer identifies a field start.

The roll-only path uses signed integer division by ten before converting
to binary64. The other path reads racer offsets 0x364 and 0x4DAC, player
offsets 4 and 0x50, the absolute difference between binary64 values at
racer offsets 0x128 and 0x120 and absolute speed at offset 0x118.
The original keeps an unchecked 32-byte formatting buffer and draws again
after each format call with the current font pointer and framebuffer pitch.

Ghidra reported no incoming reference to the entry. The original calls
and data references establish its behavior independently of reachability.
The pinned complete-unit C comparison emits 678 bytes. When formatting
SKILLNAD the compiler loads the racer pointer into EAX and takes the
buffer address in ECX. The original uses ECX for the racer and EAX for
the buffer. The absolute load into EAX is one byte shorter. The source
takes one snapshot of the volatile racer pointer for both floating-point
operands. No extent or previously accepted comparison was changed.

Adding the new code renumbers two compiler-private binary64 constants in
Race_FormatLapTime at RVA 0x407C0. Its complete 114-byte COMDAT has zero-addend
DIR32 operands at offsets 6 and 0x46 to $T30078 and $T30080. The original
operands address VA 0x47A950 and 0x47A958 respectively. Each eight-byte
COFF initializer equals the corresponding original binary64 cell.


## Complete C recovery of the shared racer snapshot

Owner remains the complete `decomp/src/race.c`; no header, profile, linkage,
callee/address mapping or code-region change is adopted. Baseline bccbb767 has
729 matches,74 differences and zero comparison blockers among803 source functions.
The complete679-byte telemetry routine now matches in ordinary C. Its original
SHA256 is `01404e8ed75009fa87afc4f5b7c35d0952533db46d72ab506bce7759ccdf53a9`.

Fresh identity-first Ghidra inspection of this routine and the802-byte HUD font
loader, their reported incoming references and a caller window is retained in
`build/hud-telemetry-c-evidence/original-evidence.json`: six responses, SHA256
`27aabb31f2113ce55edd7a110d58cad10ce67b1cdffcf96e28546f236d168c86`.
Every returned byte is independently checked against the authenticated original.
No incoming Ghidra reference to telemetry is reported; reachability is not inferred.
The separate project is discarded without analysis edits.

The old one-byte-short C body explicitly copied the volatile racer pointer into
a local byte pointer. VC4.2 chose EAX for that snapshot and ECX for the formatting
buffer, using a five-byte absolute pointer load. Native code instead uses a
six-byte ECX load, two binary64 memory operands and an EAX buffer address.
Using the existing `RaceVerticalBodyView` by itself retains the mismatch. The
successful expression views the existing pointer cell through a nonvolatile
const pointer lvalue, so the compiler shares its read within that expression.
Both typed fields then use exactly one native snapshot. The existing field
assertions authenticate ground_y at0x120 and old_ground_y at0x128. No new type,
assertion, object, declaration without a consumer or changed shared volatility
is introduced. The rest of the routine keeps its separate live pointer reads.

The actual emitted code must retain one pointer load, FLD[ECX+128], FSUB[ECX+120],
FABS and the native varargs spill/call schedule. All679 bytes and all operands,
both return paths, unchecked32-byte formatting buffer, integer roll division,
live font/pitch reads and all nine format/draw pairs remain mandatory. This
source is a compiler-generation hypothesis; it does not prove the original
language or make a concurrent-update/atomic-access guarantee.

Six complete-owner typed-view/lifetime controls retain678-byte bodies. Three
cell-view controls (byte, existing struct, native DWORD) recover679 bytes with
all74 prior race-owner matches preserved. A declaration-free repeated expression
also matches the target but regresses Race_ComputeHeadingAngle and is rejected. The reviewed
struct spelling is recompiled after formatting/comment cleanup. Its103 sibling
code/reference tuples and all3588 readonly race bytes, public storage and prior
layout assertions are unchanged; no private numeric identity is renewed.

The original FPO record is(0x3E9C0,679,9,0,8): nine local DWORDs, no parameters,
no saved registers and an eight-byte prologue. The old object differs only in
function length678. The new compiler record has679 naturally. No debug binding
or frame exception is added. Production linking must verify actual linked body,
operands and the original frame, alongside all prior source/data/frame checks.

Related independent HUD font-loader controls vary native32-bit size types,
file/size declaration order and the default/G5 scheduling profile (twelve builds).
They preserve the matched997-byte overlay sibling but retain801/default or810/G5
font bodies versus802 original bytes. File and size registers remain swapped;
the original NOP is never inserted or ignored. That function remains unfinished
and its production source is unchanged.

Complete sources, commands, hashes, objects, logs and full comparisons remain in
`build/telemetry-typed-c-controls`, `build/telemetry-snapshot-c-controls-v2`,
`build/hud-font-types-c-controls` and `build/telemetry-c-adoption/control`.
An initial snapshot-analysis script shadowed its COFF baseline variable and stopped
before comparison; its separate artifacts are not qualifying evidence. The corrected
23 successful builds supply1168 independently repeated whole-function comparisons
in `build/telemetry-c-adoption/control-audit.json`.

The calibration corpus now has19 C/C++-only functions across12 complete owners.
Two fresh baseline builds, full workflow,739 tests, fidelity/export audits, fresh
pinned default-library production linking and both normal staged gates accompany
adoption. Expected source totals are730 relocation-aware matches,73 differences,
zero blockers;312 matching C/C++-only,24 hybrid and394 assembly. Matched-code union
is267973 bytes. The other73 differences, assembly recovery,175 renderer bytes,
original executable layout, reproducible release and native acceptance remain
unfinished. Relocation-aware matching does not establish exact executable equality.
