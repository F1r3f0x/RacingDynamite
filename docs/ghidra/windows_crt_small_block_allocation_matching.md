# Windows CRT small-block allocation

This batch owns RVAs 6af40 (368 bytes), 6b2a0 (635 bytes), and 6b520
(380 bytes) in the complete `crt_small_block` production unit. Original
translation-unit boundaries remain unknown. Authenticated Windows instructions
and seven direct caller contexts are retained in
`build/crt-sbh-allocation-original.txt` and
`build/crt-sbh-allocation-callers.json`. Read-only Ghidra inspection first
verified program identity and SHA-256; decompilation is retained in
`build/crt-sbh-allocation-decompile-ghidra.json`. Instructions determine
behavior; the library identification is not historical compiler qualification.

Regions reserve 4 MB and initially commit 64 KB. Each 4096-byte page has a
cursor at offset 0, cached run length at 4, 240 byte-map entries at 8, and
a nonzero sentinel at f8. Paragraph payloads begin at page+100. Existing
region layout assertions remain intact; new page offsets are asserted.
The allocator scans current-to-end then start-to-current, rejects ff
(uncommitted) entries, and caches failed request sizes with a strict greater
comparison. Subsequent commitments cover at most sixteen adjacent uncommitted
pages, stopping at a committed page or region boundary. Commit failure does
not mutate metadata. Freshly committed pages rely on Win32 zero initialization;
new-region initialization explicitly zeros the initial 64 KB.

Page search preserves its asymmetric end tests: forward search requires
scan+units < page+f8; wrapped search permits scan+units <= page+f7. Small
unsuccessful runs reduce the available-space budget except for the initial
cached cursor run, whose cached length is updated. The fast path writes the
allocation length before advancing or resetting the cursor. Zero/oversized
requests receive no invented validation; supported callers round and bound
requests in the production heap layer. Failure cleanup releases reservation
and separately allocated region metadata, retaining the static sentinel.

These routines are source reconstruction, not an executable equality claim.
Focused comparisons and full-queue completion determine current matching
status. Native integration and remaining instruction differences are recorded
with the completed batch results.

The VirtualAlloc IAT slot is VA 64c36c: both native call operands and the
authenticated KERNEL32 import recipe (IAT RVA 24c36c) agree. New source
definitions replace the prior external-only sbh address bindings.

## Later resize instruction recovery

[windows_crt_sbh_resize_matching.md](windows_crt_sbh_resize_matching.md) records
the later complete 200-byte in-place resize match, using a documented symbolic
comparison/partial-restore exception after 96 unsuccessful complete-unit C trials.
All nine earlier owner matches and runtime data/layouts remain intact; ten owner
functions now match (1,180 bytes). Both allocation kernels remain different.
Fresh native execution links the two actual complete small-block/heap units and
passes 65,792 resize cases with 526,336 metadata checks. Allocator/game integration
and executable layout remain unfinished; this is not a whole-image claim.

## Complete allocation schedule recovery

[windows_crt_sbh_allocation_schedule_matching.md](windows_crt_sbh_allocation_schedule_matching.md)
records the later complete635/380-byte region/page matches after128 unsuccessful
complete-unit C trials. Both symbolic schedules retain real callees/IAT references,
all metadata and the ten earlier owner matches. All twelve routines now match
(2,195 bytes). Fresh two-unit native heap integration and independent page-vector
oracles pass; the earlier differing-kernel results above remain historical.
Complete game linking, original layout and executable equality remain unfinished.


The adjacent heap diagnostic at RVA6b770/460 is now sourced in the same complete
owner; see [heap diagnostic evidence](windows_crt_sbh_check_matching.md). It remains
different (461 source bytes), while all twelve established owner matches and
metadata layouts remain unchanged. Its diagnostic/error/quirk and live-allocator
validation does not turn that differing result into an instruction match.
