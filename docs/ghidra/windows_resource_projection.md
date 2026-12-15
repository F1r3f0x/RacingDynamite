# Windows resource projection leaves

Existing owner graphics_resources,complete production
`decomp/src/graphics_resources.c`. Source roots5EEA0/243 and5EFA0/125;matrix
dependency5EA20/282 is analyzed separately and remains unsourced. Semantic names
are Gfx_ProjectResourceVertices,Gfx_ProjectResourcePoint and
Gfx_BuildResourceRotation. Historical names are unknown. Target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

## Authenticated evidence and numeric ownership

Identity-first discard-only Ghidra evidence is retained in
build/resource-projection-ghidra.json. Independent PE checks authenticate all1141
returned bytes:the three complete roots,the412-byte caller5E880,20 numeric bytes
at47AEF0 and39-byte real ftol plus20 following bytes. Calls45E8BB and45E9CE bind
the matrix and vertex helpers. No direct Ghidra references reach the double leaf;
its interface follows complete instruction operands without invented callers.

The existing const-volatile binary32 scale g_math3dLightmapScale at47AEF8 remains
owned by math3d. New ordinary const-volatile numeric definitions40960.0f and
25600.0f bind47AEFC/47AF00. These are semantic fixed screen centers,not copied
instruction/data blobs. Source compilation and linked bytes must authenticate
the complete two-float span. No sine table,draw cursor,primitive layout or old
numeric storage is duplicated or moved to a new owner.

## Vertex loop5EEA0

Seven cdecl arguments are kind1 vertex parameters,kind2 projection parameters,
3x3 binary32 matrix,unused output pointer,and three binary32 translations.
The actual output uses the existing live g_resourceDrawNodeCursor. The unused
argument remains ignored even when inaccessible. Existing kind1/2 types and
all their assertions are retained. The matrix and vector view sizes36/12/24
are checked;they describe consumed values,not game allocation bounds.

Before testing signed count,the helper reads projection centerY,scaleX,centerX,
scaleY in original order and reads the vertex storage pointer. Positive counts
cache these values and translations,then consume three floats per vertex. Matrix
column sums are ordered X:(x*m0+z*m6)+y*m3,Y:(x*m1+z*m7)+y*m4 and
Z:(x*m2+y*m5)+z*m8,followed by their translations. Products and sums remain on
x87 with the original lifetime. Each output is converted through the real
ST(0)-input,signed64-result ftol;only its low DWORD is stored. Center addition
wraps as a DWORD. X/Y divide by unchecked transformed Z;depth is converted last.
Each store and subsequent four-byte cursor increment uses the live global,
including self-aliasing cursor writes and input/parameter feedback. Nonpositive
counts still perform the early reads but leave cursor and x87 input stack alone.

Initial C emits264 bytes. Sixteen complete-owner type/loop/cast/sum/scale variants
remain232..276 bytes and alter arithmetic ordering,registers,spills and partial
publication. The symbolic243-byte exception uses a checked60-byte borrowed frame:
16 saved bytes,12 private cached bytes,return and seven argument DWORDs. It adds
no runtime frame storage. All three actual ftol calls and x87 cleanup remain;
no helper replacement,manual opcode bytes,padding,relaxed extent or new flag is
used. The cached-field and fault schedule are part of the reconstruction.

## Double leaf5EFA0

Four cdecl arguments are binary64 vector input,binary32 matrix,binary64 output
and binary64 translation. It computes Y,Z,X in native term order before writing
output. It writes `(X*65536)/Z+40960`,then `(Y*65536)/Z+25600`,then Z. Multiplication
precedes division;no reassociation,zero-depth guard or extra store is introduced.
Source/output/matrix overlap retains the complete initial input snapshot.

Eight whole-owner C trials recover the125-byte body with split Y/Z sums and
separate multiply/divide assignments. Adding the vertex exception changes four
bytes in X operand order;one further split-X form restores the complete match.
The final leaf is ordinary C with no assembly or barriers. Existing input/store
qualifiers remain. A whole-owner comparison protects this match and all799 prior
matches after source context changes.

## Matrix dependency remains unfinished

5EA20 uses existing fixed sine storage,quarter-phase cosine offset40000000,
maskFFF3FFFF and shift18 as a byte offset,with exact2^-31 scaling. Its native
8-byte private span contains mixed binary32 intermediates. A whole-owner symbolic
trial produces279 bytes versus282 original bytes because the native four-byte
zero-displacement FSTP at+188 and FLDs at+196/+245 each shorten by one byte.
The rejected trial,source hash and compiler artifacts are retained in
build/resource-rotation-symbolic-trial.json. It is removed from production,has
no matching claim and is still unreviewed by the matching queue. No padding,
copied bytes or comparison exception fills those differences. Caller5E880 and
its other matrix/packet dependencies remain unfinished.

## Required validation and limits

Full workflow and the actual-index staged hook rebuild all121 code owners and
four numeric producers;all799 earlier matches,701 zero labels,old headers,
profiles and ranges remain protected. Only two source-order regions and two
numeric correspondences are added. SQLite,SQL,inventory and both dashboards
are regenerated from real comparison evidence. Existing source-link,imports,
private bindings and data/code layout audits remain required.

Source-native finite fixtures are generated independently with rational integer
arithmetic. Across24/53/64-bit x87 precision,four rounding modes,both DF values
and zero/one caller x87 operand,they check6144 vertex and6144 double projections.
Further alias,negative-count,zero-depth and nonfinite cases exercise cached views,
live cursor feedback and the real ftol. Seven terminal faults check projection
and header reads,early vertex access,first/second output publication,double
output and first matrix access. Existing16782421 cases and38 fault scenarios
remain required;no production helper is modeled or replaced. These probes execute
source-built code,not the original or complete game.

Different/unreviewed functions,complete outer resource logic,original absolute
layout,remaining metadata,two clean identical builds,native game acceptance and
exact executable equality remain unfinished. Relocation-aware function matches
are separate from whole-image equality and release certification.

## Shared projection and lightmap constants

The authenticated read-only span VA 0x0047AEF0 through 0x0047AF17
contains the following consecutive definitions. The last column counts
original HIGHLOW operands targeting each value.

| VA | Representation | Value | References |
|---|---|---:|---:|
| 0x47AEF0 | binary64 | 1 / 2147483648 | 18 |
| 0x47AEF8 | binary32 | 65536 | 8 |
| 0x47AEFC | binary32 | 40960 | 1 |
| 0x47AF00 | binary32 | 25600 | 1 |
| 0x47AF04 | binary32 | 256 | 9 |
| 0x47AF08 | binary64 | 0 | 1 |
| 0x47AF10 | binary32 | 1 | 6 |
| 0x47AF14 | binary32 | 0 | 2 |

The math3d unit defines this 40-byte group in its read-only numeric
contribution. Graphics resource code retains the named externals.
The two elements of the unit-and-zero array have independent original
references. The baker reads the preceding zero as a double.

Moving the declarations renumbers two VC4.2 private constants in
Math3d_ApplyLight. Its operands at offsets 0x57 and 0x228 address
the binary32 value 300 at VA 0x47AFB8. The operand at offset 0x69
addresses the binary64 value 0.005 at VA 0x47AFC0. The new COFF
labels are $T657 and $T658 respectively. Each operand and value was
checked against the authenticated image before rebinding.

The [reviewed C vertex loop](../ports/resource-instance.md#vertex-projection) compares the early field loads, projection and conversion order, cursor aliases and fault prefixes. The pinned compiler must scale each screen coordinate before dividing by depth.
