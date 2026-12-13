# Track spline and AI waypoint loader analysis

RVA14E40 is an unreconstructed4164-byte root, called from race loading at418C49.
Ghidra calls it Track_LoadSplines; the original source filename is unproven.
Its responsibilities extend beyond visual preview: racer telemetry/tuning,
road-boundary splines and AI waypoint directions. Existing menu-owned storage,
lookup and centroid helpers provide its current dependency ownership context.
No partial loader, new allocation arena or replacement callee is added.

Read-only identity-first sessions are retained in
build/track-preview-loader-ghidra.json, build/track-preview-state-ghidra.json,
build/track-preview-extent-ghidra.json and build/spline-lookup-data-ghidra.json.
They authenticate target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Three disassembly pages cover1156 instructions/4147 bytes through RET415E72.
Separate4096+68-byte reads authenticate the complete4164-byte inventoried range,
including NOP415E73 and the four-entry16-byte switch table415E74..415E83.
The table entries target414EC7,414EEF,414F09,414F09 within the same root. The
following gap through415E8F is excluded from that range; it is not source padding.
The418C49 caller has an authenticated64-byte window. All sessions discard unsaved
analysis changes.

The root writes a seven-WORD order at4C5488, allocates NumRacers*124 telemetry
bytes, applies model tuning from mutable493960 records, and seeds RNG from the
low signed WORD of converted first-racer X. Explicit allocations then reserve
1500*75 spline-node bytes,50 marker bytes,3000 pointer DWORDs and one pointer
per section. These sizes are actual operands; no inferred capacity replaces them.

It selects final/individual road meshes from active PLC/MSH, executes the centroid
helper, formats LEVELS\\%s%s.TRI, allocates500 bytes per PLC item plus a leading
DWORD and constructs a pointer table for those records. Left/right section paths
handle negative sentinels, optional midpoint splits and packed75-byte nodes.
The final pass emits eight FPATAN direction floats and four converted trigonometric
coordinate offsets per ordinary node. Only temporary TRI data and its lookup
array are freed before returning1. Failure, overflow, unterminated search and
unaligned-field behavior must be recovered in full before promotion to source.

A concrete missing layout fact is the filename destination at63A040. Its two
original references pass it to sprintf and File_ReadAt. The next known global,
63A140, does not establish this buffer's allocation extent. No bounded writer,
explicit length, allocation or independent producer authenticates that capacity
in the inspected evidence. Declaring a256-byte buffer solely from adjacency would
invent storage. The complete root therefore remains analyzed/unsourced pending
stronger evidence or a separately authenticated non-code layout recipe.

Additional newly owned state and the full model-tuning extent also need explicit
provenance before implementation. Difficulty6393AC already lies in the existing
platform-owned saved-settings backing at6393A0; it must not become a duplicate
DWORD. The root's numerous known centroid/spline globals are existing menu
definitions, not missing storage. Their sixteen newly authenticated correspondences
are recovered in [the lookup batch](windows_menu_spline_lookup_matching.md).

The original centroid15EE0 and lookup160B0 are inspected in full. The lookup
contains a DWORD road-record load followed by a WORD publication, exposing a
real width defect in the old reconstruction. That independent repair can advance
without guessing the loader's filename buffer. The loader remains unreviewed by
the strict source comparator; analyzing it does not add a reconstructed function,
resolve its production link symbol or establish executable equality.

Later complete source recovery: [windows_track_spline_load_matching.md](windows_track_spline_load_matching.md). The authenticated shared image backing supplies the filename view without a capacity guess. The complete body is reconstructed but still differs in strict comparison; historical prerequisite analysis above is retained.
