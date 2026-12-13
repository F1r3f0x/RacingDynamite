# Locked compiler-private runtime ownership

The user authorized the pinned compiler's default libraries and requested unused
code removal. This batch replaces two redundant handwritten implementation
units with five complete LIBC archive members. It changes CRT ownership, not the
game's algorithm or ABI. The retained source-built preservation checkpoint still
checks every complete function; the default production link obtains these
helpers through normal pinned LIBC extraction.

The authenticated target remains IGN_WIN.EXE SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The library remains LIBC.LIB SHA-256
2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370.
Every archive entry occurs once; no prefix or original instruction payload is
installed as source, padding or an executable patch.

| Logical owner | RVA | Full bytes | Archive FILE scope | Member offset |
| --- | ---: | ---: | --- | ---: |
| crt_float_to_integer | 6950C | 39 | i386\ftol.asm | CF230 |
| crt_signed_divide | 69680 | 170 | intel\lldiv.asm | 5792E |
| crt_multiply | 69730 | 52 | intel\llmul.asm | 57AFA |
| crt_unsigned_divide | 72010 | 104 | intel\ulldiv.asm | 580AA |
| crt_unsigned_remainder | 72080 | 117 | intel\ullrem.asm | 5823E |

The five JSON recipes bind the full member hashes, ABI strings, exact inventory
ranges and canonical public symbols (__ftol, __alldiv, __allmul, __aulldiv,
__aullrem). All482 native instruction bytes agree without relocations. Each
member contains one complete .text definition at offset zero, one empty .data
section, one FILE scope and no code/data/callee dependency.

Fresh read-only Ghidra inspection began with get_program_info and the exact
target hash. It read all five bodies, queried all five caller sets, and read
representative caller windows. The22 responses and1186 bytes are retained at
/tmp/ignition-vendor-arithmetic-evidence.json, SHA-256
06b524c1785e90878eb7cd1c0306952effd6d256bc5f57e73ccff7607c18b7bd.
Every returned byte was independently checked against the authenticated PE.
No analysis changes were saved. The ftol query returns1182 references, with a
first100-row page; only three caller windows were re-read, not an assertion that
all1182 callers were individually reanalyzed. The complete rebuild protects all
current game consumers.

Game_StateDispatcher calls ftol after x87 arithmetic (417492/4174CA); it consumes
the EAX result without a C stack argument. Timer logic at41249B/4124B0 calls the
multiply then signed divide with four stack DWORDs. __atoi64 and __input also
call multiply (46A172/4704F4). __output and x64toa call remainder before division
(46C8C0/46C8D8 and4789BC/4789D7), pushing the four original operand words and
using EDX:EAX results. All four integer helpers end with RET16; ftol preserves
the original WAIT/FNSTCW, truncation control, FISTP, restore and ordinary RET.
Earlier behavior/fault evidence remains in windows_ftol_processor_matching.md,
windows_crt_signed_arithmetic_matching.md and
windows_crt_unsigned_division_matching.md; it is historical, not a fresh receipt.

## Metadata and assertion preservation

The raw assembly .text sections are not COMDATs. The normal function comparator
requires a complete isolated COMDAT and remains unchanged. Schema2 explicitly
permits a narrow conversion only for these five standalone private helpers:
set IMAGE_SCN_LNK_COMDAT, change the section's zero selection to NODUPLICATES,
and reorder whole symbol records from [FILE,aux,TEXT,aux,DATA,aux,PUBLIC] to
[FILE,aux,TEXT,aux,PUBLIC,DATA,aux]. LINK4.2 uses the immediately following public
record as the /ORDER key. Both sections, all payloads, extents, original alignment,
FILE bytes, public values and complete symbols remain intact. No relocation or
line-number index can be present. Unsupported sections/symbols/auxiliary shapes,
extra storage, multiple entries and unknown helpers fail closed. Each build
reports the locked raw hash and the independently derived object hash.

The four integer sections retain16-byte alignment; ftol retains the archive's
four-byte alignment. The retired C ftol section used16-byte alignment. Checkpoint
placement can consequently change; no absolute layout or identical checkpoint
image is claimed. The production vendor image already used the raw four-byte
archive alignment. There is no change to its instructions or ownership.

The old CrtFtolFrame pack4 type, sizeof12 and offsets0/8/10 assertions move intact
to the complete code-free windows_runtime_abi.c translation unit. The retained game-facing header also asserts the actual result/control-word
sizes. The old assembly-only frame-offset constants are removed as unused.
crt_arithmetic.h remains consumed by that check and preserves its DWORD4,
operand8 and pointer4 assertions; it is not unused code. The ftol body is also
decoded in full and must use the asserted native frame and exact memory widths
and offsets. Each schema2 item requires the successful pinned compiler proof,
source/lock/command/object/log hashes and a storage/code-free object. That object
is retained as evidence, not linked. No assertion is removed or bypassed.

The old four naked arithmetic bodies emitted four FPO placeholder rows. None of
these five native entries has an original FPO row, and their complete locked
objects have none. Removing the old C also removes that surplus debug metadata;
no artificial FPO row is invented. The strict linked debug audit remains intact.

The deleted implementation files are crt_arithmetic.c and
crt_float_to_integer.c (310 lines), together with the obsolete /G5 override.
Old implementations and comparison evidence remain in Git history. Five original
function matches must remain protected; summaries distinguish seven total
archive-backed matching functions from1025 compiled-source matching functions.
The full queue remains1032 relocation-aware matches,120 differences and zero
blockers among1152 reviewed candidates; differing functions are unfinished.
This migration leaves59 manual CRT implementation owners to retire,122 compiled
code owners and six whole archive objects in the checkpoint. Its1155 complete
code regions comprise1148 compiled-source and seven archive-backed bodies.
Native game acceptance, original executable layout and exact executable equality
remain unfinished. Successful object comparison or linking is not certification.
