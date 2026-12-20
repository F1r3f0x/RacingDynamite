# Private numeric data bindings in the production diagnostic

This tooling batch concerns audio.c at RVA67920 (Audio_InitDirectSound),
game_state.c at172B0 (Game_StateDispatcher), joystick.c at596A0/59A20
(Joystick_InitDevices/PollDevices), network.c at5A830
(Network_DialogCreateSession), and race_midpoint.c at27D70 (Race_UpdateRacerMidpoint).
Preflight includes each unchanged source owner and the three linker audit tools.
Identity-first authenticated Ghidra reads and callers are retained in
build/link-private-symbols-ghidra.json; decoded original instructions and direct
inventoried callers are in build/link-private-symbols-original-evidence.json.
No production source, original address correspondence or original comparison rule
changes in this batch.

The baseline5e35599 has666 relocation-aware matches,417 differences and one
blocked reconstructed function (1084 reviewed,46 unreviewed). Its production
link retains1086 complete compiled functions, but six linked-code checks have27
unbound operands referring to12 private constants. These are two distinct sets
of results. The network and race functions already match their original ranges;
the other four remain different. Resolving source-to-linked-image operands adds
no original-function match.

## Controlled linker evidence

The historical experiment at
build/link-private-symbols/e585dfdd2af24ec6a43a2bf1f29ec136/result.json uses the
same pinned LINK4.20.6164,119 complete code objects, code-free support objects,
eight import libraries and arguments as the baseline diagnostic. Only output/map
paths and /DEBUG /DEBUGTYPE:COFF /INCREMENTAL:NO /PDB:NONE differ. Merely supplying
/DEBUGTYPE:COFF without /DEBUG supplies no private symbols.

The observed debug link inserts88 bytes at the start of .rdata: three28-byte
debug directory entries plus four zero alignment bytes. All3649 MAP public
records agree with this measured displacement;3641 unique COFF external symbols
independently confirm the debug symbol value-as-RVA schema. All29233 HIGHLOW
locations agree after translation;2602 pointer fields change their readonly
address targets. Every2823425 logical virtual program byte agrees after that
translation, including virtual zero storage. Raw alignment bytes are checked;
.reloc is compared as the complete relocation set, rejecting unsupported or
duplicate entries. Normalization occurs only in an analysis buffer. Neither
linked executable is patched.

The format references are Microsoft's
[PE/COFF specification](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format)
and [/SYMBOLS documentation](https://learn.microsoft.com/en-us/cpp/build/reference/symbols?view=msvc-170).
The pinned linker's behavior and exact value conventions above were measured,
rather than inferred from contemporary documentation.

## Binding and fail-closed checks

The debug image's FILE auxiliary records carry the exact compiler command source
paths. STATIC private symbols are resolved only within that source namespace.
External symbols are independently checked against MAP addresses, without using
the last FILE record as their owner. Private storage must be an entire initialized
immutable source COFF contribution with no relocations. Its complete bytes must
agree at the independently named companion location and translated candidate
location; equal-value searching and instruction-operand address inference are
not used. Symbols in one source section must retain one section anchor.

The12 symbols are Audio_InitDirectSound's bits/rates/channels arrays;
Game_StateDispatcher's $T2783 through $T2787; Joystick_InitDevices's
_s_joystickPercentSpan$S22221; Joystick_PollDevices's $T22353;
Network_DialogCreateSession's _g_networkDirectPlay2aInterface$S25494; and
Race_UpdateRacerMidpoint's $T106. These are readonly arrays, doubles or a GUID.

The production linker now emits an authenticated companion only when its initial
complete-code audit has unresolved operands. Both images must then pass strict
whole-function byte and relocation-addend checks for all1086 functions, with
zero unresolved private fields. The original diagnostic stays debug-free.
Reports retain the initial blocked result, companion commands/maps/images,
scoped bindings, full contribution proofs, complete program congruence and hashes.
All inputs and artifacts are rechecked after validation. Unknown metadata,
unsupported layout movement, malformed scopes, conflicting known bindings,
mutable contributions and changed code/data fail closed. Synthetic adversarial
tests cover these rejection paths without original instruction fixtures.

This resolves six source-to-image proof blockers (1080 verified/six blocked to
1086 verified/zero blocked). It does not resolve the original multi-range LISA
comparison blocker at537DC, the417 differing functions,46 unreviewed functions,
original executable layout, remaining non-code provenance, clean-build
reproducibility or native whole-game acceptance. The result remains
linked_unverified and is not exact executable equality. Historical probe artifacts
retain their original input closure; fresh completion and actual-index builds
must establish the current tooling result separately.

## CodeView production link

The original .rdata begins at RVA 0x79000 with three 28-byte directory
entries. In order they reference a 272-byte MISC executable name, 1,012
16-byte FPO records and a 49-byte NB10 PDB reference. All three payloads
are in the overlay. The CRT entry at RVA 0x69950 is one retained code owner.

LINK 4.2 with /DEBUG /DEBUGTYPE:CV /INCREMENTAL:NO produces these three
formats from the complete objects. The verifier resolves each .debug$F
DIR32NB relocation to its MAP function and compares the sorted records
byte for byte, including the stack description. It also checks the NB10
signature and age against stream 1 of the freshly linked MSF 2 PDB. The
original build paths, PDB identity, frame records and timestamp still differ.

The private-symbol evidence link replaces only the CodeView options with
the COFF debug policy. Both images have the same 84-byte debug directory
extent and identical FPO payload. The program comparison covers every byte
following the directory, including alignment, and requires the same linked
addresses for public and private data. The debug-free comparison path still
checks the independently measured displacement when used with older images.

The compiler objects and options go to LINK in a recorded response file.
With the long direct command line, the pinned linker left three nonzero
reserved bytes in the MISC header. Three fresh response-file trials with
local output names produced zeros as in the original. The verifier checks
the reserved bytes and the complete overlay padding.
