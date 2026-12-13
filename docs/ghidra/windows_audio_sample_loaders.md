# Authentic Windows Audio Sample Loader Subsystem

## Executive Summary

- Target executable: `Ignition/Ignition/IGN_WIN.EXE` (SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`, image base `0x00400000`).
- Range: `RVA 0x000582B0 .. 0x00059320` (`VA 0x004582B0 .. 0x00459320`), total 3,839 bytes across 6 routines.
- Module ownership: `audio` (`decomp/src/audio.c`, `decomp/include/audio.h`).
- Subsystem responsibility: Multi-format sound sample decoding, asset directory traversal, and sample bank hierarchy population. Supports Microsoft RIFF WAVE (`.WAV`), Gravis UltraSound GUS patch (`.PAT`), FastTracker II Extended Instrument (`.XI`), and raw 8-bit PCM (`.RW8`).

## Extension & Search Constants (VA 0x004BA9B4)

```c
char g_soundExtensionGusPat[12] = "GF1PATCH110"; /* 0x004BA9B4 */
char g_soundExtensionXi[4] = ".XI";             /* 0x004BA9C0 */
char g_soundExtensionRw8[8] = ".RW8";           /* 0x004BA9C4 */
char g_soundExtensionPat[8] = ".PAT";           /* 0x004BA9CC */
char g_soundExtensionWav[8] = ".WAV";           /* 0x004BA9D4 */
char g_soundSearchAll[8] = "\\*.*";            /* 0x004BA9DC */
```

## Routine Catalog

### 1. `Audio_LoadPatSample` (`RVA 0x000582B0`, `VA 0x004582B0`, 535 bytes)
- **FPO**: `(535, 87, 4, 794)` (locals: 87 dwords = 348 bytes, regs: ebx, esi, edi, 4 args).
- **SHA-256**: `ec8a4fe87b3ce89b8165826ba3a3a2067f083bc74d7e803f1f2f30a2164c0720`.
- **Prototype**: `int32_t Audio_LoadPatSample(const char *filename, int32_t bank_index, int32_t group_index, int32_t sample_index);`
- **Semantics**:
  Loads a Gravis UltraSound GUS patch 1.10 file (`.PAT`). Verifies `"GF1PATCH110"` magic, extracts wave data size, loop start, loop end, sample rate, and 8/16-bit and sign flags. Allocates sample via `Audio_AllocSample`, reads wave data, performs unsigned-to-signed sign conversion if requested, builds volume envelope, and registers into the bank hierarchy via `Audio_StoreSample`.

### 2. `Audio_LoadXiSample` (`RVA 0x000584D0`, `VA 0x004584D0`, 461 bytes)
- **FPO**: `(461, 10, 4, 778)` (locals: 10 dwords = 40 bytes, regs: ebx, esi, edi, 4 args).
- **SHA-256**: `b828bf8bb7a1b318670fbb1d7e3bd1e98945f24f235a3ebe0f17ec898f7a38d7`.
- **Prototype**: `int32_t Audio_LoadXiSample(const char *filename, int32_t bank_index, int32_t group_index, int32_t sample_index);`
- **Semantics**:
  Loads a FastTracker II Extended Instrument sample (`.XI`). Seeks to sample header offset 0x12A, reads sample length, loop start, loop length, and 8/16-bit flags. Reads raw data and performs delta-PCM decoding (cumulative addition of 8-bit or 16-bit signed sample deltas). Builds envelope and stores sample into bank.

### 3. `Audio_LoadRawSample` (`RVA 0x000586A0`, `VA 0x004586A0`, 294 bytes)
- **FPO**: `(294, 0, 4, 775)` (0 locals, regs: ebx, esi, edi, 4 args).
- **SHA-256**: `9c1867bc2655ee824681485830513350f5f322955dc625c742c09823194156d6`.
- **Prototype**: `int32_t Audio_LoadRawSample(const char *filename, int32_t bank_index, int32_t group_index, int32_t sample_index);`
- **Semantics**:
  Loads a raw 8-bit unsigned PCM sample file (`.RW8`). Probes file length via low-level `_open` and `_filelength`, allocates sample buffer, reads PCM bytes, defaults sample rate to 22,050 Hz and bit depth to 8, builds envelope, and stores into bank.

### 4. `Audio_LoadWavSample` (`RVA 0x000587D0`, `VA 0x004587D0`, 1236 bytes)
- **FPO**: `(1236, 37, 4, 5134)` (locals: 37 dwords = 148 bytes, regs: ebx, esi, edi, ebp, 4 args).
- **SHA-256**: `1ca4881c231457b8c317fbd4724987e8cb6cbd9320598dc86443e57a0c4e2b87`.
- **Prototype**: `int32_t Audio_LoadWavSample(const char *filename, int32_t bank_index, int32_t group_index, int32_t sample_index);`
- **Semantics**:
  Loads a standard Microsoft RIFF WAVE sample (`.WAV`). Verifies `RIFF` and `WAVE` headers, iterates chunks (`fmt `, `data`, `smpl`, `fact`). Validates mono uncompressed PCM format (`format_tag == 1 && channels == 1`). Reads wave data, extracts loop points from `smpl` chunk if present, performs sign conversion for 8-bit unsigned PCM, builds envelope, and stores sample.

### 5. `Audio_LoadSampleGroup` (`RVA 0x00058E00`, `VA 0x00458E00`, 832 bytes)
- **FPO**: `(832, 142, 3, 5146)` (locals: 142 dwords = 568 bytes, regs: ebx, esi, edi, ebp, 3 args).
- **SHA-256**: `71a02956737f12f0658f713c7f8dce6a6ba73e7356edf34d4efef80d1bd4bba4`.
- **Prototype**: `int32_t Audio_LoadSampleGroup(const char *dir_path, int32_t bank_index, int32_t group_index);`
- **Semantics**:
  Loads all sound samples belonging to a specific group within a bank. Clears any existing samples via `Audio_FreeSampleBankGroup`. Traverses `dir_path` with `_findfirst` / `_findnext`, parses numeric sample indices from filenames, and dispatches to format loaders based on extension (`.WAV`, `.PAT`, `.RW8`, `.XI`).

### 6. `Audio_LoadSampleBank` (`RVA 0x00059140`, `VA 0x00459140`, 481 bytes)
- **FPO**: `(481, 137, 2, 5146)` (locals: 137 dwords = 548 bytes, regs: ebx, esi, edi, ebp, 2 args).
- **SHA-256**: `85b40b330460d4ae00783e470be3e6407edc119f4625a797c0448f32c755c0f4`.
- **Prototype**: `int32_t Audio_LoadSampleBank(const char *base_dir, int32_t bank_index);`
- **Semantics**:
  Top-level sound bank loader called during resource initialization. Validates `bank_index in [0..7]`, clears bank via `Audio_FreeSampleBank`, scans `base_dir` for numeric group subdirectories, and calls `Audio_LoadSampleGroup` for each discovered group.
