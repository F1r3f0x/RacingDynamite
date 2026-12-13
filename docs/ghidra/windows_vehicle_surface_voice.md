# Vehicle surface-voice update

Race owns the complete790-byte RVA44FA0, caller442111 in control parent42030.
The source remains in the complete existing race translation unit. The original
filename is unknown. Identity-first read-only Ghidra receipts are
build/surface-voice-ghidra.json and build/surface-voice-data-ghidra.json.
The original target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

The decompiler omits essential x87 formulas and misidentifies the zero-distance
integer quotient. Reconstruction follows the complete232 original instructions.
The source reuses existing racer, camera, split-screen and actual audio state.
Seven immutable double operands at47AC88..47ACBF and nine consumed mutable
frequency DWORDs at4974D0..4974F3 are expressed as numeric C initializers.
The nine-entry view follows remainder-by10 and the original9-to4 remap; it does
not claim an original allocation boundary or add index validation. Existing
105-float camera storage remains the single420-byte owner at498538.

## Original control and arithmetic

The cached active racer is selected with the original0x484C-byte stride. Four
ordered flags at+354/+358/+35C/+270 suppress its sounds: both handles at+978
and+97C are still resolved through actual Audio_ResolveVoiceHandle, and successful
voices receive frequency1000 then volume0. Neither handle is replaced or sanitized.
The normal path selects a leader listener or one of the existing cinematic
cameras. Timer NaNs take the leader path. Split-screen flags, both cinematic
racer flags, camera angle3 and the first racer's+604 flag retain their original
short-circuit and live-global reads. The original selected racer stays cached.

Absolute X/Z differences are converted with the actual private _ftol. A nonzero
pair is converted again after multiplication by0.8. Squares and their sum wrap
modulo32 bits before signed conversion and FSQRT. The nonzero distance formula
is ftol((1500 - sqrt(signed_sum)) * 0.0006666666666666666), then a lower-zero
clamp. The zero path instead performs integer(1500 - 0)/1500, yielding1.
This severe integer attenuation is original behavior, not a floating factor.
Split-screen mode0 evaluates a second listener using X squared twice, with no
Z read or0.8 scale, and retains the larger integer factor. Overflow and masked
invalid-square-root behavior are not repaired.

The signed surface DWORD at+158 passes through the real private remainder-by10
closure and _ftol. Selector9 becomes4. Negative selectors retain unsigned32
address arithmetic into earlier memory; the new nine-entry view describes only
the nonnegative entries0..8, not those neighboring data or an inferred complete
allocation. Final data layout remains unfinished.

Frequency is ftol(rate + speed*100), with speed read at+118. Volume uses the
low32-bit integer factor/rate product, then speed and0.01, and is clamped only
above65536. Negative volume is retained. The rate and speed are read again
for volume, rather than reused from frequency. Each voice gets frequency then
volume; an unselected voice receives a further zero-volume store. Both complete
handle resolutions execute, including equal handles, stale generations and
NULL returns. Active index and racer base are reloaded for each handle.

The original direct caller is442111;442116 immediately calls the next sound
helper, ignoring this function's incidental EAX. A full inventoried instruction
scan and the fresh64-byte caller window establish the zero-argument cdecl
interface. The caller and engine-sound helper remain unsourced.

## Compiler refinement and component evidence

No new assembly exception is introduced. Complete C translation-unit build
763b7039cbed42f09d002bfa73a8c19f emits793 bytes versus790 original. That result
is explicitly different and unfinished. The first786-byte candidate failed the
ordered timer/constant read; an explicit timer load restores original operand
order and unordered behavior. A second786-byte candidate hoisted the racer's X
load before the leader-index read. A volatile local leader preserves that order,
including fault prefixes, at the cost of the remaining code-generation difference.
The smaller candidates are rejected. Fresh negative controls execute their real
objects and retain the failures in build/surface-voice-negative-timer.log and
build/surface-voice-negative-leader.log; equal final voice values do not excuse
those access-order differences.

/tmp/probe-surface-voice.py binds27 actual source functions across12 complete
production units: the new caller, the real voice resolver, _ftol and the full
remainder/dispatch/error closure. It uses no successful service models, original
instruction fallback or substitute production globals. Original executable
sections are cleared in the source engine. Numeric records come from the actual
compiled data; other mutable state is explicit component fixture input.

All252 paired cases agree in ordered game/audio reads and writes, fault prefixes,
complete fixture data, conversion/resolution call counts, normal cdecl returns,
nonvolatile registers, x87 control/status/tag words and all eight x87 register
values. Nine cases fault;201 cases additionally check final voice bytes with an
independent integer/rational oracle. Full general processor state differs in all
252 cases and does not establish instruction equality.

