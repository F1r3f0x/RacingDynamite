# CRT descriptor and stream comparison refinement

Owner crt_stdio, complete production decomp/src/crt_stdio.c. Authenticated image
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The retained layout assertions, canonical IO cells and native error paths stay
unchanged. Scope: get_osfhandle70D40/67, close6A9D0/199, filelength787C0/138 and
fcloseall6FB50/115. No range or address is inferred from a convenient code match.

Identity-first read-only Ghidra artifacts are build/crt-descriptor-bounds-ghidra.json,
crt-stream-count-refinement-ghidra.json and crt-stream-count-caller-ghidra.json.
The stream xrefs query returns no items; this is not treated as proof of no caller.
Independent authenticated inventory-range decoding finds Crt_TerminateStreams'
tail jump at0046A77E, and the full20-byte caller is inspected separately. It calls
flushall, then conditionally transfers to fcloseall when the exit-return cell is
nonzero. The saved project has no function object at0046A770, so its function
request reports FUNCTION_NOT_FOUND. Identity-first read_memory in
build/crt-stream-count-caller-memory-ghidra.json authenticates all20 bytes without
gaps; independent complete decoding is in build/crt-stream-count-caller-original.txt.
No function is created and no original project analysis is modified.

## Rejected descriptor trials

Each descriptor routine still differs at two CMP/Jcc bytes. get_osfhandle and
filelength require descriptor-versus-capacity CMP/JAE; close requires the opposite
capacity-versus-descriptor CMP/JBE. Seven complete-TU C variants per function
compare unsigned values through signed/unsigned views, pointer-width casts,
unsigned-long types or local captures. None recovers an accepted match; local
variants also regress established matches. All21 are discarded, and the three
source bodies remain byte-for-byte identical to HEAD. Concrete results and real
objects are retained in build/crt-descriptor-bounds-trials.json. These routines
remain different and unfinished; equivalent unsigned relations are not equality.

## Accepted stream loop

fcloseall has its complete115 bytes; only the final CMP opcode and signed branch
opcode differed at function offsets64/6A. Move the existing index increment into
the trailing condition: while(++index < g_crtStreamCount). There remains exactly
one volatile count read after each body/callback sequence. Stream index3 start,
active flags, successful-close count, dynamic-stream free/table reloads, unchecked
arithmetic and native order are retained. The complete native code match proves
the emitted ordering rather than relying on source equivalence alone.

The existing now-unused limit declaration is retained, with an explanatory
comment. It adds no runtime code or storage. Removing it in the first matching
trial perturbed the already matched chsize73800/359-byte body at two comparison
bytes; that candidate is rejected. Keeping the existing source context preserves
all44 prior matches and all58 sibling bodies in this complete59-function unit.
This is an observed VC4.2 context dependency, not a claim about original variable
names or historical TU boundaries. No dead declaration is added, assembly emitted,
padding inserted, compiler flag changed or comparison relaxed.

The initial seven loop trials and follow-up candidate are retained separately in
build/crt-stream-count-refinement-trials.json and -followup-trials.json. Full and
actual-index builds must preserve all497 prior matches, add only6FB50 and retain
all runtime data, relocations, COMMON extents and98 other complete units.

A relocation-aware function match is not exact executable identity. The remaining
three descriptor differences, production-link roots, original layout and native
game/release certification stay unfinished.

## Follow-up after b1d97f3

Fresh preflight covers existing crt_stdio _get_osfhandle70D40/67 and
_filelength787C0/138. Readonly identity-first Ghidra bytes/callers and independent
full original decoding/call windows are in build/crt-descriptor-guard-ghidra.json
and -original.json. Seven inventoried direct calls target get_osfhandle,35 target
filelength. The original bounds checks compare descriptor against capacity;
current C reverses the operands and unsigned branch, retaining two differences
per complete extent. No type/capacity/address/layout assumption changes.

Two fresh C local-index/capacity forms still differ by those two bytes and
perturb established functions elsewhere in the complete unit. Symbolic assembly
can match both complete bodies, but regresses existing stdio matches. Five
single/both-body and retained-existing-declaration experiments likewise fail the
preservation requirement. The least disruptive filelength-only variant with its
existing declarations changes matched Crt_OpenFile, _chsize and _sopen. Results,
complete candidate sources/objects/compiler logs and actual regression lists are
in build/crt-descriptor-guard-candidates/result.json and context-result.json.
No candidate is installed; the entire stdio source, data and headers are unchanged.
These are failed complete-unit experiments, not new matches or resolved blockers.
Independent math-name lookup reconstruction proceeds in its own existing unit.

## Parameter-identifier follow-up after e20d2a7

Fresh preflight and identity-first read-only full disassembly/decompilation/xrefs
are retained in `build/crt-descriptor-identifiers-ghidra.json`. Eight meaningful
parameter spellings for each of the three bounds routines produce24 complete-TU
trials under the unchanged pinned compiler/profile. Every candidate has exactly
the baseline59 comparison tuples:45 matches and14 differences. In particular,
each selected routine retains its two CMP/Jcc byte differences. The real complete
candidate sources, hashes, objects, logs and comparison artifacts are recorded in
`build/crt-descriptor-identifier-candidates/result.json`. No candidate is installed;
the full stdio source/header and all runtime data remain unchanged. The observed
context dependence does not make parameter renaming a successful remedy here.
Independent recovery continues with the missing wide string-type wrapper in the
existing locale owner; the descriptor functions remain unfinished.

## Existing-label follow-up after605ca10

Fresh identity-first full bytes/decompilation/xrefs for70d40/67 and787c0/138
are retained in build/crt-descriptor-native-labels-ghidra.json. Three complete-TU
symbolic variants retain every existing local and use ordinary invalid/done/
seek_end labels, testing handle-only, length-only and both bodies. Selected bodies
match, but the owner still regresses3..5 established stdio functions. The actual
complete sources/objects/commands/hashes/results and regression lists are in
build/crt-descriptor-native-labels-candidates/result.json. All are rejected; no
stdio source, header, address, flag, assertion or current claim changes. The
compiler-context remedy that worked for the renderer is insufficient here.
Independent release-loop recovery continues in the existing font owner.

## Control-expression follow-up aftere339eed

Baseline576 matches. Fresh identity-first complete original reads and references
are retained in build/crt-descriptor-control-ghidra.json. Twenty complete stdio-TU
C trials test early guards/returns, existing-local Boolean captures, conditional
guards, valid/invalid labels, do/break and combined/conditional error exits under
the unchanged pinned profile. No candidate matches its descriptor function;
equal extents still retain the two CMP/Jcc byte differences, and several other
forms also regress established siblings. All sources/objects/commands/hashes,
comparison results and actual regression lists are retained in
build/crt-descriptor-control-candidates/result.json. The entire production stdio
source/header remains unchanged. These functions remain unfinished; independent
race line-math recovery proceeds in windows_race_line_math.md.

## Superseding low-IO initialization and lookup evidence

windows_crt_lowio_init_lookup_matching.md records the accepted coupled complete-unit
schedules, two additional matches and five preserved helper outputs. Earlier C,
rejected context and matching results above remain historical and unaltered.
