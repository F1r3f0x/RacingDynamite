# Windows menu page-key callback

## Identity and placement

The source is the standard Windows `Ignition/Ignition/IGN_WIN.EXE`, 915968 bytes,
SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
PE32 x86 with image base `0x400000`. RVA `0x9610` is VA `0x409610`;
the 2272-byte FPO extent hashes to
`d2d56667a955489bcc07b6228f61c2a86a0ef9c8aa749c205c381516c969f6a2`.
FPO is `(2272, 3, 2, 0x141f)`. The cdecl arguments are a scan byte and a signed
action byte in two stack slots; return is a 32-bit result, with `0x441` used to
suppress the caller's normal processing. EBX/ESI/EDI/EBP are preserved.

`Menu_ProcessPageKey` lives in the directly compiled C89 menu module. The
original source filename is unknown. Local Ghidra program identity was checked
against this binary using the documented discard-only headless project copy.
The disassembly, PE initializer/relocation inspection and independently executed
original are the evidence; DOS behavior was not substituted.

## Recovered behavior

The callback first processes cheats, then the two menu timers. Timer `4BE598`
uses a signed-zero-aware bit test, clears both words when nonzero, and suppresses
processing at or above 1080. The intro timer uses the x87 C0 condition: a masked
NaN follows the same skip branch as a value between zero and 1278. This branch
loads the palette pointer before publishing timer 1278, resolves two voice
handles, publishes each result and clears frequency only for non-null voices,
then silences output. Preserve that ordering and the null checks.

The remaining code gates network confirmation, plays action/error sounds,
excludes conflicting paired settings, applies language selection, changes the
car list, loads the six original CDP filenames or initializes scene resources,
updates page enable flags and multiplayer delay, detects duplicate key bindings,
and resets car-preview movement. Significant original quirks include:

- Page 2 writes `low16(selection) XOR 1`, not a normalized boolean.
- Key collision scans use the current page's count for both pages. The current
  selection is excluded only on its own page.
- A negative car-exclusion count produces zero available cars and maximum/
  selection `-1`; zero excludes no cars.
- The language/intro path clears 64000 framebuffer bytes twice, uses font 7,
  centers text using signed integer division, and loads the six exact original
  filenames in order. Filename pointers are reloaded after allocation.

## Shared storage

The original three resolution pairs at VA `47DC30` are followed by two words,
six intro filename pointers at `47DC50`, the load flag at `47DC68` and a final
word. One 64-byte `MenuStartupTables` union now owns this entire range; the
legacy eight-resolution view aliases that same storage. Intro pointers use
actual compiled strings, not integers containing original process addresses.

VA `4BE6E0` has twelve car-index words followed by four network words at
`4BE710`. One 64-byte `MenuCarNetworkState` union preserves the existing
sixteen-index view and the network view. ApplySettings comparisons explicitly
exercise indices 12 and 15, which overlap the network state. Validation symbol
bindings resolve storage before dependent timer aliases `4BE718/4BE71C`.

The callback owns the 624-byte localized-page state at `4BE8C8`: six sets of
25 page pointers and six page-table pointers. Configuration's keyboard edge
pointer remains the existing input-owned array at `50E068`; only its shared
header declaration is added. No duplicate keyboard state is introduced.

## Validation contract and limits

`tools/verify_menu_page_key.py` builds the complete production menu module and
compares fresh original/rebuilt executions. All 948 direct pairs and 234 real
controls-caller pairs pass. The direct matrix covers page
identity/actions, paired settings, network modes, key collisions, delay bounds,
low-word selection behavior, timer infinities/signed zero/NaNs, missing voice
handles, six languages and car availability, with and without intro loading.
It compares ordered public accesses, mutated state, child arguments/results,
return values and the cdecl nonvolatile registers/stack balance. The loading
text and filename bytes are checked before pointer identity normalization.
Only the loading-text entries used here are certified by that string check;
the old six-by-fifty string-table view has unverified adjacent-data entries.

A second matrix uses the real `Menu_ProcessControls` caller at RVA `10D80`,
plus real consume/save/refresh/transition children, through the new callback.
Nine pages, thirteen actions and two numeric-item modes make 234 pairs.
The existing controls fixture retains its original default behavior and checks;
the live callback is an explicit additional fixture option.

