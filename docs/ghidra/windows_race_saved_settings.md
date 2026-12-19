# Windows race saved-settings load

Race_LoadStage1 calls the saved-settings loader at
RVA `0x19260`. The authenticated Windows FPO extent is 1,080 bytes, SHA-256
`e778d1951b3fd13311dee49f8cdb79fd2a99213ffc8e779039b0d5a6326f674b`.
Its direct track-name child at RVA `0x198d0` has a 448-byte FPO extent,
SHA-256 `0c493b91854b97a2a84b75aa15e96b643b7a43354a8f629ec510969095437e4f`.

The loader opens `ign_win.btz`, obtains its size, closes that descriptor and
reads exactly that many bytes into the original settings-copy base. It maps
settings to race globals, builds per-player records and writes the mutable
standings fallback table. Its child selects three original track path/name
strings with separate comparisons that reload the track index after calls.

The original loaded 1,431-byte copy at VA `0x006393A0` is physically distinct
from the menu's file-source copy at VA `0x004BF580`. Existing CD-mode,
race-option, results and language views at `0x00639497`, `0x0063949B`,
`0x0063955B` and `0x00639933` lie inside the loaded copy and share its backing.
The loader does not clamp malformed file lengths or racer counts. General
out-of-range file writes, all external-call mutations and complete native race
startup remain unproven.

The results view begins at offset `0x1bb`, four bytes before the packed menu
layout's `track_records` member at `0x1bf`; it must not be treated as a
separate allocation. The loaded copy also supplies the existing CD mode,
race-option and language aliases. Its backing is separate from the menu's
save-source copy. The original-initialized fallback table at VA `0x004972B0`
is shared with `Race_RecalculateStandings` and is writable by the loader.

## Stage-one settings contract

In CD mode zero the loader copies the track's table entry, then overwrites
it if it exceeds the disc count. In mode −1 it draws once, multiplies by
the signed count, adds one and truncates. A zero count still selects track
one in random mode. Other CD modes pass through unchanged.

Style 3 swaps the first two control bytes for player one and, when split
equals one, player two. More than one player whose type differs from one
clears the ordering flag even in mode 2. The loader reads the racer count
again after formatting each name.

The [review](../../tracking/behavior/0x19260.json) and
[comparison](../../tests/stage_settings/run.py) cover ordered writes and calls,
the original random generator and CRT conversion, short input, failed opens
and reads, ignored close failure and up to eight players. File access,
formatting, logging, exit and track-name resolution are modeled.
The [native stage-one test](../../tests/stage_settings/caller.c) reads a
two-player file and checks the records, ordering and zero-count CD choice
at the missing track asset exit. It does not exercise CD playback.

The first C trial moved the constant to file scope and removed the local
conversion temporary. VC4.2 then read the scale at `0x479c18` before the
average at `0x479c00` in the [impact emitter](../../tests/impact_particles/run.py).
Keeping both locals restored the reviewed order. Replay that contract after
further edits to this owner.
