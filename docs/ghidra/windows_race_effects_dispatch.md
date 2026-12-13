# Vehicle-effects dispatcher schedule

Owner race;complete existing decomp/src/race.c. Original filenames and source
boundaries remain unknown. Affected RVA2BC20 retains its complete81-byte FPO
extent and SHA256d33672defa9982f728dc98c27f56ff5ae48f973912b1aceb3557dadab49af565.
Target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first discard-only Ghidra reads are retained in
build/race-effects-dispatch-ghidra.log. Independent authentication covers nine
reads,the complete24-instruction dispatcher,its96-byte prefix span,all four real
callee bodies and its inventoried direct caller. No analysis project is modified.

The selector at5285C0 is read once. Its low32-bit product with racer stride484C
is added to the single captured base5DAFFC. Three volatile DWORDs at354/358/35C
are tested in order,stopping at the first nonzero. Only three zero values enter
2BC80,333E0,338D0,33F90,in that order,without arguments. There are no added bounds,
pointer checks,field normalization or callback substitutions. Negative/extreme
selectors retain wrapped32-bit addresses. The first callee's9816-byte body already
matches;the remaining three1262/1727/509-byte bodies remain different.

Fourteen complete-owner C trials retain all original locals and dependencies.
Capturing the raw selector before multiplying it in the final address expression
recovers the original EAX/ECX/EDX lowering and single EBX save. The register-qualified
form also matches but is unnecessary. Ordinary C shrinks83 to81 and matches every
byte/reference. No assembly,byte payload,padding,array change,object rewrite,
new global binding or comparison exception is introduced. The stale comment
calling the now-sourced2BC80 descendant unresolved is corrected.

Native scope uses twelve wrapped selectors,seven nonzero-gate patterns and four
signed nonzero values,across twelve masked x87 controls,both DF values and empty/
seeded physical x87 stacks:16128 no-op calls. Independent checks cover the entire
input arena,unchanged globals,all nonvolatile registers,ESP,EAX/ECX/EDX and defined
TEST flags. Ten guarded original-PC observations cover both global reads and all
three conditional field reads;two terminal observations stop at the actual first
child's entry. Saved EBX,original return frame,wrapped registers,physical x87 and
defined flags are checked. No real callee is skipped or replaced. Successful
four-child completion,arbitrary asynchronous mutation and native game acceptance
remain outside this bounded observer. Every compiled production body and prior
native lane remains retained and independently link-verified.

The linked dispatcher and following child must retain their original96-byte
relative prefix:81 source bytes plus fifteen natural linker CC bytes. This is a
required layout assertion,without inserted filler or original absolute addresses.
All prior numeric/storage/layout assertions and841 matches remain protected.
This bounded function/prefix proof does not establish exact executable equality.

+
+Tire-smoke follow-up: the complete509-byte33F90 descendant now has a strict
+source match in [the smoke schedule](windows_race_tire_smoke_schedule.md).
+333E0/338D0 and the smoke publisher34380 remain different;successful completion
+of the whole four-child dispatcher is still outside the native acceptance scope.
+