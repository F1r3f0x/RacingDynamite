# Original Windows CRT allocation and file callees

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Ownership: crt_heap owns calloc RVA692c0 (148 bytes); crt_stdio owns fclose
69100 (112), fflush6a540 (76), buffer flushing6a590 (100), commit6fae0 (111)
and fcloseall6fb50 (115). Existing complete translation units, state and layout
assertions remain; original source filenames/TU boundaries are unknown.
All previous matches in both modules and other consumers are protected by full
comparison. Original instruction/caller and result details follow inspection.

## Authenticated behavior and references

calloc's multiplication wraps to 32 bits before the maximum-size comparison;
no overflow guard is added. Nonzero products <=ffffffe0 are rounded to 16 bytes,
zero becomes16. Each retry uses original small-block threshold4bbc24, clears the
full rounded allocation via memset, or HeapAlloc(heap64af64,8,size). Even oversized
requests can enter the original new-mode4bb400/new-handler46ae60 retry graph.
The callback receives the rounded size; mode is read again after failure.

fclose handles string streams (flag40) by clearing flags and returning EOF;
active flag83 streams call internal flush46a590, freebuf46aaa0 and close46a9d0.
Temporary-name memory is freed and cleared only if close is nonnegative.
All paths clear flags, even inactive streams; no NULL guard is introduced.
fflush(NULL) invokes mode0 stream flushing. Other streams first flush their
buffer, then optionally commit on flag4000. Internal flush writes only when
(flags&3)==2, buffered flag108 set and ptr-base positive. A short/failed write
sets error20 and returns EOF; successful read/write streams clear write2.
All paths restore ptr=base and cnt=0.

commit validates the descriptor as unsigned against capacity64af60 and open bit1,
using the original block offset ((fd&ffffffe7)>>3), slot fd&31 and eight-byte
layout. get_osfhandle470d40 is passed to FlushFileBuffers at IAT64c3b4.
GetLastError IAT64c338 is called only on failure; a returned error0 still makes
commit succeed, as originally emitted. Nonzero OS error stores errno=9 at4bb0b0
and doserrno=error at4bb0b4, returning-1. Invalid descriptors set only errno.
Both error cells are file-backed four-byte zeros verified in the original.

fcloseall starts at index3, counts active streams whose fclose result !=EOF,
and frees every non-NULL dynamically allocated FILE at index>=20, including
inactive records. Standard static records3..19 are never freed. Live table/count
reads after callbacks and before pointer clearing remain. No locks or added
validation change the original single-thread CRT behavior.

Read-only Ghidra identity matches the authenticated SHA before instructions and
caller inspection (build/crt-file-callees-ghidra.json). Complete raw PE decoding
is retained in build/crt-file-callees-original.txt. Caller evidence includes
memory users in menu/race/LISA, file wrappers and audio fclose paths, logger
fflush calls45b615/45b67a, stream initializer calloc46a6d1/46a6f0, flush scan
fflush46a646/46a65f and pre-terminator fcloseall46a77e. Existing explicit
fclose/fflush/calloc/fcloseall maps are removed only after asserting identical
original addresses; actual source definitions now establish their COFF identity.
External private dependencies remain genuine unsourced routines, not stubs.

Extended scope: crt_stdio also owns freebuf RVA6aaa0 (57 bytes) and
get_osfhandle RVA70d40 (67 bytes), the direct dependencies of fclose/commit.
Their complete existing FPO extents and original callers are inspected before
implementation; no extracted function harness is introduced.

freebuf frees base only when active bits83 and owned-buffer bit8 are both set.
After free it clears ptr, flag408, base and count; ineligible streams are
untouched. get_osfhandle uses unsigned descriptor bounds and open bit1, returning
the actual 32-bit handle. Failure sets errno9 AND doserrno0, unlike commit's
invalid-descriptor path which leaves doserrno untouched. Ghidra identity was
rechecked before instructions/xrefs for both helpers; fclose46912e and
commit46fb08 are authenticated direct calls (addresses in full original dump).
The old explicit helper references are removed only after asserting their VAs;
actual C definitions establish __freebuf and __get_osfhandle symbols.

