# Windows race saved-settings load

The first native Single Race launch reaches the unresolved stage-one call at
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

`tools/verify_race_load_config.py` compares the actual compiled race module
against these authenticated original bodies in Unicorn. It exercises 670
loader pairs and 12 direct track-name pairs, including file failures, partial
loads, modes, racer records, randomized input, aliases, callback mutations,
ordered effects and register preservation. External file, formatting and
random boundaries are modeled; this is component evidence, not proof of a
complete native race. The ordinary standings suite also varies the shared
fallback values. The helper's known output strings fit their buffers; wider
adjacent-global alias behavior and malformed oversized writes are not proven.
