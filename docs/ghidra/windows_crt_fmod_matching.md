# Windows CRT x87 remainder operation

Owners crt_fmod and crt_fmod_entry; two new whole production units. Baseline73e8ca1 has417 matches,
464 different,two blocked among883 reconstructed functions and24 unresolved
production-link symbols. Scope is nine complete functions,887 bytes total:
fmod69910+10,_CIfmod6991A+10,Crt_FmodKernel69924+30,
Crt_IntrinsicReturnZero6D2A4+7,Crt_IntrinsicNanSecond6D2DD+42,
Crt_IntrinsicNanBoth6D307+63,Crt_IntrinsicReturnIndefinite6D346+29,
Crt_FpremCommon6DB76+518,Crt_AdjustFprem6DD7C+178.

Authenticated target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Locked LIBC identity and full relocation checks are retained in
build/crt-fmod-library-identity-next.json. Members820030(i386/87fmod.asm),
817434(i386/87disp.asm) and828516(i386/adj_fdiv.asm) authenticate every new code
byte, the full80-byte descriptor, the complete458-byte classifier/return region
and the94-byte adjacent workaround numeric region. Public archive labels and
terminal branches/returns establish all boundaries; alignment INT3s after469942
are outside the30-byte kernel, not silently trimmed from a function.

Identity-first original memory/xref receipts are
build/crt-fmod-closure-ghidra-next.json. Original nine intrinsic callers and the
full dispatch prerequisites are documented in windows_crt_private_math_entries.md.
The operation uses the real existing dispatcher/error closure;
a bare FPREM thunk would omit the descriptor, classification and CPU workaround.

Assembly exception: these are handwritten original assembly routines with private
x87 stack/register state, inherited EBP scratch records and quotient/status/control
preservation. C value arguments or modern fmod would change that ABI and behavior.
The source uses symbolic instructions, named data and branches, not instruction
blobs, _emit or linked archive bodies. Complete source functions occupy isolated
COMDATs and retain their full original extents. Existing dispatcher common entry
owner+65 is separately guarded; the top-NaN descriptor alias is the authenticated
second-NaN owner+2 and requires its complete owner to match before use.

Canonical startup-owned g_crtStartupFdivFeature at4BB09C remains shared; no new
flag backing is introduced. The old explicit __CIfmod correspondence is replaced
by the same automatically derived address once its real C definition is tracked.
New writable descriptor/numeric cells preserve the original .data mutability;
scalar initializers and the16-byte divisor-risk predicate table are semantic data.
Their separate address correspondences do not certify original linker placement.

## Source and compiler checks

All nine complete functions are relocation-aware matches,887 bytes total. This
includes both full518/178-byte workaround routines, not just the10-byte intrinsic
entry. Eight new candidates use authenticated archive entry labels and terminal
control flow; no existing code range is shortened, split or changed. The existing
nine intrinsic callers remain original-source evidence; the ordinary entry also
has its original complete10-byte body. The established dispatcher is reused as-is;
four of its complete functions remain different and are not relabeled as matches.

The global candidate O2 profile is retained. Disabling optimization expanded short
conditional jumps and failed six extents. Enabling normal optimization preserves
all lengths; explicit g_crtFpremRisk[eax] syntax preserves the original register
index, which VC4.2 discarded in the alternative bracket expression. The normal
entry uses pragma function(fmod) because otherwise the pinned compiler refuses a
C definition of its intrinsic. No compiler command-line options are weakened.

Static function-typed address+2 initializers also lose their addend in VC4.2.
Integer casts and indexed casts did not fix it; rejected manifests/objects are
retained in build/crt-fmod-alias-trials-next.json and the earlier focus builds.
The entry/descriptor unit declares an external42-byte code-address view under
the real NaN-handler COFF name. It defines no bytes and reads no code. Its array
address expressions retain the genuine0/2 relocatable offsets, while the kernel
unit supplies the actual complete42-byte naked function. This assembly-ABI address
view is isolated from the ordinary C function declaration in the other new unit.
All16 function-pointer relocations and every descriptor byte must agree with the
original. The three+2 aliases are guarded by the owner's full42-byte match and
its two-byte FXCH prefix; there is no duplicate tail, alternate stub, runtime table
patch or fabricated linker symbol. Both source units are compiled in full.

