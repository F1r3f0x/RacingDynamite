# Color square-table mirrored reload

Owner: `color`, complete `decomp/src/color.c`; RVA `0x2260`, original 67 bytes.
Preflight declares all 14 functions in that owner and protects every HEAD match.
Original source filename remains unproven. Target SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

## Original instructions and caller

Fresh read-only project-local Ghidra identity, disassembly and xrefs cover the
initializer and blend-table caller at RVA 2450; evidence is retained in
`build/color-mirror-reload-ghidra.json/log`. Authenticated original and previous
full COFF disassembly is retained in `build/color-mirror-reload-before.txt`.
Original 402266 compares the pointer cell at 47c67c to center 63acd0;402270
publishes that center.402288 writes the computed square to the positive index.
40228b reloads the pointer,402291 reads the stored positive entry,402294 subtracts
the byte offset and 40229d stores the observed value at the negative index.
The count runs0 through 299; the two outer source guard elements remain untouched.
The caller at 402466 initializes the table before blend-table construction.

The prior C reused a local computed square for the negative store. Ordinary
stable-memory output agreed, but it omitted the original observable read. The
revised C captures the published pointer for each store/read phase and explicitly
reads the positive entry through a volatile DWORD view before mirroring. It
retains the existing repeated-call guard and global pointer publications.
There is no new assembly in production, helper, padding, flag or comparison change.

## Address correspondence and allocation limits

`_g_tableOfSquares` corresponds to VA `0x47c67c`: exact operands at 402266,
402270,402281 and 40228b identify the same original cell. Its complete four
file-backed `.data` bytes are zero. The complete source object's initialized
four-byte pointer definition also contains four zeros without relocations.
This adds only the authenticated pointer-cell binding.

The source private array retains 601 DWORDs and center index 300. Original center
VA 63acd0 and written indices [-299,299] are observed, but those instructions do
not establish the original allocation's full boundaries. Correct the misleading
source allocation comment; assign no original base or extent to the whole source
array. Current source BSS remains 2404 bytes with an empty file payload. Data layout
and private-array correspondence remain unfinished reconstruction work.

## Fresh native test and negative control

`build/color-mirror-native/b68e66efc67849ef8ec7b007caf78601/result.json`
binds the actual newly tested complete color object from
`build/matching/1dea51e28b1c4259a2355d2dbdb5570f` and a fresh run of the
previous complete source-built unit. Each links with kernel32 and `/NODEFAULTLIB`.
The probe uses the actual production pointer and private source storage after
normal publication; it substitutes no globals or callees.

The current run passes 1807 assertions and 3609 real x86 single-step observations.
Initial publication checks all 599 written values and the two source guard zeros.
The guard preserves deliberate corruption when already initialized. After
seeding the actual array and resetting the actual pointer to NULL, a Win32
single-step exception handler changes positive index 7 from 49 to 0x13579bdf just
after its store. The source reload propagates that value to negative index -7.
`stepped.bin` records both changed entries. Only the real complete function
address/extent bounds the observer; no copied instruction bytes are executed.
A later reset/reinitialization restores all 599 squares and leaves both outer
source guard values untouched.

The previous complete unit executes freshly as a negative control:3309 steps,
607 assertions, and expected failure 17. Its positive entry contains 0x13579bdf
but the mirrored entry remains 49, demonstrating the missing read. This is a
controlled hardware observation of source behavior under Wine, not original-binary
execution, a C concurrency guarantee, or proof of original allocation boundaries.

## Byte reconstruction remains unfinished

The complete source initializer becomes 65 bytes versus original 67, previously 61.
The reloaded pointer/value registers and original NOP still differ; no NOP is
inserted to fill the extent. All other 13 color code/reference tuples remain
unchanged. Fresh whole-unit code/data equivalence binds final objects to the
actual native-tested object; all other production units and HEAD matches require
full protection. Tests, fidelity/provenance/data/export audits and the actual-index
staged gate remain required. Production linking, layout and executable equality
remain incomplete.

Follow-up: [square-center matching](windows_color_square_center_matching.md) binds the existing source interior reference through its actual COFF addend, without claiming original allocation bounds, and recovers the complete initializer through a documented assembly exception. The C/native results above remain historical.
