Current ordinary-C recovery: [windows_menu_resource_event_c_recovery.md](windows_menu_resource_event_c_recovery.md). Byte-sized resource-event formals reproduce both complete gates without assembly; the int32/cast failures below are historical controls.

# Windows Menu: Menu_SetViewDistanceA & Menu_SetViewDistanceB (0x004045B0, 0x004045E0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`

### Menu_SetViewDistanceA (0x004045B0)

- **Virtual Address**: `0x004045B0`
- **Relative Virtual Address (RVA)**: `0x45B0`
- **Byte Size**: `42` bytes
- **FPO Record**: `(42, 0, 2, 0)` -> 42 bytes, 0 locals, 2 parameters (`void *item, int32_t event`), frame 0 (cdecl, caller pops arguments)
- **SHA-256 Digest**: `c4f035bc2c9b6c5fe2140edb1ed4ef994d45e64d9dcadc00b205d965d99f6107`
- **Fidelity**: `EXACT`

### Menu_SetViewDistanceB (0x004045E0)

- **Virtual Address**: `0x004045E0`
- **Relative Virtual Address (RVA)**: `0x45E0`
- **Byte Size**: `42` bytes
- **FPO Record**: `(42, 0, 2, 0)` -> 42 bytes, 0 locals, 2 parameters (`void *item, int32_t event`), frame 0 (cdecl, caller pops arguments)
- **SHA-256 Digest**: `742eeb10449123863122e0d81dcf5a1ca254391fe9d52d92882ae39d83ef44a1`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_SetViewDistanceA` and `Menu_SetViewDistanceB` are menu action callbacks stored at slots 0 and 1 of the menu action callback table (`0x0047DF70` and `0x0047DF74`).

When a menu item triggers event `6` (menu item selection/confirmation):
1. `Gfx_SetViewDistance(800)` (`0x00410D70`) is invoked, setting `g_viewDistance` (`0x004C4E5C`) to 800.
2. The corresponding transition timer (`g_menuTransitionTimerA` at `0x004BE8C0` or `g_menuTransitionTimerB` at `0x004BE8A0`) is primed to `0.01` (`0x3F847AE147AE147B` in IEEE 754 64-bit double).

When `event != 6`, both functions act as no-ops.

### Disassembly

```x86asm
; Menu_SetViewDistanceA (0x004045B0)
004045B0  mov   al, byte ptr [esp+8]      ; event
004045B4  cmp   al, 6
004045B6  jne   0x004045D9
004045B8  push  0x320                     ; 800
004045BD  call  0x00410D70                ; Gfx_SetViewDistance(800)
004045C2  mov   dword ptr [0x004BE8C0], 0x47AE147B ; g_menuTransitionTimerA low dword
004045CC  mov   dword ptr [0x004BE8C4], 0x3F847AE1 ; g_menuTransitionTimerA high dword
004045D6  add   esp, 4
004045D9  ret

; Menu_SetViewDistanceB (0x004045E0)
004045E0  mov   al, byte ptr [esp+8]      ; event
004045E4  cmp   al, 6
004045E6  jne   0x00404609
004045E8  push  0x320                     ; 800
004045ED  call  0x00410D70                ; Gfx_SetViewDistance(800)
004045F2  mov   dword ptr [0x004BE8A0], 0x47AE147B ; g_menuTransitionTimerB low dword
004045FC  mov   dword ptr [0x004BE8A4], 0x3F847AE1 ; g_menuTransitionTimerB high dword
00404606  add   esp, 4
00404609  ret
```

## Complete matching recovery

Baseline4628cd9 has727 relocation-aware matches,357 differences andzero blockers.
Fresh project-local read-only/discard Ghidra identity-first inspection is retained
in build/menu-distance-ghidra.json and -ghidra.log: both complete42-byte bodies,
callback table47DF70/20, direct callers, actual15-byte Gfx_SetViewDistance410D70,
and both timer cells. The original condition is **low byte of event equals6**:
for example0x106 and0xFFFFFF06 select the action too. The earlier full-int source
condition and prose above are superseded by this decoded byte-load evidence.
The opaque item pointer is ignored. On an unselected event, AL receives that
byte while the high24 EAX bits survive; CMP publishes the original flags.

Five valid complete-menu C variants (unsigned/signed cast, masked int and two
volatile byte reads) remain41 versus42 bytes; pinned VC4.2 folds them into a
memory CMP. build/menu-distance-c-trials.json retains conditions, complete-unit
manifests, compile commands/logs/hashes and honest differing results. A minimal
symbolic inline-assembly gate retains MOV AL/CMP/JNE. The actual call and0.01
timer assignments remain C; no naked wrapper, copied opcodes, padding, trimming,
new helper or comparator exception is introduced. Signatures, named types,
volatile qualifiers and every existing header/layout assertion remain unchanged.

Original DWORD stores at4045C2/4045CC target4BE8C0/+4, and4045F2/4045FC target
4BE8A0/+4. Each low/high pair reconstructs double0.01 from47AE147B/3F847AE1 after
the real setter call. These independently decoded original operands authenticate
_g_menuTransitionTimerA and _g_menuTransitionTimerStorageB. Original writable
.data virtual-tail layout puts both eight-byte cells in loader-zero storage;
read-only Ghidra and PE virtual-image checks confirm zeros. Their existing exact
double and volatile MenuStoredDouble declarations become extern views of the
same canonical region, preserving all667 old labels and1634848 backing bytes.
Only two labels are added (669 total); no individual buffer capacity is inferred.
The two independent initialized zeros are removed from menu.data offsets1928/1936;
all other initialized bytes, adjusted relocation positions and public data offsets
are explicitly audited. No duplicate timer storage or readonly twin is linked.

The paired diagnostic runs original and complete pinned source callback bodies
with their actual original/matched15-byte setter, with no substitute callees.
It checks full registers/flags, both touched production data pages, the seeded
stack and ordered memory access traces, plus an independent field/publication
oracle. Low-byte exhaustiveness includes nonzero/negative event high bits,
both DF states and invalid ignored item pointers. One-byte-readable event tails
and read/write/stack faults exercise access width and partial publication.
This is emulated machine evidence, not native menu/game acceptance.

Required completion, tests, fidelity/provenance/export, code/data preservation,
production-link/layout and normal actual-index staged gates must pass. Target
counts are729 relocation-aware matches,355 differences,zero blockers and174776
unique matched bytes; count the two42-byte routines once each. Original absolute
layout, other differing/unreviewed routines and exact executable equality remain
unfinished. The memory primitive memmove still needs a source producer for its
inline symbolic tables/alignment; it is not silently substituted or declared
matched by this independent callback recovery.

Fresh paired execution passes3192 cases:3132 returns and60 faults, with3192
independent data/publication oracles,1596 incoming-DF-set cases,24 returns with
only the event's first byte readable, and all22 instruction starts across both
callbacks and the actual matched setter. No external callee fixtures, control
escapes or bounded prefixes are used. Exactly the two callback bodies change;
the other1085 complete physical code/reference tuples remain unchanged.
