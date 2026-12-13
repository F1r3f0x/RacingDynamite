# Shared original data zero region

Baseline115292c has640 relocation-aware function matches,424 differences and one
LISA mapping blocker among1065 reconstructed functions. All102 complete code
units compile; production linking has eleven unresolved symbols. This batch
reconstructs a shared non-code storage domain and addresses five data symbols,
without assigning unknown individual allocation ends or changing instructions.
Target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

## Original domain and ownership evidence

The authenticated PE .data header has RVA7C000, virtual size1CFF80, raw size40E00
and characteristicsC0000040 (read/write, no executable flag). Its loader-zero
tail is RVA BCE00..24BF80, VA4BCE00..64BF80,1634688 bytes. This is an image
reservation, not an inferred game array capacity. Identity-first read-only
sessions in build/windows-zero-fill-ghidra.json and
build/windows-zero-prefix-ghidra.json authenticate the PE headers, both ends,
the five missing-data bases, the palette prefix and the square initializer/center.
All reads are at most4096 bytes; the original image is never changed.

A complete-object audit found568 external zero-state definitions in39 code
owners. Every source initializer span is zero and contains no relocation;
COMMON extents fit the original tail. The complete source declarations retain
all original reconstruction types, dimensions, qualifiers and assertions.
The first complete-unit experiment compiles all39 owners and preserves every
one of their826 function byte/reference tuples, including424 established
matches. The other216 matches have unchanged source owners.

Two color views require special care. The existing4096-byte palette bands begin
at4BCD60,160 bytes before the raw-data end; those160 file-backed bytes are all
zero. The recipe includes that exact prefix so the bands and green plane retain
their original contiguous/spill relationship. The private square view's existing
601-DWORD declaration remains the same typed view. Its original center63ACD0
and actual addend1200 bind its label at63A820; neither proves an original601-
element allocation. The former COFF name _s_tableOfSquaresStorage$S156 becomes
_s_tableOfSquaresStorage at that same address. Its full67-byte initializer,
including the original NOP, remains strictly compared; only the relocation's
source spelling changes. No other global correspondence or instruction changes.

The resulting575 labels comprise570 existing source views and the five previously
undefined bases: ground4C5498, body527F94, wheels5537D0, shadows603710 and raycast
candidates63A170. Their source headers keep the incomplete arrays/non-owning
views. The old individual-extent prerequisites are not solved or hidden; image
backing is established independently through the complete known PE reservation.
The setup producer's live count and unchecked writes are retained. Source data
owners keep their typed logical declarations while the metadata owner supplies
physical shared backing, eliminating duplicate independent buffers.

## Source-built numeric initializer and non-code recipe

The complete windows_zero_fill data translation unit emits one1634848-byte
numeric-zero C array, asserted at compile time. Pinned VC4.2 compiles the whole
unit; the validator checks all initializer bytes, logical extent, writable/data
permissions, absence of instructions/relocations and absence of other runtime
storage. It is not a function stub or a copied image/instruction payload.

The deterministic renderer emits an initialized160-byte .data$ZA contribution
and an uninitialized1634688-byte .ignz contribution. Both are32-byte aligned;
the prefix is a multiple of32, so their relative boundary requires no filler.
Every575 data label plus the two region/tail observer anchors is section-relative.
No label acquires an invented object length. Virtual bytes have no file payload.
The two observer anchors describe image regions, not recovered original names.
Pinned LINK4.2 requires /MERGE:.ignz=.data for this uninitialized contribution.
The ordinary .data$ZB trial created a separate output section; .bss trials
inserted other COMMON storage between the prefix and tail. Those failed trials
remain in build/windows-zero-fill-section-trials.log. The explicit merge emits
the expected LNK4078 initialized/uninitialized-attribute warning. The native
observer must verify actual adjacency and all relative label positions; the
warning alone is never a success criterion.

All current typed declarations and existing original-address evidence are checked
against the recipe. Every fresh code owner is required; surviving definitions or
known views crossing the reservation are rejected. Function bytes are not patched,
relocations are not masked and complete COMDAT/code-region comparisons are not
weakened. The one private-to-external square rename preserves its original
address-plus-addend equation. Code ownership and the1130-function inventory do
not gain a fake data-owner function or a new function-match count.

The mandatory completion/staged check compiles the complete data source anew,
retains its actual compiler object/log/manifest, validates the rendered object
and binds those artifacts to the real complete code build. The proof object is
archived, while production linking uses only the rendered code-free data object.
The required import and absolute-SEH metadata checks remain separate and strict.

## Validation boundaries

Unit tests exercise independent COFF logical/stored spans, section-relative labels,
deterministic rendering, uninitialized bytes without payload, address bounds,
alignment, duplicate ownership, stale manifests, code/absolute/function-label
rejection, nonzero initializers and malformed declarations. Native component
observation uses pinned CL/LINK and real source-built data/color objects, with
no default CRT or replacement game helpers/state. Its scope is image-region
zero initialization, label addresses, cross-boundary aliasing and the actual
square initializer, not complete game or original-native execution.

Fresh full comparisons, source/data/reference preservation audits, native receipts,
append-only history, all required tests, authoritative DB/SQL/inventory/registry/
both dashboards and the normal actual-index gate are required before commit.
No function match is added merely for zero storage. Original absolute section
placement, the remainder of initialized data/metadata, six unsourced game roots,
all differing functions, LISA region mapping, full native game smoke checks and
exact executable equality remain unfinished. Original individual buffer capacities
remain unknown. The physical backing recipe does not clamp or repair overflows.

The later complete track spline loader adds nine evidenced zero-region labels (584 total), including an incomplete filename view and real producer cursors. The physical span, all575 original labels and all comparisons remain intact. See [windows_track_spline_load_matching.md](windows_track_spline_load_matching.md).

## Font boundary and default runtime storage

The original numeric domain spans RVA 0xBCD60 through the exclusive end
0x24BF80. Its size remains 1,634,848 bytes. The 30 font records end at RVA
0x24AE60. Three complete native font loops use this one-past address.
The same address begins the pinned LIBC `___pioinfo` allocation. The nine
default-library COMMONs and their natural alignment supply the final 4,384
bytes of the domain. The game producer supplies the preceding 1,630,464
bytes. The full numeric C initializer and every game's section-relative
label are still verified against the complete logical domain.

Production requires the font end, first common, and the final common end to
meet exactly at the authenticated relative positions. Both images must
contain zeros throughout every file-backed byte, with the rest covered by
writable loader-zero storage. A relocation crossing any byte in the domain
fails validation. The production report distinguishes physical raw-file
coverage from the logical allocation. Absolute placement, raw-file rounding
and private library BSS contributions still need separate evidence.
