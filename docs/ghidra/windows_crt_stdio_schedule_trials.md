# Rejected complete-stdio scheduling trials

Owner `crt_stdio`, complete `decomp/src/crt_stdio.c`. These are unsuccessful
experiments, not new matches or completed functions. The entire source/header,
all 59 definitions, canonical data and 45 established owner matches remain
unchanged in the subsequent small-block resize batch.

Fresh preflight and identity-first read-only Ghidra inspection cover:

- Crt_MapSystemError RVA6f8e0/105, _commit6fae0/111.
- _get_osfhandle70d40/67, _close6a9d0/199, _filelength787c0/138.
- _flsbuf6c1a0/328 and fwrite69b20/384.

Authenticated program SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
`build/crt-file-refine-ghidra.json` and `build/crt-stream-write-order-ghidra.json`
retain the program identity, complete original reads and xref requests.
Their -original.json files independently decode the complete extents and direct
caller instruction/argument windows. No guessed boundary/callee/global is added.

There are 272 unsuccessful complete-TU C trials under the unchanged pinned
CL10.20.6166 `/TC /O2 /Gy /Z7` profile:

- `build/crt-file-error-order-candidates/`: 64 index type/initialization,
  publication-order and for/while/do/break loop forms.
- `build/crt-file-error-register-candidates/`: 64 register-hint/loop/type forms.
- `build/crt-file-commit-candidates/`: 64 flag-width/view, comparison and control
  forms, still failing the native MOV/AND and capacity comparison schedule.
- `build/crt-stream-flush-order-candidates/`: 32 descriptor address/condition
  and register-hint forms, still failing the original lookup scheduling.
- `build/crt-stream-block-write-order-candidates/`: 48 declaration/initialization
  and signed copy-count forms, still differing in stack/register operands.

Each result.json binds complete candidate source/object/commands, real comparison
results and every changed/regressed sibling. No candidate changes production
source, flags, headers, layout assertions, extents or comparison rules.

Two symbolic error-map candidates match their complete 105 bytes but regress
seven or eight established stdio functions. The retained-local candidate changes
matched Crt_OpenFile, alloc_osfhnd, chsize, set_osfhnd, sopen, fprintf and
get_short_arg. Removing its old local also regresses free_osfhnd. Both are rejected;
`build/crt-file-error-assembly-candidates/` retains the actual code and regressions.
An isolated function match cannot authorize regression of sibling functions.

All seven original scope functions remain different. Their concrete limitations
are not repaired by truncation, altered comparisons, copied opcodes, fabricated
state or new matched claims. Independent evidence-backed work continues in the
existing small-block owner, documented in windows_crt_sbh_resize_matching.md.
Production linking, the LISA mapping blocker, full layout and executable equality
remain unfinished.
