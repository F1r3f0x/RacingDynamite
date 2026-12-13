Current member-order follow-up: [original member selection](windows_runtime_bss_member_order.md). The520-byte wrong-order layout below records the earlier baseline.

# Private default-library zero storage

Baseline `3141a89c11ee63bf5397ae0d1ad02dfd77ecf74d` has 733 relocation-aware
matches, 70 differences and zero blockers among 803 source functions. Matching
forms are 332 C/C++ without assembly, 21 hybrid and 380 assembly bodies.
This batch identifies external runtime data and adds a mandatory linked-image
audit. It changes no game body, declaration, backing, code mapping, compiler
option, library input or final layout. It contributes zero source matches.

Ownership is the six real pinned LIBC members below. The shared-domain/font
owner is preservation scope: RVAs 0x56180, 0x56210 and 0x56270. Original private
storage occupies VA 0x525C1C through exclusive 0x525E2C. No existing game data
label is inside that span; the existing reset-word view begins at its exact end.
These observations do not infer unknown game allocation capacities.

| LIBC member | Original VA | Complete BSS bytes | Alignment | Incoming operands |
| --- | --- | --- | --- | --- |
| handler.obj | 0x525C1C | 4 | 4 | 4 |
| cvt.obj | 0x525C20 | 4 | 4 | 5 |
| 87cdisp.obj | 0x525C30 | 9 | 16 | 6 |
| stdargv.obj | 0x525C40 | 260 | 8 | 1 |
| cfout.obj | 0x525D48 | 48 | 8 | 9 |
| tzset.obj | 0x525D78 | 180 | 8 | 41 |

The complete contributions total 505 bytes. Their original ordering and required
alignment account for another 23 loader-zero bytes, a 528-byte span. All 66
original HIGHLOW operands into the entire span are accounted for, with 35 distinct
target addresses and none into alignment gaps. Sixteen existing original runtime
provider ranges anchor the code. Every complete contributing code section agrees
outside its COFF relocation fields. The provider ranges retain their original
whole-function fingerprints. External callee relocation identities and complete
library function equivalence remain separate from this data correspondence proof.

## Authentication and audit

An identity-first read-only Ghidra session inspected all sixteen anchors, incoming
callers and all data-reference sites. Every memory response was independently
checked against the authenticated Windows PE. All unsaved analysis changes were
discarded. `build/runtime-private-bss-placement/ghidra/original-evidence.json`
contains 161 responses; SHA-256
`40c1ac3590885495c4c18bf5c34b3512c0b7a8bb5b16de16d2478cbb12101d2c`.
Target SHA-256 remains
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
LIBC SHA-256 is
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.

`tools/vendor_private_bss.py` reads the locked library solely for evidence. It
requires all six complete member fingerprints, logical BSS extents and real code
anchor identities. It checks complete nonrelocated code, every BSS-reference
addend, HIGHLOW presence, consistent section bases, writable loader-zero bounds,
natural alignment, the entire incoming-reference inventory including gaps,
public runtime data ownership and absence of game/foreign aliases. It emits no
object or linker input. No library code or instruction payload is installed.

The production-link report now includes `linked_runtime_private_bss`. The audit
records original and linked placement separately and reports original relative
layout and exact placement as false while they remain unresolved. Existing game
code/data/frame, font/COMMON, library provenance and layout checks remain strict.
The staged gate prevents deletion of the adopted checker. Tests mutate a real
nonrelocated instruction, a private operand, an unrelated incoming operand into
an alignment gap, code/data ownership, game aliases and shared-section anchors.

## Rejected linker controls and remaining layout

Link-only controls use complete accepted game objects and unmodified pinned
libraries, from accepted tree `06f077d6ceae848c47f24fb0dab1811829092e92`.
The fresh baseline reproduced source image SHA-256
`0c2bc87d53bbe47db5d3dccaa429579825a6c9d1a1eed639446effd1b5a02e5f`.
The current private contributions occupy a 520-byte tail after the existing
shared zero domain, in another order, with 15 natural alignment bytes. Their
original addresses are still covered by shared game-domain reservation; removing
that reservation requires a qualified source/link recipe that supplies every
original zero byte through the actual libraries. No such change is adopted here.

Direct `/ORDER` of the public handler data yields LNK4065 and is ignored. Static
private names produce LNK4037; the 87cdisp code entry also cannot be ordered.
The established unexpected-order-warning guard rejects those controls. Explicit
`/INCLUDE` of six existing public runtime functions selects the private members
in the original order, but changes other runtime data layout: the existing scanner
locale check rejects the image. Removing COMMON ordering instead leaves their
order incorrect, and the mandatory COMMON audit rejects that control. None is a
passing production result; the warnings or failed checks are not suppressed.
Receipts and control sources remain in `build/runtime-private-bss-placement/`.

A separate bounded allocated-string C campaign also adopts no production change.
A dedicated complete owner, actual local declaration orders and four copy-address
forms still differ, at best by one SIB byte at offset 65 of RVA 0x60480/72.
The unchanged C++ hypothesis fails its bare return and implicit void-pointer
conversion. No historical language conclusion follows. Fresh original/caller
evidence is `build/graphics-string-unit-controls/original-evidence.json`, SHA-256
`54b6d41dbc705db3fe6cb29575a17946f516b348afa4aaa5b0c770b40e678ec3`.
The established assembly reference and every accepted C/C++ match are retained.

Function totals and executable bytes are expected to remain unchanged; fresh
completion, tests, calibration, audits, exports, linked verification, clean
reproduction and staged gates must establish that before commit. Original layout,
70 source differences, assembly-backed recovery and literal executable equality
remain unfinished. No external prerequisite blocks independent reconstruction.
