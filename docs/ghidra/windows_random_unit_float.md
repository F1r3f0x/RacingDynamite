# Windows game unit-random helper

## Provenance and callers

`Random_GetUnitFloat` reconstructs Ghidra's `FUN_00446180` at VA `0x00446180`
(RVA `0x46180`) from the locally fingerprinted `IGN_WIN.EXE` (SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`). Its
complete FPO extent is 76 bytes with digest
`c9d0177e83f8ba3b70155b6074d61227eb8417834e0bebc57e3c415a2c86c7cd` and FPO
record `(76, 1, 0, 3)`. Ghidra reports a zero-argument `float10` return. The
body has no stack arguments and returns an x87 value; cdecl/stdcall cannot be
distinguished from that zero-argument body. The C interface returns `float`,
which the compiler returns in ST(0) on the verified x86 target.

Ghidra xrefs include two calls from `Input_ProcessRaceHotkeys`, two from
`Track_SaveBinaryCache`, and repeated uses in car creation, damage and physics
code. The helper is consequently placed in the shared `random` module. This
does not reconstruct any of those callers.

## Behavior

The function calls CRT `rand()` once, masks its result with `0x3FFF`, converts
that integer to a float and multiplies by the exact binary scale `1/16384`.
It returns the resulting single-precision value in `[0, 1)`. If a range check
fails, it calls `Log_Printf` with the original message `FLUM SLUMP!!\n`.
Because the mask constrains every integer return to `0..16383`, the diagnostic
branch is unreachable for every possible `rand()` return value; the validation
still observes and requires zero diagnostic calls.

The helper consumes the recovered Windows CRT stream and owns no RNG state.
The scalar differential harness supplies matched integer returns at that boundary
and captures the logger boundary. The separate [CRT stream contract](windows_crt_random.md)
also executes the real generator and this caller together.

## Validation

`uv run python tools/verify_random.py` compiles the production `random.c`
directly as strict C89 with GCC i386/x87 and compares it against the authentic
PE in Unicorn. It compares 355 original/C calls covering spread and boundary
values, all 12 masked x87 precision/rounding combinations at edge values, and
three signed/extreme modeled values. Each call checks the exact widened float
return, one RNG boundary call, no diagnostic call, stack balance, saved
registers, x87 stack and control word. A separate arithmetic sweep covers all
32,768 legal CRT outputs and confirms the 16,384 distinct masked float results.

The compiler and linker are provisional behavioral-validation tools. These
component results do not establish instruction equality, native game execution,
or a playable race.

## Shared completion integration, 2026-10-25

`tools/verify_matching.py` registers `verify_random.run_tests` alongside the
race contract. Previously this helper was validated only by its standalone
command, so a shared-input change could make its evidence stale without the
completion suite renewing it. The registered entry executes the same real C89
build, 355 original/C cases and exhaustive arithmetic sweep; it does not replay
a saved result or change the helper, CRT boundary, or fidelity classification.

The production module and ownership manifest are unchanged. Completion still
requires a fresh fidelity audit and synchronized exports. Registration changes
the shared driver, which is also a hashed input of the memory, font and file
contracts; the real completion run renews those affected records as well.
Native random-stream/caller behavior and whole-game acceptance remain open.
