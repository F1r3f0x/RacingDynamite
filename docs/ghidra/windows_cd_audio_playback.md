# Windows CD Audio MSF Parsing/Formatting, Track Seek, Playback, Mode Query, and Resume (`IGN_WIN.EXE`)

## Target Binary

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Image Base**: `0x00400000`
- **Subsystem**: `audio` (`decomp/src/audio.c`, `decomp/include/audio.h`)

## Covered Routines

| Symbol | RVA | VA | Size | FPO `(size, locals_dw, args_dw, flags)` | SHA-256 |
| --- | --- | --- | --- | --- | --- |
| `Audio_IsCDPlaying` | `0x57b10` | `0x00457B10` | 55 B | `(55, 0, 0, 0)` | `3b346169eb37c44aecc2fe38d9b4f3aeb0a232eef2b2ae59049a2416c9102e95` |
| `Audio_SeekCDTrack` | `0x57d30` | `0x00457D30` | 42 B | `(42, 0, 1, 0)` | `9589edca5d65e712b22bf6604951124f54784e24383c5e5f6376737afa50cfb6` |
| `Audio_SeekCDFrame` | `0x57d60` | `0x00457D60` | 49 B | `(49, 0, 1, 0)` | `969e4317c9b76692147052511c0057d215fd488b727b38d4e7d8eb76df08019b` |
| `Audio_PlayWholeCD` | `0x57eb0` | `0x00457EB0` | 27 B | `(27, 0, 0, 0)` | `30a68ed08e57cedcf2fc2d60347b03c0405b2cafe307409f442ba316b08e2b41` |
| `Audio_PlayCDTrack` | `0x57ed0` | `0x00457ED0` | 51 B | `(51, 0, 1, 0)` | `9afda113966083fb72b7270d83323dfc7351b10eda0339f630465236e4012d78` |
| `Audio_PlayCDTrackRange` | `0x57f10` | `0x00457F10` | 72 B | `(72, 0, 2, 0)` | `0e7c3f3c599c5f263244fe2455c048cf928fe940a8b93cc088cc0fd64f6b866c` |
| `Audio_PlayCDFrames` | `0x57f60` | `0x00457F60` | 82 B | `(82, 0, 2, 0)` | `4ddd7acb446161589298a7b4ced11a68bbb84c76bb9d3ae776ca887f3c6c5aa4` |
| `Audio_ResumeCD` | `0x57fe0` | `0x00457FE0` | 78 B | `(78, 7, 0, 522)` | `b040ea2facea97b7e842cacc6d50532f0ead4f4d0be2007aab51c402c9288f48` |
| `Audio_NoopCD` | `0x58030` | `0x00458030` | 6 B | `(6, 0, 0, 0)` | `2db31f4e09597946e56e859813bfdad7046d457c32332c3a882654d1e3ffdf67` |
| `Audio_ParseMSFFrames` | `0x580e0` | `0x004580E0` | 122 B | `(122, 0, 1, 514)` | `881bd34b198f0d5d4a18fdbc9bd7a0c9f918ed19a119e03988d6f8919c51ec16` |
| `Audio_ParseMSFPacked` | `0x58160` | `0x00458160` | 80 B | `(80, 0, 1, 514)` | `96b7c5eaac035f73d330f8eddaba569eda79444e8f204263aca96adc40e7c9d2` |
| `Audio_FormatMSF` | `0x581b0` | `0x004581B0` | 134 B | `(134, 0, 2, 776)` | `b94d1e861309c6526336ae1412d1a6114e46e0e53f018a79ce8e3af0a788addb` |

## Global State and Mutable Command Templates

