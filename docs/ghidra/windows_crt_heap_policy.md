# Windows CRT new-handler policy

Historical behavioral evidence below is not reused as current byte matching.
The original raw allocation, malloc and free bodies and unconditional delete
forwarding are now reconstructed in [the matching follow-up](windows_crt_heap_matching.md).
DEV-015 remains a historical boundary description; private small-block helpers
and CRT heap initialization are still explicit reconstruction dependencies.

Evidence is the immutable standard Windows `IGN_WIN.EXE`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
image base `0x00400000`. Local Ghidra12.2 MCP identity was checked before
inspection; PE bytes and complete extents are independently checked by
`tools/verify_crt_heap.py`. Original compiler and source filenames remain unknown.

| C89 symbol | RVA | VA | Bytes | SHA-256 |
| --- | --- | --- | --- | --- |
| Crt_CallNewHandler | 0x6AE60 | 0x0046AE60 | 33 | 28ef314b4f249b799376af4a8ad3b36423bd37be8d09789e546da5bf2ca92f32 |
| Crt_AllocateWithNewHandler | 0x69420 | 0x00469420 | 74 | e5f16fa33e711cb75b167e53e548f8adaaafe1fa4c36e906b3054d795787ffa9 |
| Crt_New | 0x694B0 | 0x004694B0 | 16 | c134063cf133763b447d18fbceec21f3a7ee77d1bca44283a592c4b3ee1ccac6 |
| Crt_Delete | 0x694C0 | 0x004694C0 | 14 | 20d97749e8ecdd9d4e523d871b4bc04b729e319dbf85a4c8efca66ab5d9a8c86 |

All four use public cdecl stack arguments. The handler receives unsigned size
and returns signed32; its pointer is the existing zero-initialized DWORD at
VA00525C1C. CallNewHandler captures that pointer once, calls it when nonNULL,
and normalizes any nonzero result to1. Allocate rejects unsigned sizes above
FFFFFFE0 without allocating or invoking a handler, normalizes zero to1, and
retries failed allocations while mode is nonzero and the handler returns
nonzero. There is no retry limit. New forwards `(size,1)`, independently of
malloc's global new mode. All eleven menu descriptors use its caller's allocation.
Delete (`Crt_Delete`, RVA0x694C0, FPO `(14, 0, 1, 0)`) forwards its pointer to
the rawCRT free entry RVA0x693B0 (`free`, 79bytes) and returns void.

The original raw helper RVA69470 (54bytes, SHA-256
`4deb4b0cbae0873f42215d4b19ee2dc7c6664b75b0fa22ac427b1e802f5ca4ab`)
rounds requests upward to16bytes, optionally tries the private small-block
allocator at RVA6B2A0 using threshold VA004BBC24, then invokes HeapAlloc through
IAT VA0064C314 with heap VA0064AF64 and flags0. Raw free RVA693B0 ignores NULL,
routes small-block addresses through RVA6B1F0/6B250, and otherwise calls
HeapFree (`IAT 0x0064C318`) on `VA 0x0064AF64`. Those raw helpers and the
small-block allocator are not reconstructed. The C89 policy retains request
rounding and uses the provisional compiler's matching malloc/free at this
explicit raw-heap boundary: **DEV-015**, ADAPTED allocation and delete bodies.
The callback and forwarding bodies (`0x6AE60`, `0x694B0`) are EXACT at this
boundary; these labels do not establish instruction or whole-runtime
equivalence. Wine's exported `_nh_malloc` was unimplemented, so it cannot supply
the private policy recovered here.

The combined menu-resource contract executes the real original policy and C89
bodies in21 handler,314 allocation,114 new and36 delete emulation pairs. Controlled raw
heap and handler fixtures compare ordered calls, live handler replacement,
mode/size extremes, NULL/non-NULL deallocation, caller-saved clobbers, stack/nonvolatile registers and12
floating-point control words. The original raw helper actually executes with
small-block threshold0. Twelve allocation and six new cases deliberately stop
nonreturning retry prefixes after32 allocations; these are prefix comparisons,
not successful returns and not a production retry limit.

Native Wine execution directly calls relocated original and rebuilt routines:
15 handler,33 allocation,11 new and25 delete pairs. It compares handler normalization,
NULL/live replacement, rejected sizes, retry/stop behavior under impossible
Win32 allocations, and writable rounded payloads for normal requests. The probe
initializes the original CRT heap and uses each allocator's matching free.
Private heap identity/metadata, allocation addresses, errno/LastError, extra
slack, arbitrary OOM/concurrency and original Windows95/compiler behavior remain
unproven. No raw/instruction/linked equality is claimed. Run:

```sh
source ../retomar.sh
uv run tools/verify_menu_resources.py --record
```

This is a focused contract, not a complete-suite certificate. Full fidelity/export/staged certification is required for this increment. The raw heap boundary must be resolved before a
claim of original CRT architecture parity.