Coverage includes all10 selectors, remapping and negative/extreme signed inputs,
all three active racers, six masked x87 controls, the real CPU FPREM-workaround
path, finite extremes and nonfinite coordinates/speeds, signed volume, upper
volume clamp, squared-distance wrapping, ordered flag exits, cinematic timer/angle
and split-screen gates, shared voice handles, NULL/stale/disabled audio state,
guarded racer/listener/camera/coefficient/audio accesses and protected voice
stores. One write-protected second voice faults after the first voice is updated.
Injected rate changes at the real frequency-conversion boundary and active/base
changes at the first real resolution verify the subsequent live reads. These
fixtures change state without substituting callee execution or asserting native
game concurrency behavior. Unmasked native exceptions and audio-device playback
remain unverified.

## Material preservation and remaining work

All59 prior race instruction bodies remain byte-identical. Only compiler private
constant names change; their complete244-byte readonly group retains all contents
and relative offsets after the new56-byte numeric group. The old5128 named
readonly bytes are unchanged. Readonly size5372 becomes5428; mutable size3208
becomes3244 by the exact36-byte rate view. Existing mutable camera bytes, COMMON
extents, signatures and every layout assertion are retained. The new opt-in
header follows all established definitions to preserve compiler symbol stability.
There is no duplicate racer/camera/voice allocation or fabricated padding.

The material audit must bind the full and actual-index objects to the252-case
component receipt, authenticate all original code/data/callers and retain every
one of the495 established relocation matches. Fresh workflow completion exports
the database, SQL, inventory and both dashboards together. Required checks are
163 tests, fidelity and DB audits, export checks, the99-unit staged gate and a
fresh production-link diagnostic. The new source increases reconstructed count
996 to997; it does not itself increase the relocation-match count or resolve the
Lisa perspective-region blocker. Complete powertrain/engine/control parents,
production link/layout and exact executable equality remain unfinished.

## Negative surface selectors during driving

A postmortem of the rebuilt game found voice 252 reading beyond a 29,755-byte
sample. Its frequency was 1,071,226,933 Hz with 22,050 Hz output. A hardware
watchpoint in a separate run identified the frequency write in this routine.
For selector -1 it published 1,071,226,267 Hz. The linked DWORD immediately
before the rate base held 1,071,225,241. The equivalent original DWORD is zero.
The speed contribution accounts for the difference between the loaded rate and
the published frequency. The mixer's integer step in the postmortem was 48,581.

The signed integer remainder can select -9 through -1 and 0 through 8 after
the 9-to-4 remap. The original reads use the same scaled base at operand RVAs
0x451D4 and 0x451EF. The writable ten-DWORD row at VA 0x4974A8 ends exactly
at that base. Its last nine DWORDs back the negative selectors. The production
link now checks all 76 bytes across this row and the existing nine positive
and zero index cells, their adjacency, ownership, and absence of relocations.
The two stores, index arithmetic, and unguarded mixer boundary follow the
original instructions.

A native PE harness reproduced the postmortem frequency exactly with surface
-1 and speed 16.92. Both voices received 1,071,226,933 Hz in the previous
linked game and 1,692 Hz in the original and corrected games. Across integer
surface inputs -64 through 64 and four speeds, all 516 pairs of voice updates
agreed with the original on frequency and volume.

## Shared surface controls and HUD layout

The original landing-dust routine reads a byte at VA 0x497438 plus a
surface index from 0 to 39. Its operand is at RVA 0x33929. That address is
120 bytes into the same writable material table used by the skid driver.
Dust indices 32 through 39 alias the first two four-byte sound frequency
entries. The rebuilt landing routine now addresses that shared storage
directly. Its existing 40-byte view and bounds checks are preserved.

The pinned production link checks 2,836 consecutive initialized bytes at
original VAs 0x4973C0 through 0x497ED3. The rate arrays precede three HUD
rectangle tables, the system sprite descriptor, three position tables,
three coordinate tables, 80 road icons, and seven CD track numbers. The
original stores even the coordinate and icon arrays in writable memory.
The player's indexed road-icon access reads one word before the icon base
at index zero, which is the final wide coordinate. The link checks the
physical placement of all sixteen labels, every initializer byte, the
absence of base relocations throughout, and all eight skid/dust references.
The differing joystick routine still shares the CD lookup between two
branches that have separate instructions in the original.

A native PE harness changed each of the 40 material bytes in turn to 0,
1, and 2, then invoked the landing producer through both its primary
surface index and its fallback index. It recorded the resulting particle
type and three coordinates. The previous separate dust array gave different
results from the original in 98 of 240 calls. The shared view reproduced
the original results in all 240.

The later [attached particle/burst/voice native evidence](windows_attached_burst_voice_native.md)
supersedes the corresponding differing schedule and earlier private numeric names.
It preserves the complete3532-byte readonly contribution, all earlier assertions
and all existing checks, and extends the mandatory particle frame registry to nine.
Earlier measurements remain historical.
