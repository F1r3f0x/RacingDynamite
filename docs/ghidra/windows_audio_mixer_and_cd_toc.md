# Windows CD Status/TOC, Voice Pool Allocation/Sorting, and Software Mixer Initialization Cluster

## Target Binary
- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Image Base**: `0x00400000`
- **Module**: `audio` (`decomp/src/audio.c`, `decomp/include/audio.h`)

---

## Routine Inventory

| Symbol | RVA | VA | Size | Routine SHA-256 | ABI |
|---|---|---|---|---|---|
| `Audio_PlaySoundRequest` | `0x579b0` | `0x004579B0` | 238 B | `8547b979d942f873924324d4c5d7c751f7013c985b0a93681e3abb6c61322535` | `cdecl` |
| `Audio_CheckCDMediaPresent` | `0x57b50` | `0x00457B50` | 402 B | `4260f99777b6f4652765029504a2f689b361d9519822e78def5d45518099baea` | `cdecl` |
| `Audio_InitCDTracks` | `0x57da0` | `0x00457DA0` | 267 B | `5f692f3d932577a4adca815bc29bad8cb9381220011908f2b3d958891da7329e` | `cdecl` |
| `Audio_AdvanceVoiceCursor` | `0x65d90` | `0x00465D90` | 43 B | `148777878078db119c8471eb17f57a3abf2b5b41550bb82934d9bdd7267caa5a` | `cdecl` |
| `Audio_MulHighU32` | `0x65dc0` | `0x00465DC0` | 15 B | `685e30da5d42aca759c963b9d861b896819d5a1b2ecae2913a3b3946cd6c5555` | `cdecl` |
| `Audio_InitMixerBuffers` | `0x65df0` | `0x00465DF0` | 293 B | `c36b96a3207b6342f14e2df65cc364bc9e8f5f9c59c4a7d9499310312397060a` | `cdecl` |
| `Audio_FreeMixerBuffers` | `0x65fa0` | `0x00465FA0` | 34 B | `0fffca523a4b8fcdedf08f01bb2b7338adbc001d96d92fa939cc9b710c2ad082` | `cdecl` |
| `Audio_InitVoicePool` | `0x65fd0` | `0x00465FD0` | 88 B | `21ebc1a922c93959c82465feff242c583eec4de5fc62300fed90777c76b6f242` | `cdecl` |
| `Audio_BuildMixerVolumeTable` | `0x66030` | `0x00466030` | 106 B | `5589f3fb22052fdad03ad9befd7f15906ddb46687032ced6387f6a0362d3b61c` | `cdecl` |
| `Audio_ClearMixerScratchBuffers` | `0x660a0` | `0x004660A0` | 166 B | `a79bff3049045883b2b9a738067a92d1565bda20c6cf503755f609a41b2a78e6` | `cdecl` |
| `Audio_ReclaimFinishedVoices` | `0x67120` | `0x00467120` | 85 B | `9e11193cb313485362e5dfc2b14faf484c9cf6a2913ee69f922fe8393fb49299` | `cdecl` |
| `Audio_SortVoicesByPriority` | `0x67240` | `0x00467240` | 390 B | `3f69eda533c0053be4016d8eb697e77896773c019082c84ae99a4aa513e679d5` | `cdecl` |

---

## Data Structures and Global State

### `SoundVoicePool` (`10,252` bytes / `0x280C` bytes at `VA 0x0063CAA0`)
- `+0x0000` (`VA 0x0063CAA0`): `SoundVoice *active_head` (`g_activeVoiceHead`)
- `+0x0004` (`VA 0x0063CAA4`): `SoundVoice voices[256]` (`g_soundVoices`)
- `+0x2404` (`VA 0x0063EEA4`): `SoundVoice *free_stack[256]` (`g_freeVoiceStack`)
- `+0x2804` (`VA 0x0063F2A4`): `int32_t free_count` (`g_freeVoiceCount`)
- `+0x2808` (`VA 0x0063F2A8`): `int32_t master_volume` (`g_soundMasterVolume`)

