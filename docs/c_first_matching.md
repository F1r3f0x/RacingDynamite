# Recovering pure C

Use evidence from original instructions, data, callers and ABI to write maintainable assembly-free C in complete .c owners. An evidenced assembly bridge remains unfinished porting work. Preserve lifetimes and externally observable behavior. Isolate any necessary assembly bridge and record its private interface and minimum boundary. Use the pinned compiler for compatible x86 behavior and ABI. Direct experiments toward observable differences. Record specific verdicts, regressions, partial coverage and revisit conditions separately. Follow the behavioral acceptance gates in [the workflow](workflow.md).

The two graphics table walkers now have a complete C owner and separate behavioral contracts. See [the reviewed operations and limits](ports/gfx-table-walk.md). The frontend and allocation trials below remain historical evidence.

## Historical graphics table-walk trials

These trials describe the archived byte-matching workflow. Both functions can now be ported through differential tests of table reads, capacity changes, traversal, return values and caller ABI. The old register-allocation revisit conditions are historical.

At master 1ad952c both functions in graphics_table_walk.cpp have protected matches under VC4.2 /TP. A complete-owner /TC control with the same flags and the C++ linkage wrapper removed produced the following results against the protected objects.

| Function | C result | Revisit evidence |
|---|---|---|
| Gfx_FreeTrackedBytes (0x5F5F0) | 79 bytes. The loop comparison first differs at +0x20. | A C expression that preserves the live capacity read and emits the original operand order and signed branch. Reversing the comparison in source retained the difference. |
| Gfx_NextOccupiedResourceId (0x5F770) | 69 bytes versus 61. Separating the table load from pointer indexing restored 61 bytes. The first difference then moved to +0x0C. | A C expression that compares the current index against the cached capacity in the original register order while preserving when the records pointer is read. |

Both C trials preserved the relocation lists. The sources, commands and objects are in the private control directory `build/c-port-controls/017ed4c379084828b8de054a5824cd5d/`. Qualify the replacement C implementations under the current behavioral gate. See [the original ownership and ABI evidence](ghidra/windows_graphics_table_walk_cpp.md).
