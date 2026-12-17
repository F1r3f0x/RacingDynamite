# Native text-mesh resource pipeline

See the [current behavioral C review](../ports/mesh-inputs.md) for mesh
loader implementation, ordering, reviewed cases and limitations. Older
byte comparisons and implementation status below are historical.

Original Windows image SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline c7dc1d2 has786 relocation-aware matches,300 differences,zero blocked and44
unreviewed. New complete owner graphics_text_mesh covers loader61EA0/548 and its
only line scanner620D0/56. No established translation unit is split or modified.

Identity-first discard-only Ghidra reads authenticate both complete bodies,their
real callers and count/vertex/face formats and scale. Caller461BF7 and all four
scanner calls are independently authenticated. The loader returns a20-byte
resource-list value through the native hidden stack result pointer. Its132-byte
private data contains only real count,coordinate,index,list,count-table and
60-byte primitive fields;all widths/offsets are asserted using existing public
types. The real graphics and sscanf callees remain unchanged and are not stubbed.

The first text line is skipped. A signed vertex count selects descriptor5,6 or7
at100/10000/100000;counts at least100000 return the zeroed list without allocation.
Negative counts retain the original path. Three binary32 coordinates per vertex
are multiplied by1000.0f with each live storage/scale reload. Each face line has
four integers;the leading count is ignored and the stored record always says3.
The published triangle count is parsed-face-count+1,including when no face exists.
Parse results,allocation failures,index values and capacities are unchecked.
Premature vertex EOF frees owned primitive fields and returns the empty list.
Success inserts the primitive,appends a zero terminator and frees its owned fields.

The line scanner deliberately ignores NUL while seeking the first CR/LF,then
skips CR/LF runs and returns NULL only at a following NUL. It can read beyond a
string terminator or fault;no safety correction is installed. Its first ordinary
C producer matches every one of56 original bytes without relocations. The
loader now matches all548 bytes with verified native references.

The writable "%d" count cell493C78 is reused from its existing HUD producer.
Two format strings and three original alignment zeros form one semantic24-byte
writable span4BAD10:faces at0,vertices at12. Separate arrays measured a spurious
four-byte gap and are replaced with the checked aggregate. Scale47AF6C is the
readonly binary32 value1000.0. No pointer or instruction-byte blob initializes
these data. Original full executable placement,sharing with future consumers,
whole-game execution and two clean identical builds remain unfinished.

The first committed C loader in576abac was558 bytes against548 original. Its
count-tier selection used three full-width MOV immediates and one shared call
instead of short immediate pushes;register allocation and x87 load order also
differed. Sixteen complete-TU C alternatives produced four548-byte,four549-byte
and eight552-byte loaders,all different. A further24 complete-TU trials varied
local declaration order and register hints. Even the548-byte best cases differed
in95 bytes:the compiler hoisted EDI initialization before the first sscanf and
exchanged EBP/EDI through the vertex loop. Native counter zeroing happens
immediately before construction;byte-offset zeroing happens only after the
positive-count test. That changes the
observable stack/register/fault schedule;equal extent length is insufficient.
Trials remain under build/graphics-text-mesh-c-trials and
build/graphics-text-mesh-loader-declaration-trials,with source and strict reports.

A documented symbolic assembly exception preserves the native132-byte frame,
all179 decoded instructions and three distinct20-byte hidden-result returns.
Every frame,field,element and format offset derives from sizeof/offsetof on the
existing checked C views. All prior layout assertions and volatile data qualifiers
remain. Ordinary C still produces the scanner and semantic initialized data.
No original instruction bytes,padding or opcode normalization is supplied.

Fresh identity-first Ghidra evidence is retained in
build/graphics-text-mesh-loader-ghidra.json with independently authenticated
reads/callers in build/graphics-text-mesh-loader-authentication.json. The real
caller461BF7 passes its hidden result first and consumes the returned EAX pointer
as a five-word value;its additional cdecl argument words remain caller-owned.
The descriptor fields and shared initialized data are unchanged.

Full completion must preserve all787 existing matches and all1090 other complete
function/reference tuples. The resulting queue has788 relocation-aware matches,
300 differences,zero blockers and42 unreviewed candidates;unique matched code
grows548 bytes to187114. The121 code owners,1091 complete code bodies/fragments,
four numeric data producers,five code-free metadata objects and114 imports remain.

Validation uses the complete production link and actual source-built heap,sscanf,
floating-dispatch and graphics dependency closure. The scanner exercises2048
byte/CR/LF/NUL cases and two terminal guard-page reads. Loader coverage includes
24 successful meshes,three premature vertex EOFs spanning all capacity tiers,
two allocation-free >=100000 returns,the hidden-result/nonvolatile register ABI,
and terminal x/y/z publication and hidden-result write faults. This does not
claim arbitrary malformed-input equivalence,whole-game execution,original layout
or exact executable equality. The actual-index gate independently rebuilds
staged sources and checks SQLite,exports,both dashboards and prior matches.
