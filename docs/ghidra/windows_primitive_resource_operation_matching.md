# Native primitive resource operation

The [reviewed C operations](windows_primitive_descriptor_lifecycle.md#reviewed-publication-and-cloning)
supersede the archived assembly implementation described below.

## Historical matching evidence

Owner graphics_resources,unchanged complete decomp/src/graphics_resources.c.
RVA60150 covers419 bytes. Target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline24096c9 has789 relocation-aware matches,299 differences,zero blockers
and42 unreviewed candidates. The initial behavior remains documented in
[the replacement/control evidence](windows_primitive_replacement_control.md).

Identity-first discard-only Ghidra reads authenticate the entire function and
all real callers,including the text-mesh loader46201A. Evidence is retained in
build/primitive-resource-op-ghidra.json and independently authenticated against
the PE in build/primitive-resource-op-authentication.json. Every production
callee and global correspondence already exists;no address or capacity is guessed.

The previous C producer was398 bytes. Twelve complete production-TU C trials
retain explicit retry/delete/select/validate/publish blocks,alternate real slot
address order,and code-free compiler barriers. They compile to400/404 bytes and
preserve all70 existing graphics-owner matches,but do not match419. The compiler
omits native EBX zeroing before growth,commutes table comparisons,reorders the
candidate address calculation,and merges/repositions return paths. The complete
source/manifests/reports remain under build/primitive-resource-op-C-trials.

A documented symbolic assembly exception retains all137 decoded instructions,
the native four-register save area,first argument read order,three return paths,
growth retry and every live table reload. All field,descriptor and argument
offsets derive from sizeof/offsetof on existing checked views. No local frame,
new storage,raw instruction bytes,padding,flags change or comparison exception
is introduced. The ordinary C464-byte descriptor dispatcher remains matched.

With a NULL descriptor,only IDs above7 and below the live signed capacity can
free a record. Current fields are released when non-NULL,the live slot is read
again before freeing its allocation,then the live table is read again before
clearing the slot. The cursor lowers to the removed ID when appropriate,even
for an empty slot. Other removal IDs return0 without a new guard or dereference.

With non-NULL input,ID0 grows the real table until its signed cursor is below
capacity,then scans following slots and publishes the next cursor. Existing
nonzero IDs reject negatives/out-of-range values. The selected record releases
its current fields,reloads the slot,allocates60 bytes only for a NULL slot,and
reloads it again before REP MOVSD copies all60 input bytes. There is no CLD.
The name is cloned,and four independent live kind tests select real parameter
copiers. Kind5 remains shallow. Owned mirrors copied from the input remain stale;
this entry does not republish them. Aliased replacement and allocation failures
retain their unchecked native behavior. No ownership/safety bug is fixed.

Validation uses the complete production link with actual source-built heap,
growth,constructors,copiers and cleanup. Native fixtures exercise insertion,
replacement,removal,invalid IDs,cursor holes,growth and ownership behavior;
guard-page observations check real argument/table/publication boundaries.
Existing descriptor/text-mesh/scanner tests remain in the same full closure.
These component observations do not claim every callback/self-alias state,
whole-game execution or original executable layout.

Full completion and the actual-index gate must preserve all789 prior matches.
The other1090 complete function/reference tuples retain their bytes and targets;
two existing switch owners only rename scoped LABELs at unchanged offsets.
All467 non-code contributions,public symbols,headers,profiles,ranges and layout
assertions remain. The new queue is790 relocation-aware matches,298 differences,
zero blockers and42 unreviewed;unique matched code grows419 bytes to187997.
The121 code owners,1091 complete code bodies/fragments,four numeric data
producers,five code-free metadata objects and114 imports remain. SQLite,exports
and both dashboards derive from one fresh snapshot. Original layout,two clean
identical builds,native game acceptance and exact executable equality remain open.
