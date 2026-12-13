# LISA depth bucket C port

RVA `0x4B570`, `Lisa_FlattenDepthBuckets`.

The port keeps this function in `lisa3d.c` and compiles its complete owner with the
pinned VC4.2 C frontend (`/TC`). It snapshots both global pointers once, walks
buckets 5999 through zero, emits packet words including zero values, clears each
bucket after its traversal and writes a final zero word. It returns zero with the
ordinary no-argument C ABI. No direct historical caller has been identified; the
native fixture is a new C caller, not a claim about an original call site.

Output may overlap the input graph. In particular, the head link is read for the
initial decision before the head packet is stored, but is reloaded to select the
next node after that store. Each subsequent packet store precedes the next link
test and reload. A lower bucket created by an output write is subsequently visited.
A higher bucket repopulated after its clearing remains repopulated; the port does
not invent an unconditional final all-buckets-zero invariant or a capacity check.

The contract in `tests/lisa_depth` compares the authenticated original and the
compiled C body on 33 complete cases. It compares the whole PE image and fixture
arena, the ordered non-stack write trace, return value, stack cleanup, callee-saved
registers and the tested x87 state. Cases cover empty and boundary buckets, sparse
ordering, shared tails, zero packets, seeded disjoint lists, head/inner-link aliases,
bucket aliases and writes to the snapshotted global pointer cells. A one-line
mutation reuses the head's cached link instead of reloading it. The contract must
detect that mutation; the native production-link caller must return zero for the
candidate and the selected failure code 42 for the mutation. The accepted textured
batch contract at `0x4BB90` remains a separate regression replay.

This is scoped behavioral acceptance, not a byte match. VC4.2 emits 96 bytes for
the original 107-byte function. It still reads the head's next field before its
packet field, despite the source's volatile accesses. The contract does not claim
identical fault order on unreadable memory. It excludes concurrent mutation,
unmapped/faulting graphs, cycles, output capacity exhaustion, stack/code aliasing,
and whole-game display/gameplay acceptance. Those cases and native runs of the
historical game caller remain unverified. The original instruction reference stays
available in Git history and the private freeze. No previous byte match is waived.

## Replay the depth bucket contract

From the original Linux workspace, set `PRODUCTION_LINK_REPORT` to the verified `vendor-runtime/result.json` and run:

```sh
python ../run-build-scratch.py -- uv run --frozen \
  python tools/run_pinned_renderer.py -- uv run --frozen \
  python tests/lisa_depth/run.py --production-link "$PRODUCTION_LINK_REPORT"
```

A standalone replay builds the full owner. During staged qualification this contract shares a fresh positive owner build with the textured batch contract. Its mutation changes only the link reload inside `Lisa_FlattenDepthBuckets`. The runner retains its own differential and native results under `build/lisa-depth-contract/`. [Reviewed depth bucket verdict](../../tracking/behavior/0x4b570.json)
