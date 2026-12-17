# Windows menu configuration

The [current C startup review](../ports/menu-engine-setup.md) supersedes
earlier implementation and verification status here. Original observations
and historical code comparisons below are retained.

RVA `0x4A60` is VA `0x404A60` in the standard Windows `IGN_WIN.EXE`
(image base `0x400000`, 915968 bytes, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`).
Its 19362-byte FPO extent hashes to
`c77adad50cc6b1831ff7de000cc83f80f8c033a49637a3280aa7780a6e11763d`.
The cdecl entry has no arguments and returns the root-page pointer; it preserves
EBX/ESI/EDI/EBP. Local discard-only Ghidra identity/decompilation, authenticated
instructions, PE data/relocations and original execution establish the behavior.
Original source filename is unknown; DOS evidence is not used.

`Menu_InitConfiguration` is compiled directly in the menu module. It initializes
48 guarded visual groups, preserving the first visual store before each byte
flag publication, all remaining field stores and repeated-call behavior. Only
the low byte of each four-byte guard is used. The six groups of flags cover
252 visual records and 2232 field writes. Track title pointers remain writable.
The previous C version did not always preserve their load order: with only
bit 1 of guard 0 clear, the retail read at 47DFAC preceded the store at
48F742 while C delayed that read. Volatile snapshots now preserve this
order as well as saved choices, selected pages, dimensions and audio.

It then publishes 25 page pointers, invokes real default settings, saves page
selections, copies the 840-byte default record table as 210 words, and attempts
to read `ign_win.btz`. The four-byte version local starts at zero. Version 30
causes a full 1431-byte read from offset zero; both read results are ignored.
A one-byte header containing 30 therefore passes. Empty and partial reads retain
existing bytes. The routine clamps the preserved selection, derives the lap
count, initializes six localized page sets and root selections, publishes the
runtime pointers/dimensions/audio flags, invokes real preview initialization
and returns the root page.

## Shared resources and callers

The typed writable resources comprise 145 unique pages, 505 items, 108 editors,
2052 visual records, six 128-pointer page tables, six 25-pointer localized lists,
25 sets of 16 signed-word route pairs, callbacks, key maps and text. Verified
packing is page24/item28/editor22/visual24 bytes. The mapping in
`tools/menu_configuration_layout.py` binds original object VA/extent to each
reconstructed object and offset; it is validation metadata, not game assets.
Static validation compares 1499 regions, 79041 bytes and 3486 relocations.

Eight legacy language-table entries share seven strings with the resource text
pool. Ten resource digit strings also alias the existing 40-byte key-digit pool
at VA `491F8C`; numeric page visuals and record ranks reference that same
writable storage. The resource pool contains 3909 other bytes. The eight-byte `DEFAULT` string at
VA `491F6C` is owned by memory as `g_memDefaultPoolName`; both menu visuals and
`Mem_InitPools` (RVA `5AD50`) use that writable backing. The full-suite pool
check detected the earlier duplicate, and its uniqueness assertion is retained. The writable settings filename at VA `47E940` is also used by existing
`Menu_InitMenuData` (RVA `29A0`) and `Menu_Tick` (`2C00`). `Menu_InitAssets` now
calls the real configuration entry. Its legacy focused tests still model that
child; the new contract executes the actual entry and its real children.
Keyboard edges at VA `50E068` reference the input module's existing backing.
Focused links explicitly model this external storage. The pending page frame
callback at RVA `9FB0` has only an external production declaration; focused
validation supplies an unreached trap/nonreturning boundary.

The settings layout names seven pairs of 60-byte track records at offset
`0x1BF` (VA `4BF73F`), leaving the preceding six bytes unclassified. Each record
contains five four-byte names followed by five doubles. The total persistent
settings size remains 1431 bytes. Record kind names are not inferred.

## Validation and limits

`tools/verify_menu_configuration.py` compares fresh original/production-module
executions across three resolutions, seven additional file cases and six actual
controls/page-key scenarios, each on first and repeated calls: 32 pairs. It
checks all image writes, mapped state, child calls, return and cdecl ABI. Real
defaults, preview initialization, transitions, controls and page-key bodies run.
Heap/file/Gfx and caller cheats/sound are modeled. The controls private numeric
cache is explicitly seeded with 7; this does not prove other stack histories.

Original interobject gaps are not reproduced by the typed pools. Malformed
resource indices traversing those gaps, private frame identity, arbitrary
corrupted file contents, native startup/interactive menus and whole-game
acceptance remain unproven. The configuration's private header pointer is
excluded from address comparison; its byte contents and file calls are checked.
Compilation and differential parity do not establish instruction equality.
Next integrate frame/background callbacks, model/scene rendering and native
frontend execution; dispatcher DEV-016 remains open.

## Linked writable menu configuration

The ten consumers at RVAs 29A0, 2C00, 3BC0, 3E80, 4310, 4380, 4790,
4A60, 20870 and 225D0 reference the menu-owned span at original VAs
47E58C through 49101F. Its first four bytes align the 14 default score
records at 47E590. The notification timeouts follow at 47E8D8. The menu
lookup filename begins at 47E928. The settings filename, palette filename
and sound strings share a contiguous record at 47E940 with field offsets
0, 12 and 36. The sprite filenames begin at 47E9C8 and the seven ghost
filenames at 47EA50. The race pointer at 494AD8 addresses the first byte of
the settings record.

Each language beginning at 47EAE0 interleaves visuals, selection items,
key/name editors, pages and a 128-entry page table. The first language has
an extra item and 25 pages. Each of the other five has 24 pages. Groups of
22-byte editors and odd counts of 28-byte items end on eight-byte group
boundaries. The six localized item lists begin at 490788 and the routes
at 4909E0. The next text pool begins at 491020.

The production link checks all 76,436 bytes at offsets 258C through 1501F
in writable, file-backed .data. It compares ordinary bytes directly and
checks each of the 3,473 HIGHLOW fields against its source COFF symbol and
addend in both images. The initializer addresses 2,265 configuration fields
in the original order. Matching these operands leaves the rest of the
initializer's instructions subject to the normal complete-function check.

VC4.2 renumbered ten private floating literals in the complete menu and
race objects. The original operand RVAs 3E00/3E42, 43A7, C526/C566,
115C0/11602, ABC1/AD58 and 407C6/40806 identify the corresponding binary64
constants. Each recovered binding has identical eight-byte content in its
source object and the original image.

## Localized labels and shared pool name

At original VA 491020 the menu records give way to 4,296 bytes of writable
text. The existing text ranges include adjacent NUL-terminated strings
within a range, the game's original non-ASCII display bytes, and alignment
to four-byte boundaries. The source uses C string initializers in this
order and retains the byte offsets of interior labels.

At 491F68 four adjacent CD choices read “11”, “DEFAULT”, “RANDOM” and
“CD TRACK”. The absolute operand at RVA 5AD60 in Mem_InitPools and two
menu visuals point to the same writable DEFAULT field at 491F6C. The
next menu record at 491F88 contains “10”, the ten scan-code digit labels
and the English settings and control strings. The ten pointers beginning
at RVA 93328 select the digit labels for scan codes 02 through 0B.
Menu_DrawTrackRecords loads five of these addresses at RVAs C1E7, C1EF,
C1F7, C205 and C215.

The production verifier checks the entire 4,296-byte span at offset 15020
in writable .data and accounts for all 1,788 incoming HIGHLOW relocations.
Of these, 1,772 originate in configuration records, ten in the key-name
table, five in the track-record routine and one in the allocator.

In the pinned compiler this storage declaration changes local register
allocation in Mem_Free. Moving its unchanged C definition immediately
before Mem_ReleaseHandleSlot restores all 127 original bytes after
relocation. All other memory function bodies retain their established
instruction bytes, with the initializer addressing the shared field.

The menu literal operands listed above now bind to COFF symbols
$T28628/$T28630, $T28629, $T28851/$T28852, $T28801/$T28802 and $T28676
respectively. The race literal bindings retain their existing names.

## Menu state in the writable zero-filled region

The original loader supplies zero-initialized storage for the four-byte
language index at VA 0x4BE60C, the 32-byte sprite descriptor at 0x4BE738
and six four-byte resource guards at 0x4BFB18. Each lies beyond the raw
end of the writable data section. All three use the shared zero-region
producer at their original offsets relative to its start.

At 0x402A67 the original pushes the address of the language index as the
settings read destination. It also clears the same DWORD at 0x402A7B.
Menu_ProcessPageKey stores the selected index there at 0x409997. Across
the initializer, page key handler, frame and background renderers, the
original has 36 relocated operands targeting this DWORD. The rebuilt C
has 27. Their differing instruction schedules remain under comparison.

Menu_InitAssets first publishes the sprite descriptor address at 0x4040F8.
That routine and Menu_DrawPageFrame use seven offsets from its base,
0, 4, 8, 16, 20, 24 and 28. Each offset occurs five times in the first
routine and three times in the second, in both images. The 48 guard
groups in Menu_InitConfiguration produce 96 absolute references in both
images. Each low-byte flag is read and written eight times. The sequence
of all 96 offsets agrees, starting with the read at 0x404A65 and write
at 0x404A94 to guard 1. Guard 0 is processed last.
