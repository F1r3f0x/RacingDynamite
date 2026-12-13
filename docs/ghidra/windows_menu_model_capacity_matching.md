# Menu model capacity scalars and texture-loader preservation

Existing owner menu, complete decomp/src/menu.c, pinned CL10.20.6166 with unchanged
/TC /O2 /Gy /Z7. The new complete ranges are28-byte Menu_UpdateModelBufferSizeA
at RVA101F0 and25-byte Menu_UpdateModelBufferSizeB at10210. Texture loaderCD60
retains its established145-byte match; no new matched bytes are claimed for it.
Public interfaces, existing type assertions, headers and original ranges remain
unchanged. The two scalars move onto their existing shared-zero backing. The original Windows translation-unit filename is unknown.

## Address and instruction evidence

Identity-first, read-only Ghidra inspection in
build/menu-model-capacity-ghidra.json authenticates the target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
It records both complete bodies and their real397-byte model-loader callerFFE0,
including call sites410074/41007F and caller cleanup. Separate fresh inspection
in build/menu-texture-consumer-ghidra.json covers the preserved145-byte loader
and its caller. Original binary bytes are inspection/comparison inputs only.

Both capacity routines read the argument pointer first, cache their global
maximum next, then read the signed32-bit count at chunk+4. A multiplies with
LEA(count*3)/ADD(result,result), retaining32-bit wrap; B doubles with ADD. The
cached maximum is compared signed against the wrapped result. Only a smaller
maximum is replaced. There is no validation, overflow repair, NULL check, second
global read or new allocation bound. Incidental registers and flags, including
fault state before reading count and before publishing the result, are retained.

Two missing correspondences are added from decoded original operands, not source
comments or linked instruction guesses. _g_menuModelBufferSizeA is VA4C4CA8:
MOV at4101F4 references it at operand4101F6, and MOV at410206 references it at
operand410207. _g_menuModelBufferSizeB is VA4C4C54: MOV at410214 references it at
operand410216, and MOV at410223 references it at operand410224. These are the
existing volatile int32_t source views. Completing the evidence-backed addresses
exposes their old standalone eight zero bytes as duplicate backing inside the
adopted shared region. Both definitions become exact typed externs; two relative,
code-free data labels raise the existing recipe from663 to665 labels. The same
1634848-byte numeric producer, all prior labels, relative placements and source
assertions remain. No buffer capacity is inferred. Their old adjacent four-byte
zero contributions disappear from menu storage; the remaining writable bytes and
references are rebased solely by that eight-byte deletion. These relative backing
and address bindings do not establish final absolute executable placement.

The full comparison also exposes a private pooled-zero rename in the still-
different99-byte Menu_DrawNotifications4380. Read-only Ghidra evidence in
build/menu-model-pooled-zero-ghidra.json authenticates FCOM at4043A5 referencing
479140 and the complete eight-byte +0.0 value. In both old and new complete
objects the zero occupies readonly section9 offset1080; the entire1528-byte
readonly payload and relative reference identities remain unchanged. Old private
$T28665 becomes$T28650, with the same type/storage and no other code owner using
the new name. Preserve the old correspondence and add the new identity at the
same authenticated VA. No constant storage or instruction bytes are synthesized.
Nine tuple-only private-data name changes are distinguished from real instruction
changes; the original notification body still has18 differing bytes. The first
unrecorded completion attempt stopped at the duplicate-backing check; no blocked
or success result from that failed attempt was inserted into matching history.

## Compiler trials and preservation

build/menu-model-capacity-trials retains48 complete-unit C forms, two separate
symbolic leaves and their combined producer. C forms vary parameter/pointee
volatility, actual cached local order, unsigned wrapped/signed multiplication
and an empty scheduling barrier. None agrees with the full original body.
Resolved results retain the same real objects while supplying only the two
independently authenticated correspondences; no comparison is relaxed.

The combined symbolic leaves match all53 bytes but disturb the established
texture loader. build/menu-texture-preservation-trials retains36 full-unit C
consumer forms varying only live declaration/initialization order and scope.
None preserves145 original bytes in this context. The documented symbolic
consumer in build/menu-texture-symbolic-trial retains its entire previous
instruction/reference tuple. Strict comparisons preserve every established menu
match. No dummy local/type, instruction blob, byte directive, padding, COMDAT
slice, helper substitute or compiler change is used.

Texture loading still aligns its live destination upward to64KiB, checks eight
50-byte path records through real File_GetSize, returns-1 on nonpositive size,
caps each positive size at1MiB and calls real File_ReadAt with offset zero.
The read result remains ignored. It publishes one pointer per rounded64KiB page,
advances the destination and finally appends NULL. Original register-save order,
caller cleanup, partial page publication and failure exits remain intact.

## Fresh verification and remaining scope

The complete-unit context inspection in
build/menu-model-capacity-original-and-context.txt reviews35 original extents
and67 direct caller sites. There are34 changed physical function/reference
tuples out of1087: the two scalar roots,22 unchanged-source already-different
instruction schedules, nine compiler-private data name changes and one same-offset
local-LABEL rename. The other1053
tuples, including the entire145-byte texture consumer, remain identical. Context
changes in differing code stay unfinished; raw LABEL renaming is not classified
as a strict-match regression. All703 earlier matches remain protected.

