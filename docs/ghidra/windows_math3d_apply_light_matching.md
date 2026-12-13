Current compiler-private constant name follow-up: [windows_math3d_quad_matching.md](windows_math3d_quad_matching.md). The private names below describe the lighting batch; their values/offsets/addresses remain preserved.

# Native light accumulation: mixed precision and live state

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline68c04e0:520 relocation-aware function matches,508 differences and one
mapping blocker among1029 reconstructed functions. Math3d owns ApplyLight
RVA655F0,all785 native bytes. The source remains complete C in math3d.c.
Original source names,definition order and final linked placement are unknown.

## Original evidence and C reconstruction

Identity-first read-only Ghidra output in build/math3d-apply-light-ghidra.json
records complete disassembly,decompilation,the direct caller at4646D9 and its
64-byte context. The current PE independently authenticates instructions and
caller operands. The helper/constant follow-up authenticates the vector and
conversion closure and the scalar data cells. No original program or asset is
modified. The prior analysis is windows_math3d_lighting.md; its formula summary
is historical,including its imprecise use of floor for truncation.

The first normalized-difference dot is stored as binary32 before the distance
call. Distance squared and attenuation remain on x87; under the pinned flags,
the float casts express the native single-width constant operations without
inserting an extra spill. Multiply context scale by the spilled dot,then light
intensity,then attenuation in that order. The initial intensity access uses
the named offsetof(LightSource,intensity) view,which preserves the native
context-pointer-before-light-pointer loads. Direct member access reverses
those independent MOVs. Complete-unit trials show the offset view recovers
the native instructions; no assembly or altered compiler flags are used.

The native contribution comparison happens before edge setup. Nonpositive
height is checked only after both edge copies,subtracts,divides and RGB scale
reads. Do not move it earlier: zero height can set x87 exceptions or fault in
those inputs even though no output row is drawn. Width is converted once,
then each row computes its horizontal step before checking width. Reuse the
same float dot cell for initial and per-pixel results; hoist the two point
vectors to function scope. Keep the three channel scales as binary32 values.

A row offset and pixel offset replace a cached destination pointer. The native
reloads the destination argument after each point-distance calculation,uses
its offset for that pixel,and advances the point through the real vector add.
All three signed conversion results are calculated before pixel stores. The
upper threshold is256; negative results retain their low byte. Conditional
stores recover the original red/blue provisional write plus high clamp and
green's selected write. The original byte/flag/fault order remains strict.
Do not replace these with a lower clamp or generic safe color conversion.

## Scalars and ownership

The original instructions use binary32 one at47AF10,binary32 attenuation300
at47AFB8,and binary64 threshold0.005 at47AFC0. The current compiler emits
$T658 at readonly+4,$T659 at+8,and $T660 at+16 with those exact widths/bits.
Full instruction operand positions,original data and complete source initializers
authenticate these correspondences; numeric private names supply no addresses.
Those names have no conflicting definitions in the other baseline units.

The pixel FCOM reads binary32 zero at47AF14,the existing vector-normalization
cell g_math3dNormalizeZero. Reuse that same backing. The old ApplyLight-only
binary64 zero is removed; the entire first24 readonly bytes remain unchanged,
and the unit readonly contribution shrinks from32 to24 bytes. The separate
four-byte lightmap scale contribution is unchanged. No new data or COMMON
storage,header,layout assertion or production stub is introduced. All17 other
math instruction bodies and relocation references remain identical. These object
offsets do not establish final placement of the separately evidenced original
scalar cells; original executable layout remains to be reconstructed.

## Validation scope and remaining reconstruction

Trials use the pinned compiler,unchanged flags and whole math3d.c. Sources,
objects and logs are retained in build/math3d-apply-light-*-candidates. A first
staged-factor variant put declarations after a statement and is invalid C89;
it proves no compiler limit. The later valid C sets and selected
byte-offset01 candidate establish the recovered source form. Full extents and
actual relocations are compared without masking instructions or trimming data.

Component validation executes the complete root and real normalized-difference,
normalization,length,dot,distance,distance-squared,subtract,scale-divide,add and
39-byte FTOL bodies. It does not substitute successful children or call back
into original code from the source lane. The161-case probe covers149 normal returns and12 memory faults,including all
three x87 precision settings and four rounding modes. An exact rational rounding
oracle checks86 finite axis cases and their original byte-write order; all161
cases compare complete memory/access/call/register/flags/physical-x87 state. The
observed9143 helper calls include1751 real FTOL calls and2018 output byte-write
events,including fault attempts. No processor trap was observed in these Unicorn
fixtures; unmasked-control samples check status/state,not Windows exception
delivery. Ten prior-C fixtures differ in output bytes and two differ in fault
events. The diagnostic807-byte prior root is relocated to01000000 to avoid
overlapping its next original helper,and its obsolete double zero has synthetic
backing02000000. These diagnostic placements are not production mappings or
source/native fallbacks. Finite/precision/status,alias,guard and saturation
observations are separate from native game acceptance.
Full workflow,tests,audits,exports and the fresh actual-index gate protect every
established match. Production link still requires missing definitions; the LISA
multi-region mapping,original executable layout,two clean linked builds and
native startup/menu/input/audio/race/shutdown acceptance remain unfinished.
Relocation-aware function equality is not exact executable equality.
