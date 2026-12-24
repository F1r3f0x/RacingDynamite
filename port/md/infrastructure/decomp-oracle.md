# Decomp Oracle (`decomp/`, `tracking/`)

## Intent

`decomp/` and `tracking/` hold the complete 803/803 pure C89 reconstruction of `IGN_WIN.EXE`. They serve as the frozen behavioral oracle for the native port.

## Invariants

- Do not alter frozen `tracking/` baselines or weaken qualification checks.
- Every edit in `decomp/` must preserve Windows calling ABI, exact struct layout, side effects, and VC4.2 `/TC` `/O2` compilation under `behavior-v2`.
- Run Windows VC4.2 / Wine checks with `runtime/wine-msvc420`. Pass `--private-wine` to `run-build-scratch.py` when an isolated prefix is required.
- Use `.githooks/pre-commit` (`tools/workflow.py check --staged`). Set `RACING_FORCE_FULL_GATE=1` for a full replay.
- Keep retained proof files under `build/`. Prune unreferenced scratch proofs only with `python tools/port_retention.py --prune`.

## Tricky Aspects

- VC4.2 `/O2` code generation depends on declaration and symbol ordering pins in `decomp/code_order.json` and `docs/symbol_renames.md`.
- Keep `decomp/src/` clean C89 with no C99 or C++ syntax. Put native portability adaptations in `port/` adapters.

## References

- [Oracle workflow](../../../docs/workflow.md)
- [Qualified checkout checks](../../../docs/qualified_checkout.md)
- [Symbol rename remediation](../../../docs/symbol_renames.md)
- [Project status](../../../docs/project_status.md)