## Full production-TU comparison result

The complete crt_heap/crt_stdio objects establish four newly sourced matches:
fclose69100 (112 bytes), fflush6a540 (76), Crt_FlushBuffer6a590 (100) and
freebuf6aaa0 (57). The existing Crt_InitStreamTable6a6a0 also now matches its
complete193-byte extent: its previously differing pointer/index registers agree
in this production TU context. Every established HEAD match is preserved.

Three routines have complete matching extents but two differing bytes each:
calloc692c0 (148 bytes), fcloseall6fb50 (115) and get_osfhandle70d40 (67).
Their CMP memory/register operand ordering and unsigned/signed opposite branch
encoding differ despite equivalent tests. These are still different, with no
masked bytes or comparison relaxation. commit6fae0 emits110 versus111 bytes;
its open-flag memory TEST replaces the original byte MOV/AND sequence. Its
complete extent remains different rather than being trimmed or patched.

Adding these full helper definitions changed instruction selection in other
functions in the same production TU; rejected variants regressed established
scan/acquisition CMP encodings and were not recorded as passing. Source ordering
here keeps release/handle helper definitions before stream scans and preserves
the established functions. It is an experimental production-module organization,
not evidence of original TU boundaries or final code layout. Early focused
fcloseall matches from a different complete source context are not claimed for
this final context; its two differing bytes remain an explicit limitation.

calloc uses ordinary g_crtNewMode state: the emitted comparison reloads the
original cell after failed allocation and each new-handler callback, and original
malloc20 plus all existing heap matches remain. The old volatile qualifier
caused a retained zero register/extra saved EBP in this function; removing it
recovers the original148-byte extent and observed reloads. Threshold state and
its shared declaration retain their established type. Buffer flush uses ordered
volatile accesses only for its final ptr/count stores, preserving original
write ordering and exact epilogue without an assembly exception.

Baseline:166 relocation_match /394 different /51 blocked,611 reconstructed.
This batch adds eight sourced callees and resolves the former193-byte initializer
difference, for expected171/397/51 among619. Completion verifies the actual
counts and protects every previous match. No existing unresolved-reference blocker
is claimed resolved. Further close/write helpers, constructor/exit placement,
production linking and whole executable equality remain unfinished.

Error cells errno4bb0b0 and doserrno4bb0b4 are emitted from semantic zero
initializers and checked as eight complete non-executable bytes. Existing FILE,
pre-terminator, startup/SEH and loader-zero state checks remain applicable.
The new FlushFileBuffers/GetLastError IAT identities are authenticated by the
semantic import recipe. Strict function matches are relocation-aware object
comparisons, never exact executable certification.

Review also retains equivalent live-count > index loop conditions in the
established flush/acquisition scans, with their original comparison encodings.
The final fcloseall loop captures exactly one post-callback count read in a
local limit; it still differs by the documented two bytes. No additional count
read, guard, lock or semantic assumption is introduced. Final data checks cover
653 file-backed bytes (including the two error cells),4364 loader-zero bytes,
the prior64-byte startup/SEH initializer set and2072-byte small-block initializer
set. All86 tests and the source audit passed; final full/staged rebuilding and
export checks remain required after the source whitespace cleanup.

## Stream-loop comparison follow-up

The full115-byte fcloseall6FB50 now compares as a relocation-aware match; see
windows_crt_descriptor_bounds_refinement.md. Its trailing increment/count test
retains one post-callback read and preserves all prior code/data. The existing
local declaration remains because deleting it perturbs matched chsize code in
this complete VC4.2 unit. Earlier comparison limitations above are historical;
get_osfhandle, close and filelength still have their two native comparison bytes
to recover. Executable equality and production linking remain unfinished.

## Superseding low-IO initialization and lookup evidence

windows_crt_lowio_init_lookup_matching.md records the accepted coupled complete-unit
schedules, two additional matches and five preserved helper outputs. Earlier C,
rejected context and matching results above remain historical and unaltered.
