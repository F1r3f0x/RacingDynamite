# Windows scene billboard producers in C

The complete cdecl `void(void)` producers `Lisa_EmitShadedBillboard` and
`Lisa_EmitLookupBillboard` remain in [the C production owner](../../decomp/src/lisa3d.c).
Their original scene slots are 7 and 8. Both consume one 36-byte polygon even
when the indexed vertex Z is at most 200. Otherwise they emit a 68-byte opcode-7
packet through the original `Lisa_RenderVisibleSubmeshes` caller.
[Slot 7 review](../../tracking/behavior/0x4d0f0.json) and
[slot 8 review](../../tracking/behavior/0x4d230.json).

| Packet offsets | Stored values |
| --- | --- |
| 0 | Opcode 7 |
| 4, 8 | Self-pointers to packet offsets 20 and 52 |
| 12, 16 | Projected X/Y; slot 8 clears their low eight bits |
| 20, 24 | Wrapped rectangle half-differences |
| 28, 32, 36, 40 | Original U0, V0, U1, V1 words |
| 44, 48 | Texture base plus polygon offset; supplied lookup pointer |
| 52, 56, 60, 64 | Converted width word, zero, zero, converted height word |

The C type asserts every field offset and the complete stride. Rectangle sums
wrap in 32 bits, use the original signed truncation by two, then subtract the
corresponding endpoint with wrap. Loads and stores remain interleaved, so an
aliased packet can change a later polygon or vertex read. These are packet
values; the tests do not establish their complete raster interpretation.

Slot 7 uses unmasked projected coordinates, the live active shade pointer and
`4.0 / depth` for both extent products. It rereads vertex Z before the first
conversion, then retains that captured depth for bucket selection. Its initial
command cursor is also retained through publication. Slot 8 uses the race-owned
lookup pointer, camera projection-scale Y, and original width/height factors;
it rereads vertex Z after the height conversion. Its command cursor is reloaded
before packet-end publication and again before insertion. Both consume the
cached polygon plus 36, rather than reloading the global pointer on exit.

The original constant cells are read-only and retain these values:

| VA | Kind | Bits |
| --- | --- | --- |
| `0x47AEA4` | float 4.0 | `40800000` |
| `0x47AEA8` | double 2.8 | `4006666666666666` |
| `0x47AEB0` | float width factor | `3B81848E` |
| `0x47AEB8` | double height factor | `3F73BE5A4707089E` |

[Original/object storage authentication](../../build/lisa-billboard-next/constant-storage-review.json)
checks their exact bytes and section flags. The
[native binder](../../tests/lisa_billboards/native_calls.py) derives private
constant addresses from linked operands and COFF addends, verifies their bytes
and read-only sections, and binds the complete tested body and locked `_ftol`
provider. It does not edit the emitted map. The real 239-byte caller is also
rebound to original addresses to authenticate its complete original body, then
bound in each native image with all 24 initialized table identities.

All three conversions use the original signed-64 result's low 32 bits.
Products must retain the original x87 evaluation precision. For slot 7,
Z=201 and width input=201 produce extent word 4 at precision 64. Spilling the
ratio to binary64 first produces 3. The complete C body preserves 4, and a
function-scoped volatile-double factor mutation produces the deliberately
failing native packet result. This is a numerical requirement; instruction
selection, register allocation and function size are not acceptance criteria.
[Exact-ratio hypothesis](../../build/lisa-billboard-next/ratio-boundaries.json),
[complete-function boundary control](../../build/lisa-billboard-next/boundary-v1.log)
and [native original/C/mutation controls](../../build/lisa-billboard-next/native-e7cf29fe5bdc4c0fbb822ecb4b7c3cb7/summary.json).

Bucket depth converts `captured Z * 2.8`, shifts the low signed word right four,
then conditionally subtracts 92 and lower-clamps when the signed object word at
30 is at least 100. The other branch preserves unchecked negative indices.
Both paths upper-clamp at 5999. For example, Z=1533916891 can select bucket -1
at precision 64; the port retains that behavior. Native controls provide 32
prefix words and check all 6000 buckets plus both 32-word guards. This backing
makes the tested negative accesses observable without adding a production
clamp. Larger unchecked offsets are covered only by bounded emulated faults.

The two producers differ in ordering: slot 7 reads the polygon texture offset
before the mip-prefix word; slot 8 reads the mip-prefix word first. Slot 8 reads
the active object and its signed material **before** storing the texture word.
The original comparison's flags survive that store. The C snapshot preserves
this dependency; a draft that reversed the read/store was rejected and remains
[retained with its correction trigger](../../build/lisa-billboard-next/v1-first-difference.json).

[The differential oracle](../../tests/lisa_billboards/oracle.py) compares full
supplied PE/RAM state, ordered shared accesses and conversion boundaries,
alias/fault prefixes, all three x87 precisions and four rounding modes,
sticky exception flags, return control/TOP/tags and seeded live payloads.
Private live FP temporaries at a first fault and unmasked FP traps are excluded.
[Whole-original caller controls](../../tests/lisa_billboards/original_controls.py)
cover 280 slot-7 and 664 slot-8 cases, one/three polygons and intervening rejection.
All packet/command words, counters, termination and guarded buckets are checked.
Actual original native FP exception outcomes are frozen against each exact input
matrix, and replayed by the candidate and function-scoped X-store mutation.
Slot 7 also repeats the ratio-spill mutation natively.

Native cases return with an empty incoming x87 stack; live-payload and malformed
storage cases are emulated. Arbitrary concurrency, exception recovery, all
possible aliases, raster consumers, asset-specific appearance and general
pixel/audio/timing fidelity are not established. The paired `3de9ae4` game
checkpoint predates these ports. Use `python tools/port_status.py` for live
qualified progress.
