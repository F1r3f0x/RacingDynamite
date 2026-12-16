# Windows persistent menu settings

This increment recovers storage needed by MenuTick; it does not reconstruct or
execute MenuTick. The source of truth is the standard Windows IGN_WIN.EXE,
SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
image base00400000. Ghidra12.2 MCP identity and independent PE bytes were checked.
The original compiler and translation-unit names remain unknown.

## One persistent object

MenuTick RVA2C00 passes VA004BF580 and size0x597 to File_Write at call sites
VA004030B5 and VA0040315F. The complete serialized interval is therefore
VA004BF580..004BFB16,1431bytes. This is one byte-addressable block, including
unaligned DWORDs, inline arrays, names and untouched gaps. The earlier C globals
were independently allocated, so their linker placement could not implement this
operation. `MenuPersistentSettings` in `decomp/include/menu_settings.h` now owns
that exact packed block in the existing menu module. Existing field identities
are macros into this sole backing; the size and53 member offsets are checked.
The52 existing validation field names bind the corresponding member addresses,
not duplicate globals. Runtime language selection VA004BE60C remains separate.

The complete-block oracle exposed an omitted original defaults write: instruction
VA0040C870 writes zero to VA004BF5BC, offset0x3C. The C89 initializer now performs
that store. Its previous per-field tests did not cover this word. This corrects a
reconstruction omission; original game behavior is retained, without an optional
bug fix or new deviation. Other unclassified gaps retain incoming bytes.

## Affected public routines

| Symbol | RVA / VA | Bytes | FPO | SHA-256 |
| --- | --- | --- | --- | --- |
| Menu_InitDefaultSettings | C810 / 0040C810 | 578 | 578/0/0/531 | 2cedbb3de92ad520d36636878f14512804b9699f583e21205146a6c41a9c6f64 |
| Menu_ApplySettings | 4800 / 00404800 | 606 | 606/0/0/5126 | 53e856e93425a41ea3c01340187ad5f2a6817836d33deeade96f157ad5abb63a |
| Menu_RestoreSettingsCallback | 4740 / 00404740 | 65 | 65/0/2/777 | c26e3226208bd1c576b32745044eac7653781f8734419c859223970292f60efe |

Defaults and apply are void cdecl functions without arguments; restore is void
cdecl `(void *item,int32_t event)`. Only event6 invokes the real defaults child,
preserves three settings words at offsets587/58B/593, restores them and writes
control byte1. Defaults/apply have no direct calls. Existing behavioral evidence
is retained in [defaults](windows_menu_settings_and_preview.md),
[apply](windows_menu_apply_settings.md) and [restore](windows_menu_restore_settings.md).

## Differential and file validation

`tools/verify_menu_settings.py` compiles whole production modules. It compares
96 default,270 apply and99 restore emulation pairs against actual original code.
Three restore cases are NULL-control fault prefixes; they are not normal returns.
Normal cases compare every settings byte, full64KiB RAM, guards, incoming stack,
nonvolatile registers,12 control words and actual default-child entry order.
Fixtures vary invalid difficulty choices, multiplayer/split modes, seeded opaque
bytes, custom-name lengths0/3/14/15/31 and control aliases into preserved words.
The original unchecked name spill into later driver slots remains observable.
An independent oracle checks the version, PL1/PL2 defaults, missing-word clear
and preservation of the large unclassified span. Existing menu tests also passed
3298 comparisons across90 routines after the storage migration.

Native Wine execution runs the actual original and complete C89 routines:
96/270/96 pairs. Each side then calls the actual File_Write at RVA57590 using
real old CRT initialization and modern msvcrt respectively. All462 paired files
are checked by actual Win32 size/readback calls, including all1431 bytes and exact
length. The original is mapped at30000000 and the rebuilt DLL is forced away
from its preferred base. The actual restore child executes; there are no code
patches or successful replacement children. The archive includes the generated
cases, DLL, probe, manifest, readback files and logs. Source assets are untouched.

These are host-orchestrated settings/item/control fixtures, not actual MenuTick,
UI navigation, startup, presentation, audio/music or race acceptance. Native calls
use public cdecl without register hardware watches; the register/CW/fault claims
are emulator-only. Arbitrary aliases, malformed indices, concurrency, native
faults and stdio failure paths are unproven. The old car-map declaration spans
menu-mode cells in original memory; fixtures access only car indices0..7 and
check each image's post-setup footprint. They do not certify that unused tail.
Guard snapshots are captured after fixture setup because compiler placement can
put other fixture globals adjacent to the packed object. Returned guard changes
still fail. Original heap/FILE internals and compiler/Win95/raw/instruction/linked
matching remain unproven.

```sh
source ../retomar.sh
uv run tools/verify_menu_settings.py --record
```

The focused result does not replace the normal complete-suite, fidelity, export
and staged gates. Whole-game startup and acceptance remain unproven.


## Canonical backing and callback follow-up

The [current event/read schedule](windows_menu_settings_event_schedule.md) binds
the existing checked1431-byte aggregate to the canonical zero region at4BF580.
Its former separate initialized-zero definition is removed;the exact typed extern
is the711th label,with no new allocation. Both complete restore/reset callbacks
now match and compare only the low event byte with6. The defaults child remains
596/578 different;the historical component receipts above are not current byte
matches or full-game acceptance.

## Assembly-free defaults and apply review

The historical source forms and byte-matching statements above are superseded
by the separate [defaults](../ports/menu-defaults.md) and
[apply-settings](../ports/menu-apply-settings.md) behavioral reviews. Both
complete definitions now use ordinary C in the existing owner, declarations
and checked packed backing. The nine defaults layout guards remain. Each
function has its own repeated-original/C ordering/state matrix, failing
mutation, real native caller, source snapshot and reviewed evidence.

The defaults matrix preserves every selected write-fault prefix under both
DFs; apply covers interleaved selection publication, live map/lap operands,
unchecked name overlap and backward string/fill behavior. These scoped
contracts exclude native exception recovery, arbitrary caller aliases and
full game fidelity. The independently reviewed game pair on `bcb7c5e` covers
the earlier input ports and predates these settings conversions.
