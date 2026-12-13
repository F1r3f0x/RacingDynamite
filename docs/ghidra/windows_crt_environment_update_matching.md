# Windows CRT environment mutation and conversion

## Historical initial reconstruction (current scan update below)

The update unit owns conversion765b0/138, setter76e60/587, lookup770b0/92
and vector-copy77110/116. The multibyte-search unit owns77340/141 and
string-duplicate owns773d0/38. Original source filenames are unknown.
Read-only Ghidra inspection checked program identity before disassembly/xrefs:
build/crt-environment-update-ghidra.json/log and
build/crt-string-duplicate-ghidra.json/log. Raw complete instructions and six
inventoried direct caller contexts are in build/crt-environment-update-original.txt
and its callers JSON. The duplicate entry is absent from the original FPO inventory;
Ghidra metadata gives a contiguous38-byte body773d0..773f5. Its authenticated
call from77168 and complete instructions establish the boundary, not padding
or a prefix match. No original bytes are inserted in source.

The augmented original instruction/caller scan is retained separately under
build/crt-environment-update-with-duplicate-original.txt and its callers JSON;
it includes the newly inventoried duplicate entry and seven direct calls. Its
three actual calls establish strlen477400, malloc469400 and strcpy477480.
#pragma function(strlen, strcpy) retains the two separate authenticated calls;
it does not assert recovered historical compiler settings. The duplicate remains
44 versus38 bytes with frame, cleanup and return-code differences. No assembly
bytes, fake implementation or linked original code is substituted.

The wide converter uses actual WideCharToMultiByte64c394, codepage1/flags0 and
NUL-terminated input, queries size, allocates that size and converts each wide
entry. Query/allocation/conversion failure returns-1. Conversion failure leaks
its allocated option. Success increments the vector cursor and calls the real
setter with primary0, ignoring its result. The converter does not check whether
the wide vector itself is NULL before dereferencing it; no new validation is added.

The setter takes char *option, int primary, not the decompiler's char **. It
rejects NULL, absent '=' and empty names via real multibyte search. Empty value
means deletion. If initial alias4bb0dc equals current narrow vector4bb0d8, it
first deep-copies the vector, even for a later no-op. Both aliases can be NULL.
A primary operation may convert the real wide vector4bb0e0; otherwise insertion
creates narrow/wide sentinel arrays as needed. A failed second allocation leaves
the first allocation installed. It preserves all unchecked32-bit size arithmetic.
Lookup returns a matching index or negative entry count; empty-vector miss is0,
and the setter explicitly checks the first pointer to distinguish it from a hit.

Insertion grows the real vector with realloc and takes ownership of the supplied
option pointer. Replacement overwrites the pointer without freeing its previous
string. Deletion frees the existing string, shifts entries through the sentinel,
and shrinks the vector; failed shrink retains the shifted original vector. The
supplied deletion option itself is not freed here. Primary update allocates
strlen(option)+2, copies and splits the name, passes NULL to SetEnvironmentVariableA
for deletion, ignores the native result and frees only this temporary buffer.
Temporary allocation failure still returns success. Deleting a missing entry
returns immediately without calling the native API. Native setter IAT64c2f4 and
initial alias4bb0dc are authenticated by the original instructions; the alias's
four initial bytes are zero. There is no host getenv or synthetic vector backing.

The copy helper returns NULL on NULL input, counts the sentinel-terminated vector,
allocates (count+1)*4, calls the actual fatal _amsg_exit(9) on allocation failure,
and continues if it returns. It duplicates each entry through the actual _strdup;
individual duplicate failures are unchecked and therefore can truncate the new
vector at a NULL entry while later allocations continue. Lookup uses original
_mbsnbicoll and accepts '=' or NUL immediately after the matched name length;
there is no ASCII-only comparison or added length validation.

Multibyte search consumes codepage4bc05c and table4bbf58 without duplicated state.
Codepage0 delegates to actual byte search46f6b0. A nonzero codepage tests lead bit4,
consumes a nonzero trail byte, compares the combined unsigned high/low pair and
returns the lead pointer on a match. A dangling lead returns NULL, including a
search for NUL. Otherwise NUL search returns the final terminator. Values above
0xffff do not match the multibyte path; the single-byte fallback retains its own
low-byte semantics. The byte-string batch now sources that byte search; its complete extent remains
different. Its real entry correspondence is retained through the source inventory.

Focused complete-unit comparisons establish relocation matches for converter138
and multibyte search141. Lookup92 and copy116 each remain different by four register
operand bytes. Setter583 versus587 and duplicate44 versus38 remain unfinished;
comparisons keep all instructions, branches and extents. The previous collation
core also remains one operand byte different. Full workflow completion protects
all328 HEAD matches, rebuilds the whole queue and exports both dashboards and the
authoritative database together. The three narrow/initial/wide pointer records
have12 authenticated zero initializer bytes in their complete production objects.

Complete native environment integration remains unproven. The byte-string batch
now supplies production strlen, strcpy and strchr bodies, with code differences
and a declared two-region shared-copy mapping; its jump/block layout still
differs. Separate native byte-string/heap
checks do not establish full environment integration. No host CRT helpers, fake
globals or ASCII stubs replace these bodies. The combined-link diagnostic must
retain all remaining unresolved callees and the still-missing
DINPUT.LIB/DPLAYX.LIB import libraries. Full executable layout, startup/menu/race
smoke checks, two clean production links and image equality remain open.


