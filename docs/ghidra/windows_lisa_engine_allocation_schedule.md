# LISA engine allocation and sine-table schedule

Existing LISA owner: engine initializer RVA468D0 (863 bytes), viewport471E0
(146), mipmap consumer47280 (830, still different), visibility matrix4B340
(294). Authenticated original SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first discard-only Ghidra inspection reads the complete initializer,
its real calloc callee, complete inventoried callers and the96-byte readonly
span47ADC0..47AE20. Binary instructions retain original allocation arguments,
attach-before-check/leak behavior, untested visible-submesh failure, repeated
sine-pointer publications, four native saves and the single integer local.

Complete-owner pinned C trials produce845 bytes; separate volatile factors851,
volatile intermediate859, and forward-output848.
C folds the two original FMUL operands into one constant unless loads/spills
are introduced. The symbolic assembly exception retains all863 original bytes
under relocation, including the two existing NOPs at+179/+195, native error
returns and pipelined8100-sample FSIN loop. No code bytes are copied as data.

One ordinary const numeric aggregate preserves original fields at offsets0/8
(engine doubles0.1 and0.017453292519943334),16 (seven viewport doubles),72
(binary32 one-half),80 (binary64 one128th),88 (binary32 two). Natural eight-byte
alignment supplies four original zero bytes at76 and92; the source has no
padding arrays. Existing viewport and mipmap names are typed member views,
without duplicate storage. Original numeric locations and code operands bind
_g_lisaProjectionNumeric to47ADC0. Three independent matrix cells retain their
existing correspondences; they are not treated as adjacent original data.

The complete relocation-aware engine comparison authenticates SHA256
b2b00c07121c2130d597a4d73277fb61a693a79b5d86d5a467b5a32dbcd7e73b;
all863 bytes and actual references agree. Full viewport146 and matrix294 matches
remain required. Mipmap830 still compiles to824 bytes: its three original numeric
references are checked independently without calling its complete body matched.

Five existing live globals gain correspondences from decoded original operands:

| Source symbol | Original VA | Initializer publication/reload offsets |
| --- | --- | --- |
| g_lisaVisibleSubmeshes | 63C5FC | +048 / +144 |
| g_lisaVertexStorage | 63C5EC | +0AF / +0F6 / +17E |
| g_lisaDepthCommands | 63B600 | +0C3 / +173 / +1DE |
| g_lisaSineBacking | 63B5F4 | +126, repeated failure gates, +346 |
| g_lisaCosineBacking | 63B5F8 | +354 after +900 floats |

The five old separately initialized null-pointer definitions overlapped the
adopted original zero region. Their unchanged typed declarations are now externs
and five code-free labels name the existing backing at those exact offsets.
All703 prior labels and the complete zero span are unchanged;708 labels now
resolve to one backing. No new buffer extent or storage allocation is inferred. The memory-touch
count is used as a raw DWORD index, including odd values; no signed divide by two
is inserted. The original6200-bucket allocation clears6000 entries before testing
allocation success. The nine-entry owned list and three touch pairs are attached
before failure checks. Earlier null allocations may fault, failed initialization
leaks, visible-submesh null is unchecked, and reinitialization overwrites the prior
owned-list pointer. None of those behaviors is repaired.

The adopted numeric gate checks120 original/compiled bytes (the96-byte span and
three independent doubles),26 numeric references including mipmap operand widths,
all three complete matching consumers, fresh complete owners and compiler lock.
It rejects retired separate camera/mipmap backing, foreign/pointer storage, bad
natural padding and missing canonical support. Existing camera checks are retained
through the canonical member addends; no comparison or layout assertion is removed.

Native validation uses every complete source-built production body and real CRT
calloc/free/heap routines. Across12 masked x87 modes, empty/seeded x87 stacks and
six initial touch-word offsets (including odd),288 initialization calls check all
ten allocations, original camera bytes, zeroed workspaces, owned/touch publications,
reinitialization leaks and real cleanup resets. An independent80-digit Decimal
Taylor oracle checks all8100 samples within2.5e-6; this is a numerical bound, not
an exact nonzero FSIN bit oracle. Two real protected-touch writes check original
PCs+078/+07F, saved registers, argument stack, partial publication and x87 state.
The prior native suite is rerun on the fresh link. No production helper is replaced.
Heap paths use DF=0. Arbitrary allocation failures, whole-game acceptance, final
absolute placement and exact executable equality remain unproven.

Inspection artifacts: build/lisa-engine-schedule-ghidra.log and authenticated
read/caller report build/lisa-engine-schedule-authentication.json; complete-owner
C trials build/lisa-engine-C-trials/results.json. These ignored proof artifacts
are evidence records, not source or production link inputs.
