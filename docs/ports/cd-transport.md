# Windows CD status, track initialization and seeking

`Audio_CheckCDMediaPresent` sets the media flag when the MCI command
succeeds, even when the reply text says `false`. A later failure leaves
earlier publications in place. A successful length command compares the
integer prefix of its reply, then publishes the disc-change flag and writes
the new prefix when it differs. The routine publishes the current frame,
the packed time bytes and current track before asking whether the CD is
playing. The track-position query uses the current track again after that
call. The remainder calculation uses signed division, including when the
reported current position precedes the track start. It rereads the elapsed
frame word twice, with the final read before publishing seconds. Its direct
status queries use the MCI entry sampled at function entry. [Media state
cases and native evidence](../../tracking/behavior/0x57b50.json)

`Audio_InitCDTracks` writes the signed track count before requesting the
disc length. It uses that live count while collecting track starts and
deriving durations. After the last position it writes an end entry using
the old first start and total length. It derives a track's length from two
consecutive starts and finally sets start zero from start one. The two
150-word arrays are adjacent. The original does unchecked indexed writes
and can overwrite the neighboring array when the reported count is too
large. A failed query returns with the earlier writes intact. [Track table
cases and native evidence](../../tracking/behavior/0x57da0.json)

`Audio_SeekCDTrack` rejects a track below one before reading the count. It
rejects a track above the count and otherwise seeks to the stored frame
and reports success, including when the MCI seek itself fails. [Seek cases
and native evidence](../../tracking/behavior/0x57d30.json)

The differential fixture compares ordered MCI commands, selected memory
accesses, state, protected faults and the cdecl return. It supplies
deterministic MCI replies and controls CRT text conversion for the fixture
inputs while the original game parsers execute. The native probe runs
`Game_InitState` through the production media and track routines and
calls the seek routine through a fixture. It uses the real CRT and routes
the fixture's MCI import to its own reply handler. The evidence covers
those protocol and game-state paths. It does not establish physical
CD playback, driver behavior, timing, or recovery from arbitrary corrupt
replies and stack frames.

[Original and candidate comparison](../../tests/cd_transport/contract.py) ·
[Native caller fixture](../../tests/cd_transport/caller.c)
