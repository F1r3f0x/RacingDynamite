# Menu_SignDouble

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x0040FFA0`
- RVA: `0x0000FFA0`
- Size: 55 bytes (`0x37`)
- SHA-256: `f207a579298cd7cd8a712c6c8bf56d9e9802069fc4e23790d792ad8e8b5c36e3`
- Calling Convention: `__cdecl`
- Parameters: `double val` (8 bytes, `[esp + 4]`)
- Return Value: `int32_t` (`-1`, `1`, `0` in `eax`)
- FPO: `(55, 0, 2, 0)` (55 bytes, 0 locals, 2 parameter dwords, 0 flags)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- `0x0040FFA8`: `0x00479398` (constant double `0.0`)
- `0x0040FFBF`: `0x00479398` (constant double `0.0`)

## Assembly Implementation
```x86asm
0x0040FFA0: dd442404         fld       qword ptr [esp + 4]
0x0040FFA4: d9c0             fld       st(0)
0x0040FFA6: dc1d98934700     fcomp     qword ptr [0x479398]
0x0040FFAC: dfe0             fnstsw    ax
0x0040FFAE: f6c401           test      ah, 1
0x0040FFB1: 7408             je        0x40ffbb
0x0040FFB3: ddd8             fstp      st(0)
0x0040FFB5: b8ffffffff       mov       eax, 0xffffffff
0x0040FFBA: c3               ret
0x0040FFBB: d9c0             fld       st(0)
0x0040FFBD: dc1d98934700     fcomp     qword ptr [0x479398]
0x0040FFC3: dfe0             fnstsw    ax
0x0040FFC5: f6c441           test      ah, 0x41
0x0040FFC8: 7508             jne       0x40ffd2
0x0040FFCA: ddd8             fstp      st(0)
0x0040FFCC: b801000000       mov       eax, 1
0x0040FFD1: c3               ret
0x0040FFD2: ddd8             fstp      st(0)
0x0040FFD4: 33c0             xor       eax, eax
0x0040FFD6: c3               ret
```

## Authenticated behavior and assembly exception

The source owner is the complete existing `menu` translation unit, not a new
math unit. Read-only local Ghidra receipts `build/menu-sign-ghidra.json`,
`build/menu-sign-callers-ghidra.json` and
`build/menu-sign-preservation-ghidra.json` each authenticate the loaded program
before inspecting instructions. The original file hash above is unchanged.
The helper's two relocated memory operands read the immutable eight-byte zero
at VA `0x00479398`; both references and all55 instruction bytes are authenticated.
The following INT3 padding is outside the55-byte function and is not compiled
into its comparison range.

The first FCOMP tests C0 alone. Both a negative ordered value and an unordered
operand take the minus-one return. In particular, positive and negative quiet
or signaling NaNs return -1 when invalid exceptions are masked. They do not
reach the second comparison. Ordered positive values return1; positive and
negative zero return0. Each exit pops the retained input, and the final x87
condition codes and sticky exception flags are observable state.

The former plain C `val < 0.0` / `val > 0.0` body emitted41 bytes. VC++4.2
reversed the comparison operands into FLDZ/FCOMP(argument): it tested C0|C3
for the first branch and C0 for the second. A NaN consequently returned1.
Replacing the first predicate with `!(val >= 0.0)` produced the same incorrect
instructions. Adding `val != val` also failed: the compiler tested C3 alone
for equality, treating unordered as equal. The failed complete-unit builds are
`31e2c0eba0044545872e2e2dd6b639d2` and
`b4e0ec84fd594cddb4a4604adeb5e451`; the original HEAD object supplies the
independent negative control.

Named-zero C trials retained the correct operand order but emitted49 bytes,
reloading the input rather than preserving the original duplicate/pop lifetime.
Register annotations, local copies, common-result and conditional-expression
forms did not recover the complete instruction/status behavior. Rejected trials
are retained in `build/menu-sign-*-trials.json`. None supplies a matching claim.

This function therefore uses a documented naked inline assembly exception in
its complete C translation unit. The exception spells the floating operations,
condition tests, local branches and returns as assembler mnemonics. It preserves
the original unordered behavior, x87 stack lifetime and status effects; it does
not emit instruction-byte directives, padding, a copied body or a callee model.
The zero is a C numeric initializer, with a DIR32 correspondence for each FCOMP.
No original instruction bytes are inserted into a produced object.

## Callers and complete-unit preservation

All18 direct calls are inside the four preview geometry routines at VAs
`0x0040EC20`, `0x0040F050`, `0x0040F6F0` and `0x0040F960`:

- `0x0040ECDA`, `0x0040EDFA`, `0x0040EF61`, `0x0040EF8B`, `0x0040EFEF`, `0x0040F019`
- `0x0040F25C`, `0x0040F286`, `0x0040F2F5`, `0x0040F319`
- `0x0040F79C`, `0x0040F7F3`, `0x0040F8FE`, `0x0040F928`
- `0x0040FAB2`, `0x0040FADC`, `0x0040FB4B`, `0x0040FB6F`

The fresh caller receipts cover their complete original instructions. Ghidra
has no function definition for the notification adder; its failed lookup is
retained as such, with raw authenticated reads used for the notification code. No caller
source body or signature is edited. The declaration remains at the original
source position and the naked definition follows the existing layout assertions.
This avoids regressing the established texture-page loader match at RVA0xCD60
through VC++4.2's complete-unit allocation sensitivity. Rejected declaration
orders, local names, register hints and constant names did not preserve that
match; their sources were restored. Final placement preserves all15 previous
menu matches and adds the sign helper as the16th. Source order is not a claim
that final executable function placement has been recovered.

The only new storage is the readonly eight-byte `g_menuSignZero` initializer.
The menu readonly section grows1520 to1528 bytes; removing that one record at
object offset1064 reproduces the previous section exactly. Writable data remains
88632 bytes, COMMON extents and the56025-byte .mntxt section remain unchanged,
and every existing layout assertion is retained.

The compiler's private notification-zero label changes from `$T28508` to
`$T28509`, and its readonly offset1072 becomes1080 following the new record.
The complete surrounding readonly data, the unchanged notification instructions,
and the original notification FCOM at VA0x004043A5 prove that the same zero
still corresponds to VA0x00479140. The obsolete label mapping is removed and
the new label mapped from that evidence. The sign zero remains a separate
original address; equal zero contents do not establish interchangeable addresses.

## Focused verification and limits

Complete-unit build `51257c7086eb4652960c3076645bffc3` produces a strict
relocation-aware match over the entire55-byte original range, with both zero
references resolved. All111 menu functions compile;16 match and95 differ.
The differing functions remain unfinished, including the spline lookup.

`/tmp/probe-menu-sign.py` executes the actual compiled helper against the
original in Unicorn, with original executable sections cleared from the source
engine. It checks3360 calls:280 binary64 patterns, six x87 control words and
empty/three-deep incoming stacks. Inputs include signed zeros, subnormals,
finite extremes, infinities, signed quiet/signaling NaNs and256 reproducible
random patterns. All return values agree with independent bit-pattern oracles;
all120 NaN cases return-1. The return stack, nonvolatile registers, input bytes,
ordered constant accesses, x87 control/status/tag words and eight register
values agree. There are no service models or source instruction fallbacks.
The old HEAD object disagrees on all120 NaN cases. Receipts bind the actual
complete-unit object hashes; source-identical rebuilds require fresh comparisons.

The changed compiler allocation also warrants a fresh spline preservation run:
153 paired cases,23 faults,13 deliberately bounded loop prefixes and117
independent oracles retain the original ordered accesses, faults, published
state and x87 register/status behavior. Full general-register agreement still
fails for that different function and is not claimed.

The full workflow, actual-index gate, material-data/component audit, tests,
tracking audit and export check must preserve all494 baseline matches. The
expected new total is495; only current recorded results establish that count.
Database and both dashboards are regenerated from the same full comparison.
This is a relocation-aware function match, not exact executable equality.
Unmasked native exception delivery, final link/layout and full native game
acceptance remain unverified. The previous retired behavioral-tool validation
paragraph is superseded by these fresh pinned-compiler receipts.


## Current complete-owner C recovery

This section supersedes the assembly exception for the current reconstruction.
Baseline ff6e5d06 has730 relocation-aware matches and73 differences among803 source
functions, with312 C/C++-only,24 hybrid and394 assembly matches. The complete menu
owner now produces this same55-byte native routine in ordinary C. Its existing
readonly zero, data layout, header/prototype and source position remain unchanged.
The old implementation remains in Git history; no duplicate source archive is kept.

The chosen source uses `!(val >= g_menuSignZero)` for the negative/unordered path,
then `val > g_menuSignZero` for positive and returns zero otherwise. This expresses
the original NaN-to-minus-one result directly, including both NaN signs, while
preserving positive/negative zero and ordinary ordered results. The emitted code
retains the initial argument FLD, both DUP/FCOMP/FNSTSW sequences, C0 and C0|C3
tests, all three input pops and original integer returns. Native x87 stack/status
and fault behavior follows from the entire instruction/reference identity; no
old component receipt is represented as a new execution receipt.

Eight complete-owner C controls test the real zero definition before/after the
function, ordinary/volatile views and less-than/not-greater-or-equal predicates.
All recover the55-byte body, all107 existing menu matches and complete non-code
storage. The final readable not-greater-or-equal version is recompiled after
comment/format cleanup. All114 menu code/reference tuples remain identical to
the previous accepted assembly owner; no private identity is renewed. The natural
compiler FPO remains(55,0,2,0), with no debug binding or new assembly exception.
No flags or data are changed to obtain this result. The existing /G5 complete-owner
profile is retained. Older41/49-byte controls describe their historical owner
contexts; the cause of their difference from this current success is not proven.
They do not establish a permanent assembly requirement or original source language.

Fresh get_program_info-first Ghidra inspection reads the full helper, incoming
xrefs and all18 reported caller windows. The21 responses are retained in
`build/menu-sign-highlevel-evidence/original-evidence.json`, SHA256
`33a6b7eacb8dff4c59be35d7f7699e357ad107bbbcc103fbdd4b819dfa77276c`.
Every returned byte is independently compared with the authenticated PE and the
separate project is discarded without edits. The two original FCOMP operands
still select VA479398; actual source storage is readonly and its full zero cell
is checked independently against that original address.

Sources, pinned commands, objects, compile logs and all complete-owner reports
remain under `build/menu-sign-highlevel-controls` and
`build/menu-sign-c-adoption/control`. The batch also records failed placement/mesh
counter-expression and raw-float-bit classifier hypotheses. No rejected candidate
is installed. `build/menu-sign-c-adoption/control-audit.json` independently repeats
all2184 whole-function comparisons from34 complete-owner builds and binds their
artifacts. Original/caller receipts total33 responses and26 memory reads.

The calibration corpus now has20 assembly-free C/C++ cases across13 complete
owners. Required validation includes two fresh matching baseline builds, complete
workflow,739 tests, fidelity/export checks, fresh pinned default-library linking,
all804 code/reference tuples,65 storage owners,1935 public definitions,1093 layout
assertions and the normal staged/commit gates. Expected totals remain730 matches,
73 differences and zero blockers; matching source forms become313 C/C++-only,
24 hybrid and393 assembly. Matched-code union remains267973 bytes: these55 bytes
were already matched and are not counted twice. The linked reconstruction is
expected to retain its previous hash. Exact executable equality, remaining
assembly recovery,73 differences,175 renderer bytes, original layout, two clean
release builds and native game acceptance remain unfinished.
