# Native triangle and lightmap quad setup

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline e51b276:521 relocation-aware matches,507 differences,one mapping
blocker among1029 reconstructed functions. Math3d owns RVA650B0,all1342 bytes.
The source remains complete vintage C in math3d.c. Original source filename,
compiler declaration order and final linked placement remain unknown.

## Instructions,callers and physical storage

Identity-first read-only Ghidra output in build/math3d-quad-ghidra.json retains
complete disassembly,decompilation,xrefs and caller context. The follow-up
build/math3d-quad-data-ghidra.json authenticates both output buffers and the
complete root again. Independent PE decoding binds every instruction and
relocation operand to the authenticated target. No original program is changed.

The existing three20-byte triangle records occupy51FEB0..51FEEB (60 bytes).
The existing four20-byte quad records occupy51FEF8..51FF47 (80 bytes). Both
are loader-zeroed .data beyond its initialized file payload. Their source
COMMON definitions already have exactly60/80 bytes; this batch adds address
correspondence,not new storage. Do not claim the12-byte gap between them or
the16-byte gap after the quad. Neighboring graphics controls and sprite packing
state remain separate. The inventoried instruction scan in
build/math3d-quad-buffer-consumers.json finds139 references in the root and its
baking parent63CD0. A preliminary broad span also included three references to
51FEF0/51FEF4 in a graphics routine; those are in the unowned gap and are excluded
from the final array scan. Exact intervals,not nearby labels,define ownership.

## Recovered C and preserved behavior

Cache all three double base coordinates before mesh reads or output stores.
Keep index,vertex-pointer and UV-pointer expressions live for each component;
the previous cached indices/UV pointer changed feedback when publication aliases
those inputs. Triangle coordinates are published as binary32 before staging
three double vectors. UV transfers remain raw32-bit copies. No bounds,finite,
null or degenerate-triangle guards are introduced.

Use two24-byte work vectors for all three squared-distance calls,then reuse
them for edge/apex normalization,projection and perpendicular height. Remove
the separate projection/perpendicular objects; their native storage is shared.
Use signed32-bit role indices and remainders by3,matching the original CDQ/IDIV
sequence. Selection still uses strict greater-than and retains native ties and
unordered behavior. The second comparison happens before publishing its float
candidate; the third compares the raw x87 return without an added spill.

Two ordinary float cells first hold selected/candidate squared distances and
later the edge/apex lengths. Their reuse and declaration ordering recover the
native192-byte local area. The projection factor is published as binary32 before
the scale call. Double UV delta variables express the original operand widths;
under the pinned flags their values remain extended on x87 across quad stores.
Long-double casts from the historical GCC contract caused different caching and
spill code under VC4.2 and are removed. Keep the resulting float publication,
input reload,write order and fault state; no tolerance or comparison masking is
used. All1342 bytes and actual relocations agree. No assembly exception,opaque
instruction data,padding,trimmed extent or compiler-profile change is used.

Complete-unit experiments are retained in build/math3d-quad-c-candidates and
build/math3d-quad-scalar-candidates. The selected double1-reuse source preserves
all17 other math instruction bodies. Shorter or differently allocated forms
remain rejected experiments,not completed reconstruction.

Changing local declarations shifts the three compiler-private lighting constants
from $T658/$T659/$T660 to $T652/$T653/$T654. The complete readonly data,offsets4/8/16,
widths and native addresses47AF10/47AFB8/47AFC0 are unchanged. Transfer those
correspondences by data identity; numeric names provide no address evidence.
There are no conflicting names in the other baseline objects. All headers,
existing layout assertions,ranges,COMMON sizes and other source/data are retained.

## Validation scope and remaining work

The bounded component executes this complete root and real vector children,
without successful-child substitutes or original-code fallback in the source
lane. Exact global outputs,ordered accesses,ABI/register/flags/full-stack/x87
state and fault prefixes are checked separately from independent finite geometry
oracles. The252-case fixture set has241 normal returns and11 memory faults,
with4802 actual vector calls and8450 shared write events. Exact rational
precision/store arithmetic checks44 finite collinear/Pythagorean cases and
selects all three longest-edge roles (12/20/12). The other rounding modes and
special/degenerate values use full native/source state pairing. Three prior-C
fixtures differ in shared output bytes and four differ in fault events; do not
claim a numerical defect for ordinary fixtures whose output bytes still agree.
No processor trap was observed; Windows exception dispatch is not validated. These observations do not execute the complete baking parent or certify
native game behavior,Windows exception delivery or executable layout.

Full workflow,163 tests,provenance/storage audits,exports and the actual-index
commit gate remain required. The LISA multi-region mapping,missing production
link definitions,original data/section placement,two clean linked builds and
native startup/menu/input/audio/race/shutdown acceptance remain unfinished.
Relocation-aware function matching is distinct from exact executable equality.
