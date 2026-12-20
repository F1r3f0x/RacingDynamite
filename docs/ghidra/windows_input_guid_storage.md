# Retained original DirectInput GUID records

Ownership is `decomp/src/input.c`, using the existing C frontend and SDK GUID
type. Historical source language and original compiland ownership remain unknown.
This is original data recovery, with no new function-match or vendor-source credit.

The authenticated Windows image (SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`)
contains seventeen contiguous 16-byte GUID records at VA `0x479448..0x479557`
(RVA `0x79448..0x79557`). All 272 bytes are file-backed readonly non-code data,
without overlapping base relocations. The existing Key GUID at `0x479518` is
record 13; SysKeyboard at `0x479548` is record 16. Their names and authenticated
global bindings are unchanged. The other fifteen records, totaling 240 bytes,
were absent from the previous source-built image, including as independent
occurrences elsewhere in that image.

`build/input-guid-table-20261129/authentication.json` binds the serialized,
identity-first Ghidra inspection, receipt SHA-256
`84bfd5b73f48d8862f7c7301dc921f20e0472c17bf3f877465606cd1511bc8a3`.
`original-evidence.json` retains all 31 responses: complete instructions and
callers for Input_InitNative (RVA `0x55ac0`, 406 bytes) and Input_InitTimedNative
(RVA `0x55c60`, 436 bytes), the data span with sixteen-byte neighbors, and
references to all seventeen records. The complete routine hashes are respectively
`cf2e4a6c7b8596487d881bf18519ca764fcdfc408e3b4411252c92e6a61aa174` and
`6ade6c95c919cb9ea6d550e552623c057dbefcdef7b325d552d883a7ad782efe`.
Both initializers copy SysKeyboard before the DirectInput CreateDevice call.
Ghidra reports four SysKeyboard references and none for the other records; this
is incomplete data-reference analysis. The separately authenticated 256-entry
keyboard descriptor table refers to Key through PE HIGHLOW fixups. Its existing
strict producer/link checks remain required. Missing Ghidra references do not
authorize deletion of original data.

`sdk-identities.json` and `guid-fields.json` record each original address, GUID
fields and source name. Sixteen values agree with the installed Wine analysis
header `/usr/include/wine/windows/dinput.h`. That header is not a build input
and does not establish historical SDK provenance. The record beginning A36D02E5
has an unresolved historical semantic name and retains the neutral name
`g_nativeInputGuidA36D02E5`. No guessed axis identity is used.

The implementation uses seventeen ordinary typed `const GUID` initializers in
authenticated address order, not a byte blob, padding or instruction payload.
The unchanged-control and candidate complete-owner builds are retained at
`build/matching/c01eae38e8c2400ab24b779e5b3c0089/build.json` and
`build/matching/96bdee1bea6b47ab82fa7b46bab378d0/build.json` (2 trial invocations).
`preliminary-review.json` verifies all 272 bytes, SHA-256
`019dfd478fe5d85022fabd33aeb9ac209bcc4843a7187d5ddaacd69ec2711fc4`.
All previous function matches and frames are preserved. Two already-different
bodies, Input_ProcessRaceHotkeys and Input_PollJoystickControls, change integer register
allocation/scheduling with unchanged extents (3506 and 3297 bytes), identical
floating-point instruction tuples and callee-reference sequences. Their source
statements are unchanged; `code-context-review.json` retains that comparison.
They remain unfinished differences, with no claimed matching improvement.

The source readonly contribution grows from 112 to 352 bytes, preserving its
existing 80-byte numeric tail. Only the 272-byte GUID span is authenticated as
contiguous original data. The full 352-byte source contribution does not match
adjacent original storage; this is not proof of original compiland extent or
absolute final placement. No original neighboring bytes are added by inference.

`tools/input_guid_storage.py` verifies all seventeen field values and relative
positions, public ownership, ordinary readonly storage, absence of relocations
and foreign aliases. Workflow completion and staged validation bind this check
to a fresh complete production manifest. The production link checks every GUID
public against input.obj and compares the entire linked source contribution,
including its existing tail. It does not certify original absolute placement.
Adoption proof, full tests/calibration, full-owner preservation, link audits and
actual-index artifacts belong in `build/input-guid-adoption-20261129/`.

All seventy differing functions and remaining original PE/data/layout work stay
required. Function relocation-aware matching, retained original data, and literal
executable equality are separate measures. Neither this span nor a successful
production link certifies executable equality or native release acceptance.
