# Windows PLC placement-file loading

Owner track_placements: Race_LoadTrackPlacements, RVA19a90, complete315-byte FPO extent.
Original source filename unknown. Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Complete original routine SHA256:
e33a7448671a9d3a3705e739f806488e5e708ea3a8ccc2229a5923bc518268e6.

## Original instructions and caller

Read-only build/track-placement-next-ghidra.json authenticates identity before
metadata, decompilation, instructions and xrefs. Original419170 calls419a90
from the existing source-backed Race_LoadAllAssets. No arguments are passed;
ESI/EDI are saved and RET has no argument adjustment. The52-byte local path is
unbounded, as in the original. No safer path API or bounds check is substituted.

Ghidra's returned body size309 omits two three-byte ADD ESP,4 instructions after
exit calls at419ae2/419b75. They ARE present in the full315-byte FPO range and
are retained in comparison. No region is excluded to fit the source. Likewise,
the decompiler misses the path vararg in the error calls; actual LEA/PUSH at
419ac9/419acd and419b5c/419b60 prove Log_Printf receives both format AND path.
Original calls at419add/419b70 target the normal exit4697e0, not quick _exit.

Real source-backed children: sprintf4695c0, _open470e90, _filelength4787c0,
Mem_Alloc45ae10, _read46abd0, _close46a9d0, Log_Printf45b5c0,
exit4697e0 and Mem_FatalOutOfMemory446560. No new callee or runtime service is
introduced. The loader first formats LEVELS\\%s%s.PLC using existing track folder
553790/name552f40; the second filename is CARS\\CARS.PLC. Both open with8000h.
Negative handles log the actual path and exit1. File lengths, including zero
and negative results, pass unchanged as allocation/read DWORD sizes. There is
no new length validation, error cleanup, retry or read-status handling.

## Shared storage and publication

Reuse race-owned pool ID55307c, allocation accounting494980 and active PLC54f9cc,
plus the existing track-name arrays. Each Mem_Alloc result is published before
adding its size to the wrapping accounting DWORD, even on failure. A null result
calls the actual fatal helper. Original instructions then reload that same
published cell if the helper returns. Both success and returned-fatal paths
republish before _read. Read and close return values are ignored. The second
pool ID is a fresh read, preserving changes caused by earlier calls.

Original419b93/419ba7/419bad use car-placement pointer552fc8. Its original
initial DWORD is zero and no previously built unit defines it. The new owner
provides exactly one g_trackCarsPlacements pointer cell; future scene/vehicle
reconstruction must reuse it. This does not initialize scene objects or complete
other PLC consumers. Excluded legacy DOS/globals files remain untouched.

Four new address correspondences follow original operands and complete actual
COFF definitions, not textual-name or same-valued-data guesses:

| Current COFF definition | Original VA | Full initializer |
| --- | --- | --- |
| _g_trackCarsPlacements | 552fc8 | four zero bytes |
| ??_C@_0BA@BIBI@LEVELS?2?$CFs?$CFs?4PLC?$AA@ | 498b88 | LEVELS\\%s%s.PLC plus NUL,16 bytes |
| ??_C@_0O@BOFM@CARS?2CARS?4PLC?$AA@ | 498b78 | CARS\\CARS.PLC plus NUL,14 bytes |
| ??_C@_0BP@GFKK@Error?5while?5trying?5to?5read?5?$CFs?6?$AA@ | 498a74 | Error while trying to read %s plus newline/NUL,31 bytes |

The candidate has writable initialized literal COMDATs; this correspondence does
not certify original linked readonly placement, pooling or section ordering.
All old production code/data remain unchanged. No assembly or numeric instruction
initializers are added and no assertion or comparison is relaxed.

## Complete-TU results and component scope

Focused whole-TU build834a4209ea524ea08bfff0c0fbbb3cd6 emits313 bytes versus315
original: DIFFERENT. Object SHA256:
34f031b82f52f54ab3e6a1d966c0089946857fb48faa87e6265a797a3742367f.
Register assignment differs and the two original NOP instructions are absent.
A declaration-order trial remains313; a whole-unit /G5 trial emits331 bytes
and is discarded. Production flags/compiler stay unchanged; no NOPs are added
to manufacture the original extent.

