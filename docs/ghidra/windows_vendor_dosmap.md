# Pinned system-error map provenance

Production now verifies the complete system-error mapper and its private numeric
table from the unchanged, authorized LIBC. This is an external-runtime provenance
check. It adds no reconstructed function, source match or C/C++ progress.

## Authenticated complete contributions

The original image remains SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The analyzed runtime entry `Crt_MapSystemError` occupies RVA `0x6F8E0..0x6F949`
(105 bytes), SHA-256
`887f92f8a29ef270057ca6aad04c4529b4ca3b059f77a2fc91b14ec6830fa1de`.
Its existing ABI is `void __cdecl (unsigned long)`: one argument DWORD, no private
locals or saved registers. Its complete FPO tuple is `(RVA,105,0,1,0)`.
The retired manual source is not compiled or restored.

The locked LIBC hash is
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.
Archive member offset `144872` identifies the complete `dosmap.obj`, hash
`568aa6eb64b7461ff1145079e7acfdffcfc1d5deb5442814bc43d6304f95b822`.
Its source record names `dosmap.c`. The three complete COFF contributions are:

| Contribution | Bytes | Flags | Relevant identity |
| --- | ---: | --- | --- |
| `.data` | 360 | `C0400040` | static `_errtable$S7806` at offset zero |
| `.text` | 105 | `60501020` | public `__dosmaperr` |
| `.debug$F` | 16 | `42101048` | the same function's one-argument FPO |

The data has no relocations. All 45 ordered DWORD pairs, including every numeric
zero byte and duplicate Windows-error entries, have SHA-256
`dc5aaf854d47b0fa4deddacb6ff02e9a7d99cb1ac06c16e03e587d4599067fbe`.
They equal original VA `0x4BC210..0x4BC378`. No payload search establishes this
address: the original whole-function fingerprint and its actual operands provide
the independent binding.

## Private data binding and the shared boundary

The table does not have a named public data record in the actual LINK map.
`vendor_dosmap.py` first checks the immutable complete member and the mapper's
nonrelocated instruction bytes. Three authenticated local-data COFF operands
must then imply the same table base:

| Code offset | Original operand VA | Local addend | Original target |
| --- | --- | ---: | --- |
| 7 | `0x46F8E7` | 0 | `0x4BC210` |
| 27 | `0x46F8FB` | 360 | `0x4BC378` |
| 57 | `0x46F919` | 4 | `0x4BC214` |

The two operands targeting the half-open table interior are its complete original
and linked HIGHLOW incoming inventory. The one-past operand is checked at its
specific function offset separately. Original `0x4BC378` also names `__pctype`;
unrelated legitimate ctype references to that value are not attributed to the
error table or rejected. The current linked table end need not equal the current
ctype address.

All eight code relocations, not just the three table operands, must match their
real targets. `_errno` and `__doserrno` retain their original independently bound
addresses `0x4BB0B0/0x4BB0B4`. Linked records must identify writable zero-initialized
DWORDs owned by `LIBC:crt0dat.obj`, four bytes apart. Their mapped segment, offset,
file backing, alignment and lack of overlapping HIGHLOW fixups are checked.
This does not certify every other byte in `crt0dat.obj`.

The full table must be aligned, writable, completely file-backed and identical to
the complete locked member data. No HIGHLOW may overlap its bytes, including a
DWORD starting up to three bytes before the table. Foreign map identities cannot
claim its interior. The linked function must be owned by `LIBC:dosmap.obj`; its
complete code, every reference, exact HIGHLOW sites and FPO are checked.
The table's membership follows this complete member-local relocation proof,
not a fabricated public symbol or an address guessed from a byte occurrence.

The retained pre-change source link binds `__dosmaperr` at `0x470F50` and the
complete table at `0x4A97F0..0x4A9958`. These differ from original placement.
The guard proves the contribution and its references; it does not claim original
global data ordering or exact executable equality.

## Validation and limits

`tests/test_vendor_dosmap.py` uses the real immutable member and authenticated
native bytes, with independently corrupted linked fixtures. It rejects changed
numeric zero bytes, branch/return opcodes, table addends and the explicit end,
missing HIGHLOWs, an extra incoming reference, physical relocations crossing the
table boundary, truncated/readonly data, wrong function/global owners, a foreign
overlapping map identity, changed error initializers, FPO arguments and retired
runtime ownership/ABI changes. The positive boundary fixture retains unrelated
ctype consumers. The byte mutations sample representative zero/interior/end
positions; the implementation compares and hashes the entire 360-byte table.
Original-as-linked unit fixtures are not build certification.

`vendor_runtime.verify_game_layouts` requires the new
`linked_crt_system_error_map` report alongside all existing production guards.
The normal complete source build, calibration, full unittest suite, audits,
exports, source production link and fresh actual-index commit hook remain
required. No original instruction payload, library checkpoint object, executable
patch, replacement runtime or weakened comparator is introduced. Library bytes
are read in memory for verification and still enter the link only through the
authorized unchanged default libraries.

The broader initialized-data coverage remains incomplete. The error map is one
proven 360-byte contribution; the displaced zero-domain boundary is not evidence
of missing padding or a complete CRT/game ownership partition. Literal image
equality, two clean independent target-identical builds and native whole-game
acceptance remain unfinished.
