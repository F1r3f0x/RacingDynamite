# Complete font measurement and drawing scans

The existing font owner, decomp/src/font.c, owns Font_GetTextWidth564D0/397 and
Font_DrawText56660/978. Original translation-unit identity remains unknown. This
batch preserves all708 established matches, the five other font bodies/references,
all existing headers/assertions/ranges/flags and canonical g_fonts backing. No
comparison normalization, range truncation, original instruction payload, helper,
padding or substitute production callee is introduced. Font_Parse remains different.

## Evidence and C limitations

Fresh get_program_info authenticates IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782 before read-only
Ghidra inspection of both complete bodies, their callers and the16-byte numeric
coefficient span. build/font-scan-ghidra.json retains that session; analysis changes
are discarded. Independently authenticated PE disassembly is retained in
build/font-native-scans-original.txt. Earlier behavioral descriptions are in
windows_font_get_text_width.md and windows_font_draw_text.md; their retired
Clang/behavioral receipts do not establish current matching results.

Width is called by UI layout and centering code. Drawing is called throughout the
menu/HUD, including the matched99-byte Menu_DrawNotifications4380. The complete
bodies use the existing two/four-argument cdecl interfaces. Their only non-inline
callees are the real private ST(0)-input _ftol46950C/39 and, for drawing, the
existing three-argument Gfx_DrawDispatch456D20/25. strlen is inline REPNE SCASB;
there is no inserted strlen helper or loop-bound cache.

Thirty complete-unit C variants are retained across build/font-native-scans-trials
(six coefficient/shared-or-split scan candidates) and build/font-scan-c-trials
(24 width candidates). Commands, full sources/objects, hashes, logs and strict
whole-region comparisons use pinned /TC /O2 /Gy /Z7. Public const/const volatile
factors prevent folding, but do not restore the original schedule. Width variants
emit350,357,372,379,390 or410 bytes versus397. Ordinary discarded-result/expression
forms remove the initial conversion; volatile forms retain extra stack accesses.
Locals and empty ordering barriers do not restore the original separate fixed
paths. Four separate C drawing scans emit953 versus978; the old shared pass emits
520 bytes with folded factors,526 with separate factors.

The documented assembly exceptions retain complete symbolic loops and real typed
operands. An initial symbolic candidate reproduces all397 and978 bytes under
strict relocated comparison. Moving the two numeric definitions after the existing
release routine preserves all five sibling tuples, including the still-different
427-byte parser. The final source keeps the actual _ftol interface declaration,
the existing glyph-release assertions and adds checked native frame/field views.

## Frames and behavior retained

Width borrows8 local bytes plus four saved registers: FILD scratch at+16, index
at+20, return at+24, text at+28 and font ID at+32 after saving registers. Drawing
borrows20 local bytes plus four saved registers: index+16, original X+20, point+24,
unwritten word+32, return+36, text+40, font ID+44, X+48 and Y+52. Early argument
loads account for the partially saved frame. Five new assertion groups bind those
layouts and every consumed font field. The height/FILD scratch aliases point.x;
proportional drawing spaces later reuse the no-longer-needed original-X word.

Width publishes1040 for font_id>=30 or zero in_use, then continues reading that
slot. Drawing returns1040 immediately for either condition without writing the
error global. Neither routine checks a negative ID. Nonzero mode returns2 before
text access or x87 conversion. Width accepts the original flag values and drawing
returns1 for empty/normal strings, ignoring the renderer result.

Signed bytes index presence at slot+30+character-32, widths at slot+1152 plus
twice that index and handles at slot+256 plus four times that index. Presence must
equal exactly1; present space takes precedence over fallback. Height and widths
are signed16 values; spacing and cursor arithmetic retain32-bit wrap. Missing
fixed spaces advance by height+extra_spacing. Missing proportional spaces use
the two floating multiplications without extra_spacing. No clamp is added.

The proportional flag is read once before choosing the native scan path. Drawing
measures only when alignment is nonzero, then rereads alignment. Centering uses
the signed truncated half of wrapped original-X minus measured-end-X; right
alignment uses twice original-X minus measured-end-X. Other values restore X.
Fixed glyphs receive the signed truncated half of height-width as an inset only
when those words differ. X and live caller Y are shifted8 with32-bit wrap.
Rendering is followed by fresh metric/spacing reads, without rechecking presence;
the next strlen and byte read see callback mutations. Caller DF is preserved.

## Numeric ownership and correspondences

New immutable C doubles g_fontSpaceFactor=0.35 and
g_fontPixelReciprocal=1.0/256.0 have verified VAs47AEC8 and47AED0. These are
numeric initializers, not original instruction bytes. The complete original span
is independently checked against those semantic values and the decoded FMUL
operands in both complete functions. Existing address correspondences contain
no other owner for either cell.

The complete font readonly contribution remains32 bytes: the unchanged16-byte
fontExit() prefix,0.35 at+16 and1/256 at+24. Previously the second private double
was the compiler-folded0.35/256. No duplicate pool, mutable cell or allocation is
added. Other data/COMMON contributions and public storage offsets are unchanged.
The obsolete private factor names were not configured address correspondences.
The compiler swaps the font object's .data/.rdata section-record order (old3/4,
new4/3). Each contribution retains its flags, size and relative public offsets;
the only payload change is the second numeric double. This is not original
executable section placement. Source factors reproduce the two original operations in order; at height20,
extended precision037F yields6 while double precision027F yields7 before adding
any other characters. The discarded initial height*256*0.35 _ftol remains observable
through x87 state and faults even for an empty string.

## Verification scope

Focused strict comparisons, full completion, the standard unit suite, provenance,
fidelity, export checks and normal actual-index gate remain required. Preservation
checks bind all prior matches,1087 physical compiled bodies, complete numeric data,
typed frames, assertions, headers, address maps, flags and append-only history.
SQLite, SQL/inventory/registry and both dashboards share the new snapshot.

Paired execution uses real source-built _ftol, compares registers, flags, x87 state,
memory/stack, ordered accesses and faults, and supplies explicit controlled renderer
behavior. Native diagnostics use the actual complete source objects and separate
authenticated PE input; only HIGHLOW relocation is applied to that input. Width
has no modeled callees. Drawing selects a controlled renderer backend through the
real dispatch pointer; this checks font/dispatch behavior, not framebuffer rendering.
Production linking independently verifies all1087 retained bodies and114 original
imports. Original absolute layout, two clean identical builds, whole-game native
acceptance and exact executable equality remain unfinished.

The scoped diagnostics cover1056 paired cases (944 returns,112 faults), all129
width and300 drawing instruction starts,496 independent arithmetic/layout oracles
and4900 native original/source pairs. Native checks confirm the height20 precision
split, caller DF, all general registers/flags, architectural x87 environment and
physical FP registers, complete font-table/text state and ordered renderer requests.
The diagnostic x87 IP/coefficient pointers use their independently known addresses;
reserved environment bytes are excluded only from that native state comparison.
The production comparator is unchanged. Signed glyph handles can alias header
fields: character-31's handle is alignment itself. Fixtures preserve that overlap
instead of assigning separate values to the same word.
