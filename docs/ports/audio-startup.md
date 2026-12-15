# Windows DirectSound and mixer startup

`Audio_InitDirectSound` tries cooperative level 4 first. If that succeeds,
it uses only a primary buffer. Otherwise it tries level 3, configures
the primary format and creates a secondary buffer. The six attempted
PCM formats are attempted in the following order.

1. 22,050 Hz mono, 16-bit
2. 22,050 Hz stereo, 16-bit
3. 44,100 Hz mono, 16-bit
4. 22,050 Hz mono, 8-bit
5. 22,050 Hz stereo, 8-bit
6. 44,100 Hz stereo, 8-bit

The
game uses the 16-byte PCM format, 20-byte descriptors and buffer caps,
and 96-byte device caps.

The initializer publishes the negotiated fields even for a rejected
format. It retains earlier state and acquired interfaces on a later
failure. The secondary path computes a lead using a 27-tick allowance
and changes it to two ticks if the device caps query succeeds without
flag `0x20`. The primary path samples the alignment for its clamp
before publishing the lead. Both paths clamp against one tick less than
the buffer size using a signed comparison. The game calls Play and
publishes success regardless of the Play result. [DirectSound cases and
native caller](../../tracking/behavior/0x67920.json)

`Audio_InitMixerBuffers` accepts a signed voice limit from 2 through 256
and reads that limit again when publishing it. Its first divide uses
the live tick input before allocating. A successful volume allocation
publishes a 512-byte-aligned pointer and builds the volume table.
Scratch allocation uses six bytes per tick sample, divided into three
contiguous 16-bit planes. It uses the tick count read after allocation for
plane offsets. On scratch failure it frees the live raw volume pointer
and leaves the earlier publications intact. [Mixer cases and native
caller](../../tracking/behavior/0x65df0.json)

The differential tests exercise modeled COM and heap results, ordered
calls and stores, format and timing changes, partial failures and the
tested processor divide exceptions. The native fixture calls the
production `Audio_InitSoundSystem` against the workspace Windows runtime
and checks negotiated startup, table values, plane addresses and teardown.
It covers one runtime device configuration. Physical driver coverage,
audible mix fidelity, exception recovery and corrupted private frames
remain outside these tests.

[DirectSound comparison](../../tests/audio_startup/device.py) ·
[Mixer comparison](../../tests/audio_startup/mixer.py) ·
[Native caller](../../tests/audio_startup/caller.c)
