# Shared startup and system-font text span

Authenticated original IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline21cb47e9 has733 relocation-aware matches,70 differences and zero blockers;
333 C/C++ without assembly,21 hybrid and379 assembly-backed matches.

## Original bytes, fields and consumers

VA498820..4989DC is one444-byte writable, file-backed, pointer-free interval.
Its banner starts at0, graphics-error format at36 and the existing380-byte
system-font text at64. The original33-byte banner and27-byte display format
retain three/one zero cells before their following fields. These are verified
static image widths, not inferred heap allocation bounds. All original font
paths, case, diagnostic text and field widths remain unchanged.

Identity-first read-only Ghidra evidence is retained at
build/startup-resources-unit-current-context/original-evidence.json:6 responses,
SHA25694d695edc76068c59091ad5baf4a133214343feca2fd9484a1e07e414da7cd7f.
Complete655/405-byte consumers and all444 data bytes agree independently with
the authenticated PE. A separate original HIGHLOW scan finds exactly18 incoming
operands: three from Game_InitResources17EA0 and15 from Game_InitFonts18130.
Their complete native bodies have hashes6c13b716b211dc0cbbccf308ac2028daf82012e7edd6b47223654eab7cb04b52
and8b27c1333b4f0805ad58002f32ad42770199f1073fbf52b41e03df6e33661340.
The full span hash isdef8f06c6f29112fd8b60566616c2f4c16ca833326a94d70d98b96aa21b9860b.

## Source ownership and preservation

The ordinary C aggregate g_gameStartupText in resources.c owns all444 bytes.
The shared header retains the original SystemFontText structure and adds the
verified prefix/layout assertions. g_systemFontText is a source member view,
with no second backing or executable alias. Platform formatting calls use the
same canonical span. Both compiler-pooled startup format contributions retire.
Existing layout assertions remain. The pinned compiler and default runtime
libraries, selected C frontends and every original code extent remain unchanged.
Historical source languages and translation-unit boundaries remain unknown.

The earlier link has banner/error at49A1BC/49A1E0 and font text at49C198:
the two text regions are separated despite original adjacency. A single source
aggregate restores their relative positions and all observed zero cells.
Absolute original placement and whole-executable equality remain unfinished.

The first complete-owner proposal preserves platform matches but changes nine
font-loop operand bytes. Moving the existing font_id local into the loop after
slot_offset restores the complete405-byte match and unchanged raw frame. No
new local, padding, assembly barrier, address guess or comparison change is used.
The audit separately qualifies the compiler's CodeView S_GDATA32_16t declaration
and its SECTION/SECREL relocations in each consumer's discarded debug section.
Those records are not runtime operands; all18 actual PUSH consumers still pass
the complete source and linked-pointer checks. Malformed or foreign debug
references remain rejected.
The complete owner trials and444-byte data proof are retained under
build/startup-text-span-adoption. Game_InitResources remains unfinished; its
constant lifetime and coordinate scheduling differences are not credited as a
match. The original font failure writes before the -1 check and diagnostic-buffer
format call remain intact.

Full completion, compiler calibration, required tests, source/data/frame audits,
exports, production linking, fresh native smoke checks, independent reproduction
and normal actual-index/commit gates qualify adoption. This is relative data
layout recovery with no new function/high-level-source match claim.
