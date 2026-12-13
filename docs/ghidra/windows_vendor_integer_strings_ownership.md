# Whole locked integer conversion ownership

The crt_integer_strings owner replaces its redundant C implementation and two
unused declaration headers with the entire2075-byte LIBC xtoa.c member. The user
authorized pinned default libraries and removal of unused code. Every existing
match, native quirk, full range and width assertion remains required. This is
archive-backed ownership, not newly reconstructed C or executable certification.

The target remains authenticated IGN_WIN.EXE SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
LIBC.LIB remains locked at
2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370.
The unique member at archive offset1F68E has FILE scope xtoa.c and SHA-256
6924d3da81b93a084db19ac3fdae1041bd23af34825f6d3c4e255bd2f8b329ce.
It contains seven complete isolated code COMDATs and seven FPO contributions,
with no global data. No target instruction bytes are used to construct inputs.

| COFF definition | RVA | Complete bytes | Original member visibility |
| --- | ---: | ---: | --- |
| __itoa | 78850 | 60 | public |
| _xtoa | 78890 | 96 | private |
| __ltoa | 788F0 | 47 | public |
| __ultoa | 78920 | 30 | public |
| __i64toa | 78940 | 61 | public |
| _x64toa@20 | 78980 | 160 | private |
| __ui64toa | 78A20 | 32 | public |

All486 code bytes match the original with actual symbolic references. The full
original group spans496 bytes, including ten linker-generated INT3 alignment
bytes. Each function keeps its whole original region. The ordinary COMDAT
comparator, code-order coverage and original extent assertions remain unchanged.

## Original instructions and callers

Fresh read-only Ghidra inspection authenticated get_program_info first, read all
seven bodies and both arithmetic bodies, queried all nine xref sets and read up
to three caller windows per set. All1347 returned bytes were checked against the
PE. The29 responses are retained at /tmp/ignition-vendor-xtoa-evidence.json,
SHA-256 3b7c3bd3670c1d8ce1c49bae2070725eb7a257c77daf93b24e25bf64238f2ab6.
The session discarded unsaved analysis changes. Several unsaved CRT entries have
empty/incomplete Ghidra xref sets; those do not establish absence of callers.
Independent complete PE instruction decoding confirms all eight direct calls in
the seven regions, including calls from the two64-bit wrappers to the helper.

The two game _itoa calls are Audio_CheckCDMediaPresent at457C65 and
Audio_InitCDTracks at457E19; both pass radix10 and clean12 stack bytes.
Lisa_LoadOrCreateShadingTable calls _ultoa at44868E with radix16 and likewise
cleans12 bytes. All three complete caller regions were independently decoded.
The public wrappers return their original caller buffer; neither pointer,
capacity nor radix validation is added. The32-bit helper negates a prefixed
magnitude. The64-bit helper writes '-' without negating its unchanged unsigned
bit pattern, so signed decimal-1 retains the native -18446744073709551615 output.
Its final RET14h cleans20 helper argument bytes. Radix0 and radix1 behavior is
preserved; no new fault handling or bounded writer is introduced.

The two external references are __aullrem at472080 (117 bytes) and __aulldiv at
472010 (104 bytes). The original calls at4789BC and4789D7 use four stack DWORDs
and EDX:EAX results; the complete callee objects both perform RET16 cleanup.
Schema4 names the existing whole archive-provider recipes explicitly, checks
registered CRT ownership, ABI and entire original ranges, and requires their
independent complete matches. Both providers must remain schema2, so this is a
finite verified dependency closure, not an arbitrary recursive import graph.
Correspondences derive from those existing authenticated providers, never by
solving an original E8 displacement and accepting the inferred address.

## Private keys and checkpoint ordering

A pinned-linker-only diagnostic using the three entire archive objects, not a
replacement game or executed program, is retained in
build/vendor-runtime-policy/xtoa-order-e0eff9821efc477b92d5ede70e9c7783.
LINK4.2 emits LNK4037 for both private helper order keys and places them after
all ordered public functions. Ignoring that warning would break the strict
original order; no order assertion is disabled or weakened.

On a checkpoint copy, change exactly the two function symbol storage bytes from
STATIC3 to EXTERNAL2: _xtoa at member offset1506 (symbol index9) and
_x64toa@20 at1866 (index29). The complete member size, all section payloads,
relocation records/targets/addends, symbol values, FILE bytes, alignments and all
FPO fields remain identical. No symbol records are reordered. The derived member
SHA-256 is 0fb1b44e1c299b9d9c5bd225b7b663797136e863ee84089ba79ad8b001cf0089.
A second pinned diagnostic at
build/vendor-runtime-policy/xtoa-order-32ee73a148ba43aeb6ecfff35663f098
has no ignored keys and produces the exact relative seven-function starts
0/64/160/208/240/304/464 and the full496-byte group. Its result is an ordering
diagnostic, not executable acceptance or a new comparison receipt.

The previous handwritten checkpoint already exposed both helpers as external
functions. This conversion preserves that checkpoint namespace. The default
production link continues to extract the original private LIBC definitions;
its runtime object is never promoted or instruction-patched. All existing callers
already use canonical names; in particular no undecorated external _x64toa alias
is invented for the private stdcall helper. Vendor map extraction is limited to
the actual LIBC:xtoa.obj scope; unrelated private names cannot supply addresses.

## Retained assertions, cleanup and validation scope

Remove decomp/src/crt_integer_strings.c (109 lines) and its sole-consumer headers
crt_integer_strings.h (13) and crt_integer64_strings.h (12). No game/other CRT
source includes those headers. All four named assertions for int4, long4,
pointer4 and unsigned-int64-8 move verbatim into windows_runtime_abi.c. That
complete pinned compiler check must still be code-free and storage-free, with
source/command/compiler-lock/object/log hashes bound to the archive build item.
A headerless archive module is explicit; ordinary source/extracted ownership
still requires a repository header path. Historical implementations and native
vector evidence remain in Git and the two earlier integer-matching documents.

Both links now verify all seven original function bodies, their actual linked
calls, both full arithmetic callees, the entire496-byte group and all ten gap
bytes. All seven archive FPO records equal their original native frames and
argument counts; both linked images must retain those records exactly once at
their actual function RVAs. The default vendor verification independently reads
its two private helper records only from LIBC:xtoa.obj and checks its five public
anchors against the already audited map. Missing/ambiguous/wrong-owner records,
partial members, wrong stdcall decoration, foreign or changed callees, changed
padding, FPO metadata, instruction bytes and references fail closed.

The complete queue should preserve1033 relocation-aware matches,119 differences
and zero blockers among1152 reviewed candidates. Fifteen matching functions come
from eight whole archive objects;1018 remain compiled-source matches. Its1155
code regions comprise1140 compiled-source bodies and fifteen archive-backed
bodies. The other57 manual CRT owners remain transitional. These expected counts
require fresh focused/full comparisons, tests, audits, exports and the actual
staged gate; no historical receipt establishes a current claim. Original absolute
placement, exact executable equality, two clean identical builds and native game
acceptance remain unfinished.
