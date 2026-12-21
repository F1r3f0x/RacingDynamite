# Audio Subsystem & Soundtrack Architecture (`IGN_WIN.EXE`)

## Verified Windows Audio Contracts

* **Sample envelope reciprocal (RVA `0x58240`):** Takes `(sample.length - 1) / 64` and returns the low 32 bits of `floor(2^32 / divisor)`. Lengths `0..64` produce divisor zero and fault before envelope fields are published. [Reciprocal contract](../ports/audio-reciprocal.md)
* **Unsigned high product (RVA `0x65DC0`):** Computes the envelope index for voice-priority sorting from upper 32 bits of `position * reciprocal`. [High-product contract](../ports/audio-high-product.md)
* **Virtual voice cursor (RVA `0x65D90`):** Writes fractional word before updating integer position with fractional carry. [Voice cursor contract](../ports/audio-voice-cursor.md)
* **DirectSound startup & buffers:** Tries six PCM formats, allocates aligned volume storage and three contiguous scratch planes, and manages split lock spans on buffer loss. [Startup evidence](../ports/audio-startup.md) · [Buffer evidence](../ports/audio-buffer.md)
* **Sample directories & decoders:** Numbered `.WAV`, `.PAT`, `.XI`, and `.RW8` loaders. [audio_samples.md](../formats/audio_samples.md) · [Mixer tick](../ports/audio-mixer.md)
* **MCI Red Book CD-DA transport:** Media check, track table discovery, and track seeking via Windows MCI command strings. [CD transport contract](../ports/cd-transport.md)

---

## 1. Windows Audio Topology

`IGN_WIN.EXE` pairs a **256-slot software voice mixer** (`decomp/src/audio.c`, `decomp/src/audio_voice_mixer.c`) driving DirectSound with **Windows MCI Red Book CD-DA** playback:

* **Voice pool (`SoundVoicePool`, 10,252 B, [`decomp/include/audio.h`](../../decomp/include/audio.h#L49-L55)):** Holds `256` `SoundVoice` records (36 B each) managed via `active_head` and `free_stack[256]`.
* **Runtime limits (`SoundInitConfig`):**
  * **Menu (`Menu_InitAudio`, `0x00403BC0`):** `channels = 100`, `max_voices = 2`, `latency_ticks = 5`.
  * **Race (`Race_InitSoundSystem`, `0x0041F9B0`):** `channels = 100`, `max_voices = 6`, `latency_ticks = 10`.
* **Sound banks (`g_soundSampleBanks[8]`, VA `0x0050F528`):**
  * **Bank 0:** `GENERAL\SOUND\{ROLL,SKID,COLL,BOOST,DIV}` (groups `0..4`).
  * **Bank 1:** `LEVELS\<TRACK>\SOUND` (group `0`).
  * **Bank 2:** `CARS\<CAR>\SOUND` (groups `0..NumRacers-1`).

---

## 2. Software Voice Mixer (`decomp/src/audio_voice_mixer.c`)

Each tick, the mixer clears its three scratch planes, sorts active voices by priority (using each sample's 64-entry peak envelope and `Audio_MulHighU32`), advances virtual voices past the active cap, and mixes active voices into the DirectSound lock span using fixed-point integer/fractional playhead stepping (`position_int`, `position_frac`) and the precomputed volume table (`g_mixerBinding.volume_table`). See [audio-mixer.md](../ports/audio-mixer.md).

---

## 3. Vehicle Acoustic Synthesizer (`ENGINE.INF`)

Each vehicle loads an 800-byte headerless `CARS\<CAR>\SOUND\ENGINE.INF` file into its `0x484C`-byte racer block during [`Race_InitSoundSystem`](../../decomp/src/race_sound_init.c#L84-L98) (VA `0x0041F9B0`):

| File Offset | Racer Offset | Table |
| :--- | :--- | :--- |
| `0x000..0x0C7` | `+0x658` | `sample0_pitch[200]` (`0..100`) |
| `0x0C8..0x18F` | `+0x720` | `sample0_volume[200]` (`0..100`) |
| `0x190..0x257` | `+0x7E8` | `sample1_pitch[200]` (`0..100`) |
| `0x258..0x31F` | `+0x8B0` | `sample1_volume[200]` (`0..100`) |

In [`Race_UpdateEngineVoice`](../../decomp/src/race.c#L4227-L4320) (VA `0x004452C0`):

* `index = clamp(((int32_t)*(double *)(racer + 0x288)) * 2, 1, 199)`
* **Pitch:** `frequency = pitch * 600 + 20000` Hz (signed byte reads at `racer + 0x658 + index` and `racer + 0x7E8 + index`).
* **Volume:** Reads `int8_t` at `racer + 0x71F + index` (`curves[1][index - 1]`) and `racer + 0x8AF + index` (`curves[3][index - 1]`), multiplied by distance attenuation `factor_val` and `g_raceEngineVoiceVolumeScale`.

Full format table and retail `.WAV`/`.PAT` vehicle split: [inf.md](../formats/inf.md).

---

## 4. Red Book CD-DA Soundtrack Mapping (`g_raceCdTrackTable`, VA `0x00497EB8`)

`Race_LoadSavedSettings` (`0x00419260`) reads `g_AudioCdTrackMode` (`ign_win.btz` `+0x0F7`): `0` selects the circuit's default track from `g_raceCdTrackTable[g_CurrentTrackIndex]`, `-1` picks a random track `1..g_cdTrackCount`, and positive values force a specific CD track. Playback is driven through Windows MCI command strings (`g_cdPlayCommand`, `g_cdSeekCommand`, `g_cdTrackPosCommandA/B`) and tracked in `g_cdTrackStartFrames[150]` / `g_cdTrackLengths[150]`.