The descriptor is exactly80 initialized writable bytes; six numeric cells total60
writable bytes. The kernel object retains six zero alignment bytes between its
10-byte indefinite and16-byte predicate table. Source data order/padding differs
from original placement; these independent cell/descriptor bindings are not a
complete original .data recipe, linker layout or whole-executable match.

## Execution evidence

The focused manifest carries crt-fmod-native-receipt-next.json. Native checks use
nine complete production objects, the pinned compiler/linker, NODEFAULTLIB and
real kernel32 imports. All180864 finite binary64 cases pass an independent exact
rational remainder oracle across ordinary, intrinsic and direct-kernel entries,
FDIV feature0/1, twelve masked precision/rounding control words and policy0/1.
Incoming control, errno and two live80-bit values are checked. The legacy zero
handler returns positive zero even for negative-zero input; nonzero divisible
inputs retain the FPREM sign. No modern fmod is substituted as the oracle.

Native probe data fixtures are external FDIV feature, fastflag, errno, unused
fltused and the unused exception-pointer cell (five4-byte cells). Whole
crt_float_env also references setdefaultprecision from the untested fpreset body;
a probe-only fail-closed boundary exits40 if reached. It is never reached, never
returns a fabricated helper result and is absent from production linking. No
native FP-reset, unmasked exception or complete CRT/game execution is claimed.

The component receipt crt-fmod-component-audit-next.json compares2992 full
original/source ordinary/intrinsic returns. Real descriptor targets, held x87
values, quotient/status/control/tag, errno, callee order and saved registers agree.
It includes zero, finite, infinities and signaling/quiet NaNs,1040 actual87except
calls,736 masked handle/FP-status calls and1758 real adjustment/common entries.
Twenty-four genuine source functions are loaded, nineteen execute; the unmasked
raise/decomp/set-exp/status/clear branches do not execute. There are no service
models or successful boundary substitutions. Unicorn's NaN behavior is not an
independent native NaN oracle, so the paired special-value comparisons are not
claimed as native hardware certification.

All observed common-workaround calls take its direct FPREM fallback. The retained
slow branch has contradictory stable-operand predicates: DB82 requires bits8..10
of the DWORD at local+6 to be111, hence bits24..26 of the same operand's high
mantissa DWORD are111. DBDA..DBE0 later requires twice that high DWORD modulo32
to be zero, which would require those bits to be000. No input or comparison is
changed to make that branch appear covered. Its full original instructions remain
matched; asynchronous stack mutation and extended80-bit denormal scaling are not
covered by the native binary64 cases. Original bugs and unreachable code remain.

## Batch gate and remaining limitations

Full completion,163 repository tests, fidelity, provenance, import/factor checks,
data/caller/material audits, exports and the actual-index gate are required.
All417 established matches and all prior runtime material of94 units must remain.
Fresh production linking must use real source objects and metadata, never the
native probe's fixtures or fail-closed boundary. SQLite and both dashboards are
regenerated from genuine full comparisons.

The remaining private asin entry, game/render callees, two discontiguous code
blockers, different shared dispatcher/error routines, native unmasked traps,
original production layout and byte-for-byte executable equality remain unfinished.

## Linked 87fmod member

The cdecl entry, intrinsic entry and reduction loop form one 50-byte code
member in the original. Their entries at 0x469910, 0x46991A and 0x469924
have offsets 0, 10 and 20. The second and third contributions use the pinned
compiler's size optimization to retain their byte alignment across the two
translation units. The production link checks all instructions, both dispatch
jumps, the feature flag, the adjustment call and all 16 classification slots
in the 80-byte writable descriptor. This includes the two-byte interior entry
in Crt_IntrinsicNanSecond.
