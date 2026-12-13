# Menu presentation recovered in C

The complete existing `decomp/src/menu.c` owner uses the unchanged pinned VC4.2
C/G5 profile. Historical language, qualifiers and translation-unit boundaries
remain unknown. Baseline `a4d38a49de8152fd8b3a98ed0e7ec626f15a0349` has733
relocation-aware matches and70 differences, with353 assembly-free C/C++ matches.
This batch recovers the already matching68-byte presenter in C. It adds no total
function match and makes no original-executable-equality claim.

## Original instructions, callers and contract

Authenticated image SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Owner scope is `Menu_FlipScreen` at RVA3DA0/68 and its compiler-context dependency
`Menu_UpdateModelBufferSizeA` at101F0/28. Identity-first, read-only original
inspection is retained in `build/menu-flip-scalar-20261129/original-evidence.json`
(SHA256 `8fbfebc90e01b551ea0d0ec40bad0687c8bc3a1e2cd1650c1be63d4f1b796036`)
and `owner-evidence/original-evidence.json` beneath the same directory
(SHA256 `5e22c063b192370bdfc680e2f87109c94466b36d855c2254d11bff6aa7773921`).
Authentication records independently check complete ranges against the PE.

The presenter whole-body SHA256 is
`9a32c015a03b34d652eee9ddec6d993283b290852a8432df005fb828b254cee4`.
Real callers include menu initialization29A0, tick2C00, display initialization3B10,
audio initialization3BC0, transition43F0, page input9610, frame9FB0, backgroundB820
and script frameC740. It first calls audio3E70, reads mode4BE730 once, then reads
width47DC30+mode*8 before height47DC34+mode*8. The existing unchecked index and
shared width serve both stride and width arguments. Framebuffer4BE840 is read
amid argument preparation. The nine-DWORD cdecl copy56B70 is followed by caller
cleanup36, then the real one-pointer present56C90 and cleanup4. Both surface
arguments name the existing first native surface50E688. No extra guard, allocation,
call substitution or saved-register frame is introduced.

The C body captures mode once and spells the same width field twice; the compiler
emits one width read. Full extent comparison includes every instruction and all
nine relocations, not a prefix or normalized instruction subset. The old assembly
remains in Git history. The older presentation-schedule document describes the
previous implementation; this recovery supersedes its menu assembly limitation,
not its separate unfinished race presenter.

## Complete-owner dependency

Adding the real mode local initially changes private literal identities and flips
the signed comparison in the existing C model-capacity helper. Those controls
are rejected; a local target match alone is insufficient. The adopted helper
removes its redundant cached maximum and compares the existing live volatile
global directly with the wrapped sixfold payload length. Its `const void *`
argument and `void` result declaration remain unchanged. Every local is used;
no dummy declaration, new storage, path change or owner split is introduced.

The helper original SHA256 is
`70f61a5d32b8ce17c2ae0efeafa6ad52d8d992fb18c0230d8309db999b136873`.
Native code loads the argument to EAX, reads maximum4C4CA8 into EDX before the
payload word, computes uint32 length*6 with LEA/ADD, then uses signed CMP EDX,EAX
and JGE around the store. The complete compiled helper retains that order despite
the live expression appearing later in C. Its real model-chunk callerFFE0 invokes
it at10074 and ignores EAX. No inferred return-value API or chunk record type is
adopted. Modulo multiplication, signed capacity comparison and original bugs stay.

The successful `model-live-maximum/result.json` control retains all114 menu
code/reference tuples, all raw frames, ordered initialized/zero data, publics,
COMMONs and undefined identities exactly. Private names return to baseline:
there is no mapping, alias, CDP audit, header, profile, ownership or layout change.
The candidate source is reachable at
`refs/candidates/menu-flip-scalar-20261129/model-live-maximum`; its actual complete
owner build is `build/matching/cee0368f388e467193fa1f7941199a28/build.json`.
Separate-owner and alternate local/return controls remain rejected diagnostics.
Failed trials do not establish original assembly or retire recovery targets.

## Qualification and remaining work

The first completion attempt remains under `build/menu-flip-c-adoption-20261129/`.
Its full game comparison passed, but the renderer runtime gate rejected the missing
locked host zstd library. Fresh acceptance receipts after restoring that exact
runtime belong under `build/menu-flip-c-adoption-20261129/qualification-v3/`.
Required gates are complete production reconstruction, independent whole-program
code/data/frame/public and source-form preservation, all2069 existing assertions,
25-case calibration, full repository tests, fidelity/database/export audits,
production linking, fresh actual-index staged verification and normal commit hook.
Expected qualified forms are354 C/C++ (33985 bytes),30 hybrid (2755 bytes),349
assembly (232364 bytes). The733 total matches and269104-byte union stay unchanged.
Only an accepted commit establishes those new counts.

Smallest-first predecessor blockers and revisit triggers remain in the existing
scope/evidence records, including the63-byte descriptor constructor,66-byte square
initializer,67-byte square reader and the67-byte flag-preserving calloc wrapper.
Independent71-byte triangle-height C trials remain unfinished on read/register
and IDIV/epilogue scheduling. No reference is discarded or function retired.
The70 differing functions, remaining high-level recovery, complete code coverage,
final original layout/metadata, literal equality, two clean original-identical
builds and native release smoke checks remain unfinished.

## Build environment prerequisite

The stopped prior job returned exit1 at the renderer assembler runtime check;
it did not finish completion or qualify this source change. The host SONAME now
selects zstd1.6.0, while the unchanged assembler lock requires1.5.7. The cached
`/var/cache/pacman/pkg/zstd-1.5.7-4-x86_64_v3.pkg.tar.zst` contains the exact locked
`usr/lib/libzstd.so.1.5.7`, SHA256
`28305b9e5e67265edb2b72a6fbd1dcc501dab41816e650dec021a6644af59bbb`.
No package manager or host library replacement is required.

`tools/run_pinned_renderer.py` supplies the shared immutable library and its
SONAME symlinks through a read-only private mount over `/usr/lib`. It verifies
every original runtime/tool hash and the actual loader resolutions of both
assembler tools before executing the foreground build command. Loader overrides
are removed; foreign, missing and changed runtime resolutions fail closed.
The compiler, assembler, converter, six runtime hashes, semantic fragment source
and full-byte authentication are unchanged. The ordinary staged gate and hook
inherit this namespace. This prerequisite resolves the completion blocker for
RVA3DA0/68 and101F0/28; it grants no source or executable-equality credit.
