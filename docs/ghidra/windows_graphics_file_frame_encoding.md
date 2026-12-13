# Graphics file-loader frame and scheduling exclusions

Owner: complete `decomp/src/graphics_resources.c`. Baseline `fc9cea97` has
1,030 relocation-aware matches,122 differences and zero compile blockers.
This investigation adopts no source, flag, address, extent or comparison change.
Both investigated functions remain unfinished.

| Routine | RVA | Original bytes | Baseline source | Original SHA-256 |
| --- | --- | ---: | ---: | --- |
| Gfx_LoadMeshFile | 0x61A90 | 260 | 259 | `4f7cc8af661ce6c814ae6cc476e44bb6fc94b06d46e0eeed7b164106460f0fb1` |
| Gfx_LoadLegacyImageResource | 0x63250 | 332 | 332 /31 differing | `60b894ab3acf12de9bfcd5a50e8af9d329572418c158e2705288024705d9d50d` |

Fresh discard-only Ghidra inspection starts with get_program_info and authenticates
standard IGN_WIN.EXE SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The retained `/tmp/ignition-gfx-file-frame-evidence.json` includes the two complete
roots,448-byte format dispatcher,166-byte file-buffer loader,810-byte legacy
caller and caller windows. Independent local PE reads authenticate all2,272 returned
bytes. The legacy call at462334 is inside62110; no direct mesh-filename caller
is reported. Absence of direct xrefs does not exclude computed entry.

## Explicit zero displacement

The original mesh entry reserves its64-byte frame, then computes its input-slot
address with a four-byte ESP-relative LEA before saving ESI/EDI. The current pinned
inline assembler produces the three-byte zero-displacement form. Its259-byte
contribution is different; neither extent nor comparison is trimmed or padded.

Nine complete-owner frame trials retain the native declarations/assertions and
try named frame/input locals, naked/normal functions, frame-pointer optimization,
and typed explicit-ESP field forms. Named locals reference EBP instead of the
original ESP. Normal functions add an EBP frame and move register saves. One
260-byte form using `[esp + frame.input]` actually addresses
`[esp + ebp - 64]`; its two differing bytes represent an incorrect address, not
an improvement. Equal extent alone is insufficient.

Eight expression trials test local/field subtraction, explicit EBP cancellation,
type-qualified fields and local-label differences. Seven fail compilation; the
remaining form emits262 bytes. Eight additional operand trials cover
`__LOCAL_SIZE` memory expressions and BYTE/WORD/DWORD address qualifiers. Four
special-size expressions fail compilation; all four other forms remain259 bytes.
No rejected form supplies production code or new address correspondences.

## Legacy image-loader C scheduling

Sixteen complete-unit variants cover ordinary/volatile signed and unsigned byte
views, separate versus combined expressions, shifts/multiplication and an explicit
pixel-pointer temporary. Twenty-nine more cover comma sequencing, word/pointer
lifetimes, all16 individual volatile-read masks and separate/scoped dimension
locals. None improves on the retained31 differing bytes. The ordinary byte-view
forms change pointer-register lifetimes; partial volatile masks also change
register assignment. Alternative expressions are rejected experiments, not newly
accepted language/overflow contracts.

The native routine reads input bytes7/6 before releasing the descriptor call's
arguments, uses ECX/EDX for the next signed-byte pair, loads stride into EAX, and
reloads the input slot for the pixel pointer. The retained C schedule releases
arguments earlier, uses EDX/EBX for height, and schedules the later address setup
differently. All complete332 bytes remain in comparison. Uninitialized input on
open failure, signed low bytes, live reloads, unchecked allocations and ownership
publication remain as documented in windows_file_image_loaders.md.

Six complete-unit flag experiments use /G4,/G5,/GB,/Og-,/Og and/O1. None matches
the mesh or legacy loader. /G5 moves the legacy extent to334 and the neighboring
TGA loader to478 versus479; that neighboring result is also different. No flag
is selected from these experiments and no established match is sacrificed.

## Retained receipts and limits

All sources are complete copies of the production translation unit, compiled by
the pinned VC4.2 executable with its SDK environment. Results retain commands,
source/object hashes, compile logs and complete comparisons under:

| Ignored build directory | Trials | Compilation failures |
| --- | ---: | ---: |
| gfx-file-frame-candidates | 9 | 0 |
| gfx-file-frame-expressions | 8 | 7 |
| gfx-file-frame-local-size | 8 | 4 |
| gfx-legacy-c-revisit | 16 | 0 |
| gfx-legacy-lifetime-trials | 29 | 0 |
| gfx-file-processor-trials | 6 | 0 |

Each directory's results.json is retained. These76 exclusions supply no new
function match or runtime certification. Compiler errors in rejected trials are
separate from the zero blockers in the unchanged production queue. No original
instruction initializer, emitted byte directive, surrogate callee, invented
address, removed assertion or added padding is adopted. Further work needs an
accepted producer for the stack address and the complete legacy schedule.
