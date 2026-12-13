# Windows graphics file-buffer loading and bounded CRT concatenation

Owners are the existing complete `graphics_resources` and `crt_byte_strings`
translation units. Affected functions are RVA `0x63580` (166 bytes) and
`0x6A850` (291 bytes), authenticated against original image SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
These are relocation-aware function matches, not exact executable equality.

## Original evidence and assembly exception

Identity-first Ghidra inspections are retained in
`build/mesh-reader-setup-ghidra-next.json`,
`build/graphics-file-concat-ghidra-next.json` and
`build/graphics-file-concat-raw-next.json`. The last includes complete raw ranges
for both functions and callers at RVAs `0x61A90`, `0x63250` and `0x633A0`.
The loader's three call sites are VAs `0x461AA6`, `0x46326F` and `0x4633BF`;
its concatenation call at `0x4635BF` is the original strncat caller.

The pinned LIBC.LIB member identifies its source as `intel\strncat.asm`.
Member SHA256 is
`f4d29d4098e3b1add5faa9cf84b3e8f954eb0e17621be7dd927705f6d6b5c978`;
its sole 291-byte function has no relocations and agrees with the entire original
range (code SHA256
`32a4d488063c2dacce370bb4992ac15030125848360c5507e7b28c2f66d6ac3d`).
`build/crt-strncat-archive-evidence.json` retains the provenance check.
This original assembly-source evidence supports the documented assembly exception.
Production uses mnemonic source, never copied instruction-byte directives or the
archive's implementation. The code preserves destination alignment/scanning,
source alignment, the word zero detector and reloads, count partition, terminal
store widths and zero-count return without dereferencing either pointer.

## File helper and compilation context

The C loader copies the entire prefix into its 256-byte local path, then appends
at most 64 filename bytes without adding a separator. It opens binary read-only,
rejects descriptors <=0 without closing them, returns zero without publishing an
output on that branch, and otherwise publishes the unchecked allocation before
reading. Raw 32-bit file length and ignored read/close results are preserved,
including allocation failure, negative length and short-read behavior.

The four local file API declarations match pinned IO.H. They occur after existing
functions, and no new declaration is added to the shared graphics header.
Header/declaration placement experiments are retained in
`build/graphics-file-concat-header-trials-next.json`: this placement preserves
all previously emitted graphics function bodies and references. No existing
function, layout assertion, comparison rule or compiler flag is changed.

## Validation and limits

Focused complete-unit compilation matches both entire ranges, adding 457 matched
code bytes. `build/graphics-file-concat-focus.path` identifies the fresh objects.
The paired execution probe checks 3,743 ordinary concatenation cases, 128 aliases,
9,471 stores, three invalid-pointer zero-count cases and seven fault patterns,
comparing full general registers, flags, access traces and output buffers.
An independent whole-buffer oracle covers ordinary non-overlapping cases.
The 180 loader cases execute the actual source concatenation implementation;
five explicit models cover file open/length/read/close and graphics allocation.
They include 36 descriptor-zero cases, suffix truncation, raw length extremes,
NULL allocation and ignored service errors. They do not establish native file I/O.

The native Wine probe links complete production byte-string and substring objects
with the pinned linker and /NODEFAULTLIB. Its 3,618 cases check an independent
whole-buffer and return-pointer oracle, all alignments, count/NUL boundaries,
all 255 nonzero byte values and three NULL-pointer zero-count cases. Receipts are
under `build/strncat-native/`; the current receipt is named in
`build/strncat-native-next.log`. No original instructions, helper substitutes or
service models enter that executable.

Full workflow completion and the actual-index commit gate recompile the entire
queue and preserve all established matches. SQLite is authoritative and its
inventory/dashboard/SQL exports are regenerated together. The remaining LISA
multi-range blocker, differing functions, image-loader dependencies, complete
production link, original layout and exact executable equality remain unfinished.
