# Complete native font parser

The existing font owner decomp/src/font.c owns Font_Parse56270/429, called by
the complete71-byte Font_Load56420. This batch preserves all710 prior matches,
the other six font bodies/references, every existing header/assertion/range/flag
and canonical font/handle backing. Original source-unit identity remains unknown.
No instruction payload, padding, helper, range trim, flag change or comparison
normalization is introduced. All seven inventoried font routines can now pass
complete relocation-aware comparison; this is not exact executable equality.

## Authenticated evidence and C trials

Read-only Ghidra inspection begins with get_program_info and verifies SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782 before reading
the complete parser, loader, callers and four signature bytes. The retained session
is build/font-parser-ghidra.json; analysis changes are discarded. Independent
authenticated PE disassembly is in build/font-native-scans-original.txt. The
original parser uses Font_InitSystem456180/134 and Gfx_HandleOpDispatch456D40/20.
The loader passes buffer and the ignored second argument, caches the result and
releases its temporary buffer even after parser failure.

Forty complete-unit C variants are retained in build/font-parser-c-trials and
build/font-parser-walk-trials, including actual compiler commands, full sources,
objects, hashes, logs and strict comparisons for all seven font functions. The
first16 test live offset reloads, offset/width cursors and descriptor scope. They
emit425,427,428,440 or442 bytes. The next24 test forward source/destination walks,
byte-offset slot views, volatile offset/descriptor views, descriptor-store ordering
and empty ordering barriers; they emit415 or426 bytes. None matches429. Every
trial retains all six established sibling matches. The pinned flags remain
/TC /O2 /Gy /Z7; no modern compiler or altered comparison is used.

The documented symbolic exception uses typed file/slot/descriptor/frame views,
semantic signature bytes and real callees. Member offsets in stack expressions
are explicit offsetof-derived enum constants accepted by the pinned assembler.
All429 bytes and all references agree. Only the parser tuple changes among the
1087 physical compiled bodies; the other six font tuples remain identical.

## File, frame and storage ownership

FontFileHeader describes signature+0, version+4, field_06+6, height+8, spacing+10,
224 signed offsets at+12, the uninterpreted768-byte span at+908 and224 width words
at+1676. The pixel base is+2124. Five assertion groups bind these consumed extents,
the existing32-byte SpriteDesc and1600-byte FontSlot, and the borrowed parser frame.
The unknown header span is a type view only; no storage, pixel capacity or check
is inferred.

The native frame borrows44 local bytes plus four saved registers: slot byte offset
at+16, pixel base+20, selected slot+24, descriptor+28, return+60, buffer+64 and
unused argument+68 after saving registers. Descriptor stores account for one/two
pushed arguments. Its first word at+28 is deliberately unwritten borrowed stack
contents, including modifications made by a callback through the descriptor.

Original MOV EDI at456285 references VA4BA6D4, whose complete writable four-byte
payload is L,F,T,NUL. New char g_fontFileSignature[4] owns those semantic bytes;
the correspondence is authenticated from that instruction, original data section
and exact payload. The previous compiler string COMDAT had no configured original
address correspondence. It disappears; no duplicate signature is added.

The font object's writable contribution grows8 to12 bytes with the signature at
offset8, replacing the separate four-byte writable string COMDAT. Total initialized
runtime payload remains44 bytes. Existing public offsets, the first eight writable
bytes and the complete32-byte readonly contribution remain unchanged. The new
ordinary data uses the previous writable/alignment flags without COMDAT selection.
This is data ownership evidence, not recovered absolute executable placement.

## Original behavior retained

Zero g_fontSystemInitialized triggers real Font_InitSystem before any buffer read.
Its result is ignored. A failed four-byte comparison writes1050 and returns-1;
version other than100 writes1060 and returns-1. No buffer/null/length guard is added.
REPE CMPSB retains caller DF. The ascending slot scan accepts only zero in_use;
all30 nonzero slots write1030 and return-1. Error stores retain original pop/store
ordering. Successful parsing does not clear an earlier error.

Slot field_18,height,spacing receive the three raw words, followed by a forward
224-word width copy. Only offset-1 means absent: presence and handle become zero.
Every other signed offset publishes presence1 before descriptor construction.
The offset is reread after publication; input overlapping glyph presence therefore
changes the pixel pointer. For example input=slot+18 makes offset0 alias presence0;
publishing1 changes the offset's low byte before adding it to the cached pixel base.

Width and stride are separate live signed-word reads. Descriptor height comes
from the live header.spacing word at+10, while slot.height came from+8. Only
field_0c/field_18/field_1c are zeroed; the first word is not initialized. Signed
offset addition wraps at32 bits without a pixel-bound check. The real dispatch
receives (descriptor,NULL), and its returned handle, including NULL, is stored
without rolling back presence. Later iterations reread current offsets/metrics;
there is no cleanup on partial failure or callback-result validation. Selected
in_use becomes1 only after all224 iterations, and the cached slot ID is returned.

## Validation scope

Focused strict comparison, full workflow completion, the standard unit suite,
fidelity/provenance/export audits and normal actual-index rebuild are required.
Preservation checks cover all710 prior matches,1086 other physical tuples, headers,
assertions/ranges/flags, all prior bindings, data and append-only tracking history.
SQLite, SQL/inventory/registry and both dashboards use the recorded snapshot.

Paired execution compares registers, flags, complete x87 state, fixtures/stack,
ordered publications, descriptor/callback events and faults. Explicit initialization
and graphics-backend behavior is distinguished from executed source functions.
Native diagnostics execute the real parser, initialization/memory handle chain and
graphics dispatcher from complete source objects beside a separate authenticated
PE input, with HIGHLOW-only rebasing. A controlled engine handle backend observes
descriptors and applies declared mutations without reading arbitrary pixel pointers.
This does not certify sprite pixels, heap/file I/O, framebuffer rendering or a game
run. Production linking independently verifies all1087 retained source-built bodies
and114 original import lookups. Original absolute layout, two clean identical builds,
native game acceptance and exact executable equality remain unfinished.

Scoped diagnostics cover268 paired cases (230 returns,38 faults),216 independent
copy/descriptor/publication oracles, all121 parser instruction starts and the full
loader/dispatcher instruction sets, including134 loader cases. Native650 pairs
execute the real initialization/memory chain and observe controlled handle-backend
events. Descriptor pixel pointers are compared as modular offsets from the known
fixture buffer; arbitrary pixels are not dereferenced. The native caller uses DF
clear. DF-set paired cases use authenticated original signature-neighbor bytes;
the current linked signature's preceding bytes have not been reconstructed in
original relative layout, so native DF-set parity is unproven. The native observer
retains all1087 source bodies and verifies exercised roots; six unrelated private
operands in that observer remain unbound. The separate production diagnostic
verifies all1087 bodies without those blockers.
