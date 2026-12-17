# LISA four-level mip and quantized texture batch

The [current C review](../ports/lisa-adaptive-batch.md) supersedes the
historical compiler and native frame results below for production use.

Authenticated Windows target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline68fcca0:457 relocation-aware matches,465 differences,one blocker;
923 reconstructed functions in98 complete production units. Owner lisa, existing
complete lisa3d.c. Preflight declares RVA4DC60/1352, selector4B480 and caller4C1F0.
No original range, shared header, assertion, duplicate backing or comparator change.

Identity-first complete original/caller/selector reads and their xrefs, plus11
exact DWORD scratch reads/xrefs, are retained in
build/lisa-adaptive-batch-raw-next.json. All29 requests succeed with no gaps or
further xref pages. The semantic callee identity is established by actual selector
stores. Independently decode all1352 original bytes; this is a no-argument leaf
preserving EBX/ESI/EDI/EBP with ordinary RET and no callees.

The44-byte opcode17 batch retains the existing fast/full clipping distinction,
shifted-by-four winding and orientation XOR, wrapped depth sum>600, rejected-run
continuation, next-opcode read before count testing, and outer count compensation.
Retain signed option210's84 bias and92 for other options>=100, zero clamp only
after bias and final5999 cap. All packets occupy36 bytes; no guard is added.

Screen/UV metrics use the original wrapped signed shoelace operations with input
coordinates shifted8. Screen is multiplied3, shifted right1 then wrapping-absolute;
UV is wrapping-absolute directly. Signed screen>UV selects[-5], screen*4>UV selects
[-4], screen*16>UV selects[-3], and the remaining case selects[-2]. Every multiply
wraps before the signed comparison. The UV scratch is overwritten with the index.
Do not replace overflow or INT32_MIN behavior with floating ratios or saturation.

For selected[-5], compare mip[0] against mip[-5]. Equal entries use ordinary
opcode17 and the selected word plus polygon offset. Unequal entries use opcode22:
quantize first U/V by signed shift14, publish both DWORDs, then form
((offset + (quantizedV*16384)) * 4) + word_at(mip + quantizedU*16), all modulo32.
The table is reloaded as originally; negative quantized U keeps modular addressing.
Coordinate/UV pointer publication precedes opcode selection, followed by texture,
packet/cursor publication and bucket linking in the original observed order.

Canonical new DWORD scratch: cached vertices50DDE4, second word4CDC40, third
word50DD34, bounds/area50DD40, first word4CDC30, screen metric50DD70,
UV/selected mip50DDA0, active packet50DDD0, depth4CDC2C, quantized U50DD80,
quantized V50DE08. Exact operands and zero initializers authenticate each cell;
no inferred array extent or aliases to the other emitter scratch are introduced.
Existing scene/camera/polygon/mip/cursor/object/bucket backing is reused.

The initial C body compiled to 2,537 bytes in complete-unit build
`0ce193b3319447bea704b1fd0b69048d`. The original contains 1,352 bytes.

Fresh original/source execution covers1888 cases and4663 consumed polygons:
1200 emitted,3463 rejected. Mip[-5],[-4],[-3],[-2] occur56,27,22,1095 times;
1165 packets use opcode17 and35 use opcode22. The selected[-5] descriptor
comparison covers21 equal and35 unequal cases. Quantized U includes negative,
zero, positive and both17-bit extrema; U=-1 also exercises the original lookup
alias of descriptor[-4]. The separate4MB table fixture covers the entire signed
quantized-U address range and forbids writes. No static production array extent
is inferred from this test fixture.

All1888 input-read and output-write traces agree. An independent modular cyclic-
shoelace/packet oracle checks every texture, coordinate, cursor/count advance,
bucket chain and all128KB ordinary fixture bytes. Saved registers and stack
balance are checked. Dedicated metrics exercise equality at screen,4*screen and
16*screen, wrapped indices/arithmetic, signed depth/option edges and mixed batches.
The actual complete source object executes without callee models or fallback to
original code. Receipt: lisa-adaptive-paired.json beside that focused manifest.
Arbitrary aliases, concurrent mutation, native raster and full game execution
remain outside the component proof.

Earlier positioned-read definition trials leave the123-byte function's one CMP
operand difference and are discarded. RGB setup, placement, palette-addressing
and valid volatile-view trials add no match; one C89-invalid declaration-placement
variant fails compilation and supplies no behavioral evidence. File and math3d
sources are restored exactly to HEAD, preserving their established matches.

Full completion,163 tests, fidelity/provenance/export audits, fresh production-link
diagnostics and the actual-index gate remain required. SQLite and both dashboards
record differing results honestly. The
scoped VC4.2 global-optimization setting is an access-order workaround, not a
historical build claim. Differing functions remain unfinished; native raster,
original layout and whole-executable equality are unverified.

## Complete native body and frame

The identity-first Ghidra read agrees with all 1,352 bytes of the
authenticated original. The selector publishes this entry to slot 17 at
VA `0x44B4C5`. The dispatcher calls the selected slot through
`0x49C8E0` at VA `0x44C27E`.

The complete register schedule preserves mip selection, ordered scratch
stores, affine packet publication, bucket insertion and both exits.
The complete VC++ 4.2 COMDAT and its verified references agree with
the original.

The original 25-byte prologue loads the polygon cursor before saving
EBX, loads the vertex base before saving EBP, and publishes the cached
vertex pointer. FPO records eleven local DWORDs, zero argument words and
four saved registers. The production frame recipe checks that prologue,
both exits, the original FPO row and the compiler placeholder before
binding the existing COFF link record.
