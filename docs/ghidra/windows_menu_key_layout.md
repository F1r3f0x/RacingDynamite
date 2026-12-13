# Menu keys, callbacks and credits layout

The original writable data at VA 0x47dc70 through 0x47e58b contains nine
tables in order. The pages use the key map at 0x47dd70. Menu_DrawPageFrame
(RVA 0x9fb0) restores keys from a separate map at 0x47dc70. Their initial
256 bytes agree, but stores to the live map must preserve the restore map.
The accepted-key map starts at 0x47de70. The action callbacks at 0x47df70
are followed by cheat strings at 0x47df88, track names at 0x47dfa8, track
pixel offsets at 0x47dfc8 and the credits and language backing at 0x47dfe8.
Menu_ApplySettings (0x4800) reads the driver names at 0x47e560.

Menu_InitConfiguration (0x4a60), Menu_ProcessPageKey (0x9610),
Menu_UpdateCheatCodes (0x9ef0), Menu_DrawPageFrame and Menu_DrawPageBackground
(0xb820) provide consumer evidence. The original HIGHLOW directory covers
five callback addresses, seven cheat names, eight track names, 317 menu
message and credit pointers and eleven driver names. Each of the 145
file-backed page-record slots that target this span points into the live key
map. The linker check verifies their mapped consumers, every byte in the
2,332-byte span including alignment, and all 348 outgoing relocations.
The absolute location of the data section still differs.

Five internal menu numeric labels changed names in the pinned object.
The identical bodies and relocation offsets identify the same original cells
for Menu_DrawNotifications, Menu_GetDeltaTime and Menu_FormatLapTime.
