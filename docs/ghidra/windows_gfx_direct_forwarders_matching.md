# Direct native sprite forwarders

Authenticated standard Windows target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline b7ad0d5:762 relocation-aware matches,322 differences,zero blockers,
46 unreviewed. Owner: graphics_dispatch, complete graphics_dispatch.c. Scope
includes all32 existing owner routines and new roots5C900/19 and5C980/14.
Original source names and historical translation-unit boundaries remain unknown.

Fresh identity-first read-only Ghidra original instructions/caller xrefs are in
build/gfx-forwarders-ghidra.json; independent PE authentication is retained in
build/gfx-forwarders-authentication.json. Both xref queries return no recorded
callers. This is not proof that no indirect caller exists. No dispatch pointer,
caller or existing function body is changed to introduce new uses.

At45C900 the original loads image ID from ESP+8, descriptor from ESP+4, pushes
ID then descriptor, calls actual Gfx_SpriteImageOpNative at461360, removes8 bytes
and RETs with the actual callee's EAX unchanged. At45C980 it loads option from
ESP+4, pushes it, calls actual Gfx_SpriteReservedNative at461A80, removes4 bytes
and RETs with that actual result. Neither adds success1, argument validation or
a shortcut based on current known callee behavior. The latter callee's original
three bytes return0; the caller still performs the call and argument-slot read.
The329-byte image operation callee remains different and unfinished.

Two ordinary vintage C definitions appended to the complete existing owner
express these exact calls/returns. Descriptive new names identify forwarders;
they are not claimed recovered COFF/source names. No assembly, copied instruction
bytes, filler, address guess, new global, stub or header/type/assertion change.
Original inventory sizes, fingerprints and ranges remain unchanged. Track the
two genuinely reconstructed candidates, retain all existing code-order rows and
add only their complete regions in authenticated RVA order. Matching these
forwarders does not certify their differing image-operation callee.

Completion must rebuild complete owners and preserve all762 prior matches,
including the complete20-function network group. Fresh actual-index linking and
native checks must retain every old body plus the two new producers, all114
original imports, numeric backing and original source-code order. Native probes
use actual compiled callees and CRT allocation; they do not redirect calls to a
model or replace a production helper. Preserve malformed-input/fault behavior,
unchecked counts and ownership. Report partial scope honestly; native complete
game acceptance, absolute original layout, two clean identical builds and exact
executable equality remain unfinished.

## Measured complete-owner and native results

Both C roots match immediately, making34 of34 functions in the dispatch owner
relocation-aware matches. Full comparison records764 matches,322 differences,
zero blockers and44 unreviewed candidates. Unique matched code is183180 bytes,
up33. All1087 previously compiled function/reference tuples and1084 previous
comparison rows are unchanged, as are all runtime data, flags, relocations,
COMMON allocations, old correspondences and old code-order rows. There are now
1089 complete function/fragment producers across the same120 code owners.

Pinned LINK also restores all five starts in the direct-wrapper group at RVAs
5C900/5C920/5C940/5C960/5C980. Its entire142-byte span agrees after verified
relocation normalization:100 function bytes plus42 naturally emitted CC gap
bytes. The complete4109-byte normalized network span remains equal. These are
relative-placement/normalized-byte proofs, not original absolute layout or exact
executable equality.

The native observer passes4078 cases and7769071 independent checks. New probes
make960 calls through the image forwarder and256 through the reserved forwarder,
observing the same counts at the real callee entries with actual argument DWORDs
and return PCs at wrapper+15/+10. EAX, cdecl cleanup and nonvolatile registers
are checked. Image fixtures exercise real record allocation, name duplication,
replacement, automatic/explicit IDs, deletion and rejection before reading a
guarded descriptor; they use zero-height descriptors and do not certify positive
packing geometry or equivalence of the still-different image-operation callee.
Reserved options include raw all-one/high-bit words, with no normalization.

Two additional terminal processes protect an argument page inside a committed
real thread-stack fixture. They verify the original first-load faults, including
image-ID-before-descriptor ordering and the reserved wrapper's mandatory option
read even though its child ignores option. No fault is repaired/resumed. All11
terminal fault probes pass. Fifty-seven selected roots/helpers and all1089
production bodies are independently linked-byte verified through the controlled
COFF companion; no address is inferred from an instruction operand. The previous
file/audio/raster/LISA/race/hidden-USER32 checks remain in the same observer.
This does not execute the authenticated original or establish full native game
acceptance. The image-operation callee still compares371 versus329 original bytes.
