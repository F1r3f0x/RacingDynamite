# Windows callback: historical fullscreen and layout investigation

The later [behavioral review](../ports/window-procedure.md) qualifies this C callback and its native dispatch. The layout trials below describe the former byte-matching workflow.

Owner: `decomp/src/platform.c`, `Game_WindowProc`, RVA `0x122D0`, VA
`0x4122D0`, complete 400-byte stdcall region including the switch table. The
original SHA-256 is
`461e5b4afef4dd9642c7ce031556749db188c41ea06480eab871723b337452e0`.
The original executable SHA-256 remains
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
No header types, layout assertions, compiler flags, address correspondences or
comparison rules change in this batch.

## Authenticated evidence

The project-local Ghidra launcher reported the authenticated executable hash
before inspection. Complete reads of the callback and 1575-byte
`Gfx_SurfaceOpenNative` at RVA `0x5B740`, plus the 64-byte caller window starting
at VA `0x4120E2`, independently agree with the authenticated PE file bytes.
Ghidra's callback xref is the data reference at `0x4120F2` in `WinMain`
(RVA `0x120A0`): the window class receives the callback address before
registration. `Gfx_SurfaceOpenNative` creates the window with that class and
publishes `g_nativeWindow`; it does not register a second callback.
The callback is not defined as a Ghidra function in the current project, so
`get_function_calls` reports `FUNCTION_NOT_FOUND`. Its full instructions and
callee operands were inspected from the authenticated read without modifying
the analysis project.

Evidence responses are retained in `/tmp/ignition-window-proc-evidence.json`;
the trial index and evidence hash are in
`build/window-proc-native-c/batch-evidence.json`. These ignored investigation
artifacts are supporting records, not substitute build receipts.

## Recovered behavior and source changes

At callback offset `0x13B`, the original sequence is:

```asm
cmp dword ptr [g_nativeFullscreen], 1
sbb eax, eax
neg eax
mov dword ptr [g_nativeFullscreen], eax
```

The unsigned carry after comparison with one is set only when the 32-bit
value is zero. Consequently this is logical NOT: zero becomes one, while
one, two, negative values and every other nonzero bit pattern become zero.
The previous `(value == 1) ? 0 : 1` source incorrectly mapped nonzero values
other than one to one. The earlier historical XOR description in
`windows_platform.md` was also incorrect and is corrected there explicitly.
The source now uses `!g_nativeFullscreen` and VC++ 4.2 emits the authenticated
CMP/SBB/NEG sequence. The existing volatile signed 32-bit state type remains.

The native fullscreen rectangle path calls `GetSystemMetrics(SM_CYSCREEN)`,
pushes the returned height, calls `GetSystemMetrics(SM_CXSCREEN)`, then pushes
width, zero, zero and the rectangle address before `SetRect`. Keeping the
height query in a named local and expressing the width query as a SetRect
argument reproduces that stack and call schedule with the pinned compiler's
right-to-left argument evaluation.
The windowed path retains the original client-rectangle and two point
conversions, including the rectangle address addend of eight.

The move/size, activation, system-key and default paths share the final
`DefWindowProcA` call. Replacing their repeated returns with switch breaks
lets the compiler recover that shared forwarding block, including its cached
window handle on the windowed rectangle path. Destroy handling still tests
the changing-mode flag, shuts down and posts quit only when zero. Cursor
handling still makes the original branch-specific calls and returns one.

Alt+Enter still requires `VK_RETURN` and initialization exactly equal to one.
The changing-mode publication, input shutdown, graphics shutdown, stored
window destruction, fullscreen assignment, graphics open, input init and
changing-mode clear keep their native order. In particular the original
no-argument `Input_InitNative()` call is preserved, including its inherited
caller-slot behavior; it is not repaired by passing new arguments. No new
success checks or cleanup behavior are introduced.

## Translation-unit preservation

The first fully nested metric expression changed the compiler operand order
and conditional branches in the six view-gradient loops at RVA `0x200E0`,
although that function's 349-byte extent and all ten relocations remained
unchanged. The full completion gate rejected that candidate: 1030 matches
and 122 differences, down one established match. It was not recorded as an
accepted completion. Eighteen further complete-TU preservation trials tested
metric locals, equivalent predicates and declaration orders. The adopted
height-local form restores the exact previously matched gradient body and
relocations without editing its source or adding compiler barriers/padding.
Fresh authenticated Ghidra reads of that complete 349-byte function and its
caller at VA `0x4180E7` agree with the PE file; the existing gradient evidence
remains authoritative. The six loop comparisons remain native `CMP ESI,EAX`
with signed JGE/JL branches. Trial tables alone do not establish preservation
of the rest of the queue; full completion and the staged gate enforce that.

## Strictly unfinished byte reconstruction

The baseline production callback was 484 bytes for the complete 400-byte
original. Sixty-eight complete-translation-unit pinned-compiler trials tested
boolean forms, shared forwarding, nested metric calls, shared zero cases,
goto/exit structures and isolated compiler-flag experiments. They retain
all complete object extents; none supplies a 400-byte relocation-aware match.
The adopted ordinary C variant is 408 bytes under the unchanged production
flags. It recovers the native instruction schedule after an extra eight-byte
`WM_CREATE` zero-return block; the original instead targets the later
`WM_KEYDOWN` zero-return block directly. Combining those case labels produces
a 396-byte body with different block placement and a shortened conditional
branch. Other exit structures and flags also differ. Experimental flags are
not adopted.

The native region comprises 379 executable bytes, one alignment NOP and a
five-entry 20-byte compiler-generated jump table. All 400 bytes remain in the
comparison. The corresponding 408-byte candidate is rejected on complete
extent length before any local-label placement could conceal the difference.
Neither the return block nor the jump table is deleted, patched, padded or
copied from original instruction bytes. This routine remains `different`,
with zero claim of executable equality or native runtime acceptance. Continue
independent reconstruction while this compiler block-placement issue remains.

## Further complete-owner controls

A later identity-first Ghidra session reauthenticated the complete400-byte callback,
complete390-byte WinMain and incoming reference context against the PE. Its five
responses and854 read bytes are retained in
`build/window-proc-near-trial/original-evidence.json` (SHA-256
`f0c46f796d0cc425bb58a696832914bf6aff2749bda2eaa0566f59fa35d986b3`).
Three branch controls and four shared-return controls are recorded under
`build/window-proc-near-trial/` and `build/window-proc-return-trials/`.
An explicit `jne near ptr` is rejected by this assembler (C2414/C2400);
`jne near label` compiles but still produces the396-byte candidate. A C goto to
the late zero-return label likewise remains396 bytes. A native assembly return
inside the C switch forces an EBP frame and changes register allocation, yielding
a differing408-byte body against the original400-byte function. No failed control,
compiler override, arbitrary padding or partial table comparison is adopted.
The production callback kept the 408-byte layout at the end of these trials.
