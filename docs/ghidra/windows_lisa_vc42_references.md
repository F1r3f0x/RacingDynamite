# Windows LISA short-entry address recovery

This extends the complete-module compilation batch documented in
`windows_lisa_vc42_rows.md`. Owner `lisa`; the shared CRT printf correspondence
also covers the production `log` consumer. Both owners and their reconstructed
RVAs were preflighted. The production queue does not compile the separate
legacy main/geputget fragments that also mention printf. No source body in
this reference batch changed, and no original extent or comparison was relaxed.

Target Windows PE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The local Ghidra session reported that identity first. It successfully inspected
the version entry and returned its call from `0045b170`; function lookups for
the other short entries and perspective wrapper failed because definitions
are absent. Authenticated PE instructions and existing tracked extents supply
their evidence instead. Historical rasterizer/scene/parent documents remain
available and their behavioral receipts are not current matching proof.

## Direct data/callee operands

| COFF symbol | Original VA | Instruction evidence |
| --- | --- | --- |
| `_g_lisaScenePolygonsRemaining` | `0050dd6c` | `0044b560` stores DWORD 1; full routine is 11 bytes |
| `_g_pLisaTransparencyLUT` | `0063c5b4` | loads at `0044caa2` and `0044cae2` |
| `_g_lisaActiveShadeTable` | `0063b5f0` | loads at `0044cac2` and `0044cb02` |
| `_g_lisaRasterizerWorkspaceAllocated` | `004b3ce4` | guards at `0044ff20`, `00452010`, `00452770`; final stores of 1 |
| `_g_lisaRasterizerWorkspaceA` | `0063b51c` | first allocation stores at `0044ff36`, `00452026`, `00452786` |
| `_g_lisaRasterizerWorkspaceB` | `0063b518` | second allocation stores at `0044ff48`, `00452038`, `00452798` |
| `_g_lisaRasterizerDispatch` | `0063b520` | `004527a7..004527ed`: eight stores at offsets 0,4,8,12,32,36,40,44 |
| `_printf` | `0046a500` | calls at `0045b4fa` and `0045b507`; existing named 61-byte CRT extent |

The four 17-byte polygon wrappers push respectively 0 or 0x50, load their
observed lookup pointer, call `0044cb20`, remove eight bytes and return. Their
original pointer entries are `0049c928`, `0049c92c`, `0049c938`, `0049c93c`.
The no-op polygon entry at `0044b560` occurs in multiple slots of the same
authenticated table. The renderer loads a signed opcode byte and calls through
`[EBP*4+0049c8e0]` at `0044c27e`. No new callback signature is invented.

The 56-byte workspace entries allocate 7208 then 2408 bytes through the
already-corresponded original malloc at `00469400`, publish the two pointers,
and set the shared guard. The 136-byte dispatch initializer has that same
prefix; the original then installs eight internal code-label values.
Their callback pointers occur at `004abe7c`, `004abe84`, `004abe80` in the
null-terminated initializer table `004abe6c`. The original parent iterates
the table and calls `[EDI]` at `0044f0bd`. Existing DEV-009/private code-label
and register-interface limitations remain; this does not establish link layout
or portable relocation behavior for those internal integer label constants.
The current C initializer still publishes continuation tokens 1..8, consumed
by its typed C row dispatcher. Those tokens are not original code-label
addresses. Do not replace them with copied addresses merely to make this
initializer compare while leaving its actual continuation implementation
unreconstructed.

The printf target is the already named CRT function at RVA `0x6a500`, code hash
`ed5882e648efe6314e582da142973e428c0c42ba90e311b3da568581151fc447`.
Its instructions acquire buffering for stream `004bb190`, form the varargs
pointer with `LEA`, pass format/arguments/stream to `0046c2f0`, restore buffering
through `0046d150`, and return the formatting result. The inspected PrintVersion
calls and arguments bind the source `_printf` relocation to this exact callee;
this is not a claim that a pinned CRT implementation itself matches all 61 bytes.

## Version literal operands

The 34-byte version entry pushes these exact addresses before its two printf
calls. The complete emitted literal bytes, including NUL, were compared with
the authenticated target at those addresses. Microsoft COFF literal names
below identify the actual pinned compiler symbols, not guessed string hashes.

| COFF literal symbol | Original VA | Complete C string |
| --- | --- | --- |
| `??_C@_0BD@JODJ@Compilation?50?491?40?$AA@` | `004bab20` | `Compilation 0.91.0\0` |
| `??_C@_0CA@GDAN@?6Lisa?52?5Development?5System?0?5?$CFs?6?$AA@` | `004bab5c` | `\nLisa 2 Development System, %s\n\0` |
| `??_C@_0BP@CKFH@Copyright?5?$CIc?$CJ?5UDS?0?51995?91996?6?6?$AA@` | `004bab3c` | `Copyright (c) UDS, 1995-1996\n\n\0` |

## Newly exposed perspective wrapper

Complete-TU compilation and the checked texture-context address correspondence
expose a 64-byte relocation-aware match for `Lisa_DrawRasterPerspectiveTriangle`
at RVA `0x516f0`, code hash
`055c0925a29006fab41283b09bd9d16828a428410124c1ad1a1e38787b37e3f1`.
The original packet flags/lookup/texture publications are followed by calls to
sorter `004512e0`, gradient `00450f90` and a final JMP to phase `00451470`.
Its pointer also appears at `00498579`; that location is pointer data, not a
function to disassemble. The compiler has produced the observed tail transfer.
The existing ADAPTED annotation is historical intent and was not promoted or
used instead of complete byte comparison.

All correspondences resolve complete COFF operands at the preferred image base.
They do not certify executable equality, actual linked placement, CRT provenance
or native game behavior. Differing and blocked entries remain unfinished.

Focused comparison of these entries plus the row finds seven complete
relocation-aware matches: the five polygon entries, version entry, and
perspective wrapper. Both workspace functions remain different by seven bytes:
the original starts `MOV EAX,[guard]; TEST EAX,EAX`, while the pinned C output
starts `CMP DWORD PTR [guard],0`. Their extents are still exactly 56 bytes;
the remaining normalized instructions agree. The 136-byte dispatch initializer
differs by 31 bytes because of the same guard instruction choice and its eight
C continuation tokens. It remains ADAPTED under DEV-009. The row remains blocked
on its disjoint regions. No difference or blocker is promoted to a match.