Direct child APIs are modeled. In caller pairs cheats, sound, view distance and
Gfx dispatch remain modeled. These are component comparisons, not native menu,
rendering, audio or whole-game acceptance. x87 exceptions are masked. Original
malformed settings that produce exclusion counts above four read beyond a
private four-byte array; arbitrary private-stack histories remain unresolved.
No instruction-equivalence claim is made. Configuration RVA `4A60`, frame
callback `9FB0`, background `B820`, scene/model presentation and dispatcher
DEV-016 remain prerequisites for authentic interactive startup.

## Local continuation evidence

`build/workflow/resume-20261102-continuation.json` preserves commands, local
artifacts, failures and the next step. Ghidra identity and expanded ownership
preflights are `resume-20261102-live-menu-production-ghidra-identity.json` and
`resume-20261102-live-key-caller-preflight.log`. The legacy menu regression log
`resume-20261102-live-menu-regression2.log` passes, including twelve original/
rebuilt ApplySettings pairs. Native alias regressions also pass: settings has 96 default, 270 apply and
96 restore pairs plus462 real file-write/readback pairs. The resource contract
passes3 native CA60 resource pairs and1124 scripted frames with audio disabled.
Those contracts now resolve shared backing names/offsets without changing their
probes or assertions. Logs are `resume-20261102-live-key-settings-regression2.log`
and `resume-20261102-live-key-resources-regression2.log`. Final authoritative
evidence and snapshot are published by normal workflow completion; a scratch
probe is not certification.

### Localized page storage in the linked image

The original writable section supplies 624 loader-zeroed bytes starting at
VA 0x004BE8C8. The first 600 bytes hold six rows of 25 pointers. The six
table pointers occupy offsets 600 through 620. The adjacent palette starts
at offset 624. The configuration initializer and page-key handler use the
same table.

The initializer copies the page pointers in 100-byte rows. After advancing
the row index by 100, its load at VA 0x409516 uses displacement 0x004BE8A0,
40 bytes before the array base. The effective offset is 60 bytes into the
row just filled, selecting page 15. VC4.2 also advances the inner pointer
before storing a page, using a displacement of minus four to write the
current element. Neither instruction accesses memory before the array.

Two functions contain eleven linked references to this state. Running the
original and rebuilt initialization loops with 150 distinct page records
verified all 150 pointers, their selected values, and the six page-15
updates. The page-key selection loop read each language's table and copied
its 25 pointers. Both complete functions still differ.

The page-key path sets the separate 32-bit refresh flag at VA 0x004BE6D8
when an action is present on page 21. Menu asset initialization clears the
same word. The rendering path reads it together with the dirty state and
clears it before refreshing. Four HIGHLOW operands across these three
routines refer to this loader-zeroed word.


Mapping the 624-byte table to its original address is supported by the
operands above. Moving its definition into the shared zero-fill object
remains blocked. Two independently built production links with that change
emitted 61 6D 65 in the reserved bytes of IMAGE_DEBUG_MISC and failed the
debug-overlay audit. The table keeps its existing C definition. Its address is recorded here
pending adoption in the production layout. The
separate four-byte refresh flag can occupy its verified offset in the
shared region while preserving the debug record.

## Behavioral C review

The [current callback review](../ports/menu-page-key.md) supersedes the old
private-stack exclusion uncertainty and the historical qualification limits
above. The original four-byte exclusion array borders the incoming return
address; larger counts read its signed bytes, argument slots and caller bytes.
The new model compares those reads and a protected boundary fault. Native
malformed-caller histories remain excluded. Credit NaN clears/continues, while
preview NaN takes palette/audio suppression; earlier C implemented these
decisions incorrectly. Volatile captures and ordinary C return helpers retain
operand/publication order. DF-dependent copies and clears and the independent
readonly 200 cell at VA `0x4791A8` are now explicit.

The new contract adds complete original/repeated-original/C ordering and state
comparisons, a function-scoped mutation and the complete real native controls
callback consumer. Its fixtures, original identities and limitations are
linked from that review and its behavioral record. The old matrices remain
historical component evidence. Whole-game startup/races have since been
observed separately in [game smoke](../game_smoke.md); those observations
predate this input correction and do not close the hybrid parent or establish
full fidelity.
