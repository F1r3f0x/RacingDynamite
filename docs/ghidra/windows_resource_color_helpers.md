# Windows resource RGB conversion and neighboring palette helpers

Owner: existing complete `graphics_resources` translation unit,
`decomp/src/graphics_resources.c`. New source root RVA63C60,107 complete bytes,
semantic name `Gfx_ConvertRgb24To565`; historical source name is unknown.
The original remains authenticated by SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first discard-only Ghidra reads are retained in
`build/resource-color-helpers-ghidra.json`. Independent PE authentication checks
all835 returned bytes, including the four complete neighboring functions and
callers, and three direct CALL operands. The converter has no direct Ghidra
references; no invented caller or application reachability claim is made.
Its six cdecl arguments are source RGB bytes,width,height,source byte pitch,
destination bytes,destination byte pitch. Return EAX is incidental: it retains
incoming EAX for height<=0 and ends at source+height*pitch otherwise.

The converter reads red,green,blue in that order and writes one unaligned little
endian RGB565 word: `(r&248)<<8 | (g&252)<<3 | b>>3`. Width and height are signed.
Height<=0 touches no buffers. Width<=0 skips pixels but still advances both row
pointers for every positive row. Destination pointer updates remain in its caller
argument slot; source's row pointer is cached in EAX. Negative and overlapping
pitches,forward alias feedback,wrapping32-bit pointer arithmetic and unchecked
reads/writes are preserved. No validation,format conversion policy or allocation
is introduced. All four nonvolatile registers and DF retain their native behavior.

Seventeen complete-owner C forms are retained: the initial105-byte form and
sixteen destination/width/byte-qualification and loop forms at103..104 bytes.
None matches the complete original. Their register assignment,early row test,
pixel access scheduling and caller-slot update behavior differ. The documented
symbolic assembly exception expresses the original operations and branches with
argument offsets derived from DWORD size and four saved registers. It contains
no original instruction-byte initializer,emit directive,padding or address literal.
The strict complete107-byte comparison is required; compiler flags,old assertions,
existing globals,headers and correspondences remain unchanged.

Neighboring unsourced routines are palette helpers:63B00/112 builds a32x32x32
lookup with channel coordinates0,8,...,248;63B70/66 initializes mirrored squares
around51B360 through pointer cell4BACEC;63BC0/154 searches256 palette triples.
The original direct chain is45E79F->63B00,63B07->63B70 and63B3B->63BC0.
These three bodies are still unsourced and unreviewed; inspection does not claim
that their globals,whole source dependencies or behavior are reconstructed.

## Independent loader experiments

Legacy image loader63250 remains the production332-byte C body with57 differing
bytes. Fresh identity-first reads authenticate its complete332 bytes,810-byte
caller and direct call462334. A symbolic full schedule produces331 bytes because
the pinned inline assembler omits the original zero displacement from its initial
stack LEA. That producer is rejected and retained only as an ignored experiment;
no bytes,padding or comparison change is used to fill the difference.

TGA loader633A0 remains the production469-byte body versus479 original bytes.
Fresh identity-first reads/callers and16 complete-owner C qualification/reload/
ID-field forms are retained in `build/tga-image-refine-C-trials/`. They produce
453..498 bytes,all different,without regressing the73 established owner matches.
Neither loader is reported as finished.

## Validation scope

The focused complete-owner build must retain all73 prior owner matches and add
only converter63C60. Full workflow completion and the actual-index staged hook
independently compile all121 production code owners and four numeric producers.
The source order recipe adds only the authenticated converter region. Database,
SQL/inventory exports and both dashboards are regenerated from real results.

The source-native observer uses the entire production link,including every prior
body and real import/data support. It checks all16777216 RGB triples,unaligned and
negative/zero pitches,nonpositive dimensions,forward overlaps,callee-saved registers,
DF and incidental EAX behavior. Separate terminal guard-page faults check each
of the three input reads and the word store at original relative PCs,including
partial register state and delayed row publication. Existing3327 native cases and
20 terminal scenarios remain required. These probes execute source-built code,
not the authenticated original or the complete game.

Different and unreviewed functions,original absolute placement and remaining
metadata,two clean identical builds,native game acceptance and exact executable
equality remain unfinished. A relocation-aware function match is not executable
byte equality or release certification.

The [reviewed C converter](../ports/resource-scene.md) compares observable input and output accesses, pitches, overlap and destination-slot changes.
