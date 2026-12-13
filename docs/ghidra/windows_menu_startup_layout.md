# Menu startup text and shared flags

The 407 bytes at VA 0x47dad9 through 0x47dc6f follow the menu credits and
language pool. They contain eight track names, seven cheat strings, six CDP
intro paths, alignment and the 64-byte startup table. The pinned linker
places the table at writable .data offset 0x1c30. The original HIGHLOW
directory identifies all 21 pointer slots into the text: six at 0x47dc50,
seven at 0x47df88 and eight at 0x47dfa8. The production check verifies
every byte, each individual pointer target and the complete relocation set
into those names. The cheat pointer table is writable in the original image.

Menu_FlipScreen (RVA 0x3da0) and Menu_InitSceneResources (0xca60) index the
resolution view of the same table. An out-of-range resolution can therefore
read live startup flags. Menu_Tick (0x2c00) reads and clears the word at
0x47dc48; Menu_InitAudio (0x3bc0) reads and sets the adjacent word at
0x47dc4c. The former source held two independent copies of these cells.
Menu_ProcessPageKey (0x9610) loads the six filenames; Menu_UpdateCheatCodes
(0x9ef0) and Menu_InitConfiguration (0x4a60) consume the cheat and track
names. Ghidra reads and caller references were checked against the
authenticated Windows image.

Five VC++ internal numeric symbols were renumbered. The complete compiled
bodies and relocation offsets for Menu_DrawNotifications, Menu_GetDeltaTime
and Menu_FormatLapTime preserve the same five numeric targets. The absolute
location of the complete .data section and the overall image layout remain open.
