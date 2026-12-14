# Menu CDP header parser

The [current Windows CDP review](../formats/cdp.md) covers the C header
parser, public wrapper and decoder. The register interface and compiler
constraints described below refer to the original and archived builds.

## Historical matching evidence

Authenticated standard Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline884525e:782 relocation-aware matches,304 different,zero blocked and44
unreviewed. Existing menu ownership and all114 complete-owner RVAs are protected.
Root12580/131 reads a caller-owned packed34-byte MenuCdpStream and CDP header.
Fresh identity-first Ghidra reads authenticate the complete parser,its callers,
the48-byte decoder wrapper,the217-byte decoder,the256-entry dispatch table and
the saved stream pointer. Original source filename for the decoder remains unknown.

The parser caches file_data before publishing is_open0. It unconditionally reads
signature bytes1,2,3 before testing byte0 against C,then the cached bytes against
D,P,NUL. Only a valid signature reads the version WORD;only version100 proceeds.
It publishes palette=source+16 and both frame pointers=source+784 before reading
and publishing frame_count,loop_flag,width,height in order. The WORDs retain all
16 bits. Height is read after EAX becomes1;the saved ESI is restored before the
height store and EBX before is_open1/current_frame0. No capacity/version recovery,
null guard,transactional rollback or flag normalization is introduced.

The original C form short-circuits signature reads and emits129 bytes. Four full
menu C candidates combine bitwise eager checks/cached signature bytes with ordinary
and volatile stream/file views. They produce147,130,147 and130 bytes;the cached forms are130
bytes and also rename the notification constant,so are rejected. The adopted
symbolic naked assembly body reproduces all131 original bytes,without relocations,
raw encodings,filler,padding or lost source declarations. The pre-existing local
file pointer declaration emits no instructions/storage in the naked body and
retains the established complete-owner compiler context. Existing named types,
headers,qualifiers,profiles,address correspondences and data remain. The existing
EOF assertion gains all original stream field offsets and the34-byte size check;
no new declaration renames private constants.

The nearby decoder boundary remains unfinished. The original48-byte wrapper
passes its stream in EAX to the217-byte body and expects six other general
registers preserved. The current pinned C wrapper is27 bytes and calls a252-byte
cdecl child;the legacy GCC-only ABI attribute is inactive under VC42. The writable
256-entry dispatch table and code/data placement also remain unreconstructed.
No wrapper/decoder match,original executable layout or playback acceptance is
claimed by this parser-only batch.

Full completion records783 matches,303 different,zero blocked and44 unreviewed,
with186191 unique matched bytes,up131. Every earlier match is preserved. Exactly
two complete function/reference tuples change:header129 to131,and the unchanged
source of already-differing Menu_InitConfiguration(RVA4A60,original19362 bytes)
recompiles19227 to19206. The latter changes register choices and guarded resource
initialization scheduling;there is no added/removed CDP reference. It remains
unfinished. Its entire original body/callers receive separate authenticated
inspection. The other1087 complete tuples and all464 non-code sections retain
all payload bytes,flags,reference targets and public/COMMON definitions. Headers,
types,qualifiers,old assertions,profiles,correspondences and all688 canonical
zero labels remain unchanged. DB matching/verification history remains append-only.

A fresh pinned-LINK diagnostic retains120 code owners,three numeric producers,
four metadata objects,1089 complete bodies and114 original imports without
unresolved/duplicate symbols. Independent object/private-binding checks validate
all linked bodies. All earlier normalized code groups and688 relative zero-label
placements remain checked;original absolute placement remains unfinished.

The native observer uses actual production objects. It compares full caller arena
bytes with an independent ordered publication model over1024 signature variants,
128 header-WORD cases and256 stream/file overlap cases. Sixty-four hardware-traced
mutations verify cached signature bytes/source pointer and live byte0/version/WORD
reads,including changes to is_open after its initial zero publication. Three
no-access early-return cases verify lazy version/header reads. These1475 cases
perform3017455 checks,256 instruction checkpoints and64 live mutation events.
Both DF states and all four nonvolatile registers are checked at return.

Eleven terminal no-access faults validate exact original EIP/access direction/
address,stack/saved registers,DF and earlier writes:three unconditional signature
prefetches,a missing/cross-page version WORD,four later header WORD reads,the
initial stream-pointer read and the initial is_open store. No handler repairs
state or resumes invalid input. The existing native suite also passes262512
cases and61 terminal fault processes with its real production dependencies.
This is function/dependency validation,not CDP asset playback or native game
acceptance. The nearby decoder ABI/body/table remain explicitly different.

The284 repository tests,fidelity/provenance audits,authoritative SQLite/SQL/
inventory/function exports/both dashboards and the normal actual-index rebuild
gate accompany the batch. A fresh link/native/layout audit uses the literal
captured staged compiler outputs. Linked diagnostics remain linked_unverified;
two identical clean builds,complete original layout and exact executable equality
remain unfinished.