| Symbol | VA | Size | Initial Value / Purpose |
| --- | --- | --- | --- |
| `g_cdPlayEndFrame` | `0x004BA7B0` | 4 B | `0`; end frame (`start_frame + length_frames - 1`) cached by `Audio_PlayCDFrames` and used by `Audio_ResumeCD` |
| `g_cdSeekCommand` | `0x004BA7E0` | 32 B | `"seek cdaudio to 00:00:00"`; `Audio_SeekCDFrame` formats target MSF digits at `&g_cdSeekCommand[16]` (`0x004BA7F0`) |
| `g_cdPlayCommand` | `0x004BA828` | 40 B | `"play cdaudio from XX:XX:XX to XX:XX:XX"`; `Audio_PlayCDFrames` formats start MSF at `&g_cdPlayCommand[18]` (`0x004BA83A`) and end MSF at `&g_cdPlayCommand[30]` (`0x004BA846`) |
| `g_cdAudioReturnString` | `0x0050EF70` | 256 B | Return buffer passed to `mciSendStringA` (`0x0064C468` IAT) |
| `g_cdTrackCount` | `0x0050F070` | 4 B | Discovered CD track count (`1..g_cdTrackCount`) |
| `g_cdTrackStartFrames` | `0x0050F074` | 600 B (`int32_t[150]`) | Track starting frame table (`[0]` = disc start frame, `[1..N]` = track start frames) |
| `g_cdTrackLengths` | `0x0050F2CC` | 600 B (`int32_t[150]`) | Track length frame table (`[0]` = total disc length, `[1..N]` = individual track lengths) |

## Behavioral Contract

### `Audio_IsCDPlaying` (`0x00457B10`, RVA `0x57b10`)
- Signature: `int32_t __cdecl Audio_IsCDPlaying(void)`
- Sends `"status cdaudio mode"` (`0x004BA858`) via `mciSendStringA(cmd, g_cdAudioReturnString, 256, NULL)`.
- If `mciSendStringA` returns non-zero, returns `0`.
- Otherwise invokes CRT `strstr(g_cdAudioReturnString, "playing")` (`0x00469CA0`, `"playing"` at `0x004BA850`) and returns `1` if non-null, `0` otherwise.

### `Audio_ParseMSFPacked` (`0x00458160`, RVA `0x58160`) and `Audio_ParseMSFFrames` (`0x004580E0`, RVA `0x580e0`)
- `Audio_ParseMSFPacked(const char *str)` parses an `"MM:SS:FF"` string using three calls to CRT `atoi` (`0x0046A0C0`), advancing past each `':'` (`0x3a`) delimiter, and returns `(MM << 16) + (SS << 8) + FF`.
- `Audio_ParseMSFFrames(const char *str)` parses the same packed 24-bit value, extracts `minutes = (packed >> 16) & 0xFF`, `seconds = (packed >> 8) & 0xFF`, and `frames = packed & 0xFF`, and returns `((minutes * 60 + seconds) * 75) + frames`.

### `Audio_FormatMSF` (`0x004581B0`, RVA `0x581b0`)
- Signature: `int32_t __cdecl Audio_FormatMSF(int32_t frames, char *out_str)`
- Converts a Red Book CD frame count (`75` frames/second, `4500` frames/minute = `0x1194`) into two-digit ASCII components inside an `MM:SS:FF` template:
  - `minutes = frames / 4500`; writes `out_str[0] = (minutes / 10) + '0'` and `out_str[1] = (minutes % 10) + '0'`.
  - `seconds = (frames / 75) % 60`; writes `out_str[3] = (seconds / 10) + '0'` and `out_str[4] = (seconds % 10) + '0'`.
  - `rem_frames = frames % 75`; writes `out_str[6] = (rem_frames / 10) + '0'` and `out_str[7] = (rem_frames % 10) + '0'`.
- Preserves `out_str[2]` and `out_str[5]` untouched (callers supply templates with `':'` separators already in place) and returns `1`.

