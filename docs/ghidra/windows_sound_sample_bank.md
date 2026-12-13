# Windows Sound Sample Bank, Voice Handle, and Sound Request Cluster

## Target Binary
- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Image Base**: `0x00400000`
- **Module**: `audio` (`decomp/src/audio.c`, `decomp/include/audio.h`)

---

## Routine Inventory

| Symbol | RVA | VA | Size | Routine SHA-256 | ABI |
|---|---|---|---|---|---|
| `Audio_InitSoundRequest` | `0x57980` | `0x00457980` | 39 B | `5fbc89d1e29b7c4ef6ec5ae0da468bacf4efb06903dfd2967cbd6882e15be88c` | `cdecl` |
| `Audio_ResolveVoiceHandle` | `0x57aa0` | `0x00457AA0` | 58 B | `d6649c02e230173285a7353f6c16b5c4ddc7920ad90fe3bc166c5dc2f8f1eda9` | `cdecl` |
| `Audio_SetMasterVolume` | `0x57ae0` | `0x00457AE0` | 40 B | `7e8c6b075e695c1e8349e414a24080bf6259e73002aeee48cde5f34fb542e19d` | `cdecl` |
| `Audio_ComputeReciprocal32` | `0x58240` | `0x00458240` | 18 B | `d8eee9bc4e5497d3cd1d69cec6a12fe3c6c1f452319e1579eee4f6c96ca177f4` | `cdecl` |
| `Audio_InitSampleBanks` | `0x58260` | `0x00458260` | 22 B | `dea168f3a02199324a7736538fce3604780639b01dada574028a7c779ac6d8de` | `cdecl` |
| `Audio_FreeAllSampleBanks` | `0x58280` | `0x00458280` | 38 B | `b2447994cd36d623dd1379dad3d6075bb85afd474ec4f71c23e445b823c51ef6` | `cdecl` |
| `Audio_FreeSampleBank` | `0x58cb0` | `0x00458CB0` | 97 B | `ce55ea88a4520d1af656391757be0fbdc551b4775040d079adf06d96a944d1d9` | `cdecl` |
| `Audio_FreeSampleBankGroup` | `0x58d20` | `0x00458D20` | 89 B | `73380b5a6169c370d963376b9cc209fcc4b979ad974bbe86374ef10c35085837` | `cdecl` |
| `Audio_FreeSampleEntry` | `0x58d80` | `0x00458D80` | 113 B | `280cd203576590f3e6ad353c8646afa8a3b169ffc811364b0767147c53374c78` | `cdecl` |
| `Audio_GetSample` | `0x59330` | `0x00459330` | 40 B | `fe58957821100167bed56b013c8c03214e291cc2dc4ccace9ea121583d674681` | `cdecl` |
| `Audio_AllocSample` | `0x59360` | `0x00459360` | 29 B | `b9d5525217d1748276d01a3810fe06c3a7e6c2e4f36f403267ad821732611005` | `cdecl` |
| `Audio_StoreSample` | `0x59380` | `0x00459380` | 107 B | `19ec550fba5d23ceb7b04d788560d9430f8723fe02687deab0ecd9fa21473cb1` | `cdecl` |
| `Audio_InitOrResetSampleBank` | `0x593f0` | `0x004593F0` | 93 B | `e6f273509568e49ee850d43453eb743bc308e3da022d713c9b854c486e1ee210` | `cdecl` |
| `Audio_InitOrResetSampleGroup` | `0x59450` | `0x00459450` | 115 B | `a95b4752a47c6a8339b8a5acc7025778276af6fd19be76e204e248b03b74bf36` | `cdecl` |
| `Audio_FreeSampleGroup` | `0x594d0` | `0x004594D0` | 53 B | `37133490a229fe1b88ccbf7066df6314fe38476029f7575eb34edac7e1a876e7` | `cdecl` |
| `Audio_FreeSample` | `0x59510` | `0x00459510` | 19 B | `963494d4a3efe18cecfcd9e85e9892cb22f1e83f358930555e9acd36658a5575` | `cdecl` |
| `Audio_ConvertSampleSign` | `0x59530` | `0x00459530` | 74 B | `bcbda7c1d23d84325d9a96d5117052cc6c906df5aa4e68755bb84c6a6d9223e3` | `cdecl` |
| `Audio_BuildSampleEnvelope` | `0x59580` | `0x00459580` | 288 B | `f434ed34b4d62e6a8b2e2b1bf23172fdc858d0020ff0fba5e351ebcc2460af76` | `cdecl` |

---

## Data Structures and Global State

