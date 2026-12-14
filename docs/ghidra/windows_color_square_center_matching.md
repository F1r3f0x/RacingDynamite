# Color square center and initializer

The [current C initializer review](../ports/table-initializers.md) covers ordered
stores and native caller behavior. The earlier matching and isolated fixture work
below remains historical evidence.

Owner color, complete production unit decomp/src/color.c, RVA0x2260/67 bytes.
Baseline0438e69 has529 relocation-aware matches,499 differences and one blocked
mapping across1029 reconstructed functions; all99 units compile. Authenticated
IGN_WIN.EXE SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first readonly Ghidra inspection is retained in
build/color-square-center-ghidra.json/log. Independent PE instruction/reference
inspection is retained in build/color-square-center-references.json. Original
402261 loads center63ACD0;402266 compares pointer47C67C,402270 publishes it,
402281/40228B reload it,402288 writes the positive square,402291 reads it back,
402294 subtracts the byte offset, and40229D publishes the mirrored value.
The index runs0..299. Three inventoried direct callers are the exact shading,
banded shading and blend builders, all already matched; searches read the same
pointer cell. The inventory scan finds no other direct reference to the center
or addresses around the written range; indirect access remains possible.

The existing private source storage is601 DWORDs with center at element300.
Its COFF reference contains actual DIR32 addend1200. The placement equation is
symbol+1200=0x63ACD0, hence symbol=0x63A820. This binds only the source symbol's
placement through its observed interior reference; it is not a recovered original
allocation start/size. It does not infer601 original elements or ownership of
outer guard cells. The original written region is599 DWORDs at63A824..63B17F;
its allocation bounds remain unknown. Both the observed region and source extent
are inside the original .data virtual zero-fill tail. Source storage and its
601-element extent remain unchanged. Comparison retains the actual addend and
all complete code bytes; no relocation is masked, guessed, patched or normalized.

Fresh complete-unit C experiments retain20 variants of guard/pointer ordering,
register declarations, positive-read/mirror ordering and square lifetimes in
build/color-square-center-c-candidates. None matches the original67-byte extent.
The selected readable assembly exception preserves the original registers,
ordered global reads/publications, mirror reload, guard and fault-time state.
The original NOP at40229C (offset60) is retained as an instruction, not added
alignment or raw encoded bytes. The candidate C also emits a pre-mirror NOP;
that does not establish the historical compiler or flags. Pinned compiler,
flags, public prototypes, existing frame assertions and all storage stay intact.

Focused/full comparisons, paired state/fault checks, a fresh native source-unit
mirror observation, all tests, data/provenance/export audits and the actual-index
staged gate are required. This reconstruction does not establish original data
allocation bounds, complete game linking/layout, native game acceptance or exact
executable equality.


Palette-global correspondences also follow authenticated operands in the same
owner. Classifier4024E6/402528 identifies band0 at4BCD60;402521/402578,
402571/4025C8 and4025C1/402608 identify the subsequent three rows at1024-byte
strides. Banded search uses the same base and index arithmetic. Classifier's
zero and nonzero chromaticity paths write red at4BE160 (40262A/40264A) and green
at4BDD60 (402630/40266C), with four-byte stride through256 entries. The complete
source COMMON definitions have4096/1024/1024 bytes respectively. These bindings
retain actual addends and the original row-terminator spill when all256 entries
qualify; no extra capacity, clamp or repaired overlap is introduced. Ghidra's
fresh classifier/search inspection and global xrefs are retained in
build/color-square-globals-ghidra.json/log. These are address correspondences,
not compiled-data equality or original allocation-boundary certification.


The initializer's52 paired cases use the authenticated center/pointer and actual
resolved production code. They cover guards, unreadable/read-only pointer/table
pages, the positive-page boundary, mirror-value mutation and live pointer
republication into another table, the pointer cell or caller stack. All ordered
reads/writes/faults, registers/EIP/flags, complete stack/global storage and physical
x87 state agree:28 returns and24 memory faults. Independent complete-table,
guard, mutation and republished-pointer checks pass. The previous70-byte C differs
in all52 full machine states while its external access prefixes remain equal.
No successful-child models or source fallback to original code are used.

Replacing the early C function changes VC++ allocation/scheduling in four later
still-different bodies: scanline steps103/112, classifier359/424, banded search
329/328 and blend palette109/109. Their source statements are unchanged; the other
nine color bodies/references remain byte-identical to baseline.242 fresh paired
baseline/candidate cases execute complete production functions and real internal
callees. Ordered external access/fault prefixes, public data/globals/caller slots,
return values and normal ABI agree for133 returns,105 memory faults and four
processor divide exceptions. Private scratch/stack and fault-time register state
are not certified for those four unmatched routines. The complete14-function
source-unit native fixture also passes6720 cases with identical independent
arithmetic/alias/storage checks and pipeline traces. A fresh source-unit native
single-step observer verifies mirrored read publication with its historical
pre-reload source unit run freshly as a negative control; this is not native
execution of the original game.

Later shared image-backing recovery: [windows_zero_fill_layout.md](windows_zero_fill_layout.md). The complete PE zero region supplies physical backing without assigning individual buffer capacities; the incomplete arrays/non-owning views and unchecked indexing remain. Historical linking limitations above are retained as prior results.
