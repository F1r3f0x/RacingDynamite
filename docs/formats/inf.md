# Ignition (1997) `ENGINE.INF` Acoustic Curve Format

## Overview

Each of the 11 vehicles in *Ignition* has an `ENGINE.INF` curve file at `CARS/<CAR>/SOUND/ENGINE.INF`. It controls pitch and volume crossfading between the vehicle's two looping engine samples (`00_A` for low RPM, `01_A` for high RPM).

* **`.WAV` engine loops (6 cars):** `COOPER`, `DODGE`, `MUSTANG`, `NASCAR`, `PORSCHE`, `VW`.
* **`.PAT` engine loops (5 cars):** `COP`, `JEEP`, `SCHOOL`, `TRUCK`, `VAN`.

All 11 `ENGINE.INF` files on the retail disc are exactly **800 bytes**.

---

## 1. Binary Layout & Structure

The file has no header or magic number. It consists of four contiguous 200-byte tables copied into each racer's `0x484C`-byte runtime state block by [`Race_InitSoundSystem`](../../decomp/src/race_sound_init.c) (VA `0x0041F9B0`):

| File Offset | Size | Field | Racer Offset | Value Range | Description |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `0x000..0x0C7` | 200 B | `sample0_pitch` | `+0x658` | `0..100` | Pitch curve for low-RPM sample (`00_A`). |
| `0x0C8..0x18F` | 200 B | `sample0_volume` | `+0x720` | `0..100` | Volume curve for low-RPM sample (`00_A`). |
| `0x190..0x257` | 200 B | `sample1_pitch` | `+0x7E8` | `0..100` | Pitch curve for high-RPM sample (`01_A`). |
| `0x258..0x31F` | 200 B | `sample1_volume` | `+0x8B0` | `0..100` | Volume curve for high-RPM sample (`01_A`). |

```c
typedef struct {
    uint8_t sample0_pitch[200];  /* 0x000 -> racer + 0x658 */
    uint8_t sample0_volume[200]; /* 0x0C8 -> racer + 0x720 */
    uint8_t sample1_pitch[200];  /* 0x190 -> racer + 0x7E8 */
    uint8_t sample1_volume[200]; /* 0x258 -> racer + 0x8B0 */
} EngineInf;
```

---

## 2. Windows Loading (`Race_InitSoundSystem`, VA `0x0041F9B0`)

For each racer in [`decomp/src/race_sound_init.c`](../../decomp/src/race_sound_init.c#L78-L102):

1. `Audio_LoadSampleGroup` loads `CARS\<CAR>\SOUND` into **Bank 2, Group `racer_index`**.
2. `File_LoadToMemory` reads `CARS\<CAR>\SOUND\ENGINE.INF`. Missing files log `"Error while loading %s\n"` and exit with code `1`.
3. A 200-iteration loop copies bytes `[i]`, `[i + 200]`, `[i + 400]`, and `[i + 600]` into `racer->curves[0..3][i]` (`+0x658`, `+0x720`, `+0x7E8`, `+0x8B0`), then frees the file buffer.
4. Looping voices for sample `0` and sample `1` are started and their handles stored at `racer + 0x650` and `racer + 0x654`.

---

## 3. Sample Data (`CARS/COOPER/SOUND/ENGINE.INF`)

| Index | `0x000`: Low-RPM Pitch (`P0`) | `0x0C8`: Low-RPM Vol (`V0`) | `0x190`: High-RPM Pitch (`P1`) | `0x258`: High-RPM Vol (`V1`) | Acoustic State |
| ---: | ---: | ---: | ---: | ---: | :--- |
| **0** | `32` | `100` | `0` | `0` | Idle rumble on sample 0 only. |
| **20** | `45` | `100` | `3` | `0` | Low-RPM pull; sample 1 silent. |
| **50** | `65` | `100` | `20` | `0` | Mid-low acceleration on sample 0. |
| **80** | `85` | `100` | `36` | `41` | Sample 1 enters crossfade. |
| **100** | `98` | `67` | `47` | `70` | Active crossfade between both loops. |
| **120** | `100` | `35` | `59` | `100` | Sample 0 fading out; sample 1 dominant. |
| **150** | `100` | `0` | `75` | `100` | Sample 1 only; rising pitch. |
| **199** | `100` | `0` | `98` | `100` | Top-speed high-RPM whine. |

---

## 4. Windows Playback Formula (`Race_UpdateEngineVoice`, VA `0x004452C0`)

In [`decomp/src/race.c`](../../decomp/src/race.c#L4227-L4320), each tick computes:

```c
int32_t index = (int32_t)((uint32_t)(int32_t)(*(const volatile double *)(racer + 0x288)) * 2u);
if (index > 199) index = 199;
if (index < 1)   index = 1;

/* Sample 0 (voice handle at racer + 0x650) */
int32_t pitch0 = *(const volatile int8_t *)(racer + 0x658 + index);
voice0->frequency = pitch0 * 600 + 20000; /* 20,000 Hz .. 80,000 Hz */
int32_t amp0 = *(const volatile int8_t *)(racer + 0x71F + index); /* curves[1][index - 1] */
voice0->volume = (int32_t)((double)amp0 * factor_val * g_raceEngineVoiceVolumeScale);

/* Sample 1 (voice handle at racer + 0x654) */
int32_t pitch1 = *(const volatile int8_t *)(racer + 0x7E8 + index);
voice1->frequency = pitch1 * 600 + 20000;
int32_t amp1 = *(const volatile int8_t *)(racer + 0x8AF + index); /* curves[3][index - 1] */
voice1->volume = (int32_t)((double)amp1 * factor_val * g_raceEngineVoiceVolumeScale);
```

Notes:

* The engine indexes **signed bytes** (`int8_t`), matching the `0..100` range stored in all retail files.
* Both amplitude lookups use a `-1` offset relative to the copied table base (`0x71F + index` = `curves[1][index - 1]`, `0x8AF + index` = `curves[3][index - 1]`), which remains in bounds `[0..198]` because `index` is clamped to `[1..199]`.
* `factor_val` is the distance attenuation factor relative to the camera/leader (or nearest viewport racer in split-screen).
