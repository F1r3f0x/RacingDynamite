# Menu background driver matching

Owner: `menu`, complete `decomp/src/menu.c`. Root RVA `0x1190`,
`Menu_DrawBackground`, all 48 bytes. Authenticated target SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

Fresh identity-first, discarded Ghidra inspection in
`build/menu-background-ghidra.json` reads the root, the complete node/span/glyph
dependencies and its inventoried direct callers. Independent PE authentication
in `build/menu-background-authentication.json` binds each complete read and
actual call instruction. Existing field/global correspondences remain unchanged.

## Producer and preservation

The original loads destination, saves ESI, reads pitch, caches the list head,
publishes destination then pitch and tests the cached head. Each iteration calls
the real node renderer, then reads that node's live successor at offset 20.
There are no pointer, geometry, pitch or cycle guards. The old C producer moves
the head read before the pitch argument and the head test before pitch publication.
Seven complete-owner C variants of argument volatility, cached pitch and empty
scheduling barriers retain differences. Their reports are in
`build/menu-background-candidates/result.json`.

The complete symbolic producer retains every original instruction/reference,
with a checked 16-byte saved/caller view and the existing named node member.
The frame check appears after all code, and preprocessor constants bind its
observed stack offsets to the producer. It defines no storage. All original
headers, declarations, qualifiers, assertions and other function bodies remain.
No padding, copied instruction bytes, comparison masks or helper substitutions
are introduced. This adds 48 unique relocation-aware matched code bytes.

The original span and glyph contain scheduling NOPs. Complete-menu /G3, /G4,
/G5 and /GB trials add no matches; /G5 also regresses an established notification
match and exposes private-literal blockers. Those profiles are restored. Neither
helper is replaced or padded; both remain different. The node renderer also
remains different. This batch does not claim reconstruction of the entire graph.

Two source organizations are retained in
`build/menu-background-organization/result.json`. Moving the nonbacking frame
check to the end preserves the established notification tuple and pooled-zero
name without a new correspondence. The rejected in-function/outside-function
frame organizations rename its private zero and change 41 tuples. Fresh Ghidra
and object checks also authenticate its original FCOM operand at 0x4043A5,
the eight-byte +0.0 at 0x479140 and readonly section9 offset1080, but no new
alias or mapping is needed in the adopted source.

The adopted complete unit changes 32 function/reference tuples: the driver,
29 unchanged-C already-differing bodies and two reference-name-only bodies.
The latter retain every byte and the same section/offset target: one local switch
label and one private data name. They gain no matching claim. All runtime data
payloads, flags, public offsets, COMMON and relative references remain identical;
15 readonly pointer relocations only rename their private string/array targets
at the same compiled offsets. A separate preservation audit checks those actual
identities rather than treating compiler names as new storage. All other 1055
function/reference tuples are unchanged. The strict comparator remains intact.

## Validation and limits

Full workflow completion and the normal actual-index staged gate rebuild all
120 code owners and three numeric producers, protect all 758 previous matches
and synchronize authoritative SQLite, SQL/inventory exports and both dashboards.
Full linked code, imports, ordering and all adopted numeric/zero metadata checks
remain required. Different functions are unfinished reconstruction.

`build/menu-background-native.c` links all real production inputs with a separate
observer entry. Its 128 driver cases use 0..4 overlapping nodes on a common menu
row, positive/negative pitch, flags 0/1/2/-1, deterministic style bytes and a
nonidentity remap table. Independent rectangle and bottom-up transparent-glyph
oracles check all framebuffer/canary bytes, unchanged node records, published
globals, nonvolatile registers and DF. The actual node/span/glyph functions execute;
none is replaced. Same-row fixtures deliberately exercise standalone panels and
ordered overlap, without certifying adjacent-row connection geometry.

A separate process guards the pitch stack argument and requires the real read
fault at driver+5, unchanged callee registers and global outputs, original
arithmetic flags, loaded destination in EAX, cached ECX sentinel and saved ESI
stack word. It terminates without repair or resumption. This checks the original
pre-head-load/pre-publication state. Prior source-heap, file/audio, graphics and
three separate native fault probes remain. Native receipts bind the actual-index
objects and complete linked bodies; original executable execution, cyclic lists,
concurrent mutation, malformed geometry and full native menu/game acceptance
remain unproven. Original absolute layout, remaining code/data, two clean identical
builds and byte-for-byte executable equality are unfinished.
