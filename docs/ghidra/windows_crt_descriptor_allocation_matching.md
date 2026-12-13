# Native descriptor reservation and handle installation

Authenticated Windows target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline0e225d0:228 relocation-aware matches,404 different,1 blocked across633
reconstructed functions. All30 production units compile.

Owner crt_stdio; complete production decomp/src/crt_stdio.c and existing named
8-byte low-IO descriptor layout. Preflight covers _alloc_osfhnd RVA70b40/186B,
_set_osfhnd70c00/163B and _open70e90/26B; original extents/hashes stay intact.
Read-only Ghidra calls get_program_info first, then original instructions/xrefs:
build/crt-descriptor-allocation-ghidra.json. Independent authenticated disassembly
and callers: build/crt-descriptor-allocation-original.txt and -callers.json.
_sopen calls allocator4710ae and installer471167; duplicate descriptor routine
470d90 calls them470de0/470e0e. _open has37 direct callers including audio raw
sample loading4586ad and race mesh loading419bfb/419c93.

Allocator scans at most64 pointer slots starting64ae60,32 descriptors per block.
A clear active bit reserves its handle by writing minusone, without activating
it or altering other fields. Index is block base plus pointer difference/8.
On the first absent block allocate256 bytes; allocation failure returns minusone
without extra errno writes. Success increments capacity64af60 by32 before the
pointer-table store, then initializes flags0,handle-1,lookahead10 only. Reserved
bytes stay untouched. The block pointer is reloaded during initialization, as
observed; no zero-fill, lock, fallback scan or active-bit setting is added.

Installer validates unsigned index below capacity and requires old native
handle exactly minusone; it does not inspect the active flag. The initialized
DWORD2 at4bb160 selects application kind; only value1 invokes SetStdHandle for
indices0/1/2 using IDs-10/-11/-12. Return status is ignored. Import metadata
authenticates SetStdHandle IAT64c3a8. Native handle is stored after those calls,
with the existing volatile block pointer reloaded. Failure sets errno9,doserrno0
and returns-1. The complete4-byte application-kind initializer is reconstructed
and width-asserted; this does not establish final linked data placement.

_open unconditionally reads its third argument slot and forwards filename,
flags,share40h,permissions to _sopen. No create-flag check is added to this wrapper.
The pinned io.h variadic declaration is retained. Removing redundant explicit
COFF bindings for these three actual C definitions preserves their authenticated
addresses while allowing source-derived decoration to establish correspondences.

Focused comparisons and full queue checks record the actual results; differences
remain unfinished. No new assembly, copied instructions, padding or comparison
exceptions are introduced. Complete production linking and EXE equality remain open.

## Complete-TU compiler evidence

Focused build/matching/e5022f5f4bf74b61929935514034e3d6/comparison.json records
three relocation_match results:186+163+26=375 bytes. The allocator's indexed,
ordinary pointer-table view permits the native loop bound CSE; aliases through
descriptor writes invalidate it at the observed sites. Globally changing the
existing table qualifier would affect previously reconstructed consumers and is
unnecessary. Explicit end/slot/base locals instead produced different register
allocation and183/184-byte extents; no padding or manual instructions were added.

The source emits allocator,open wrapper,installer in that order. The installer
uses a local unsigned capacity snapshot and explicit invalid-index path. With
installer before wrapper the pinned complete TU emitted the equivalent bounds
CMP/Jcc in the opposite operand direction (two different bytes); with the wrapper
before installer the entire163-byte native extent agrees. Original source file
boundaries/order remain unknown. This experiment establishes object matching in
this complete unit, not historical TU provenance or a final linked text order.

All prior FILE/descriptor layout assertions remain. SECURITY_ATTRIBUTES and
existing parser/descriptor-opening sources are untouched. The new initialized
application-kind DWORD is checked independently against original data, including
its width and value2. Full workflow and staged gate protect established matches,
validate source/run provenance, and refresh the DB, inventory and both dashboards.

## Superseding tell/error schedule evidence

windows_crt_tell_error_schedules.md records the accepted coupled complete-unit
schedules, preserved existing matches, retained C getter limitation and fresh
comparison/execution scope. Historical rejected results above remain retained.