The fresh paired probe executes actual authenticated original and resolved source
bodies in404 cases:372 returns,32 faults and368 independent data oracles. It
covers all68 instruction starts across the three complete bodies. Full GPR,
EIP, flags, global/input/stack fixtures and ordered memory/service/fault events
agree. The328 scalar cases cover signed extrema, multiplication wrap, growing,
equal and retained maxima, unaligned/guarded counts, twelve aliases, readonly
publication and suppressed stores, argument/global/return faults and both DF
values. The76 consumer cases cover nonpositive size at every file position,
64KiB rounding,1MiB capping, ignored read results, partial/late pointer publication
and stack/input faults. Protection changes are explicit fixtures, not fault repair.

The scalars have no callees. The paired texture probe explicitly models only
File_GetSize/File_ReadAt ABI, arguments, order and return values. Its model does
not execute a filesystem or file-payload transfers. Production code retains real
callees and the source lane cannot fall back to original instructions. Native
scalar diagnostics link all complete source owners and use separate authenticated
original input with HIGHLOW relocation and RWX probe pages. They compare signed
wrapped-result/global/input oracles, GPR/flags and controlled access-fault state.
Only independently known static global fault addresses and verified root-relative
EIP are translated between native address namespaces. Native texture/file/game
execution and arbitrary native physical-page equivalence are not claimed.

Full completion,243 unit tests, fidelity/provenance/export checks, strict complete
production-link retention/import/layout audits and the normal actual-index gate
accompany the batch. Fresh reports retain the actual compiler/support outputs,
object/input/compiler hashes and scoped observations. SQLite remains authoritative;
matching history is append-only and both dashboards export its current snapshot.
Relocation-aware function matches do not establish executable equality, original
absolute layout, native game acceptance or complete reconstruction.

## Complete C recovery of the two capacity readers and texture pages

RVA 0xFFE0 distinguishes the four little-endian tags li00, li01, li02 and li03. For li00 and li01 it passes the current stream pointer unchanged to RVA 0x101F0 and 0x10210. It advances to the next header by adding 8 and the DWORD at offset 4. That field is the payload length in bytes. The two C readers capture the live maximum, scale the unsigned DWORD by six or two, then compare the wrapped result as signed. The checks retain the signed overflow cases and the absence of an early range or null guard. The two zero-fill scalar labels, complete caller and eight file-path records retain their established identities.

The former C texture loader was recovered through Git history. It selects eight paths, requests their signed lengths, caps each at 1 MiB, ignores the read status, and records each 64 KiB page before the final null. Its 145-byte body and the 28- and 25-byte scalar bodies match all bytes and relocation targets in the complete pinned /O2 /G5 menu owner. The texture loader now obtains its original FPO record directly from the compiler (zero local and argument words, flags 0x1410). Both scalar frames have zero locals, one argument word and zero flags. The linked-image check verifies all three complete records.

Complete-owner controls compiled each subset of these three replacements. With /G5 all seven subsets reproduce the affected functions. The default processor and /G4 controls reverse the comparison sequence in the two leaves. An explicit packed or naturally aligned header type was tested both at the public prototype and in the function bodies. Those complete-owner controls changed the protected texture loader. The unchanged C++ input has SDK declaration conflicts, C pointer conversions and implicit trailing-NUL initialization. Separate C++ controls preinclude the original SDK, make the conversions explicit and preserve the initialized array lengths. These frontend results describe compiler behavior on this reconstruction. They do not establish the original menu language.

Of 114 physical menu functions, 107 have complete relocation-aware matches. Seven existing differences remain in configuration initialization, page-key processing, page background and frame drawing, track records, script-frame commands, and process controls. These seven C bodies can change code generation when the three assembly bodies are removed. All 107 complete matches are preserved after qualifying 24 compiler-private numeric spellings from their consuming instructions, unchanged readonly storage offsets, original base relocations and scalar values. For each new spelling the sole active defining owner is menu.obj. The adjacent writable cells and every non-code COFF contribution retain their existing contents and relative layout. A supplementary comparison, following direct flow and authenticated local jump tables, retains all 2,448 original bytes in previously observed call-anchored instruction runs across the seven unfinished functions and adds five. This count does not certify a complete match for any of the seven.

In the qualified /TP control with explicit game C linkage, the capacity readers match all 28 and 25 bytes. The 145-byte texture loader differs in 52 bytes starting at offset 3. The corresponding /TC control matches all three bodies. With default C++ linkage the three emitted symbols are decorated. Unresolved cross-unit name mappings in that control remain unverified. No game class or compiland language record was identified for these readers.

A paired x86 execution of the original and fully linked source images starts at each published function entry. The 292 scalar cases cover wraparound, equal maxima, unaligned and aliased inputs, the caller flags, denied and readonly pages, and 72 natural faults. The 486 file cases cover nonpositive sizes at each path, 64 KiB rounding, the 1 MiB cap, wrapped buffer addresses, negative and short read results, and the trailing null. For eight 1 MiB files the original writes 128 page pointers followed by the null. This runs beyond the reconstructed 32-slot declaration. The pinned compiler emits the same 129 writes with no added bounds check. The file services are modeled in these cases. The linked program uses the production file services.
