# Native HUD allocation and picture packing

The authentic Windows target is `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
preferred base VA400000. RVA1E990/VA41E990 and RVA20990/VA420990 retain
the complete FPO extents, hashes, ABIs and C89 implementations documented in
[HUD lifecycle](windows_race_hud_lifecycle.md). This feature adds native evidence;
it changes no production routine, subsystem ownership or fidelity annotation.

Run `uv run tools/verify_hud_native.py --record` on Windows. Shared completion
registers this real contract alongside the existing differential race suite.
Only passing actual execution records native results for initializer1E990
(three paired calls) and release20990 (six paired calls). Existing compilation
and emulation evidence remains separate. No new reconstruction stage is inferred.

## Actual native path

The C89 host copies and HIGHLOW-relocates the original image to30000000,
resolves its Kernel32 imports and runs actual old CRT heap initialization at
RVA6AE90 (57 bytes, SHA256
`ec42e04c57c285cd1ae4151b7ef75542b5b59db625e5ad61310456c77dfd3706`).
This is a bounded heap bootstrap, not the complete application CRT entry.
The rebuilt DLL's preferred10000000 range is reserved before LoadLibrary,
forcing real loader relocation. Both images execute native x86 code.

Clang compiles the **entire production race and resource modules**, plus the
existing production graphics slice used by `build_decomp.py`. Strict C89 flags,
disabled inlining/sibling calls, and function/data sections keep the reachable
contract explicit. GNU PE ld discards unreachable sections before symbol
resolution; its actual import table must contain only msvcrt malloc/free.
No success-returning dependency, allocator trap, instruction patch, handwritten
assembly or `/force:unresolved` is linked. The generated platform-mode cell is
an explicit fixture input; the platform implementation is outside this DLL.
Commands and generated graphics/input sources are archived with the result.
Clang/GCC/GNU ld remain provisional tools, not an original compiler identification
or instruction/linked equality claim.

Each side executes real constructors611D0,614D0,5C7F0 to initialize the default
descriptor, packing state and2000-handle pool. The host binds dispatch slot
VA50EBC0 to that image's actual5C830 handle implementation. HUD code then calls
the real56D40 dispatcher, image operation61360, pointer-table growth, allocation,
pixel copying and packing/release helpers. No graphics request or return is
intercepted. This controlled dispatch binding is not sprite-installer coverage.

The fixture supplies the24 selector words, platform mode and incoming layout
required by the existing component contract. DEV-010's preinitialized-table
timing limitation remains. Three sequential cycles use compact, standard and
wide incoming layouts, with consistent selector inputs. Each cycle executes
initialization, release and a second release without reinitializing graphics.

## Picture fixtures and observations

Read-only copies of ten original pictures supply the borrowed source pointers:

| Source cell VA | File |
| --- | --- |
| 563C08 /563C00 | S_PANGFX.PIC /N_PANGFX.PIC |
| 601660 /601670 | H_PAN1.PIC /H_PAN2.PIC |
| 54F990 /54F910 /54F950 | S_SIGNS.PIC /N_SIGNS.PIC /H_SIGNS.PIC |
| 60166C | POKAL.PIC |
| 54F998 /553088 | N_SYSGFX.PIC /N_SYSG_2.PIC |

Bounded Ghidra overlay-loader inspection supplies the first eight pointer
bindings; local file-backed string VAs498E3C,498E00,498DC8,498D94,498D60,
498D2C,498CF8,498CC4 independently match those names. Resource-owned system
bindings come from the already reconstructed `Game_InitFonts`418130.
Ghidra's authentic active program is the user-provided operating assumption;
local target/routine hashes are independently verified. The loader itself is
not reconstructed or executed by this probe. Its Ghidra name is not a recovered
source filename or a validation result.

The host compares109 HUD pointer cells, including12 untouched font/unclassified
cells, normalized2000-handle pool identities, live image IDs/origins, ordered
free-list identities, image-control capacity/next index, every live image's
width/height/stride, and every pixel in its active rows. Uninitialized descriptor
words and padding outside active rows are deliberately unclaimed. Released HUD
pointers must retain their bits while the real backend zeros pointed handle IDs.

Actual paired native execution passes. Live images/free handles after init are
98/1902,99/1901,100/1900 across the sequential cycles; after each release and
repeated release they are1/1999,2/1998,3/1997. Thus the originally overwritten
return91 is confirmed as a real retained allocation, not just a modeled extra
request. The reconstruction preserves it; no leak fix is introduced.

Ten fixed SHA256 values in the driver bind the picture bytes. Original files
are read only and checked again after execution; host mappings are read-only.
The ignored result archive `build/runtime/hud_native/native_hud_result.zip`
contains those exact fixtures, DLL, native host, generated sources, command/
asset manifest and execution log. Its hash is the recorded artifact, so staged
audit validates a self-contained captured experiment without committing assets
or modifying workflow snapshot policy. Source inputs and the entire archive are
freshness checked. Arbitrary later changes to installation assets are not
automatically monitored by that captured result; rerunning rejects changed
fixed-hash fixtures. The archive is a local validation artifact, not a deliverable
game package.

## Remaining limits

No window, DirectDraw presentation, rendered HUD, actual file-loader/scene-init
sequence, complete sprite installer, allocator-failure behavior, arbitrary
reentry/concurrency or whole-game runtime is certified. Native GPR/x87 equality
is not checked here; the differential contract separately checks routine ABI.
Startup, menus, rendering, input, audio and representative native races all
remain open as whole-game acceptance requirements.
