# Windows Lisa opaque textured span rows

For the current Windows port see [reviewed startup callbacks](windows_rasterizer_initialization.md#reviewed-startup-callbacks).
The dispatch initializer uses the relocated address of each internal jump
target in the retained private loop. The C cursor and selection experiments
below describe earlier work. They do not qualify the current consumer.

Target: authentic IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782,
base400000. RVA559A8 / VA4559A8,258 bytes through RET455AA9, SHA256
135b2842879cb062a4d5c96a4c503281eadfacc2c52b399a171f9449a41dfd12.
No FPO entry. Complete aligned local instruction CFG includes both return paths
and all direct branches; eight indirect continuation destinations are exact
instruction starts inside the same extent. No active inventory overlap.
Ghidra MCP responds; active authentic target remains a user operating assumption,
not an automated loaded-program fingerprint. Local fingerprint is verified.

Sixteen independently decoded E8 calls target4559A8, at4522D5/452314/4523C8/
45241F/4525E3/452629/4526ED/452755/452A57/452A96/452B4A/452BA1/452D37/
452D7D/452E41/452EA9. Parent entry extents452050/452800 remain separately
unreconstructed. Their verified call setup uses EAX=workspaceB+8 (left-X array),
ESI=workspaceA+8 (12-byte sample packets), EDI=framebuffer+startY*width,
EDX=row count. Updated EDI and ESI are used after the call. EBP is preserved;
EAX/ESI/EDI advance, EDX becomes a packed row counter, EBX/ECX carry texture
address/fraction outputs. These private inputs/outputs require explicit C89
cursor adaptation (DEV-007), not an invented cdecl original signature.

The packet has opaque prefix at0, fraction bytes at1/2, opaque byte3, packed
sampling word at4 (low16 shifted into fraction upper16, byte6 texture column),
and signed right-X at8. Three actual globals are column-step byte4BA5B4,
fraction-step DWORD4BA5B8 and texture-page pointer4BA5BC. Original sampling
replaces the pointer's low16 bits; alignment behavior must be retained.
Original width49CA3C is reloaded after each row. A mandatory byte prefetch reads
packet[2].opaque_prefix after counter decrement, even on the last processed row;
this may fault beyond caller storage and must not be optimized away.

The original eight dispatch labels455A89/455A6C/455A7E/455A72 and455A36/
455A02/455A1E/455A11 are internal continuations, not independent functions.
Production C89 represents them as named selection values consumed by the
same complete reconstructed body. Preserve twelve-entry table shape, four
untouched gap words and table-driven tail/alignment selection. DEV-009 records
the internal label representation adaptation; no fake callable bodies.
Uninitialized zero selection must fault rather than silently succeed.

Preserve32-bit row-count/width/fraction wrapping, signed branch tests and8-bit
column carry. Pixels are sampled backwards into delayed DWORD/WORD stores,
with1/2/3-byte alignment prefixes and tails. Instruction ordering, including the
last-row prefetch, matters for overlap and fault-prefix evidence. Initial DEC
can wrap INT_MIN to positive; do not replace it with a signed count<=0 guard.

## Initializers and interleaved state

Original mapped bytes at4BA5B4..4BA5BF are zero: the column-step byte,
fraction-step DWORD and texture-page pointer independently start at zero.
The48 bytes63B520..63B54F are loader-zeroed. Their middle four words are
interleaved opaque parent state, not proven unused padding. HIGHLOW operands
identify six parent writes to63B530 at44FFC7/450014/4520B7/452104/452867/
4528B4. The initializer writes only the eight continuation slots; the span's
tail index is negative relative to63B530 and selects the preceding four slots.
Current C storage preserves these middle words exactly, including nonzero
seeded values. Recover their actual parent semantics before giving them
invented meanings or clearing them. Eight initializer destinations and both
span jump-table operands are separately authenticated by relocation references.

## Actual reconstruction and validation

The complete production body compiles directly in lisa3d.c as strict C89.
A24-byte private cursor names three pointers, row counter, texture cursor and
fraction outputs; packet size12/right-X offset8 are compile-time asserted.
Unsigned operations preserve the original signed-branch/wrapping behavior.
Packed volatile word/DWORD stores retain x86 unaligned widths and ordering.
The existing Lisa module owns all three independently verified texture globals.
Initializer0x52770 now installs real semantic C continuations, rather than
literal executable addresses. Its code-label representation is ADAPTED, not
raw instruction/pointer equality. Internal labels have no invented function
records or independently claimed source filename.

Actual focused differential execution passes512 original/C root comparisons,
with48 overlap cases,4 faults,2 persistent followups and36,166 external-memory
read/write events compared in exact order. Cases include widths-2..80/all four
alignments, multiple rows, zero/negative/packed-wrap row counts, negative left
coordinates/stride, signed width extremes, fractional/8-bit carry, unaligned
texture-page inputs and texture/frame/packet/left-edge overlap. Protected-page
cases retain last-row prefetch and grouped-store faults; an uninitialized table
retains its zero instruction-target fault. The actual dispatcher bodies set
all eight roles; normalization compares only the authenticated internal-label
representation. Complete buffer bytes and all six return outputs are exact
on normal return; fault incidental register/stack state is not equated.

Actual paired native Win32 execution passes252 original/C cases, including24
overlap cases and3 real access violations (grouped write across a protected
page, final prefetch read, and zero dispatch execution target). For normal
returns all six private outputs, complete caller buffers, return stack and
required preservation are checked. The original EBP and rebuilt cdecl
nonvolatiles are preserved; integer-body CW/tag state is unchanged.

The harness creates only its own worker threads, waits in a compiler-generated
C idle loop verified as a register-preserving self jump, then supplies actual
register/stack contexts through Win32 Get/SetThreadContext. Both authentic
instructions and production C execute directly on the native CPU. Own-thread
vectored exception observation captures operation/address and preserves buffer
prefixes, then threads leave normally through actual ExitThread and are joined.
No assembly shim, emulated native API or generated replacement machine code is
used. Runtime-copy PE HIGHLOW relocations map the original at 0x30000000; the real
production DLL is forced away from 0x10000000. No original binary/asset is modified.
The 251 actual dispatcher pairs run with allocation guard 1 and verify all eight
relocated original labels/C selections plus four seeded untouched gap words;
the last zero-table fault case deliberately bypasses dispatch initialization.
CRT heap/bootstrap and parent geometry are explicitly outside this span test. Caller RAM is
64KiB-aligned native VirtualAlloc memory, with identical data for both sides.

Supported commands: `uv run tools/verify_lisa_spans.py --record` and
`uv run tools/verify_lisa_spans_native.py --record`; without--record they do not
write evidence. The shared real verifier registers both contracts. Provisional
GCC16.2/LLD compile the complete module and Win32 C89 host; command lines,
artifact/input hashes and host identity accompany actual recorded results.
Original compiler/source filename, raw/linked instruction equality, foreign
code-table entries, concurrent state mutation, invalid/aliased private cursor,
parent geometry/scene/window presentation and whole-game startup/menus/input/
audio/race acceptance remain open. This is a native rendering primitive, not
a playable rebuilt game certification.
