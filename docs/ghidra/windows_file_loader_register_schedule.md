# PLC and MSH file-loader register/frame exclusions

Owners: complete `decomp/src/track_placements.c` and `decomp/src/race.c`.
Baseline `fc9cea97`; production sources and processor profiles remain unchanged.
No candidate in this investigation is installed or declared matched.

| Routine | RVA /bytes | Original SHA-256 | Current result |
| --- | --- | --- | --- |
| Race_LoadTrackPlacements | 0x19A90 /315 | `e33a7448671a9d3a3705e739f806488e5e708ea3a8ccc2229a5923bc518268e6` | 315 /18 differing bytes |
| Race_LoadMeshFiles | 0x19BD0 /320 | `5d9af046fcff87f36b7f45d7761e2ea31bafc086b43eab705d83dabbe72f2ef1` | 320 /18 differing bytes |

Fresh identity-first Ghidra reads authenticate the standard Windows target hash
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Retained `/tmp/ignition-file-loader-register-evidence.json` includes both complete
FPO extents, the1,156-byte track-assets parent and caller windows. Local PE reads
independently authenticate all1,919 returned bytes. The parent calls these roots
at419170 and41917F. No analysis changes or original assets are saved.

Both original routines use a52-byte automatic path buffer. Their first LEA has
an explicit zero displacement and precedes the ESI/EDI saves. Native ESI retains
the file handle across file-length/allocation/read/close calls; EDI retains the
32-bit length. The current C producer uses these two registers in reverse.
Two original scheduling NOPs are already emitted by the pinned /G5 C producer;
no new NOP or instruction padding is introduced in this batch.

## Hybrid frame trials

Four complete-owner C/assembly trials keep the initial sprintf/open in C and
express the remaining file I/O schedule symbolically, using explicit ESP stack
addresses and existing data/callee symbols. With and without frame-pointer
optimization, VC4.2 adds PUSH EBP/MOV EBP,ESP and changes the path address and
register-save order. PLC emits316 versus315 bytes; MSH321 versus320. These
prologues do not preserve the original frame, even though the later register
roles can be expressed. A trial-only external name for the already authenticated
read-error text is never added to production mappings or linking.

The experiment preserves both code paths after a returned exit/fatal call rather
than assuming a non-returning boundary, but the rejected complete producer is
not used as evidence of runtime equivalence. Prior C and component evidence stays
in windows_track_placement_matching.md and windows_race_msh_load.md.

## Code-free barriers and word types

Nineteen complete placement-owner trials insert empty assembly sequencing barriers
before/after open, length, allocation, publication, read and close, including six
combinations. Compiling barriers emit no instructions. Accepted compilation is
not sufficient:315-byte forms retain the18 differences or worsen to31, and other
forms emit313 bytes. None recovers the native handle/length roles.

Sixteen further complete-owner trials vary the file/count declarations among
signed/unsigned long and64-bit types. Signed casts retain the32-bit negative-open
test where needed. The32-bit forms retain315 bytes and18 differences. Wider forms
emit325..343 bytes. They are rejected experiments, not an expansion of the
production handle ABI, a new size policy or a newly accepted overflow contract.

## Receipts and remaining work

Ignored complete source copies, pinned compiler commands, hashes, compile logs
and results.json files remain in build/file-loader-hybrid-trials (4 trials),
build/placement-barrier-trials (19) and build/placement-word-type-trials (16).
Together with the76 graphics-loader trials documented in
windows_graphics_file_frame_encoding.md, this batch excludes115 complete-unit
producer forms;11 reject compilation and104 remain different.
The summary and receipt hashes are in
build/file-loader-hybrid-trials/batch-evidence.json.

Production keeps unbounded formatting, negative/zero file lengths, wrapping
allocation accounting, publication before testing allocation, returned-fatal
reloads and second publication before read, ignored read/close results and fresh
pool-ID reads. No source edit, opcode-byte producer, assertion removal, guessed
address, shortened extent, comparator change or partial-prefix match is adopted.
The C register schedule and an acceptable complete frame producer remain
unfinished. Full workflow renewal protects all1,030 established matches; these
exclusions establish neither exact executable equality nor native game acceptance.


## Unsigned counter-cell and expression controls

The menu-sign C recovery batch reauthenticates both complete roots and their
caller windows in `build/file-counter-c-evidence/original-evidence.json`, SHA256
`3fb147e1bfdf4edf7e8b3c6b35935d3d4e59ade7d9f4b2a18d9c112570ed3a4c`.
Fourteen complete-owner controls remove the empty barriers and use signed/unsigned
counter expressions, direct or local volatile/nonvolatile cell views, and two
C++ placement-owner controls with retained current C linkage. Six additional C
placement controls test compound updates, sequenced comma conditions and reading
the just-published pointer cell for the null test. All20 compile; none qualifies.

Placement bodies remain331/333 versus315 original, and mesh336/338 versus320.
The backend still splits/schedules accounting and allocation tests differently;
no source form recovers the full original file/length register roles. No barrier,
header, profile, mapping or production source is changed. Signed compound-update
forms are rejected experiments, not an adopted overflow-language contract. Reports
and all full source/command/object/log artifacts remain under
`build/file-counter-c-controls` and `build/file-counter-expression-controls`.
Historical language remains unknown; failed C++ controls do not establish C.
