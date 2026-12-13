# Native service HWND and hotkey sentinel correspondences

Owners and complete native code extents:

| Owner | Function | RVA | Original bytes | Current compiled bytes |
| --- | --- | --- | ---: | ---: |
| input | Input_ProcessRaceHotkeys | `0x20EB0` | 3342 | 3506 |
| surface | Gfx_SurfaceOpenNative | `0x5B740` | 1575 | 1610 |
| audio | Audio_InitDirectSound | `0x67920` | 1531 | 1456 |

All three owners pass scoped preflight. This batch adds two data correspondences
only. No source instructions, declarations, storage, assets, compiler flags,
assertions or code-region boundaries change. These three functions remain
different, and no new function match or executable equality is claimed.

## Authenticated inspection

Identity-first Ghidra sessions in the separate disposable Windows project read
all three complete roots, queried callers/callees and inspected the two data
cells and their xrefs. The code/data/caller reads in
`/tmp/ignition-native-service-evidence.json` total 6708 bytes and agree exactly
with the authenticated original; a separate eight-byte sentinel read is in
`/tmp/ignition-native-service-data-evidence.json`. Analysis changes are discarded.

Complete original code hashes:

- Input: `ac1ffd9a0ffb98fcfd32bfb52c9e80b6b15376e1088d76a6865f0f1e012ebeb2`
- Surface: `4626e6dbe7c24d021c37141e72e616e63bc43ebdd89cec16ea45012cf98acdc9`
- Audio: `42ce2a233fdf4841ab27ec7fc3f8227bad8e826a93b0273d2d448a1184835b74`

The existing target SHA-256 binding is retained. The Ghidra bytes, exact PE
sections, fixups, complete source objects and original operands are checked
independently rather than trusting names or annotations.

## Shared surface window cell

The existing surface-owned definition `HWND volatile g_nativeSurfaceWindow = 0`
is qualified to the original initialized DWORD at VA `0x493738`. Its source
and original payloads are four zero bytes in writable, non-code, file-backed
data. Neither cell contains a pointer relocation in its initializer. The
pinned Windows ABI gives the existing HWND view four bytes.

The complete original surface constructor stores the actual window result at
`0x45B78E`. DirectSound initialization reads that cell at `0x4679F1` and
`0x467A0D` for the two existing cooperative-level attempts, with flags four
and three. Ghidra xrefs and a whole-image HIGHLOW census agree on exactly
these three references. The relocated operand slots are `0x45B78F`,
`0x4679F2` and `0x467A0E`.

The current source has the same one store in the surface owner (operand offset
84) and two loads in the audio owner (offsets 204 and 232), all zero-addend
DIR32 references to the same public source cell. Its already established
single definition and cross-owner sharing remain intact. The separate native
window state is not aliased, removed or renamed. This is an address identity,
not a new runtime behavior or a claim about final absolute placement.

## Hotkey timer sentinel

The current private COFF name `$T25653` denotes double -1.0 in the complete input
owner. Its exact eight initialized bytes agree with the original readonly cell
at VA `0x479A20`; SHA-256 is
`e77817b649821c634355a917817c1224a360514b1244fe09e832bac4e8ea4440`.
Both source and original storage are ordinary, initialized, read-only, non-code
and pointer-free at this cell.

Original FCOMP m64 instructions at `0x421045` and `0x4210AD` use that exact VA.
The whole-image HIGHLOW census and Ghidra xrefs agree on those two references,
with operand slots `0x421047` and `0x4210AF`. Current input operands at offsets
441 and 551 use the private symbol, zero addends, DIR32 and the same m64 FCOMP
precision. No other complete source owner references this private spelling.
The neighboring original positive-one value is not substituted or newly pooled.

The ordinary source readonly contribution is 200 bytes. Production inspection
locates it independently through the public input numeric anchors
`g_inputJoystickEarlyTime` and `g_inputJoystickTrackBias`, verifies the entire
source contribution, and checks both actual linked sentinel operands. The
private cell's original adjacency and absolute source-built placement remain
unfinished; no array capacity or extra metadata object is introduced.

## Validation boundary

All 125 complete owners, all 1155 compiled code bodies and every relocation
reference retain their previous source bytes and identities. Fresh focused
comparisons remain different at the complete extents listed above. Full
completion protects every established match; tests, fidelity/export audits,
production link proofs and actual-index rebuilds remain required.

The five newly qualified source operands and all twelve initialized data bytes
are validated separately from function matching. The original HWND has three
references and the sentinel has two; these are not counted as five matches or
as resolved compilation blockers. Existing code differences, native game
acceptance, original executable layout and whole-file equality remain unfinished.
