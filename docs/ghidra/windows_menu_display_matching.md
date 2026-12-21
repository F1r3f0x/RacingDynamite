# Native menu display-mode callback state

Authenticated original IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline2227557:211 relocation-aware matches,406 different,2 blocked among619
reconstructed functions. All29 production TUs compile. Existing matches and
layout assertions remain protected.

Owner: menu callback RVA4610, with native window/changing state owned by
platform and fullscreen flag owned by surface. All111 menu,19 platform and
complete surface routines are declared in preflight and regression scope.
Original TU names remain unknown. Authenticated complete menu instructions
and363 direct caller sites are in build/menu-display-original.txt and
build/menu-display-callers.json. Read-only Ghidra program identity precedes
4610 disassembly/xrefs in build/menu-display-ghidra.json. No analysis mutations.

Original404610 calls459e10 before checking the event. It then loads only the
low BYTE of the second DWORD argument at404617 and compares AL to6. The source
retains the public DWORD cdecl callback interface and models that low-byte view;
upper event bits are not rejected. Callback tables retain their existing type.

For event6, the original performs two full shutdown/reopen sequences, separated
by setup459d40. Each sequence sets changing49372c=1, suspends audio, shuts input
and graphics, loads native window4c539c, calls the same cached DestroyWindow IAT
function, toggles493728 by zero/nonzero, then reopens graphics/input/audio and
clears changing. The duplicated toggle is original behavior, not streamlined.

After the second sequence, mode50f9e4=3/4 polls459e80 and sets4be634=1/2
according to the live reloaded mode, clearing4be718. Other modes write control
byte1 through the existing runtime settings_control member4c50e0. It then
sets skip4be65c, calls403b10, installs palette from4be5b0 and passes4be710 to
40ce90. The64-byte existing MenuCarNetworkState backing4be6e0 owns the final
sixteen bytes as network_state+48;4be718 is element2. Retained union size/offset
assertions prove that view. No overlapping independent network-state storage
or separate4be718 object is introduced.

Original file-backed cells493728/49372c are1/0. The five remaining mapped
objects lie in the authenticated loader-zero virtual tail; their explicit-zero
C definitions are made tentative, preserving initial behavior and link storage.

| C object | Verified VA | Bytes | Owner |
|---|---|---:|---|
| `g_nativeIsChangingDisplayMode` | `0x0049372c` | 4 | platform |
| `g_nativeFullscreen` | `0x00493728` | 4 | surface |
| `g_nativeWindow` | `0x004c539c` | 4 | platform |
| `g_menuPendingMultiplayerSelection` | `0x004be634` | 4 | menu |
| `g_menuSkipInitPresentation` | `0x004be65c` | 4 | menu |
| `g_menuActivePalette` | `0x004be5b0` | 4 | menu |
| `g_menuCarNetworkState` | `0x004be6e0` | 64 | menu |


## Accepted reconstruction and comparison limits

The accepted change is a pure C low-byte event view plus seven verified address
correspondences and the original zero-filled storage classes. Original side
effects and the duplicated display transition remain. The callback still differs:
the complete290-byte production function has198 differing bytes, starting at+7.
Initial conditional load/compare and subsequent mode comparisons use different
forms and shift the intervening instruction/relocation positions. This is not
an instruction-match claim.

A C mode temporary did not change those comparison forms. Empty-boundary probes
made a292-byte body, changed EBX/ESI allocation to ESI/EDI and regressed the
established texture-loader match. Those probes are discarded. No assembly,
extra declarations or compiler flag changes are adopted from that experiment.
All established layout assertions and function matches remain protected.

Storage checks cover seven objects/88 bytes: five loader-zero objects80 bytes
and two original initialized DWORDs8 bytes. The64-byte union is one backing;
no independent4be710/4be718 symbol is defined. The address blocker is resolved
as a different comparison, so reconstruction of this callback remains unfinished.
The separate LISA two-region mapping blocker, production linking and exact
executable equality remain open.
