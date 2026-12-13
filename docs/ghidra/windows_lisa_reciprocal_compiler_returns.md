# Compiler-managed reciprocal-address callback returns

Owner: `lisa`, complete `decomp/src/lisa3d.c`. Scope is the two smallest
unfinished high-level bodies in baseline `6f0642eb`:

| Symbol suffix after Lisa_InitRasterizer | RVA | Complete bytes | Original SHA-256 |
| --- | --- | ---: | --- |
| ReciprocalAddressA | 50684 | 15 | 8f7cfd0868763c30930a16d0551f1018f47d27651b1d78f037fba7e0d276ff5d |
| ReciprocalAddressB | 52EBC | 15 | 5d5d5c74146b451d0441d0462184a20629cd1669e57b3d3ac79e8d26188769c0 |

The authenticated target SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Fresh read-only Ghidra identity, both complete leaves, their complete121-byte
dispatcher4F070, both27-byte public adapters2BE0/3E6A0, callback data and xrefs
are retained in `build/lisa-reciprocal-c-recovery-20261129/original-evidence.json`,
SHA-256 `5df2625f3b3b6c42358b4d59ae6a8cea085864e713e7ba02fc1ecfc572c7842f`.
All14 responses and all five routine fingerprints are checked against the PE.
Unsaved analysis changes are discarded. Historical language remains unknown.

## Actual private interface and retained assembly

Each leaf loads the relocated table address into ECX, shifts it right2, publishes
it and returns with EAX unchanged. The actual dispatcher calls the pointer table
while preserving EAX/EBX/ESI/EDI on its stack. These pushes are register saves,
not evidence of C arguments. The existing three unused formal names are retained
as compiler context; they do not establish an original stack-argument interface.
The table and destination bindings remain49D3A8,4AFDEC and4B630C, with their
existing authenticated semantic storage owners. No fixed encoded address is used.

Remove only the naked attribute and explicit assembly RET. The three existing
ECX instructions retain the positive private-register interface; C supplies the
natural one-byte return in each function. This introduces no assembly or new
assembly exception. The entire15-byte instruction/reference tuples remain equal
to the protected originals. This is hybrid recovery: two compiler-generated
return bytes across30 matched bytes, not assembly-free C/C++ recovery or new
function matches. Prior reference implementations remain in Git.

Ordinary C address publication and a coherent raw-word bare-return C hypothesis
both emit14 bytes using EAX. They are rejected. An unchanged-assembly return-type
control preserves the full owner. These finite failures do not prove historical
assembly or exclude future C/C++ hypotheses. Retry pure recovery when a concrete
source/frontend/compiler-context mechanism preserves the native ECX/EAX schedule.

## Complete-owner preservation and qualification

The compiler-return experiment compares all105 logical owner functions, including
the split perspective body, and all106 physical instruction/reference bodies.
Every body, raw frame, non-debug storage contribution and public/undefined identity
is identical to the protected control. Headers, flags, linkage, declarations,
layout assertions and original values/zero cells remain unchanged. The complete
experiment is `build/lisa-reciprocal-c-recovery-20261129/compiler-return-hybrid/result.json`,
SHA-256 `f6512a8a5637994676cb84d7414787d66d531424186a9210d1aa8a31659f36d5`.

Both raw compiler FPO placeholders remain `(0,15,0,3,0)`. Original FPO records are
absent, as authenticated by the existing initializer debug recipe. That recipe,
its strict full-body checks and all seven native absences remain mandatory;
there is no metadata rewrite or new frame binding in this batch.

Fresh full qualification, all25 calibration cases, required tests, audits,
exports, production linking and the normal actual-index/commit hooks are required.
Their actual objects and receipts are retained under
`build/lisa-reciprocal-return-adoption-20261129`. Expected form changes are two
whole assembly matches becoming hybrid:352 C/C++,24 hybrid and357 assembly matches,
with733 total matches and70 differences. The30-byte transfer between form unions
does not increase the269104-byte matched union. Whole-executable equality,
remaining C/C++ recovery, final layout and native release certification stay open.
