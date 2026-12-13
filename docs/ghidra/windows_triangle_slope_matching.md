# Triangle slope compiler matching investigation

Owner: existing complete renderer production translation unit. Affected RVAs:
0x5D7A0 and 0x5E5D0, each53 original bytes, cdecl four signed DWORDs.
Target SHA-256: 7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first fresh Ghidra complete instructions and callers are retained in
build/triangle-slope-refinement-ghidra.json. The original performs signed
coordinate comparisons, wrapped DWORD differences, a left shift by8 and IDIV.
Equal-Y sentinel and division overflow behavior must remain unchanged.

Current source differs by comparison operand order in the first slope and
operand/branch order in the second. Source comparison/type/name trials have
not improved those differences and are restored. Complete-unit processor
trials are experimental; they must preserve every established match before
any setting is retained. No historical compiler setting is inferred merely
from a candidate, and no byte mask, instruction replacement or padding is used.

## Retained results

The complete41-function renderer unit retains its five established matches
under default, /G3, /G4 and /GB with no gains. /G5 loses the match at RVA57110
and gains none. All settings are restored; `decomp/matching.json`, renderer.c
and its headers remain byte-identical to HEAD before this investigation.
Results are retained in build/renderer-processor-trials.json. Comparison/type
and parameter-name trials are in build/triangle-slope-form-trials.json and
build/triangle-slope-name-trials.json; none improves either selected function.
The53-byte extents remain one/two bytes different and unfinished. Historical
native/modern-compiler receipts in older slope notes are not used as current
matching evidence. No assembly exception was introduced for either slope.
