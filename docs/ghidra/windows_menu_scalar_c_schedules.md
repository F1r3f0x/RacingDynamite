# Menu notification and selector C schedules

Existing menu owner, complete decomp/src/menu.c, unchanged pinned CL10.20.6166
/TC /O2 /Gy /Z7. Scope: Menu_DrawNotifications at RVA4380/99 and
Menu_FilterCarIndex at E690/27. Both producers remain C. The selector has one
empty, code-free compiler ordering barrier; no instruction payload or helper is
introduced. Existing public signatures, named types and layout assertions remain.

Identity-first read-only Ghidra evidence in build/menu-scalar-c-ghidra.json binds
the authentic target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782
and captures both complete bodies plus caller windows. Fresh data inspection in
build/menu-scalar-data-ghidra.json covers the selected index and pooled zero.
No DOS image, guessed address, padding, truncated region or relaxed comparison
establishes a match.

Notification traversal uses existing10-row text and timeout arrays, advancing
text by256 bytes, timeout by one double and y by16. The complete original pointer
end is timeout+10. Preserve the live delta, font-index reads, subtraction/negative
clamp/store order and actual Font_DrawText call. Original x87 status/NaN quirks
are retained; no new finite, range or input validation is added.

The selector reads its argument before testing it. Zero selects the live current
index; nonzero compares against one cached live index and maps equality to zero.
The code-free barrier prevents VC4.2 folding that read into a different CMP. The
source retains conditional reads, incidental registers, flags and ordinary cdecl.

The selected index correspondence VA63A45C is authenticated by MOV at40E698
(operand40E699) and MOV at40E69E (operand40E6A0). Its existing volatile int32_t
view becomes an exact typed extern onto the adopted shared-zero region:666
relative labels retain the same1634848 backing bytes and all665 previous labels.
The old four-byte standalone zero and its following four-byte alignment gap leave
the menu initialized contribution; other writable bytes/references only rebase
by that observed eight-byte deletion. No source buffer capacity is inferred.

The same readonly pooled +0.0 remains at offset1080 in the complete1528-byte
readonly payload. Its private name becomes$T28652 from$T28650, preserving type,
storage, payload and relative references. FCOM at4043A5 still addresses479140;
old aliases are retained. No other code owner uses the new private name. This
transfers an existing evidenced identity, not an address chosen from a name.

Complete-unit experiments retain32 index-based notification and21 selector C
forms in build/menu-scalar-c-trials. Pointer/goto/cache forms in
build/menu-scalar-pointer-c-trials recover each body while protecting every old
menu match. The combined trial includes the necessary typed backing migration
and preserves both entire matches plus every protected consumer. Failed forms
remain different; no source fallback or assembly-byte escape is used.

Execution, complete-unit context, whole-code retention and fresh staged-index
results accompany the batch. Font_DrawText remains a differing dependency;
modeled caller-boundary observations do not certify its rendering or native game
execution. Relocation-aware matches do not certify exact executable equality,
original absolute layout, complete non-code reconstruction or native acceptance.


The complete context inspection records30 changed physical function/reference
tuples among1087: the two roots,19 unchanged-source differing instruction
schedules, eight private-data identity names and one same-offset code-LABEL name.
The other1057 tuples remain identical. Every established match is protected;
changed differing code stays unfinished and receives no match claim.

Fresh paired execution covers247 cases,217 returns,30 faults and205 independent
finite-dyadic timer/selector data oracles. All49 instruction starts, GPR/EIP/flags,
x87 control/status/tag/physical-register state, observed environment, complete
fixture/stack memory and ordered memory/font-boundary/fault events agree. Five
masked x87 control words exercise precision/rounding; NaNs, infinities and extreme
values use paired machine-state evidence without an independent numeric claim.
Callback fixtures alter future timers, live delta/font values and text bytes.
The sole notification boundary explicitly models Font_DrawText; it neither draws
glyphs nor substitutes production code. The selector has no callee. Native
selector diagnostics link all complete source owners and execute both original
and source roots with actual CPU flags, guarded global/argument/return reads and
independent projection/immutability oracles. Only the known static fault address
and verified root-relative EIP are translated between native namespaces. The
original input uses the diagnostic HIGHLOW/RWX loader, not native game acceptance.

Full completion,243 tests, fidelity/database/export checks, source/data preservation,
fresh production-link retention/import/layout audits and the normal actual-index
gate accompany the batch. Matching history is append-only; authoritative SQLite
and both dashboards export the same current snapshot. Two clean identical builds,
original absolute layout and full executable equality remain unfinished.