build/track-placement-component/82c555182d8f4569a0d3140997113fc8 retains240
original/compiled caller pairs and1040 checks:80 normal returns,80 negative-open
exit paths and80 allocation-fatal paths. Actual complete production COFF caller
bytes and actual race/new pointer definitions are used. All file/formatter/
allocator/error services are EXPLICIT MODELED BOUNDARIES. Calls stop at exit or
fatal entry, without supplying successful returns or replacing production code.
This evidence does not execute the actual CRT, allocator or OS I/O services.

Within those boundaries, service arguments/order, full modeled payload buffers,
published pointer/accounting state and normal-return registers/stack/DF agree.
Independent checks cover both filename formulas, double publication results,
wrapping sizes/accounting, ignored short/failed read and failed close results,
zero/negative file lengths, and pool-ID mutation between allocation calls.
Unexpected return from terminal children, unbounded path/vararg/private history,
native disk/heap/shutdown, game acceptance, complete production linking/layout
and executable equality remain unfinished. Fresh full/staged runtime material
must equal tested material and all341 matches must survive; all68 prior complete
units/796 definitions must retain their complete runtime code/data.

An independent scalar investigation was rejected and restored without source
changes. build/scalar-unordered-rejected-next.json records why ordinary volatile
and self-comparison gates still fail NaN behavior, while a three-instruction x87
gate causes per-iteration binary64 loop spills. Passing rational-output probes
cannot certify original extended-precision lifetime. No scalar exception or
candidate bytes are retained in this batch.

## Shared placement and mesh filename storage

The track-assets caller invokes both loaders at VAs 419170 and 41917F.
Four PUSH instructions reference successive fields in a single 60-byte
span of writable initialized data beginning at VA 498B78.

| Instruction VA | Field offset | Contents |
| --- | ---: | --- |
| 419B36 | 0 | Cars PLC path, including NUL and two alignment bytes |
| 419AA3 | 16 | Track PLC format, including NUL |
| 419C7B | 32 | Cars MSH format, including NUL and one alignment byte |
| 419BE3 | 44 | Track MSH format, including NUL |

Each operand carries a HIGHLOW relocation. The race module supplies the
four fields together so that writes through either loader's format pointer
address the same contiguous storage as in the original. Both file loaders
remain different in their complete code comparisons.

Adding the placement rows to the race data contribution renumbers the
private lap-time constants in the complete race object. The zero-addend
DIR32 operands at offsets 6 and 70 of Race_FormatLapTime now name
$T30109 and $T30111. The original operands address VAs 47A950 and
47A958, and both eight-byte initializers agree (1/60 and 100).

## Placement allocator scheduling

Both allocation sites in the original use a one-byte scheduling NOP between
the pool-ID load and the argument pushes. After Mem_Alloc returns, each
site publishes the pointer, adds the length directly to the accounting
DWORD, and only then tests EAX. The pinned compiler's default processor
setting omits both scheduling NOPs. Selecting /G5 alone splits the two
accounting updates and emits 331 bytes.

An empty inline assembly block after each C accounting update keeps the
counter addition before the null test, as in the adjacent mesh loader.
With /G5 the compiler emits both scheduling NOPs itself. The complete
placement routine is 315 bytes, with 18 differing bytes. The original
holds the file handle in ESI and the length in EDI. VC4.2 assigns these
registers in reverse across the two file reads.

## Recovering the placement reader in C

The 52-byte path buffer, signed file descriptor, 32-bit file length and two
independent allocations are visible in the original caller. The loader keeps
the handle in ESI and the length in EDI across each read. At VAs 0x419B05 and
0x419B98 it adds EDI directly to the DWORD at 0x494980 after publishing the
allocation. It tests EAX after the addition. A returning fatal handler can
replace the published pointer, which the caller reloads before reading.

The platform unit defines the four-byte, initially zero allocation counter.
A scan of original PE HIGHLOW relocations found 64 references to this exact
address. Some instructions add directly to the memory operand. Other paths
load and later publish the counter around other operations. Keep the signed
32-bit storage declaration and use unsigned arithmetic for wraparound. The
PLC reader uses the ordinary scalar. The previously reconstructed race and
HUD paths use a volatile view where the observed load and publication order
matters. These are properties of the recovered access paths. The binary does
not establish the counter's historical C qualifier or its signedness.

