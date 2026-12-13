# CRT environment lookup argument order

Owner crt_environment_update; complete production decomp/src/crt_environment_update.c.
Primary RVA770B0/92 bytes, findenv. Baseline691bf9a has539 relocation-aware matches,
489 differences,one mapping blocker among1029 reconstructed functions;99 complete
production units compile. Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first readonly raw bytes/xrefs are in
build/crt-copy-concat-section-ghidra.json/log. Independent complete decoding and
the __crtsetenv caller are in build/crt-findenv-order-original.json. The original
loads the current vector and tests its first slot before reading either argument.
Only a nonempty vector loads length into EBX, then option into ESI. The prior C
reverses these two loads, leaving four differing operand bytes. An unreadable
length word can therefore fault after prior C has already changed ESI; original
ESI is still the caller's value. Argument order is an observed processor-state
property, not a new public API constraint.

Sixteen fresh complete-unit C candidates vary conditional caches, volatile views,
declaration order and register hints. Four match. Retain ordinary C with a guarded
nonempty-vector do/while loop, a typed volatile read of the length word into a
size_t local and an ordinary option local. The pinned compiler emits exactly the
original92-byte extent and references. There is no new assembly, header, global,
profile, address binding, validation guard or comparison change. The other three
unit bodies/references, existing four-byte pointer assertion and all data remain.

Lookup still calls actual _mbsnbicoll, rereads the current vector slot after the
call, accepts only '=' or NUL at the original count and returns the signed index
or negative entry count. Empty miss is0. It uses the live global vector base in
its final subtraction. NULL global/vector faults, unchecked lengths, mutated
entries/base/arguments and empty-vector argument avoidance remain as observed.
No ASCII-only lookup or host CRT comparison replaces the original call graph.

A fresh280-case original/source/prior component executes four complete functions
from three code units: lookup92, matched collation shim59, actual current749-byte
comparison core and matched bounded-count helper44. Six complete source objects
supply code/data;23 source initializer bytes are independently authenticated.
There are236 returns,44 memory faults,236 independent index oracles,880 actual
collation entries,804 comparison-core entries and1316 bounded-count entries.
Full ordered accesses/faults, GPR/EIP/flags, physical x87 and stack/data/global
storage agree between original/source lookup lanes. Prior C differs at eight
terminal argument faults and has no observed normal return-value difference.

The CompareStringA boundary explicitly models fixture return codes, stdcall cleanup,
volatile-register clobbers and declared memory/protection events:852 modeled calls.
It contains no ASCII/host comparison implementation. The common real comparison
core still differs by one CMP operand byte; this component does not claim its
complete original instruction equality. Successful native NLS/environment behavior
is not established by these boundary fixtures. API-boundary faults execute real
source up to an unmapped loader fixture; no original-code fallback is used.

A fresh pinned native observer plus every complete CRT object is archived and
linked with /NODEFAULTLIB,/OPT:REF and actual import/SEH support. Linking stops at
_Menu_InitModelDataThunk and _WinMain@16. The bound archive/object/compiler/link
receipts are retained under build/crt-findenv-order-native. No executable runs;
no replacement callbacks, forced unresolved link or native environment pass is
claimed. This is a concrete native-validation limit, not completed integration.

Full workflow, required tests, audits/exports, fresh production linking and the
actual-index rebuild remain required. The setter extent, one-byte comparison-core
difference, shared copy/search layout, LISA mapping,12 production-link definitions,
original executable layout and native game/image certification remain unfinished.
