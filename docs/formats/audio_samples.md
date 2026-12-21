# Ignition (1997) Audio Sample Formats & Sound Banks (`.WAV`, `.PAT`, `.XI`, `.RW8`)

## Overview

`IGN_WIN.EXE` decodes four sound sample formats through its directory-driven bank loader in [`decomp/src/audio.c`](../../decomp/src/audio.c). Verified behavioral contracts live in:

* [Sound directories](../ports/audio-directories.md) (RVAs `0x58E00`, `0x59140`)
* [WAV samples](../ports/audio-wave.md) (RVA `0x587D0`)
* [PAT and XI samples](../ports/audio-instruments.md) (RVAs `0x582B0`, `0x584D0`)
* [Raw samples and envelopes](../ports/audio-sample.md) (RVAs `0x586A0`, `0x59580`)
* [Envelope reciprocal](../ports/audio-reciprocal.md) (RVA `0x58240`)

---

## 1. Numbered Bank & Group Directory Layout

* **Bank scan (`Audio_LoadSampleBank`, RVA `0x59140`):** Scans subdirectories named `<group_index>_*` (e.g., `BALTAZAR/DATA/SOUND/0_GRP0`).
* **Group scan (`Audio_LoadSampleGroup`, RVA `0x58E00`):** Scans files named `<slot_index>_*.<EXT>`. It uppercases only the suffix starting at the **first dot** and matches exact strings `.WAV`, `.PAT`, `.RW8`, or `.XI`. (Files with extra dots like `12.engine.rw8` are skipped.)
* **Race bank assignments ([`Race_InitSoundSystem`](../../decomp/src/race_sound_init.c#L67-L83), VA `0x0041F9B0`):**
  * **Bank 0:** Groups `0..4` = `GENERAL\SOUND\{ROLL,SKID,COLL,BOOST,DIV}`
  * **Bank 1:** Group `0` = `LEVELS\<TRACK>\SOUND`
  * **Bank 2:** Groups `0..NumRacers-1` = `CARS\<CAR>\SOUND`

---

## 2. Format Comparison

| Extension | Retail Files | Decoder RVA | Header / Magic | Sample Rate | Bit Depth & Encoding |
| :--- | ---: | :--- | :--- | :--- | :--- |
| **`.WAV`** | 82 | `0x587D0` | RIFF `WAVE` (`fmt `, `data`, optional `smpl`) | From `fmt ` chunk | 8-bit unsigned (converted to signed) or 16-bit signed PCM; `smpl` supplies loop endpoints. |
| **`.PAT`** | 41 | `0x582B0` | `GF1PATCH110\0` in first 335 bytes | `uint16_t` at `+259` | Gravis UltraSound patch; byte `+294` bit 0 = 16-bit, bit 1 = sign-bit flip. |
| **`.XI`** | 8 | `0x584D0` | Skips to offset `298` (40-byte header) | Fixed `22,050` Hz | FastTracker II Extended Instrument; byte `+14` bit 4 = 16-bit; in-place wrapping delta PCM starting at `0`. |
| **`.RW8`** | 0 | `0x586A0` | None (raw PCM) | Fixed `22,050` Hz | 8-bit raw PCM, whole-file loop, signed delta/conversion per [audio-sample.md](../ports/audio-sample.md). |

### Key Header Offsets for `.PAT` & `.XI`

* **`.PAT` (335-byte header prefix):**
  * `+0x000`: Signature `GF1PATCH110\0`
  * `+0x0F7` (`247`): `uint32_t` wave length (bytes)
  * `+0x0FB` (`251`): `uint32_t` loop start (bytes)
  * `+0x0FF` (`255`): `uint32_t` loop end (bytes; subtracted with 32-bit wrap *before* halving for 16-bit samples)
  * `+0x103` (`259`): `uint16_t` sample rate (Hz)
  * `+0x126` (`294`): `uint8_t` mode flags (bit 0 = 16-bit, bit 1 = flip sign bit)
* **`.XI` (40-byte sample header at file offset `298`):**
  * `+0x00`: `uint32_t` wave length (bytes)
  * `+0x04`: `uint32_t` loop start (bytes)
  * `+0x08`: `uint32_t` loop span (bytes; `0` fills `length - start` after envelope calculation)
  * `+0x0E` (`14`): `uint8_t` sample type (bit 4 = 16-bit)

On the retail disc, **`.PAT`** is used for 5 vehicles' engine loops (`COP`, `JEEP`, `SCHOOL`, `TRUCK`, `VAN`) plus sirens/impacts under `GENERAL/SOUND/`, and **`.XI`** is used for rolling, skidding, and collision loops (`GENERAL/SOUND/{ROLL,SKID,COLL}`).

---

## 3. Shared 64-Entry Volume Envelope

All four decoders invoke `Audio_BuildSampleEnvelope` (RVA `0x59580`) to compute a 64-point peak envelope used by the mixer's voice-priority sorter (`Audio_MulHighU32`, RVA `0x65DC0`). It computes `divisor = (sample_length - 1) / 64` and passes it to `Audio_ComputeReciprocal32` (RVA `0x58240`). Samples with length `0..64` produce a zero divisor and trigger a divide fault.
