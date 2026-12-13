# Resolution configuration pointer and dimension rereads

Owner: `race`, complete production `decomp/src/race.c`.
Affected RVA: `0x3DEA0`, Race_ConfigureScreenResolution, original 1021 bytes.
This follows commit `6b12397c`, which restored the three independent mode paths
and the ordered readonly rain pair. Those changes and all existing layout
assertions remain intact. No new address correspondence or compiler flag is used.

## Original code and callers

Identity-first read-only Ghidra evidence in
`/tmp/ignition-race-resolution-config-evidence.json` rereads the complete root,
queries its callers and callees, and inspects xrefs to the vehicle-config pointer.
The root bytes agree with the authenticated target and SHA-256
`f25471b9ac8afed02e38c8a081182f3b0f3aa2b3e5f55672fa25ff17e2ebbc48`.
No analysis changes are saved. Existing caller inspection covers the calls at
`0x418CF8`, `0x420E1E`, `0x420FC7`, `0x421012` and `0x438A7E`; these call
sites and service interfaces remain unchanged.

The native code loads the original pointer cell at VA `0x5DAFF4` three times
per configured racer, in each resolution mode. It does not cache one pointer
for all four field stores.

| Mode | First load | Second load | Third load |
| --- | --- | --- | --- |
| 320x200 | `0x43DF38` | `0x43DF43` | `0x43DF4D` |
| 640x480 | `0x43E06A` | `0x43E079` | `0x43E084` |
| 800x600 | `0x43E19F` | `0x43E1AE` | `0x43E1B9` |

The first load supplies the store at racer-config offset `0x58`; the second
supplies `0x5C`. The third supplies both DWORD stores at `0x60` and `0x64`.
These last two DWORDs retain the existing double-bit representation. No type,
value, allocation capacity, loop bound or input check is substituted.

The source retains the same `config` local and repeats its existing assignment
before the `0x5C` and `0x60` stores. It shares the last value for `0x64`, exactly
as in the original. The volatile global pointer declaration and existing shared
zero backing are reused. The native nine static load sites replace the prior
three; all nine current source loads use the established pointer identity.
This also preserves changes to the pointer between the original field accesses.

## Dispatch dimensions

Original code pushes the height read at `0x43E246` and width read at `0x43E24C`
into Gfx_ConfigureDispatch, called at `0x43E259`. After it returns, the original
reads width again at `0x43E261` and uses the fresh height at `0x43E267` for IMUL.
It tests that wrapping integer product and clears the existing surface buffer
only when the signed result is positive. The original inline REP STOSD/STOSB,
subsequent graphics-scene initialization and timer call remain in scope.

The source keeps the existing width/height argument locals and forms the clear
count from fresh `g_gameWidth553000` and `g_gameHeight563C10` accesses after
dispatch. It retains the original zero return and unchecked buffer/count behavior.
It does not reuse argument values across a service call that may change the
shared dimensions. All four original/current DWORD reads are checked on their
correct sides of the actual dispatch call.

## Guard and complete-owner evidence

The existing `tools/race_resolution_numeric.py` guard now additionally requires
nine direct DWORD config-pointer loads, three in each mode interval, and two
reads of each dimension around the single dispatch call. Original and compiled
checks retain the six ordered m64 multiplies, no intermediate floating spill,
three mode reads and the continuation paths from successful palettes.

Production linking independently verifies every actual linked config-pointer
and dimension operand against its public source-owned data label, including
existing dimension stores. It retains the readonly contribution and spatial
timer proofs. No runtime metadata object, assembly, copied instruction bytes,
comparison relaxation or guessed address is introduced.

Complete-owner trials are retained under
`build/race-resolution-{reload,offset,footer}-trials/`. A base-pointer rewrite
emits 1021 bytes but still differs in 693 bytes after strict relocation handling;
it is rejected. Matching extent alone is not a function match. Explicit loop
offsets and reversed increment order do not improve the complete comparison.
The adopted repeated existing assignment is the smaller source change. Marking
the pointed-to fields volatile emits the same code and is not adopted as a new
source type qualifier.

The adopted body grows from 975 to 1020 bytes against 1021 original. The
one-byte extent gap does not mean only one instruction byte differs: register
assignment, address formation and scheduling also remain unfinished. The other
104 complete race bodies and every reference retain their previous bytes and
identities. All other complete production owners remain unchanged.

Fresh completion, tests, audits, exports, actual-index rebuilds and production
link checks remain required. The routine is still different, with no new
relocation-aware function match or executable-equality claim. See the preceding
[rain/mode evidence](windows_race_resolution_schedule.md) and the original
[algorithm inspection](windows_race_resolution.md).
