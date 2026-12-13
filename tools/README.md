# Active tools

- `build_decomp.py`: pinned VC4.2 candidate, complete production modules.
- `port_status.py`: current qualified C inventory and remaining ports.
- `workflow.py`: preflight, completion, staged regression gate and hooks.
- `db.py`: authoritative inventory editing, audit and generated exports.
- `verify_fidelity.py`: authenticated inventory/matching audit.
- `windows_inspect.py`, asset inspectors and `ghidra_mcp/`: binary research.

See [the workflow](../docs/workflow.md) for setup, result meanings and limitations.
Old per-function verifiers and modern-compiler adapters are retired, recoverable
from `migration/bytematching-baseline-20261106`.
The standalone pedestal, terrain and road rendering prototypes are also retired;
asset inspectors and previously generated images remain available.

## Historical byte-matching dashboard

The offline atlas describes machine-code comparisons on `archive/byte-matching`. Use `python tools/port_status.py` for current counts and the generated C progress dashboard path.

Run `uv run python tools/db.py update` and open `dashboard.html` (or the identical
`docs/dashboard.html`) in a browser. Both are self-contained offline snapshots.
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