### CD Status & TOC Globals
- `g_cdLastLengthRaw` (`VA 0x004BA7B4`, `int32_t`)
- `g_cdTrackPosCommandA` (`VA 0x004BA7B8`, `char[36] = "status cdaudio position track XXX"`)
- `g_cdTrackPosCommandB` (`VA 0x004BA800`, `char[36] = "status cdaudio position track XXX"`)
- `g_cdAudioMediaPresent` (`VA 0x0050EF4C`, `int32_t`)
- `g_cdDiscChanged` (`VA 0x0050EF50`, `int32_t`)
- `g_cdCurrentFrame` (`VA 0x0050EF54`, `int32_t`)
- `g_cdTrackElapsedFrames` (`VA 0x0050EF58`, `int32_t`)
- `g_cdCurrentTrack` (`VA 0x0050EF5C`, `int32_t`)
- `g_cdIsPlaying` (`VA 0x0050EF60`, `int32_t`)
- `g_cdTrackElapsedMinutes` (`VA 0x0050EF64`, `uint8_t`)
- `g_cdTrackElapsedSeconds` (`VA 0x0050EF65`, `uint8_t`)
- `g_cdTrackElapsedFramePart` (`VA 0x0050EF66`, `uint8_t`)
- `g_cdTotalMinutes` (`VA 0x0050EF67`, `uint8_t`)
- `g_cdTotalSeconds` (`VA 0x0050EF68`, `uint8_t`)
- `g_cdTotalFramePart` (`VA 0x0050EF69`, `uint8_t`)

### Software Mixer Configuration and Scratch Buffers (`VA 0x005203D0..0x00520414`, `VA 0x0063C670..0x0063C684`)
- `g_mixerRightClearFlag` (`VA 0x005203D0`, `int32_t`)
- `g_mixerSamplesPerTick` (`VA 0x005203D4`, `int32_t`)
- `g_mixerChannels` (`VA 0x005203D8`, `int32_t`)
- `g_mixerMonoOrLeftBuffer` (`VA 0x005203DC`, `int16_t *`)
- `g_mixerSurroundBuffer` (`VA 0x005203E0`, `int16_t *`)
- `g_mixerVolumeTableRaw` (`VA 0x005203E4`, `void *`)
- `g_mixerStepDivisor` (`VA 0x005203E8`, `int32_t`)
- `g_mixerSurroundClearFlag` (`VA 0x005203EC`, `int32_t`)
- `g_mixerFormatFlags` (`VA 0x005203F0`, `uint8_t`)
- `g_mixerMaxVoices` (`VA 0x005203F4`, `int32_t`)
- `g_mixerVolumeTable` (`VA 0x005203F8`, `int16_t *`)
- `g_mixerSampleRate` (`VA 0x005203FC`, `int32_t`)
- `g_mixerMasterVolume` (`VA 0x00520400`, `int32_t`)
- `g_mixerOutputBufferBytes` (`VA 0x00520404`, `int32_t`)
- `g_mixerBitsPerSample` (`VA 0x00520408`, `int32_t`)
- `g_mixerScratchRaw` (`VA 0x0052040C`, `void *`)
- `g_mixerLeftClearFlag` (`VA 0x00520410`, `int32_t`)
- `g_mixerRightBuffer` (`VA 0x00520414`, `int16_t *`)
- `g_mixerConfigMaxVoices` (`VA 0x0063C670`, `int16_t`)
- `g_mixerConfigChannels` (`VA 0x0063C672`, `int16_t`)
- `g_mixerConfigSampleRate` (`VA 0x0063C674`, `int32_t`)
- `g_mixerConfigBitsPerSample` (`VA 0x0063C678`, `int32_t`)
- `g_mixerConfigFlags` (`VA 0x0063C67C`, `int32_t`)
- `g_mixerConfigSamplesPerTick` (`VA 0x0063C680`, `int32_t`)
- `g_mixerConfigOutputBufferBytes` (`VA 0x0063C684`, `int32_t`)

---

## Behavioral Specifications

1. **`Audio_PlaySoundRequest` (`0x004579B0`)**:
   - Returns `0` if `g_soundInitialized == -1` or `g_soundDisabled == 1`.
   - Resolves `sample = Audio_GetSample(req->bank_index, req->group_index, req->sample_index)`; returns `0` if `NULL` or `g_freeVoiceCount == 0`.
   - Pops a free `SoundVoice` from `g_freeVoiceStack[--g_freeVoiceCount]`, initializes its playback cursor (`0, 0`), volume, frequency (defaulting to `sample->sample_rate` when `req->frequency == 0` and clamping to `<= 0x27100`), pan, loop mode, and loop count, prepends it to `g_activeVoiceHead`, increments `g_voiceGenerationIds[slot]` (skipping `0`), and returns `((int32_t)slot << 16) + (int32_t)g_voiceGenerationIds[slot]`.