Complete-owner trials varied the declaration's qualification and signedness,
the addition and the empty compiler barriers. With ordinary signed storage,
the pinned C compiler emits both memory additions, both original scheduling
NOPs and the original file/length registers, without the barriers. Making
the scalar ordinary and unsigned instead emits 317 bytes. Making all
consumers use the ordinary scalar also changes other race bodies. The
explicit live views preserve the other 803 compiled bodies, including the
adjacent MSH reader. Its 320-byte body still has 18 differing bytes. All
65 owners retain the same initialized and zero storage, public definitions
and frame records. The four-byte counter keeps its original zero value.

The C and explicit C-linkage C++ controls both reproduce the complete 315
instruction bytes and operands. Default C++ linkage changes the names and
leaves an unresolved data operand. The selected frontend remains C. The
program's NB10 record does not identify this compiland's original language.

The paired caller probe uses all seven extracted track PLC files and
CARS.PLC. It checks 126 pairs, including open failures on either file,
allocation failures, pointer replacement by a returning fatal handler,
failed length and read services, wrapping totals and both direction flag
states. Seventy pairs return normally, 28 stop at exit and 28 at the fatal
handler. The probe compares complete fixture buffers, call arguments,
registers and flags at service boundaries, access order and final stack
contents. The modeled CRT and game services are explicit boundaries.
The independently relocated object and original procedure share SHA-256
`e33a7448671a9d3a3705e739f806488e5e708ea3a8ccc2229a5923bc518268e6`.
Machine-readable trials, disassembly, data references and fixtures are under
`build/race-allocation-accounting`.


## Mesh loading and model registration

The adjacent placement and mesh loader extents start at RVAs `0x19A90` and
`0x19BD0`. The track loader calls both. Each constructs two filenames, opens
and measures each file, allocates room, updates the byte counter and passes
the buffer and length to the runtime reader. The mesh loader publishes the pool
result before adding the signed length to the allocation counter with DWORD
wraparound. A null result calls the fatal handler, then reloads the public
pointer if control returns. Both paths publish the selected pointer again before
reading. The original ignores the read and close results. The car filename has
a directory argument, while the car placement filename has none.

The authentic layout places both PLC strings in the 32 bytes at VA `0x498B78`,
followed by the 28-byte mesh format record at VA `0x498B98`. The car format
occupies its first twelve bytes, including its zero cells. These definitions
move together into the placement owner. The model group traversal at RVA
`0x20090` consumes both loaded arrays, reading the PLC count and indexing the
mesh base in four-byte units. Scene registration, vehicle setup and spline
selection also scale mesh indices by four. Byte-offset and packed-record users
retain explicit byte views. The pointer slots and all allocation sizes stay
four bytes on the target.

In the complete race owner, replacing the empty inline assembly with C
still split the allocation counter update into a load, add and store. In the
placement owner, pinned VC4.2 `/TC /O2 /Gy /Z7 /G5` emits the native single
memory ADD at both sites using the ordinary counter declaration. The placement
loader and mesh loader reproduce all 315 and 320 bytes respectively. The
unchanged model registration uses its established assembly reference.
Changing only the mesh pointer declarations in the race owner leaves its
previous 18 differing bytes. The related translation-unit grouping explains
this compiler result. It does not establish the original source filename or
language. All original function bodies remain recoverable at `1f519285`.

The movement changes seven private compiler label names in the race owner.
Their complete read-only contribution, eight-byte numeric values, offsets,
COFF operand sites and original relocated users agree independently. The
identity-first Ghidra capture has 184 responses from the authenticated image
in `build/mesh-word-ownership/ghidra`.


At `/G5` the complete three-function owner also compiles under `/TP` with
explicit C linkage and matches all three original ranges. Unmodified C++
emits decorated identities. Neither the default processor nor `/G4` matches
the two complete file loaders in C or in the C++ trial with explicit C linkage.
The shared code-generation result leaves both historical frontend hypotheses
open.

The full object audit covers 65 production owners, 804 physical function
definitions and 791 frame records. Moving the two tables removes 60 initialized
bytes and four compiler alignment bytes from the middle of the old race data
contribution. The next four native bytes are the beginning of the car texture
format at VA `0x498BB4`. The complete new 60-byte contribution and all four
PUSH operands have separate link checks. Every remaining byte and public
offset in the shortened race data contribution is accounted for.

Among still-different race functions, the water-emission loop at RVA `0x32F20`
now decrements EBX where the original and preceding build decrement EDI.
Both emitted bodies count down one or two emissions and branch on nonzero.
Thirteen additional original instruction bytes adjoining known calls agree
in the weather update at `0x34840`. The complete water and weather routines
remain unfinished. These partial comparisons do not enter the match count.
