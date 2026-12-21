# Windows Menu: Menu_Shutdown (0x004038F0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x004038F0`
- **Relative Virtual Address (RVA)**: `0x38F0`
- **Byte Size**: `527` bytes
- **FPO Record**: `(527, 0, 0, 257)` -> 527 bytes, 0 locals, 0 parameters (`int32_t Menu_Shutdown(void)`), frame type FPO (1 register saved: `esi`)
- **SHA-256 Digest**: `c213416148262b3146507cf1e079e0a164c40a5ee514c00476f2a2015343c950`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_Shutdown` is the complete menu teardown and resource release routine. It is called when exiting the interactive menu system (such as launching into a race or terminating the game state). It coordinates the graceful shutdown of audio subsystems, restores the native default color palette, frees 3D scene geometry and vehicle sprites, destroys all menu sprite handles, frees all dynamically allocated menu buffers and lookup tables, and returns `1`.

### Operation Flow

1. **Audio & Subsystem Teardown**:
   - `Audio_SilenceOutputThunk()` (`0x00457910`): Silences software mixer and DirectSound audio channels.
   - `Audio_StopCD()` (`0x00457FC0`): Stops background CD audio playback.
   - `Gfx_SetPaletteNative(g_gamePaletteBuffer)` (`0x00456C40`): Re-applies the authentic zeroed palette buffer at `0x00553470`.
   - `Menu_DestroyVehicleSprites()` (`0x00410D20`): Frees vehicle sprite table (`0x004C4CB0`..`0x004C4E40`) and associated storage (`0x004C5108`).
   - `Audio_ShutdownSoundSystem()` (`0x004578D0`): Shuts down sound driver and mixer voice resources.
   - Sets `g_menuAudioEnabled = 0` (`0x004BE874`).
   - `Menu_DestroyPool()` (`0x00410920`): Shuts down auxiliary state buffer (`0x0063A300`).
   - `Lisa_FreeEngineMemory()` (`0x00446C30`): Releases Lisa 3D rasterizer engine memory structures.

2. **Single Sprite Handle Destruction**:
   Destroys active non-zero sprite handles via `Gfx_HandleOpDispatch(NULL, handle)` (`0x00456D40`):
   - `g_menuCarBannerSpriteHandle` (`0x004BE848`)
   - `g_menuTrackPreviewSpriteHandle` (`0x004BF55C`)
   - `g_menuSpriteHandleLogo` (`0x004BF558`)
   - `g_menuSpriteHandleSecondary` (`0x004BE824`)
   - `g_menuSpriteHandleTertiary` (`0x004BE844`)
   - `g_menuSpriteHandlePrimary` (`0x004BE800`)

3. **Array Sprite Handle Destruction**:
   - Iterates through 5-element handle array (`0x004BE618`..`0x004BE62C`):
     `g_menuLanguageFlagHandle0`, `g_menuLanguageFlagHandle1`, `g_menuLanguageFlagHandle2`, `g_menuLanguageFlagHandle3`, `g_menuLanguageFlagHandle4`.
     If non-zero, calls `Gfx_HandleOpDispatch(NULL, handle)`.
   - Iterates through 12-element handle array `g_menuSpriteArray[0..11]` (`0x004BE7D0`..`0x004BE800`).
     If non-zero, calls `Gfx_HandleOpDispatch(NULL, handle)`.

4. **Buffer & Lookup Table Heap Deallocation**:
   Calls `Crt_Delete` at VA `0x4694c0` for 20 menu buffer pointers.
   - `g_menuPaletteData` (`0x004BEB38`)
   - `g_menuPaletteBufferPrimary` (`0x004BE580`)
   - `g_menuPaletteBufferSecondary` (`0x004BE720`)
   - `g_menuFrameBuffer` (`0x004BE840`)
   - `g_menuBackdropPixelBuffer` (`0x004BE81C`)
   - `g_menuPageBackgroundBuffer` (`0x004BE8B8`)
   - `g_menuPalette` (`0x004BE614`)
   - `g_menuScriptModelsBuffer` (`0x004BE5F8`)
   - `g_menuLoadedFileBuffer` (`0x004BE630`)
   - `g_menuTexturePagesRawBuffer` (`0x004BE898`)
   - `g_menuSceneScratchBuffer` (`0x004BE804`)
   - `g_menuCarPlacementsBuffer` (`0x004BE604`)
   - `g_menuCarMeshBuffer` (`0x004BE5F4`)
   - `g_menuCarTextureRawBuffer` (`0x004BE658`)
   - `g_menuCarsPic` (`0x004BE84C`)
   - `g_menuTrackSprPic` (`0x004BE820`)
   - `g_menuLogoPic` (`0x004BEB48`)
   - `g_menuCarSelPic` (`0x004BF560`)
   - `g_menuFlagsPic` (`0x004BE8A8`)
   - `g_menuTabRawBuffer` (`0x004BE870`)

5. **Return**:
   Returns `1` (`mov eax, 1` / `pop esi` / `ret`).

## Byte-matching reconstruction

Ghidra inspection covered all 158 instructions in the complete menu owner.
The original game-state dispatcher calls this routine at VA `0x41733d`. Each
handle is read once before its null check.

The typed declarations use the existing loader-zero contribution. The
original HIGHLOW operand sites identify 13 labels over 112 bytes. The
complete spans are within the virtual tail of writable `.data` and
contain no base-relocation writes.

| Declaration | Original VA | Original instruction VA | Span |
| --- | --- | --- | --- |
| `g_menuCarBannerSpriteHandle` | `0x4be848` | `0x403926` | 4 |
| `g_menuTrackPreviewSpriteHandle` | `0x4bf55c` | `0x40393a` | 4 |
| `g_menuSpriteHandleLogo` | `0x4bf558` | `0x40394e` | 4 |
| `g_menuSpriteHandleSecondary` | `0x4be824` | `0x403962` | 4 |
| `g_menuSpriteHandleTertiary` | `0x4be844` | `0x403976` | 4 |
| `g_menuSpriteHandlePrimary` | `0x4be800` | `0x40398a` | 4 |
| `g_menuFlagHandles` | `0x4be618` | `0x40399e`, `0x4039b7` | 20 |
| `g_menuSpriteArray` | `0x4be7d0` | `0x4039bf`, `0x4039d8` | 48 |
| `g_menuCarsPic` | `0x4be84c` | `0x403aa4` | 4 |
| `g_menuTrackSprPic` | `0x4be820` | `0x403ab2` | 4 |
| `g_menuLogoPic` | `0x4beb48` | `0x403ac0` | 4 |
| `g_menuCarSelPic` | `0x4bf560` | `0x403ace` | 4 |
| `g_menuFlagsPic` | `0x4be8a8` | `0x403adc` | 4 |

Both array bounds are one-past-end relocations. VC++ 4.2 emits the same
527-byte function from indexed and pointer-loop C trials. Its native
FPO contribution describes a one-byte prologue and one saved register.
The next entry at RVA `0x3b00` follows one `INT3` padding byte.

The revised owner renumbers eight private floating-point constants.
Their consuming operands and complete compiled initializers identify the
following original addresses.

| VC++ 4.2 symbol | Original VA |
| --- | --- |
| `$T28449` | `0x479110` |
| `$T28451` | `0x479128` |
| `$T28450` | `0x479140` |
| `$T28636` | `0x479278` |
| `$T28637` | `0x479280` |
| `$T28586` | `0x4793a8` |
| `$T28587` | `0x4793c0` |
| `$T28497` | `0x479200` |
