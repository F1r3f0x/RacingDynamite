# Shared writable string format

At VA 0x4920E8 the Windows executable contains the three bytes for the percent-s format followed by one observed zero. The preceding key-option label block ends at this address. The next language caption begins at 0x4920EC. Every HIGHLOW fixup pointing into these four bytes names their first byte. All 43 instructions are immediate pushes in 12 complete game functions.

| Reader | Original RVA | Pushes |
|---|---:|---:|
| Menu_DrawPageFrame | 0x9FB0 | 1 |
| Menu_NetworkLobbyTick | 0xCEC0 | 3 |
| Menu_SyncMultiplayerTransition | 0xD200 | 1 |
| Race_DrawLoadingScreen | 0x18650 | 2 |
| Race_LoadSavedSettings | 0x19260 | 1 |
| Race_SetupAiOpponents | 0x196A0 | 1 |
| Race_LoadGhostData | 0x20240 | 1 |
| Race_SaveGhostAndStandings | 0x222B0 | 1 |
| Race_DrawPauseMenu | 0x383B0 | 2 |
| Race_UpdateResultsUi | 0x38A60 | 27 |
| Race_AddNotification | 0x41170 | 1 |
| Log_Printf | 0x5B5C0 | 2 |

Log_Printf already owned the named format in the reconstruction. Its C definition is now a writable three-byte array in the next ordered menu data contribution. The existing readers use its address directly, with no pointer cell. The source declaration does not extend into the following observed zero. Separate readonly and pooled writable copies previously supplied the consumers. The waiting-message dispatcher passes its translated message as the runtime format and contributes no reference to this address.

The original section permissions, FPO extents, instruction sites, caller contexts and surrounding bytes were checked against the authenticated executable. The Ghidra read set has SHA-256 `69d520be27bfdac021ce1ed298ef9d5e033b27defa1ec4998198b20e78d853fc`. The production checker scans all HIGHLOW fixups, checks the opcode and FPO ownership of each push, verifies the per-reader counts and enforces the shared writable VA. It also checks the following zero and rejects a duplicate pooled public.

The complete-unit controls tested a common header, a declaration in the existing owner, function-scope declarations, and a known three-element array extent. Changing declaration visibility in the race owner could alter register selection, unrelated function lengths or frame records. Declaring the dependency in the first pause-menu consumer and at file scope for the following consumers retained every complete body. The ghost loader's declaration belongs to its mode-two block. The menu and remaining readers keep their existing declaration sites. The compiler conditions for all seven affected source files stay fixed.

Thirty-one private numeric spellings and seven local switch-table relocations change in the menu and race units. Each numeric binding was qualified from its complete readonly section, section-relative offset, original HIGHLOW operands, instruction width and initialized bytes. Each switch target retains its section-relative address and identical complete code. Earlier spellings that the compiler reuses are interpreted in the context of their original snapshot. The CDP numeric proof and race private-data check use the newly qualified spellings. The original addresses and numeric values are preserved.

Two independent placement hypotheses for the following language caption put its start at 0x4920F0. This also occurred when the format and caption shared the same COFF contribution. Local structure-packing controls did not recover the four-byte spacing. The caption retains its previously verified 32-byte aggregate. Its absolute placement remains open.