2. **`Audio_CheckCDMediaPresent` (`0x00457B50`)**:
   - Queries `"status cdaudio media present"` via `mciSendStringA`; sets `g_cdAudioMediaPresent = 0` and returns `0` on error, or `1` on success.
   - Queries `"status cdaudio length"`, updates `g_cdDiscChanged` and `g_cdLastLengthRaw`.
   - Queries `"status cdaudio position"`, updates `g_cdCurrentFrame` and packed MSF bytes `g_cdTotalMinutes`, `g_cdTotalSeconds`, `g_cdTotalFramePart`.
   - Queries `"status cdaudio current track"`, updates `g_cdCurrentTrack` and `g_cdIsPlaying = Audio_IsCDPlaying()`.
   - Formats `g_cdCurrentTrack` into `g_cdTrackPosCommandA + 30`, queries track start position, and computes `g_cdTrackElapsedFrames` and elapsed MSF bytes (`g_cdTrackElapsedMinutes`, `g_cdTrackElapsedSeconds`, `g_cdTrackElapsedFramePart`).

3. **`Audio_InitCDTracks` (`0x00457DA0`)**:
   - Queries `"status cdaudio number of tracks"` and `"status cdaudio length"`, then iterates `track = 1 .. g_cdTrackCount` querying `"status cdaudio position track <track>"` into `g_cdTrackStartFrames[track]`.
   - Computes sentinel `g_cdTrackStartFrames[g_cdTrackCount + 1] = g_cdTrackStartFrames[0] + g_cdTrackLengths[0]`, computes per-track lengths `g_cdTrackLengths[i] = g_cdTrackStartFrames[i + 1] - g_cdTrackStartFrames[i]`, copies `g_cdTrackStartFrames[0] = g_cdTrackStartFrames[1]`, and returns `1`.

4. **`Audio_AdvanceVoiceCursor` (`0x00465D90`)**:
   - Advances a 64-bit fixed-point voice playback cursor `(*pos_int, *pos_frac)` by `((frequency << 8) << 32) / divisor` with the fractional increment masked by `0xFFFFFFF0U`.

5. **`Audio_MulHighU32` (`0x00465DC0`)**:
   - Returns the upper 32 bits of the unsigned 64-bit product `a * b`.

6. **`Audio_InitMixerBuffers` (`0x00465DF0`)**:
   - Validates `2 <= g_mixerConfigMaxVoices <= 256`, copies configuration parameters to active mixer globals, computes `g_mixerStepDivisor = (g_mixerConfigSampleRate << 8) / g_mixerConfigSamplesPerTick`, allocates `0x10200` bytes for the 512-byte-aligned 128x256 volume lookup table (`g_mixerVolumeTable`), populates it via `Audio_BuildMixerVolumeTable(0x20000 / g_mixerMaxVoices)`, allocates `6 * g_mixerSamplesPerTick` bytes for the three 16-bit scratch buffers (`g_mixerMonoOrLeftBuffer`, `g_mixerRightBuffer`, `g_mixerSurroundBuffer`), clears the three buffer-clean flags, and returns `1`.

7. **`Audio_FreeMixerBuffers` (`0x00465FA0`)**:
   - Frees `g_mixerScratchRaw` and `g_mixerVolumeTableRaw` and returns `1`.

8. **`Audio_InitVoicePool` (`0x00465FD0`)**:
   - Initializes a `SoundVoicePool` record (`active_head = NULL`, `free_stack[0..255]` pointing to `voices[0..255]`, `free_count = 256`, `master_volume = 0x10000`) and zeros fields `+0x04..+0x1C` of all 256 voice entries.

9. **`Audio_BuildMixerVolumeTable` (`0x00466030`)**:
   - Populates the 128-row by 256-entry signed 16-bit volume lookup table at `g_mixerVolumeTable` (`0..127` positive ramp followed by `-128..-1` negative ramp for each volume level).

10. **`Audio_ClearMixerScratchBuffers` (`0x004660A0`)**:
    - Lazily zeros each of the three 16-bit channel scratch buffers (`g_mixerMonoOrLeftBuffer`, `g_mixerRightBuffer`, `g_mixerSurroundBuffer`, each `g_mixerSamplesPerTick` words) if its corresponding clear flag (`g_mixerLeftClearFlag`, `g_mixerRightClearFlag`, `g_mixerSurroundClearFlag`) is `0`, setting each flag to `1`.

11. **`Audio_ReclaimFinishedVoices` (`0x00467120`)**:
    - Walks `pool->active_head`, unlinking any voice with `frequency == 0` and `loop_count != 1` and pushing it back onto `pool->free_stack[pool->free_count++]`. Returns `1`.

12. **`Audio_SortVoicesByPriority` (`0x00467240`)**:
    - Walks `pool->active_head`, computing a priority score for each active voice from its current envelope sample (`Audio_MulHighU32(voice->position_int, sample->chunk_reciprocal)`), `envelope_shift`, `frequency`, `volume`, and `loop_mode`.
    - When active voice count exceeds `g_mixerMaxVoices`, partitions the linked list so the `g_mixerMaxVoices` highest-scoring voices appear at the front of `pool->active_head`.
