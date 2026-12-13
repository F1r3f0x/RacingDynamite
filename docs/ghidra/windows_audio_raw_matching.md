# Raw sample file loader matching

Owner: `audio`, complete production unit `decomp/src/audio.c`. Root RVA
`0x586A0`, `Audio_LoadRawSample`, complete 294-byte extent. Authenticated target
SHA-256: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

Fresh identity-first discarded Ghidra inspection in `build/audio-raw-ghidra.json`
reads the whole root and its 832-byte group-loader caller. Independent PE checks
in `build/audio-raw-authentication.json` authenticate all 1126 bytes and the
actual call at `0x4590A4`. No new address correspondence or region mapping is
introduced. Existing public types, field views, headers and assertions remain.

## Original comparison and complete producer

The prior C producer emitted the correct complete length but `CMP EAX,EDI`
after `fread`, where the original uses `CMP EDI,EAX` at root+0x87. The ModRM
byte at +0x88 differed. Equality branches alone agree, but arithmetic flags on
unequal values do not, and executable equality requires the original direction.
The historical source-operand swap did not affect pinned VC++ 4.2 output.
Eight fresh complete-owner C forms try a named read result, subtraction, XOR,
signed result/length, unsigned length, equality goto and volatile filename.
Their real reports are in `build/audio-raw-candidates/result.json`; none matches.

The adopted whole-function symbolic assembly retains all 294 bytes and every
verified code/data reference through the pinned compiler. Typed `SoundSample`
field operands and a checked, nonbacking 32-byte saved/caller frame express the
observed offsets. There are no copied instruction blobs, filler, extra handlers,
truncated regions, altered comparisons or compiler-profile changes.

Open flags remain binary read; failure -1 returns zero. The measured file length
is cached, the descriptor is closed, and the original tests the saved descriptor
for zero, not the length. Allocation failure and stream-open failure retain their
original exits. A short read frees the sample before closing the stream. A close
failure frees the sample. Successful reads publish length/loop/rate/bit fields,
call the real envelope builder, reload loop fields, and register the sample through
the real bank owner. Registration failure frees it. No validation, unsigned sample
conversion, allocation repair or empty-file guard is added.

The unchanged-source, already-differing `Audio_InitDirectSound` retains its complete
964-byte producer but changes instruction scheduling in one local block after
the root producer changes. It remains unfinished. All other function/reference
tuples and runtime data are protected by the fresh preservation audit; this batch
makes no DirectSound behavior or matching claim.

## Validation scope

Workflow completion and the normal actual-index staged gate rebuild all 120 code
owners and three numeric producers, preserve all 757 previous matches, and update
SQLite, SQL/inventory exports and both dashboards. This adds one relocation-aware
function match and 294 unique matched code bytes. Full linked code retention,
imports, source order and adopted initialized/zero metadata checks remain required.

`build/audio-raw-native.c` adds an observer entry alongside every real production
object/import/support. It initializes the actual source heap, low I/O and stream
tables and invokes real file, sample allocation, envelope, bank registration,
replacement and release routines. Win32 creates fresh deterministic fixture files
under the ignored native artifact directory; no original assets are changed.
Thirty-six normal loads cover twelve lengths 65..8193 with three data patterns.
Independent byte/offset arithmetic checks every PCM byte, length, loop/rate/bit
field, reciprocal, shift and all 64 envelope bins. Nonvolatile registers, DF,
heap validity and replacement/entry cleanup are checked. Additional missing-file
and descriptor-zero cases require failure and preserve the existing sample.

A separate process loads an actual empty file and requires a real integer divide
fault at `Audio_ComputeReciprocal32+11`, with EAX=1, ECX=EDX=0 and no published
bank. It terminates without repair or resumption. Existing growth/string/named/
sprite/capacity native cases and two independent fault processes are retained.
The original group-reset/release mismatch (128-entry walk versus 16-entry group
allocation) is preserved: after releasing all 16 entries, the observer explicitly
frees that caller-owned empty container before invoking bank release. That
separate malformed walk is not certified by this probe.

The native receipt binds the actual current linked bodies, source/compiler/input
hashes and complete fixture files. It does not execute the original executable or
claim native DirectSound, short-read races, OOM paths or full game acceptance.
Remaining differing code/data, original absolute layout, two clean identical builds
and byte-for-byte executable equality remain unfinished.
