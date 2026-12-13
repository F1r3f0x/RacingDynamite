# Complete color square-table C/C++ controls

This compiler-qualification batch owns the current complete color.c and its
67-byte Color_InitTableOfSquares at RVA2260. Original source language remains
unknown. The implementation stays the protected assembly reference; these
experiments qualify no production source, header, frontend or profile change.
See [the original center and live mirror evidence](windows_color_square_center_matching.md).

## Evidence and complete-owner boundaries

Authenticated IGN_WIN.EXE SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The complete root instruction fingerprint is
1e969149395c43987ead4e6aeab054889c05a3358b960ba6b09433a085353e9e.
Ten identity-first, discard-only Ghidra responses covering the initializer and
three complete builders have SHA256
bb1500c36de5942b426a67bd3e893b26730acb441ea533dfbe17e5ae2a6233ed.
Retained responses are reauthenticated against current target bytes before the
follow-up experiments; no new Ghidra session is claimed for those follow-ups.
Independent PE decoding verifies direct root calls at402327,4023C4 and402466
from builders2320,23B0 and2450, including two absent from Ghidra's root xref list.

The original saves only ESI, uses ESI for index and EDX for byte offset, keeps
pointer/value in ECX/EAX and has no local DWORD. It compares the center against
the pointer cell, then preserves the two live pointer reads, positive store,
mirror read and mirror store. The actual pre-mirror NOP and all67 bytes remain
part of the strict comparison. Source center300 is an existing typed view,
not a recovered original allocation boundary; no cell, value or backing changes.

Thirty complete-owner compiles use the pinned existing O2/G5/Gy/Z7 conditions
and both TC/TP frontends. Source-only trials retain canonical header paths and
one stable copied-source path per batch. Game C linkage in the C++ controls
preserves the observed callable interface without claiming historical C++.
Every current C reference control preserves all14 matches. The C++ reference
retains13 but grows the accepted nearest search28A0 from155 to171 bytes.
All30 actual objects receive independently repeated full-range comparisons:
420 outcomes with verified references, unchanged backing and public identities.

## Bounded hypotheses and outcomes

The first ten controls test the four existing semantic C forms under both
frontends: captured center, reversed guard operands, scoped index and ordinary
mirror accesses. C emits70 bytes for all four; C++ emits73 for explicit volatile
mirror access and70 for ordinary mirror access. The C shape saves EBX/ESI and
loads the guard pointer into a separate register. The73-byte C++ shape uses a
memory CMP but reserves an extra DWORD and assigns EDX/ESI to index/offset.

The next ten controls remove the captured center lifetime, scope the counter,
separate the two genuinely used pointer lifetimes, and separate mirror-value
lifetime. All four C forms remain70 bytes and all four C++ forms73. No extra
source declaration or dummy runtime work is added to alter compiler state.

The final ten isolate each of the three actual memory access qualifications and
explicitly discard volatile assignment values. C remains70 bytes. C++ emits70
with only the mirror load volatile,74 with only the positive store volatile,
and73 with only the mirror store volatile or explicit discarded volatile stores.
Thus explicit volatile stores account for the extra C++ local; an explicit void
cast does not remove it. This is a bounded compiler observation, not proof of
original source types, language or assembly.

The source candidates also lose accepted neighbors: C commonly changes the
average2690 and nearest28A0 bodies; C++ retains the nearest-search regression.
Matching lengths, isolated algorithm behavior and changed register allocation
cannot waive complete-owner preservation. No candidate qualifies. All original
types, data values, assertions, accepted matches and assembly references remain.
A shared pointer-object qualification hypothesis remains independent and must
use paired unchanged-header-path controls and validate all consumers before any
adoption. The initial lifetime driver lacked a retained-evidence audit receipt
and stopped before invoking the compiler; its log is retained. The actual PE
reauthentication then completed and all ten controls ran successfully.

Artifacts are retained in build/color-square-cpp-current-controls,
build/color-square-lifetime-current-controls and
build/color-square-access-current-controls. Their audits each repeat140 complete
comparisons. Blocked or different source reconstruction remains unfinished;
these exclusions do not increase C/C++ or total match counts or establish
executable equality.