### `SoundRequest` (`32` bytes / `0x20` bytes)
- `+0x00`: `int32_t bank_index`
- `+0x04`: `int32_t group_index`
- `+0x08`: `int32_t sample_index`
- `+0x0C`: `int32_t pan`
- `+0x10`: `int32_t volume` (initialized to `0x10000` by `Audio_InitSoundRequest`)
- `+0x14`: `int32_t frequency`
- `+0x18`: `int32_t loop_mode`
- `+0x1C`: `int32_t loop_count`

### `SoundVoice` (`36` bytes / `0x24` bytes)
- `+0x00`: `struct SoundSample *sample`
- `+0x04`: `int32_t position_int`
- `+0x08`: `uint32_t position_frac`
- `+0x0C`: `int32_t volume`
- `+0x10`: `int32_t frequency`
- `+0x14`: `int32_t pan`
- `+0x18`: `int32_t loop_mode`
- `+0x1C`: `int32_t loop_count`
- `+0x20`: `struct SoundVoice *next_active`

### `SoundSample` (`96`-byte header / `0x60` bytes followed by PCM payload)
- `+0x00`: `uint8_t *data` (points to `(uint8_t *)sample + 0x60`)
- `+0x04`: `int32_t length` (sample count)
- `+0x08`: `int32_t flags` (zeroed by `Audio_AllocSample`)
- `+0x0C`: `int32_t reserved_0c`
- `+0x10..+0x4F`: `uint8_t envelope[64]`
- `+0x50`: `int32_t bits_per_sample` (`8` or `16`)
- `+0x54`: `int32_t sample_rate`
- `+0x58`: `uint32_t chunk_reciprocal`
- `+0x5C`: `int32_t envelope_shift`

### Globals
- `g_soundInitialized` (VA `0x004BA7A4`, `int32_t`, initialized to `-1` in `.data`): sound subsystem active state (`-1` = uninitialized).
- `g_soundDisabled` (VA `0x0050ED40`, `int32_t`): sound disabled flag (`1` = disabled).
- `g_voiceGenerationIds` (VA `0x0050ED48`, `int16_t[256]`): 16-bit generation counters per voice slot.
- `g_soundSampleBanks` (VA `0x0050F528`, `SoundSample ***[8]`): 8-entry top-level table of sound sample banks; each bank holds 128 (`0x80`) group pointers, and each group holds 16 (`0x10`) `SoundSample *` pointers.
- `g_soundVoices` (VA `0x0063CAA4`, `SoundVoice[256]`): 256-entry voice state array (`256 * 36 = 0x2400` bytes).
- `g_soundMasterVolume` (VA `0x0063F2A8`, `int32_t`): master sound volume (`0 .. 0x10000`).

---

## Behavioral Specifications

1. **`Audio_InitSoundRequest` (`0x00457980`)**:
   - Zeros `bank_index`, `group_index`, `sample_index`, `pan`, `frequency`, `loop_mode`, and `loop_count` of the `SoundRequest` struct, sets `volume = 0x10000`, and returns `1`.

2. **`Audio_ResolveVoiceHandle` (`0x00457AA0`)**:
   - Returns `NULL` if `handle == 0`, `g_soundDisabled == 1`, or `g_soundInitialized == -1`.
   - Extracts `slot = handle >> 16`. Checks `g_voiceGenerationIds[slot] == (int16_t)handle`; if equal, returns `&g_soundVoices[slot]`, otherwise `NULL`.

3. **`Audio_SetMasterVolume` (`0x00457AE0`)**:
   - If `volume < 0 || volume > 0x10000 || g_soundDisabled == 1`, returns `0`.
   - Otherwise writes `g_soundMasterVolume = volume` and returns `1`.

4. **`Audio_ComputeReciprocal32` (`0x00458240`)**:
   - Executes two 32-bit unsigned divisions (`EDX:EAX = 0:1 / divisor`, then `EDX:EAX = (1 % divisor):0 / divisor`), computing `0` when `divisor == 1` and `(uint32_t)(0x100000000ULL / divisor)` when `divisor > 1`.

5. **`Audio_InitSampleBanks` (`0x00458260`)**:
   - Zeros all 8 entries of `g_soundSampleBanks` (`0x0050F528`) and returns `g_soundSampleBanks`.

6. **`Audio_FreeAllSampleBanks` (`0x00458280`)**:
   - Iterates `i = 0..7`; if `g_soundSampleBanks[i] != NULL`, calls `Audio_FreeSampleBank(i)`. Returns `1`.

