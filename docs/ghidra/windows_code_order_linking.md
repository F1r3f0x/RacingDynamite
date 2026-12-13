# Authenticated complete source-code order with pinned LINK

Target standard IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline3244f51 has753 relocation-aware matches,331 differences and zero blockers.
This batch changes linker ordering for all1087 complete source code COMDATs from
120 existing owners, covering the1084 reconstructed inventory rows. No production
C/header statement, type, qualifier, assertion, original region or comparison rule
changes. The declared module/file/RVA scope is build/windows-code-order-declared-scope.json;
preflight is build/windows-code-order-preflight.log. Original filenames remain unknown.

The focal four FP functions74C30/187,74CF0/232,74DE0/876,75150/704 are all matched.
Their complete original span74C30..75410 has1999 function bytes and17 CC linker-fill
bytes, with relative starts0/192/432/1312. Fresh identity-first read-only Ghidra
instructions, data and complete callers are build/crt-fp-order-ghidra.json/log;
4484 raw bytes are independently authenticated. A full-owner definition-order
candidate is rejected: it restores the physical order but changes62 bridge register/
schedule bytes. build/crt-fp-order-trial.py/.json/.log retains that failed candidate.
The production source is restored exactly; no match is sacrificed to change layout.

Pinned LINK4.20.6164 advertises /ORDER:@filename; see
build/windows-code-order-link-help.log. Its C dialect prepends one underscore.
The first direct decorated-name trial causes LNK4037 warnings and wrong placement;
it is explicitly rejected in build/windows-code-order-trial/decorated. Remove exactly
one existing COFF underscore when writing each name, preserving remaining underscores
and @N decorations. This is linker-option syntax, not a guessed original symbol alias.
The c-names trial in build/windows-code-order-trial/c-names reproduces all1087 requested
positions with zero ignored names and verifies every complete linked body/reference.
Its independent pinned-LINK COFF companion proves private numeric bindings without
inferring addresses from instructions. All114 original import lookups remain.

decomp/code_order.json lists every source/symbol/original-RVA/complete-original-size
in authenticated RVA order. tools/code_order.py checks target SHA, each inventory
fingerprint and the exact existing explicit/default whole-region mappings. The
1087 starts are unique and ranges nonoverlapping; multiple original regions retain
their individual complete mapped producers. Every actual compiled code definition
must occur once with its proper owner and isolated complete COMDAT. Unknown/foreign,
missing/extra/duplicate, overlapping, stale, altered, non-C-dialect and failed inputs
fail closed. No address assignment, instruction rewrite, section slicing, gap
insertion or shortening of differing functions is performed. The recipe authenticates
order rather than claiming historical source/compiler order or original section kinds.

Completion and the normal actual-index gate recompile all production owners, protect
all753 established matches and validate recipe coverage alongside the existing code/
data checks. Recipe and checker are conservative compiler inputs; partial adoption
or removal of an adopted component is rejected. Compilation failures remain explicit
blocked progress and cannot supply a production link. The source-order file is
regenerated inside each fresh production-link directory, hashed with all source and
support inputs and passed to pinned LINK. Ignored names or any map-order/owner mismatch
make link validation fail. /OPT:NOREF and complete source-code/private/import audits
remain mandatory. The controlled debug companion uses the identical ordering file.

The linked FP block now reproduces all four relative starts and all17 fill bytes.
Normalizing only independently verified original relocation targets makes all2016
bytes equal, including the bridge table and compiler alignment. The first trial is
build/windows-code-order-fp-trial.json. Original absolute base474C30 is still not
reproduced (trial472F30). All20 network relative starts and171 fill bytes must also
remain intact. All other original distances, missing functions, import-thunk/section
placement, unmatched code and complete absolute image layout remain reconstruction
work. Correct global source order does not turn a differing function into a match.

Fresh production receipts retain the order file, coverage and actual1087-position map
proof, complete object/image/map hashes, numeric private proof and original import
multiset. The final native component observer uses those actual-index objects and
real KERNEL32 exception continuation, preserving existing bounded packet/ABI/FP
oracles. The probe's extra entry/oracle/adapter never enter the production image.
This is native source execution under Wine, not original native/game acceptance or
unmasked hardware-trap certification. Two clean identical builds and exact executable
equality remain unfinished.

Initialized-data inspection also authenticates the shared numeric cells at4BC920..968:
two canonical80 values, infinity4BC940, negative indefinite4BC948, maximum4BC950,
minimum normal binary64 at4BC958 and negative zero4BC960. Existing owners are
crt_fp_status_raise,crt_fp_exception and crt_pow_special; the known40-byte library
numeric record is documented in windows_crt_pow_special_matching.md. These are live
numeric fields across owners, with a separate shared-storage recipe still needed.
Their backing, flags, bytes and public offsets stay unchanged in this linker batch.

## Raster functions in the Windows code section

The original PE places 14 LISA functions and 12 renderer functions in the
section named `code`. The 26 authenticated extents span 5,377 bytes between
RVAs 0x24E000 and 0x24F597. The remaining 150 bytes include self-exchanges,
NOPs and three zero bytes between the LISA and renderer groups. The original
section is writable initialized data with read/write permissions (0xC0000040).

The source selects .raster for these functions and .cdp for the CDP decoder
at RVA 0x99ABC. LINK 4.20 merges them into code and .data respectively.
The renderer destination is declared by an empty initialized-data COFF section
after the STACK metadata object. It has no symbols, runtime bytes, relocations or instructions. It lets the linker select the
original writable data class for the compiled function bodies. Directly naming
a code COMDAT `code` instead produces a code-class section before .rdata.
Merely changing its read/write permissions leaves the content type different.

The full comparison gate checks the destination of each compiled function
against its authenticated original region. The production link checks all
complete linked bodies against the unique original section names and exact
characteristics. It also verifies the STACK, code, .rsrc sequence. Original
absolute RVAs, function lengths, alignment bytes and other section layout
remain separate comparison requirements.

## Link response file

With the two full adaptive perspective emitters, LINK 4.2 built an image
with all eight original section RVAs. Its MISC debug record carried
`61 6D 65` in the three reserved bytes, where the authenticated record
contains zeros. Local metadata arguments, a local import library, and
a different response-file basename all retained the three bytes.

Two primary response-file trials used `/ORDER:@order.txt` for the same
order-file contents and object hashes. Both produced zero reserved bytes
directly from LINK. The complete PE differed from the absolute-path trial
by exactly those three overlay bytes. Passing the longer local name
`code-order.txt` retained the nonzero bytes. The production response file
uses the verified short spelling, and the companion keeps the absolute
path for its separate working directory. The strict overlay, order and
linked-code audits apply to the resulting images.

The native menu background and glyph caused LINK to emit the same
nonzero reserved bytes with the short order argument and an absolute
import-archive path. Two trials using the same ordered archive as the
local argument `ordered.lib` produced the zero bytes directly. This is
the primary response spelling. The private-symbol evidence link uses
the absolute path to that same verified archive.