### `Audio_SeekCDFrame` (`0x00457D60`, RVA `0x57d60`) and `Audio_SeekCDTrack` (`0x00457D30`, RVA `0x57d30`)
- `Audio_SeekCDFrame(int32_t frame)` formats `frame` into `&g_cdSeekCommand[16]` (`0x004BA7F0`) via `Audio_FormatMSF`, then invokes `mciSendStringA(g_cdSeekCommand, g_cdAudioReturnString, 256, NULL) == 0`.
- `Audio_SeekCDTrack(int32_t track)` validates `1 <= track <= g_cdTrackCount`; if out of range, returns `0` without calling `Audio_SeekCDFrame`. Otherwise invokes `Audio_SeekCDFrame(g_cdTrackStartFrames[track])` and returns `1`.

### `Audio_PlayCDFrames` (`0x00457F60`, RVA `0x57f60`), `Audio_PlayWholeCD` (`0x00457EB0`, RVA `0x57eb0`), `Audio_PlayCDTrack` (`0x00457ED0`, RVA `0x57ed0`), and `Audio_PlayCDTrackRange` (`0x00457F10`, RVA `0x57f10`)
- `Audio_PlayCDFrames(int32_t start_frame, int32_t length_frames)` stores `g_cdPlayEndFrame = start_frame + length_frames - 1`, formats `start_frame` at `&g_cdPlayCommand[18]` (`0x004BA83A`) and `g_cdPlayEndFrame` at `&g_cdPlayCommand[30]` (`0x004BA846`), and returns `mciSendStringA(g_cdPlayCommand, g_cdAudioReturnString, 256, NULL) == 0`.
- `Audio_PlayWholeCD(void)` invokes `Audio_PlayCDFrames(g_cdTrackStartFrames[0], g_cdTrackLengths[0])` and returns `1`.
- `Audio_PlayCDTrack(int32_t track)` checks `track <= g_cdTrackCount && track >= 1`; if out of range returns `0`, else calls `Audio_PlayCDFrames(g_cdTrackStartFrames[track], g_cdTrackLengths[track])` and returns `1`.
- `Audio_PlayCDTrackRange(int32_t first_track, int32_t last_track)` checks `first_track <= g_cdTrackCount && first_track >= 1 && last_track >= first_track`; if invalid returns `0`, else computes `start = g_cdTrackStartFrames[first_track]` and `len = g_cdTrackStartFrames[last_track] + g_cdTrackLengths[last_track] - start`, calls `Audio_PlayCDFrames(start, len)`, and returns `1`.

### `Audio_ResumeCD` (`0x00457FE0`, RVA `0x57fe0`) and `Audio_NoopCD` (`0x00458030`, RVA `0x58030`)
- `Audio_ResumeCD(void)` initializes a 28-byte stack command buffer from the 25-byte template at `0x004BA944` (`"play cdaudio to XX:XX:XX"`), formats `g_cdPlayEndFrame` into `&command[16]` via `Audio_FormatMSF`, and returns `mciSendStringA(command, g_cdAudioReturnString, 256, NULL) == 0`.
- `Audio_NoopCD(void)` (`mov eax, 1; ret`) unconditionally returns `1`.

## Verification

- Validated in `tools/verify_audio.py` against authentic `IGN_WIN.EXE` in Unicorn x86 emulation across 594 total suite differential trials covering all 17 reconstructed `audio.c` routines (`Audio_IsCDPlaying`: 32 trials, `Audio_ParseMSFPacked`: 40 trials, `Audio_ParseMSFFrames`: 40 trials, `Audio_FormatMSF`: 50 trials, `Audio_SeekCDFrame`: 35 trials, `Audio_SeekCDTrack`: 40 trials, `Audio_PlayCDFrames`: 35 trials, `Audio_PlayWholeCD`: 30 trials, `Audio_PlayCDTrack`: 40 trials, `Audio_PlayCDTrackRange`: 45 trials, `Audio_ResumeCD`: 35 trials, `Audio_NoopCD`: 15 trials, plus existing open/close/stop/eject/enable trials).

The [reviewed seek routine](../ports/cd-transport.md) returns one after a valid seek even when MCI fails. The native fixture supplies a deliberate failure for that seek.
