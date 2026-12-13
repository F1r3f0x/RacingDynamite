# Windows CRT stream and low-level IO reconstruction

Owner: crt_stdio. Original source filenames and TU boundaries unknown. All six
routines are compiled together as one complete state-owning production TU.
Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

## Original instructions and ownership

RVA 6a600 (11 bytes) forwards mode 1 to 6a610 (137 bytes); mode 1 counts
active stream flushes whose result is not EOF. Mode 0 flushes writable streams
and reports EOF if any fail; other modes scan without flushing. Live table and
count reads are retained around callbacks. RVA 6a6a0 (193 bytes) allocates the
FILE-pointer table, defaults zero count to 512, clamps positive/signed small
counts to 20, retries calloc(20,4), then calls _amsg_exit(26) on failure.
It fills the first 20 entries from the original _iob array, and invalidates
standard FILE numbers only if the low-level handle is NULL or -1. Fatal helper
return paths are emitted in the original and remain in C without added returns.

RVA 6bb50 (126 bytes) scans table slots, selecting the first inactive FILE or
allocating exactly 32 bytes at the first NULL slot. Allocation failure stops
rather than trying another slot. Only count/flags/base/ptr/tmpfname/file are
initialized; charbuf/bufsiz remain untouched. The initial scan captures a table
pointer but selection/allocation paths reload the global, as originally emitted.

RVA 6a770 (20 bytes) calls flushall and conditionally tail-forwards to fcloseall
46fb50 when byte 4bb0f0 is nonzero. Exit dispatcher 469840 stores its third
argument there at 469871. It calls initterm(47c018,47c020) before the final
terminator range (47c024,47c028). The pre-terminator words are 0,46a770,0;
therefore the owned callback at 47c01c is registered in CRT$XPU. Sentinel
ownership and final link placement remain open with the exit dispatcher.

RVA 6ef10 (472 bytes) initializes low-level handle blocks, consumes STARTUPINFOA
inherited descriptors and completes standard handles before SetHandleCount.
Blocks contain 32 eight-byte records, maximum 2048 slots (64 pointers). Each
record initializes handle=-1, flags=0, lookahead=10; its two reserved bytes are
untouched. Inherited handles start after the ORIGINAL count bytes of flags,
before count is clamped to 2048. Negative counts and allocation failure follow
the original signed loops. Pipe-flag descriptors bypass GetFileType validation;
NULL handles are not independently rejected. Reserved2 size is checked only for
nonzero, with no added bounds validation. Standard handles gain text/open flags;
character/pipe file types add their original bits. STARTUPINFO is not zeroed.

## Authenticated data and external identities

_iob is 20 32-byte records at 4bb170. Stdin ptr/base=64af70, flags=101,
file=0, bufsiz=1000; stdout flags=2,file=1; stderr flags=2,file=2.
All remaining fields/records are zero. The 4096-byte stdin buffer is loader-zero
BSS. Stream table=64af68, count=64bf70, low-IO blocks=64ae60 (64 pointers),
capacity=64af60, exit-return byte=4bb0f0. Pointer and FILE/descriptor field
sizes/offsets are explicit compile-time assertions.

Original calls identify calloc=4692c0, malloc=469400, fflush=46a540,
_amsg_exit=469af0, _fcloseall=46fb50. Actual sourced _ioinit replaces the old
explicit __ioinit correspondence at 46ef10 only after verifying that address.
Verified IAT slots: GetFileType=64c2d4, GetStdHandle=64c2d8,
GetStartupInfoA=64c32c, SetHandleCount=64c3a4; semantic imports check these names.
Read-only Ghidra program identity was checked before instructions/xrefs. Ghidra
has not created every inventory function; complete authenticated raw PE decoding
is also retained locally in build/crt-stdio-original.txt, with inspection results
in build/crt-stdio-ghidra.json. No bytes or ranges are truncated to match.

Production linking, remaining CRT dependencies and exact executable equality
remain unfinished. Comparisons below will record actual complete COMDAT results.

## Validated batch result and unfinished work

Complete VC4.2 COMDAT comparisons establish four new relocation-aware function
matches: 6a600 (11 bytes), 6a610 (137), 6a770 (20), 6bb50 (126): 294 bytes.
The stream initializer 6a6a0 emits the complete original 193 bytes but differs
at seven register-operand bytes from offset 6b: the FILE-array population loop
assigns its pointer/counter to EAX/ECX rather than ECX/EAX. The remaining code
including the standard-handle validation loop agrees. This is still different.
Low-level initializer 6ef10 emits 469 rather than 472 bytes. Block initialization
constant allocation, register choices, comparison direction and the character
type test differ. Its complete routine remains compared, with no missing operands;
original source expression/compiler allocation recovery remains unfinished.

Direct caller inspection confirms fflush(NULL)'s mode-0 dispatch at 46a54b,
flushall's mode-1 dispatch at 46a602, terminator->flushall at 46a770,
fsopen->getstream at 469360 and CRT_Entry->ioinit at 4699cb. Original
constructor word 47c010 points at stream initialization 46a6a0; pre-terminator
word 47c01c points at 46a770. The owned callback is emitted as a semantic C
function-pointer initializer, with placement still a production-link requirement.

The full 640-byte _iob data, four-byte pre-terminator pointer and one-byte
exit-return flag agree with the authenticated original after actual DIR32
resolution: 645 non-executable bytes checked. _iob SHA256:
3a52c4133b0b84f31b92c792c2fa8745fcf9e1a5de4487e0edb7dbc3a226e22b.
Stdin's two pointer relocations both resolve to 64af70; no pointer bytes are
copied. The loader-zero BSS fields remain semantic C declarations, not original
instruction/data blobs. Data checks are retained in build/crt-stdio-data-check.json.

Baseline was 162 match / 392 different / 51 blocked among 605 reconstructed.
This batch adds six sourced routines and four matches, with expected final
166 match / 394 different / 51 blocked among 611 reconstructed. Counts are
verified by workflow completion rather than assumed. No pre-existing blocker
is claimed resolved. All established matches must pass the full and staged gates.
The 67 configured IAT-pointer correspondences are validated against the semantic
import recipe. Database/dashboard exports are regenerated with genuine reports.
No function match or initializer agreement certifies an identical executable.

Storage review: all five state ranges at 64ae60/64af60/64af68/64af70/64bf70
are beyond the original .data raw end and inside its virtual extent, hence
loader-zero. Their source definitions are tentative/uninitialized, producing
COFF common/BSS storage rather than file-backed explicit zero initializers.
The original exit-return byte 4bb0f0 remains file-backed zero. The final linker
must merge/place the zero-filled contribution in the original .data layout;
this is not established by function-address normalization.

Follow-up: the file-callee batch now establishes the complete193-byte stream
initializer match in its full production TU context. The historical seven-byte
register difference above is resolved, not ignored. See
windows_crt_file_callees_matching.md for the new source/operand evidence and
remaining low-level/CRT differences.

## Superseding low-IO initialization and lookup evidence

windows_crt_lowio_init_lookup_matching.md records the accepted coupled complete-unit
schedules, two additional matches and five preserved helper outputs. Earlier C,
rejected context and matching results above remain historical and unaltered.
