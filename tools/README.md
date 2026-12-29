# Active tools

- `build_decomp.py`: pinned VC4.2 candidate, complete production modules.
- `port_status.py`: current qualified C inventory and remaining ports.
- `workflow.py`: preflight, completion, staged regression gate and hooks.
- `port_records.py` reads the authoritative [tracking records](../tracking/records/) and maintains the local SQLite cache.
- `windows_inspect.py` and `ghidra_mcp/` support binary research. Some remaining asset inspectors use machine-specific paths.

See [the workflow](../docs/workflow.md) for setup, result meanings and limitations.
See [the migration record](../docs/migration.md) for the history of retired tools and private evidence.

## Historical byte-matching dashboard

Use `python tools/port_status.py` for current counts and the C progress dashboard path on a [qualified checkout](../docs/qualified_checkout.md). Use `python tools/port_status.py --baseline` to inspect the frozen import in a public clone.

The older `db.py dashboard` and `verify_fidelity.py` commands require the original address annotations from the byte-matching workflow. Run them in a separate copy of the local `archive/byte-matching` branch (tested at `ea68b289`). Supply your own authenticated executable at the path in that revision's `decomp/target.json`. From the root of that copy, run the following commands.

```sh
python tools/port_records.py bootstrap
uv run --frozen python tools/db.py dashboard
```

The dashboard command also regenerates `docs/tracking/windows_inventory.json` and `docs/ghidra/functions.md`. Open `dashboard.html` or the identical `docs/dashboard.html` in a browser. A new SQLite cache contains the inventory only. Historical comparison results require the corresponding private evidence.
The function atlas and searchable inventory select original x86 basic-block diagrams;
filter by matching state or source module, select blocks to inspect instructions,
and use zoom controls or an RVA URL fragment such as `#0x05B170`.

`windows_dashboard.py` derives direct branch/fallthrough edges from the authenticated
binary and recorded code ranges with Capstone. `dashboard_template.html` owns the
responsive layout and interactions. Edit these sources, then regenerate; do not
hand-edit the HTML exports. Linear decoding does not establish semantic reachability:
indirect jumps, external exits, incomplete decoding and recorded code in
non-executable PE sections remain explicit. Calls do not split blocks. Reconstruction
counts and stale historical comparisons never establish a current function match.
