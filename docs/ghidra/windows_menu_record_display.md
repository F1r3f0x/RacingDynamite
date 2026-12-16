# Windows menu track record display

RVA `0xC1E0` is VA `0x40C1E0` in the standard Windows `IGN_WIN.EXE`, base
`0x400000`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The 819-byte FPO extent hashes to
`46bb545b9e2a44fe543c66a6b55275c0baf21b5b5671e976658332e35555738d`.
Local Ghidra identity/decompilation was verified using the discard-only workflow;
Windows instructions and an independent 189-case original-execution oracle
establish the record layout and drawing sequence. The cdecl routine takes no
arguments, returns void and preserves nonvolatile registers. Original source
filename and semantic names for the two record kinds remain unknown.

`Menu_DrawTrackRecords` lives in the production menu module. It configures the
scratch framebuffer, selects the game's color lookup, builds fifteen background
nodes, and draws five rank/name/time rows. It selects record
`track * 2 + (mode != 0)` from the shared configuration settings. Each 60-byte
record has five four-byte names and five double times. Time words are read high
then low before calling the existing `Menu_FormatLapTime` interface.

Rows are at `77 + 19 * index`, with columns 59, 116 and 217. Font slot comes
from system-font entry2; original repeated loads are retained. Alignment becomes
1 before each row and 0 afterwards. The rank strings at VA `491F9C` alias the existing writable key-digit
pool at `491F8C`; no duplicate storage is allocated. The menu lookup and main framebuffer are
restored on exit. No replacement presentation interface is introduced.

`tools/verify_menu_record_display.py` compares 378 original/production pairs:
seven tracks, mode0/1/-1, three resolutions font slots0/2/29, and original/mutated shared rank digits. Ordered public
reads/writes, canonical child text pointers/arguments, complete mapped state and cdecl ABI match.
Six drawing/formatting APIs are modeled here; their existing reconstruction does
not turn this focused comparison into native integration proof. Invalid indices,
child-induced state mutation, instruction equality, native frame presentation
and playable-game acceptance remain open. Frame caller RVA `9FB0` is pending.

## Current pinned C review

The modeled comparisons above are historical. The
[current behavioral contract](../ports/menu-track-records.md) reviews the complete
C producer under pinned VC4.2 `/TC /G5`, preserving live font/track/lookup phases
and high-then-low time reads. It also executes both actual frame CALLs with real
background, font, formatter and graphics rendering dependencies on bounded
synthetic inputs. Earlier frame routing/continuation, complete presentation and
native malformed-input behavior remain excluded; the frame parent stays open.
