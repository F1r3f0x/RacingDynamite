# Live Windows PCM format dispatch in C

Owner `audio`, converter RVA0x66150+4036 and inspected pool caller
RVA0x65F20+122. The authenticated image SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
This is an ordinary-C behavioral and control-flow recovery of a **different**
function. The complete pinned VC4.2 output is4304 bytes versus4036 original;
the previous generic C emitted619. No new relocation-aware match is claimed.
Historical source language remains unknown; the adopted frontend is C.

## Original evidence and recovered structure

Identity-first, read-only Ghidra evidence, full instructions, decompilation and
real caller windows are retained in `build/output-live-evidence/`. The nine-response
`original-evidence.json` SHA256 is
`706024499b7d141a880d09d1036a8adb4fd2c110f370fa6010e02206c4805f6c`.
The complete original converter fingerprint is
`5b498641b0c8c6aa0f03cf21a8ac109dc8ccca87b75f665aee38376a027c45cd`.
Instructions take precedence over decompiler expressions that coalesce guard reads.

The original4036-byte extent contains3778 instruction bytes, two alignment bytes
and eight32-byte tables at VA467014..467113. All64 table cells have HIGHLOW
relocations and target real instruction starts. The complete C owner generates
eight switches,64 table cells and72 local jump/table references. Strict comparison
still includes every instruction, alignment and table byte; no region is trimmed.

The converter snapshots three source pointers, applies the modular doubled source
offset, then reads left/right/surround clear flags in order. Its active selector is
`(((left << 1 | right) << 1 | surround) ^ 7)` with32-bit wrap. The signed selector
is the historical `g_mixerOutputBufferBytes` cell, not a newly inferred capacity.
Eight format blocks test16/8-bit, stereo/mono and unsigned/signed combinations.
The first three can continue to another pass after output stores alter format
cells. The remaining supported blocks return success after their switch. Native
skip edges are represented explicitly; unsupported formats return success without
output, while an out-of-range selector returns failure only inside a supported
format. Nonpositive signed sample counts perform no payload access.

Each pass restarts at the original destination and cached input bases. Stereo
stores the first sample before reading the second side; mono reads second side,
common, first side in their selected order. Signed8-bit selector5 has its observed
common-before-second exception. WORD wrap, arithmetic high-byte extraction,
unsigned XOR bias and packed DWORD silence with WORD/BYTE tails remain explicit.
There is no averaging, clipping, count clamp or new fallback. Local volatile views
express live state reads without changing public declarations or storage.

The converter and its used C macros follow DirectSound teardown in the complete
owner. That source placement preserves all66 sibling code/reference tuples and all65
audio matches in the candidate build; it is not evidence of historical source order.
No duplicate source archive, assembly body, empty assembly barrier, unused macro,
callee, instruction payload, table initializer or production padding is added.

## Actual-code validation and its limits

`build/output-live-adoption-probe/probe-report.json` binds the complete original,
actual baseline and candidate COFF bodies, all existing global correspondences,
actual local label offsets, source/script/object hashes and Unicorn2.1.4 version.
This isolated analysis dependency is not a production compiler or runtime.
The analysis places each complete body for execution; it does not change the strict
original extent or comparator. There are no modeled children or original-code
fallbacks in the candidate source.

Of4929 fixtures, the candidate agrees on4913 core observations versus787 for the
previous C:4126 improvements, zero case regressions and zero newly differing
individual observation fields. Fixtures cover all formats/selectors, live image-cell
and payload aliases, unaligned accesses, modular source offsets, nonboolean flags,
nonpositive counts, page protections, cross-page faults and inherited DF.
Core observations include return/status, fault type/address/width, the entire64KiB
payload arena and selected4KiB image-state page, caller argument bytes, ordered
payload reads/writes and global writes. Normal returns also check callee-saved
registers, ESP, DF and x87 control word. All1114 original instruction starts execute
across the corpus; the candidate visits1359 and the old C198.

The16 remaining core discrepancies are inherited-DF packed-silence tails. Both
old and new C disagree in payload and access trace; the old C additionally changes
the caller's count argument. Global **read** traces are assessed separately:
4285 cases still differ because the pinned compiler coalesces adjacent format
guard reads. Only640 cases agree when those reads are included. These results
do not certify private stack/register/fault context, volatile status flags, the full
x87 state, asynchronous mutation, native DirectSound or game acceptance.

`independent-oracles.json` records1024 separate-buffer arithmetic fixtures checked
against both original and candidate, for2048 lane checks. Its expected PCM formulas
are independent of the candidate macros. A literal alias oracle also binds the
known destination-at-VA520404 case:16-bit unsigned stereo, selector7, count1,
common0, first8001, second8000. Original and candidate finish with sign80008001;
the old C leaves1. Original/candidate retain caller count1; old C overwrites it
with0. This recovers an original live-format quirk rather than correcting it.

## Controls and preservation review

Complete-owner experiments are retained under `build/output-live-*-controls/`,
`build/output-live-placement-controls/` and `build/output-live-local-prefix/`.
DWORD silence retains access widths; pair/fill alternatives changed them. Header
factoring and parameter-capture controls regressed the matching silence sibling
and were rejected. Global volatile-declaration controls still coalesced guards;
the adopted source-only views retain the public headers unchanged. None of these
bounded failures establishes original assembly or original C rather than C++.

Independent memory-pool, menu capacity/point/reset and palette frontend/processor
controls remain unsuccessful, under `build/pool-c-placement-controls/`,
`build/menu-*-controls/` and `build/palette-c-*-controls/`. They are not adopted.

Review receipts live in `build/output-live-c-adoption/`: the previous committed
database/build/image, candidate/evidence bindings, complete-owner retention proof,
fresh completion/calibration/link reports and final proof. Full review requires
all803 other emitted function tuples, all65 owners' non-debug storage,1093 layout
assertions, headers, compiler profiles, address bindings, ownership and pinned
runtime provenance to remain unchanged. The converter stays ADAPTED under DEV-011.
Original FPO is4036 bytes, six local words, three parameter words, flags140D;
old C uses619/seven/three/141A. New C restores six local words, but its complete
length/prologue metadata remains different. No frame patch is introduced.

The accepted baseline has729 relocation-aware matches,74 differences, zero comparison
blockers and267294 matched code bytes. Its matching forms are309 C/C++ without
assembly,24 hybrid and396 assembly. This batch is intended to retain those totals,
with a fresh16-case/ten-owner compiler calibration, all required tests, production
link audits, exports and normal staged gate. It does not establish exact executable
equality, complete original layout, clean-build reproducibility or native acceptance.

## Reclamation C definition context

The later reclamation recovery changes no converter source or storage, but its
complete-owner compiler context reassigns integer registers and scheduling within
the same4304-byte converter. The natural prologue length becomes19 instead of21;
original4036/140D remains unmatched. Fresh
`build/audio-reclaim-pcm-probe/probe-report.json` repeats all4929 actual-code fixtures
against the then-accepted baseline and candidate: core observations and global-read
traces are identical between source lanes, with zero regressions. Both retain4913
original core agreements,16 inherited-DF differences and4285 original global-read
trace differences. Separate arithmetic/alias oracles repeat as well. This does not
certify private frames/full CPU state or promote the converter to a byte match.
See [the complete recovery](windows_audio_reclaim_c_recovery.md).