## Current copy_environ scan-register reconstruction

Owner `crt_environment_update`, RVA77110, complete116-byte/49-instruction extent.
Fresh identity-first read-only evidence is
`build/crt-copy-environ-scan-ghidra.json` and its log. It authenticates Windows
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782,
records every instruction, the sole call at476EB0 and all210 caller instructions
of the native587-byte setter. Existing malloc469400, _amsg_exit469AF0 and
_strdup4773D0 correspondences remain unchanged. The setter itself remains different;
its current source is not replaced by this copy-helper reconstruction.

The prior C emitted116 bytes with four scan-register operand differences. Fresh
complete-unit experiments retain139 source candidates under
`build/crt-copy-environ-scan-candidates/`,
`build/crt-copy-environ-scan-more-candidates/` and
`build/crt-copy-environ-register-candidates/`. They cover equivalent loop forms,
peeling, declaration/function order, names, pointer qualifiers and count types.
None matches. Ten full-unit option experiments are recorded separately under
`build/crt-copy-environ-options/`: G3/G4/GB retain the four differences; the other
options change extents, and several regress the existing converter match.
No experimental option or source variant is installed in the production profile.

Eight guarded scan fixtures make the prior C limitation observable before any
callee: after the temporary has selected an unreadable slot at0x02002000, native
EAX holds0x02002000 and EDX0x02002004; C exchanges those registers. Ordered accesses
and the fault address agree, but processor state does not. These witnesses bind
the actual prior C object from commitd9a5638's staged build, not a reconstructed
stand-in. The assembly exception preserves that scan and caller-visible state,
while retaining the public char ** cdecl signature and a four-byte pointer assertion.
It emits the complete116-byte matching COMDAT, including all three real call
operands. There are no instruction-byte arrays/directives, padded/truncated ranges,
new global correspondences, mutable backing or allocator/string substitutes.

NULL input still returns NULL without calls. Counting consumes the sentinel;
the unchecked wrapped (count+1)*4 allocation remains. The output and input cursors
advance before each real _strdup call, individual failures are stored without
stopping later copies, and a final sentinel is written. A returning _amsg_exit(9)
continues into the copy/store path even when allocation returned NULL. Live second-
pass reads, alias effects and partial fault publications are preserved.

Fresh bounded component checks execute the actual complete compiled copy helper
at its authenticated placement with all other original code erased in the source
lane and execution restricted to its full range plus three declared boundaries.
There are356 cases:54 faults,297 ordinary returns and five modeled fatal stops;
288 independent vector and333 allocation-size oracles, including139 unchecked
individual-duplication-failure oracles. All ordered CPU reads/writes, recorded
calls/arguments, faults, fixture data, stack, full GPR/EFLAGS/EIP and physical x87
state agree. Fixtures cover misalignment, zero/large vectors, aliasing, readonly
and guarded pages, mutations between scan/copy, fatal return/stop, flags and x87
control/depth. Current manifest/object/probe hashes bind every fresh receipt.

The component explicitly models malloc's fixture allocation result, _strdup's
fixture return tokens and _amsg_exit's return/stop boundary. It does not execute
those helpers or certify allocation/string/fatal integration. The separately
matched production _strdup remains unchanged. Historical native byte-string
receipts are not reused to claim environment integration. Complete environment,
startup/game execution and original executable layout/equality remain unproven.

Full comparison and preservation audits must retain all508 established matches,
all98 other runtime units, the other three environment-update bodies/references,
headers, source data/COMMON and the complete matching configuration. This batch
adds116 matched code bytes; database and both dashboards are regenerated together.
The existing code-region blocker and eleven production-link unresolved symbols
remain unfinished work.

## Lookup order follow-up after691bf9a

The complete92-byte findenv now matches through guarded typed C caches and the
observed length-before-option load sequence. Other three unit bodies/references
and source state remain unchanged. See windows_crt_findenv_order_matching.md for
sixteen complete-unit experiments,280 fresh component cases with an explicit
CompareStringA boundary model and the fresh blocked native CRT archive link.
The earlier four-byte lookup limitation is historical. Native environment/NLS,
setter/comparison-core differences and executable equality remain unfinished.

## Setter control-flow investigation after a1d500e

Fresh existing-owner preflight covers __crtsetenv76E60/587. Identity-first readonly
bytes and caller xrefs are in build/crt-setenv-ghidra.json; independent complete
instructions and its complete138-byte converter caller (call476608) are retained
in build/crt-setenv-original.json. The current full C extent remains583 bytes.
Its deletion-loop register schedule, shrink-result branch, missing-delete return
placement and native-update pointer/mask registers differ from the original.

Two complete-TU trial sets contain48 and64 C variants, respectively: deletion
cursor/index sequencing and volatile pointer views, separate success labels,
shrink-result publication and native-value expression forms. Complete extents
range577..585 bytes; none matches587. Every variant preserves all three matched
sibling bodies/references. Exact sources, objects, compiler logs and comparisons
are in build/crt-setenv-candidates and build/crt-setenv-refine-candidates. No trial
is installed; production environment source/data, flags, maps and ranges remain
unchanged. The setter remains different and unfinished. Independent runtime
dialog reconstruction proceeds in its existing owner.