7. **`Audio_FreeSampleBank` (`0x00458CB0`)**:
   - Validates `0 <= bank_index <= 7` and `g_soundSampleBanks[bank_index] != NULL` (returning `0` otherwise).
   - Iterates `0..127` freeing any non-null group via `Audio_FreeSampleGroup`, frees the bank table via `free`, clears `g_soundSampleBanks[bank_index] = NULL`, and returns `1`.

8. **`Audio_FreeSampleBankGroup` (`0x00458D20`)**:
   - Validates `0 <= bank_index <= 7`, `0 <= group_index <= 127`, `g_soundSampleBanks[bank_index] != NULL`, and `bank[group_index] != NULL`.
   - Calls `Audio_FreeSampleGroup(bank[group_index])`; if non-zero, clears `bank[group_index] = NULL` and returns `1`, else `0`.

9. **`Audio_FreeSampleEntry` (`0x00458D80`)**:
   - Validates `0 <= bank_index <= 7`, `0 <= group_index <= 127`, `0 <= sample_index <= 15`, and non-null bank/group/sample pointers.
   - Calls `Audio_FreeSample(sample)`; if non-zero, clears `group[sample_index] = NULL` and returns `1`, else `0`.

10. **`Audio_GetSample` (`0x00459330`)**:
    - Looks up `bank = g_soundSampleBanks[bank_index]` and `group = bank[group_index]`, returning `NULL` if either is `NULL`, or `group[sample_index]` otherwise.

11. **`Audio_AllocSample` (`0x00459360`)**:
    - Allocates `data_bytes + 0x60` bytes via `malloc` (`0x00469400`), initializes `sample->data = (uint8_t *)sample + 0x60` and `sample->flags = 0`, and returns `sample`.

12. **`Audio_StoreSample` (`0x00459380`)**:
    - Lazily initializes `g_soundSampleBanks[bank_index]` via `Audio_InitOrResetSampleBank` if `NULL`, lazily initializes `bank[group_index]` via `Audio_InitOrResetSampleGroup` if `NULL`, frees any existing `group[sample_index]` via `Audio_FreeSample`, stores `group[sample_index] = sample`, and returns `1`.

13. **`Audio_InitOrResetSampleBank` (`0x004593F0`)**:
    - If `g_soundSampleBanks[bank_index] == NULL`, allocates `0x200` bytes (128 group pointers) via `malloc` (returning `0` on failure). Otherwise iterates `0..127` freeing non-null groups via `Audio_FreeSampleGroup`.
    - Zeros all 128 group pointers (`0x200` bytes) and returns `1`.

14. **`Audio_InitOrResetSampleGroup` (`0x00459450`)**:
    - Lazily initializes `g_soundSampleBanks[bank_index]` via `Audio_InitOrResetSampleBank` if `NULL`.
    - If `bank[group_index] == NULL`, allocates `0x40` bytes (16 sample pointers) via `malloc` (returning `0` on failure). Otherwise iterates 128 (`0x80`) entries (authentic original copy-paste loop count on a 16-entry group table) freeing non-null entries via `Audio_FreeSample`.
    - Zeros 16 sample pointers (`0x40` bytes) and returns `1`.

15. **`Audio_FreeSampleGroup` (`0x004594D0`)**:
    - Iterates 16 (`0x10`) entries of `group`, freeing any non-null sample via `Audio_FreeSample`, frees `group` via `free`, and returns `1`.

16. **`Audio_FreeSample` (`0x00459510`)**:
    - Calls `free(sample)` (`0x004693B0`) and returns `1`.

17. **`Audio_ConvertSampleSign` (`0x00459530`)**:
    - If `sample->bits_per_sample == 8`, XORs `sample->length` bytes at `sample->data` with `0x80` and returns `1`.
    - If `sample->bits_per_sample == 16`, XORs `sample->length` 16-bit words at `sample->data` with `0x8000` and returns `1`.
    - Otherwise returns `0`.

18. **`Audio_BuildSampleEnvelope` (`0x00459580`)**:
    - Computes `chunk_len = (sample->length - 1) / 64` and stores `sample->chunk_reciprocal = Audio_ComputeReciprocal32((uint32_t)chunk_len)`.
    - Computes 64 per-chunk average first-difference magnitudes (`(sum << 8) / chunk_len` for 8-bit signed PCM, `sum / chunk_len` for 16-bit signed PCM).
    - Normalizes the 64 values into `0..255` by right-shifting until `max_val <= 255`, stores `sample->envelope_shift = 8 - shift`, populates `sample->envelope[0..63]`, and returns `1`.
