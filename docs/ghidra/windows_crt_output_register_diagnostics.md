# Formatter register and frame diagnostics

Owner crt_stdio;complete2466-byte original at RVA6C2F0,including all internal
switch tables. Target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first discard-only Ghidra evidence in build/crt-output-registers-ghidra.log
authenticates fourteen complete memory reads,all direct callee bodies and four
inventoried caller transfers. Independent raw-range authentication is retained
in build/crt-output-registers-authentication.json. Linear decoding does not count
the inline data as a complete instruction inventory;all2466 bytes stay in scope.

Eleven complete-owner C trials vary declaration order of flags/width/precision,
three reset orders,register declarations and signed prefix-byte spelling.
Every form emits2442 bytes and580 local bytes,versus the original2466 and584.
No dummy local,array-capacity change,alignment filler or new register interface
is introduced. Full sources,compiler commands,objects and strict comparisons are
retained in build/crt-output-register-trials. None is adopted;crt_stdio.c is
identical to the committed baseline. This does not exhaust all C lowering forms.

Current tracking confirms the small file-handle primitives already match;their
older difference documents are historical. Remaining CRT search/copy/move and
formatter constraints stay explicit. Source-built formatter identity,all locale
and malformed-format behavior,original executable layout and exact image equality
remain unfinished. Independent reconstruction continues through the existing
vehicle-effects caller after these diagnostics fail to improve the formatter.
