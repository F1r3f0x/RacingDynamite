# Windows perspective row renderer: disjoint-code analysis

Authentic target `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
base `0x400000`. The active authentic Ghidra program is the user-provided
assumption, not an automated identity certification. Fresh read-only Ghidra
inspection returned the function at `0x4537DC` and the two independently
verified callers. Its existing `Lisa_DrawTexturedSpan_Op11` label and guessed
stdcall signature are not accepted as opcode/ABI evidence. The address-based
`decompile_function` endpoint responded; raw pseudocode remains disposable.

## Entry and exact code ownership

The semantic candidate is `Lisa_DrawPerspectiveRows`, entry RVA `0x537DC`,
VA `0x4537DC`. Fresh local PE disassembly authenticates876 instructions with
complete direct control-flow closure, no CALLs/indirect branches and one RET
at VA `0x453A0C`. Its body is two ordered, nonoverlapping ranges:

| RVA | Bytes | Exclusive end RVA | SHA256 of raw range bytes |
| --- | ---: | --- | --- |
| `0x537DC` | 1111 | `0x53C33` | `d4665396bd80ab7cd00401fecf7be3c476613805353cbd6af4c4f83c0987bf2d` |
| `0x53CC8` | 2174 | `0x54546` | `72e7de3962456de045f74cb4d59fb397616d53641297b9d68e9d45fdf0716769` |

The schema3 address-bound range-manifest fingerprint is
`0498a61cacd451b28f9c34830bf07d3a8b03283dde976cd7bf4b2a83c8bf378f`.

The owned code is3285 bytes. The3434-byte outer envelope includes149 bytes
of the independent, already reconstructed `Lisa_InitRasterizerPerspectiveTables`
at RVA `0x53C33`, exclusive end `0x53CC8`, SHA256
`39bf3f4da500dc1d262f4e48a98823156e422532425920a18ac2a6ca8f0abe7f`.
That initializer is not part of this row body. Neither the outer envelope nor
a contiguous3285-byte prefix is a correct owned-code extent. The new SQLite
ranges preserve the exclusion and the original separate initializer record.
No other existing function range intersects either owned row range.

The actual parent at RVA `0x51470` calls this entry at VAs `0x45157B` and
`0x4516D9`. Every instruction in both ranges is reachable from the entry;
no branch reaches the excluded initializer. These facts are derived from
current authentic bytes, not Ghidra's envelope display or old DOS addresses.

## Static interface and reconstruction obligations

The routine takes no stack arguments and uses shared perspective state.
Only EBP is pushed/restored; EBX/ESI/EDI are private clobbers, so ordinary
Windows stdcall/cdecl nonvolatile-register assumptions do not describe it.
Entry performs FWAIT/FNINIT, saves/changes x87 control and uses24-bit precision.
The exit performs FWAIT/FNINIT and restores its saved post-init control word.
Its control/tag effects must be independently measured during native reconstruction.

It consumes the real sorter/gradient output, integer/fixed clip fields,
frame/width, texture/lookup context and existing reciprocal table. The16-pixel
perspective correction blocks, packed U/V carry and ordered byte/WORD/DWORD
stores must be retained. The integer at VA `0x4B6330` is12582912 (`0x00C00000`);
FILD/FADD/FSTP and raw float-bit reads use it as a conversion bias. Ordinary
C casts do not automatically reproduce the FISTP rounding behavior.

Reuse existing saved/precision control words `0x4B6334/6336`, perspective
scale `0x4B6318`, scratch cell `0x4B6328`, reciprocal/step tables
`0x4B6448/6498`, and the committed sorter/gradient/current-vertex backing.
The scratch cell has overlapping integer and float use; a verified shared
view will be required, not duplicate storage. No new row data layouts or
production implementation are claimed by this analysis feature.

## Reconstructed state and row pipeline

The complete body is reconstructed in the existing `decomp/src/lisa3d.c`
owner, using the same two authenticated ranges. DEV-007 adapts its private
register interface to a zero-argument C89 routine. Existing scratch at
VA `0x4B6328` now has one four-byte integer/float union view; the initializer
at `0x453C33` still publishes the integer4096 into that same backing.
No duplicated scratch, scale, reciprocal, gradient or current vertex is added.

New owned state is declared in `decomp/modules.json`: block remainder/count
at `0x4B6310/14`, packed-next UV `0x4B631C`, initial UV `0x4B6320/24`,
24-byte progress at `0x4B634C`, short Y/fraction `0x4B6368/6C`,20-byte
short edge `0x4B6374`, base UV `0x4B6388/8C`,12-byte texture/lookup/flags
at `0x4B63C4`, and92-byte row work at `0x4B63E4`. Named opaque gaps
retain untouched bytes. Native layout checks validate sizes and key offsets.
The immutable integer bias `0x4B6330` is12582912.

The original orients endpoints using the side selector, clips fixed-point X,
interpolates U/V/depth with x87 FISTP rounding and corrects perspective every
16 pixels. Full blocks retain the U-before-add/V-after-add sample index,
low-WORD subtraction before packed carry, DWORD opaque stores and paired
texture/destination/lookup reads and byte stores for compositing. Tails retain
the distinct byte-carry opaque sampler and packed composited sampler, rather
than using per-pixel perspective division. The otherwise dead byte/DWORD
prefetches remain observable accesses. Texture/frame alias cases are included.

Volatile extended private intermediates keep original operation boundaries;
they prevent a compiler from combining FCHS/FADD into a subtraction with a
different NaN sign. They are not extra original global state. The provisional
GCC builtin `__builtin_lrintl` under the existing `-fno-math-errno` flags emits
x87 integer conversion instead of a new rounding-library dependency.

## Floating environment adaptation and limits

Entry FNINIT establishes CW037F, publishes saved/precision words037F/007F,
and selects PC24. The opaque branch resets to the precision word007F after
each rendered row. The composited branch instead resets to saved037F before
the next row. This original difference is retained. All final exits reset
to saved037F with empty tags and status zero.

DEV-008 uses the real MS CRT `_fpreset` and `_control87` APIs without assembly.
A bounded native adapter experiment measured24 early-empty original/reset
pairs and84 standalone rounding/overflow cases. It also measured a real
limitation: with incoming MXCSR3F80, the original leaves3F80 while `_fpreset`
sets1F80. The CRT may additionally reset private thread exception bookkeeping.
Thus x87 reset equivalence is bounded evidence, not complete machine-state
equality. Original/compiler identity and whole-game observability of those
extra CRT/SSE effects remain open. No assembly shim, instruction patch or
success-returning reset substitute is used in production/native row tests.

## Tracking and validation scope

Schema3 stores explicit rows in `function_ranges`, ordered by ordinal.
`functions.byte_size` is the sum of owned code bytes. The versioned range
fingerprint binds entry, each range's RVA/size and raw-byte SHA256. Existing
contiguous records retain their original byte hashes. Coverage unions actual
ranges, excluding holes and avoiding shared-code double counting. Audits
recompute both legacy/manual and explicit-range fingerprints against the
fingerprinted binary; results from a different routine hash are stale.

The implementation contract is `uv run tools/verify_lisa_perspective_rows.py
--record`. It compiles the whole production module directly and links the
six actual MSVCRT dependencies and the separate UCRT x87-only query used by
the shared table initializer. The query corrects SSE contamination of its
saved CW in no-row parent cases; see the
[parent contract](windows_lisa_perspective_parents.md). This modern validation
dependency is not an original-toolchain or Windows95 compatibility claim.
Existing unrelated validation paths use explicit
nonreturning boundaries for unreachable reset APIs. They do not validate rows.
The row native harness uses the actual CRT, relocates the original image,
forces relocation of the rebuilt DLL and executes both on owned worker threads.
The small C-only reset and packed-index operations are macros inside the
authentic row body, not separately tracked Windows routines. The shared
symbolic dependency audit checks all eight compiled CRT call sites in order
(GCC duplicates a reset call across branches). There
are no fabricated original helper addresses or filtered dependencies.

The contract has732 roots,35 protected-memory faults and144 cases using the
actual original/C89 sorter and gradient producers. Every root uses the actual
table constructor. The whole1MiB arena and568 selected state bytes are compared,
including gaps, aliases, singular depths, signed/wrapping UV, clipped widths,
full blocks/tails, twelve caller precision/rounding modes and dirty x87 tags.
Emulation compares ordered arena reads/writes and selected-state publications;
input-state reads are captured diagnostically but their order is not an equality
claim. Native checks include EBP/stack, C nonvolatile registers and final
canonical CW/status/empty tags on success. Every native row also checks the
measured original-preserved3F80 versus CRT-reset1F80 MXCSR difference; this is
an explicit limitation, not a passing equality claim. The test fixtures initialize parent
edge inputs explicitly; the real parent/wrapper remains separate work.

Unmasked or pending exception trap timing, reserved CW encodings, private fault
GPR/flags/FP-stack/stack equality, arbitrary aliases into module state and
concurrency remain unverified. The separate instruction/raw/linked equality
counts remain zero. The schema3 migration/range tests from the prior feature
remain infrastructure evidence, not row execution results.

Next reconstruct the actual parent/wrapper and complete dispatcher. Original
compiler and raw/instruction/linked equality remain unknown.
Whole-game startup, menus, rendering/presentation, input, audio and representative
races are unvalidated; this analysis and tracking change do not establish playability.


## Superseding native fragment reconstruction

The former single-COMDAT/private-clobber limitation is resolved by the two complete
source fragments described in [native row evidence](windows_lisa_perspective_native_matching.md).
The original1111/2174-byte ranges and excluded149-byte initializer remain unchanged.
This older document/its behavioral receipts remain historical; current comparison
and native claims require the fresh manifest-bound evidence in that follow-up.
