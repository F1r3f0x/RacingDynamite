# Matching C recovery of font glyph release

Owner: the complete `decomp/src/font.c` translation unit. Scope: `Font_Unload`,
RVA `0x56470`, with all six sibling routines retained as preservation checks.
The baseline is `df2800cd`: 729 relocation-aware source matches, 74 differences
and zero blockers. This batch replaces an already matching assembly body with
matching C; it adds no function match or matched-code bytes.

## Authenticated instructions and callers

The original Windows image SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The complete 88-byte routine has SHA-256
`d398726038e727ae65ae4041981d9970b581fa2078b75d4e946c1dc0147a4009`.
Its original FPO row is `(0x56470, 88, 0, 1, 0x140A)`.

Identity-first read-only Ghidra evidence is retained in
`build/font-release-cpp-evidence/original-evidence.json`, SHA-256
`08296f5838759775fb9b0f0513426185d770bcd722f298bcd21e3bdaed01a779`.
All 94 memory reads in its 97 records are independently authenticated against
the file-backed PE. They include the entire release routine, its real 20-byte
graphics-dispatch callee at RVA `0x56D40`, and incoming caller windows. No analysis
changes are saved. The shutdown call at VA `0x456244` and teardown calls at
`0x4208CA..0x42093A` agree with the preceding release investigation.

The original clears `in_use`, visits all 224 live tag bytes in increasing order,
and releases only tags equal to one. Each selected handle is read immediately
before calling the real graphics dispatcher with operation zero. The callback
can affect later tags and handles. Neither tag nor handle is cleared by this
loop. It returns one without font-ID validation, a null-handle filter or a new
failure policy. The pinned C producer retains the unchecked, wrapping native
indexing and the original read, call, register and fault schedule.

## Complete-owner compiler context

The ordinary C loop uses the existing `FontSlot` fields, `FONT_GLYPH_COUNT`, one
real loop index and the existing dispatcher declaration. There is no inline
assembly, helper, new runtime storage, padding or instruction payload. The old
assembly is recoverable through Git history rather than a duplicate source file.
Every existing width, offset, frame and table assertion remains.

At the old definition position the complete C function has 88 bytes but exchanges
EDI/EBP base and index roles in one scan SIB byte at offset 33. Equal ordinary
effective addresses do not satisfy the strict comparison. Moving the complete
C definition before `Font_Shutdown`, after `Font_InitSystem`, recovers that byte
and preserves all seven owner matches. Placement before parsing emits 87 bytes;
placement before initialization retains the SIB difference. These are compiler
context observations, not evidence of historical source-file or function order.

`build/font-release-c-placement-controls-v2/report.json` retains five full-unit
placement controls, and `build/font-release-c-adoption/report.json` retains the
concrete proposal with its final annotations and comments. The latter source
SHA-256 is `24db28fb036cb43a87603cdffa45660a972be0b9dbbe74994d6fb47dd912597a`.
Actual compiler commands, complete sources, COFF objects and logs are retained.
The unchanged C profile uses the pinned compiler, `/O2 /Gy /Z7`, and the complete
production owner. Its non-debug non-code sections retain their full ordered names,
sizes, flags, initialized bytes and relocations. No address mapping or private
literal alias is changed.

The compiler now emits FPO fields `(88, 0, 1, 0x140A)` directly. The preceding naked
producer emitted `(88, 0, 1, 0)` despite matching its code. The C frame fields
therefore recover original debug metadata without a link-only frame patch.
Production-link validation must check the actual linked row at the linked entry;
original absolute placement remains unfinished.

## C++ controls and remaining hypotheses

Historical source language remains unknown. The unchanged complete owner also
compiles with `/TP` and retained C linkage, but its two readonly numeric objects
receive local names such as `_g_fontSpaceFactor$S1463`, leaving two unresolved
comparison identities. The C recovery under `/TP` additionally requires an
explicit conversion from the legacy opaque handle field to `GfxSpriteHandle *`.

Explicit external definitions for the existing numeric objects restore all seven
baseline code comparisons, but move their contribution from `.rdata$L0` to
`.rdata`. That storage change is rejected. The pinned compiler warns C4068 for
the tested `const_seg` pragmas; they do not repair it. A C++ placement control
matches the release routine but changes `Font_Shutdown`. None of these controls
is adopted, and none establishes that the original was C or C++.

Full results remain in `build/font-release-cpp-controls`,
`build/font-release-cpp-linkage-controls` and
`build/font-release-cpp-section-controls`. Production retains its C frontend,
headers, numeric definitions and section directives.

## Adoption and qualification

The recovered release loop becomes calibration case 15, across nine complete
owners. The previous fourteen cases remain intact. Two fresh baseline builds,
the bounded frontend/flag controls, full comparison, source-form preservation,
required tests, audits/exports, fresh production linking and the normal actual-index
gate remain required. No old behavioral receipt substitutes for those checks.

Expected accepted source forms change from 307/24/398 to 308/24/397 for assembly-free
C/C++, hybrid and assembly matches. The total stays 729 matches, 74 differences
and zero blockers, with 267,294 unique matched code bytes. These are source-function
and frame-recovery measures. Original executable layout, all remaining differing
functions, native game acceptance and literal executable equality remain unfinished.
