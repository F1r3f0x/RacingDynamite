# Writable font state and backward signature prefix

The font owner decomp/src/font.c now reconstructs the complete20-byte writable
span at VA4BA6C4..4BA6D8. The affected consumers are Font_InitSystem56180/134,
Font_Shutdown56210/83 and Font_Parse56270/429. All seven established font matches,
all711 prior function matches, all existing range/layout assertions and unrelated
source/storage must remain. There is no new function, instruction payload,
padding instruction, truncation, compiler flag or comparison normalization.

## Authenticated evidence

Fresh get_program_info verifies IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782 before read-only
Ghidra inspection of all three complete consumers, their callers and the20-byte
data span. build/font-state-ghidra.json retains the session; analysis changes are
discarded. Independent PE inspection authenticates the same writable initialized
non-executable section and semantic initializer:

| Offset | Existing view | Initial value |
| --- | --- | --- |
| 0 | initialized int at4BA6C4 | 0 |
| 4 | const char[11] context view at4BA6C8 | fontExit() and NUL |
| 15 | alignment byte | 0 |
| 16 | char[4] signature view at4BA6D4 | L,F,T,NUL |

The parser's original MOV EDI at456285 selects4BA6D4, then REPE CMPSB compares
four bytes with caller DF unchanged. With DF set, this reads L at offset16, the
alignment zero at15, the context terminator at14 and ')' at13. Separate C globals
did not preserve this relationship. Earlier native parser diagnostics explicitly
left that DF-set linked-data behavior unproven.

Initialization reads/writes offset0 and publishes context address+4 to the real
memory handle registry. Shutdown reads/writes offset0. The parser reads offset0
before lazy initialization and compares from+16. All seven native DIR32 uses and
their full original regions are checked; addresses are not inferred from names.

## Source ownership and typed views

One ordinary writable C byte span owns the zero int representation,11-byte context,
an explicit zero alignment byte and four-byte signature. Its initializer uses
semantic zero/text fields; a private struct view describes int initialized,
char exit_context[11], the alignment byte and char signature[4]. Two new assertion groups bind
sizeof20, member offsets0/4/15/16, the original int size and both array sizes. The
context retains its const char[11] source view; physical backing is writable as
in the original. Initialized remains an int lvalue through the shared header's
first-word view under the existing Win32 flat-address contract, with no duplicate
int object. Signature remains char[4]. The shared header keeps one external data
declaration. An exploratory shared struct tag changed compiler symbol numbering,
two file schedules and two private operand names; the full-match guard rejected
that build. Keeping the layout type private restores those established matches
without adding bindings, changing their source or weakening comparison.

The new canonical symbol g_fontSystemData has authenticated VA4BA6C4. All three
previous address correspondences are retained. Their source views use the same
canonical object; there are no separate legacy storage definitions or pointer
initializer tables. Complete function comparisons still resolve every actual
DIR32 addend and every other reference without weakening equality.

The old object held its11-byte context text in a16-byte readonly prefix, plus a
separate12-byte writable contribution. Moving
the context into its original writable span retains one alignment byte there and
removes the old readonly prefix. Initialized runtime payload changes44 to40 bytes:
20 canonical state bytes,4 for the unrelated error int and16 for the two immutable
numeric factors. The factors remain unchanged at new contribution offsets0/8;
the error word is unchanged at offset20 of the new24-byte writable contribution.
This changes their incidental COFF offsets, not their authenticated original VAs.
The compiler requests eight-byte alignment for these contributions; final absolute
placement and separation of the unrelated error word remain unfinished.

## Required production check

tools/font_state_storage.py renders the20 bytes from semantic fields, authenticates
the entire original span and checks writable/non-code flags. With a fresh complete
production manifest it checks pinned inputs/object hashes, one canonical source
owner, the complete compiled initializer, no pointer relocations or foreign data
inside it, and no separate legacy backing in any owner. The three full consumers
must pass strict relocation-aware comparison and use exactly the seven expected
canonical addends: Init[0,0,4], Shutdown[0,0], Parse[0,16].

Completion and the normal actual-index gate require this check. Once adopted it
cannot be removed from the index while leaving views behind. Regression tests
exercise wrong prefix/padding/signature bytes, a real alignment gap, missing or
duplicate storage, readonly/code/BSS flags, foreign/pointer data, damaged consumer
addends and a substituted/stale manifest. No new instruction-comparison exceptions
are allowed; first adoption cannot omit the required recipe from the index. No new
result states are introduced. Existing complete-match enforcement remains.

## Native and layout scope

Native diagnostics use the actual complete source objects and a separate
authenticated PE input rebased with HIGHLOW only. The real parser, initializer,
memory handle chain and graphics dispatcher execute. A controlled handle backend
uses a DF-cleared C body and restores the incoming flags/DF at its naked ABI boundary.
Fixtures cover forward and backward signature comparisons, mutable context/padding/
signature input, invalid headers, all slots, overlapping input and descriptor
mutations. Arbitrary pixel pointers are observed without dereferencing them.
No source/original instruction patch, success fallback or replacement production
callee is introduced.

Paired instruction checks distinguish initialized-data proof from behavioral
fixtures and compare real source code at verified original addresses. Absolute
source/PE pointers in native diagnostics are compared only under independently
known fixture/data/code correspondence, without changing production comparison.
The production link separately retains/verifies all1087 compiled bodies and114
original import lookups. SQLite, exports and both dashboards are refreshed from
the real completion run. Full executable layout, two clean identical builds,
file/heap/sprite/framebuffer/game acceptance and exact executable equality remain
unfinished; this batch establishes one writable relative layout and its consumers.
