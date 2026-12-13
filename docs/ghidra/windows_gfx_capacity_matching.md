# Graphics primitive capacity constructor

Owner: `graphics_resources`, complete production translation unit
`decomp/src/graphics_resources.c`. RVA `0x5FD00`, complete 290-byte extent,
`Gfx_InitPrimitiveKind1Capacity`. This batch retains ordinary C and all existing
minimum descriptor/parameter types, volatile field accesses and layout assertions.

The authenticated target SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Fresh identity-first, discarded Ghidra inspection is retained in
`build/gfx-capacity-ghidra.json`; independent PE checks in
`build/gfx-capacity-authentication.json` bind the entire constructor and its
464-byte dispatcher caller. The three actual calls at `0x45FECC`, `0x45FEE3`
and `0x45FEFA` pass capacities 100, 10000 and 100000. No new addresses or
code-region mappings are introduced.

## C argument-read scheduling

The previous complete C producer already agreed after offset 10, including all
seven allocations, live counter loops and ownership publication. Its eight
prologue differences moved the descriptor-argument read after saving EDI and
clearing EBX. The original begins `PUSH EBX; PUSH ESI; MOV ESI,[ESP+12];
PUSH EDI; PUSH EBP; XOR EBX,EBX`. A guarded argument can fault during that load,
so register-save and zeroing order are observable.

Qualifying the descriptor pointer argument itself as volatile preserves its
single stack read before later work. It does not qualify the caller's pointer
storage, change cdecl argument/return layout, add a dereference, initialize an
allocation, or introduce a new guard. Pinned VC++ 4.2 compiles this ordinary C
form to all 290 original bytes with the seven verified allocator references.
The experiment, complete-owner manifest and all 78 owner comparisons are in
`build/gfx-capacity-candidates/result.json`. No assembly, instruction blobs,
padding, comparator/profile changes or region trimming are used.

The original unchecked allocations and DWORD size wrapping remain. Capacity
counts are reloaded at the original points; record initialization uses live
signed comparisons. Only the observed fields are initialized, and descriptor
opaque words and other allocation contents stay untouched. The six child
pointers are published through the existing live parameter field. The existing
owned-field release remains separate from current-field release.

## Validation and limits

Full workflow completion and the normal actual-index gate rebuild all 120 code
owners and three numeric producers, protect all 756 prior matches and refresh
the authoritative SQLite database, SQL dump, inventory and both dashboards.
This adds one relocation-aware function match and 290 unique matched code bytes.

`build/gfx-capacity-native.c` links every real production input with a separate
observer entry and uses the actual source CRT heap, graphics allocator and owned
release. Its 131 constructor cases use an unaligned, poisoned descriptor,
capacities 0..63 twice and all three authenticated caller capacities. Independent
offsets verify initialized headers, both counts, all six ownership mirrors,
`[3,0,0,0]` records, zero index entries and untouched descriptor/canary bytes.
Callee-saved registers, DF and the actual heap after release are checked. Other
allocated array bytes have no invented initialization requirement.

A separate native process places the first argument on a PAGE_NOACCESS page
with a writable stack below it. The observer requires a real read access
violation at constructor+2, the guarded argument address, ESP at stack-top-12,
the two saved register words and all four unchanged callee-saved registers.
It terminates after observing the fault, without repair or resumption. Existing
real growth/string/named/sprite probes and the sprite slot-zero fault are retained.
The native receipt binds current objects, linked bodies, inputs and artifacts;
these probes do not execute the authenticated original or certify the full game.

The independent legacy image loader at RVA `0x63250` remains different.
Fresh identity-first evidence authenticates all 332 original bytes, its 810-byte
caller and the call at `0x462334`. Twenty-six complete-owner C trials are retained
in `build/gfx-legacy-load-candidates/result.json` and
`build/gfx-legacy-load-next/result.json`. The best has 31 differing bytes in
signed-byte dimension scheduling versus 57 in the retained production source;
none matches the entire region. These trials are restored, with no new loader
claim. A whole symbolic producer would also need to retain the original redundant
four-byte zero-displacement stack LEA, which the pinned inline assembler normally
shortens. This is unfinished reconstruction, not an external prerequisite.

Remaining differing functions, absolute original layout, full non-code metadata,
two clean identical builds, full native game acceptance and byte-for-byte
executable equality remain unfinished.
