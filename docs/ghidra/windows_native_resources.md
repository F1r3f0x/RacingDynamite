# Standard Windows executable resources

The authenticated standard `IGN_WIN.EXE` has SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Its PE resource tree contains ten numeric type/name/language leaves: bitmap
`2/114/1053`, icons `3/1/1053` and `3/2/1053`, group icon `14/105/1053`, and
dialog `5/102` in languages 1031, 1033, 1036, 1040, 1053 and 3082. The
multiplayer dialog root passes resource ID 102 to `DialogBoxParamA`.

`tools/build_windows_resources.py` authenticates that PE, extracts its resource
payloads at build time, creates a temporary Win32 `.res`, and invokes the
32-bit Windows resource compiler to produce an i386 COFF object. No original
resource payloads are stored in the repository. The output must be explicitly
linked into the reconstructed executable; producing the object alone does not
attach resources to a game binary.

The independent native resource fixture links the object into a small PE,
compares every resource key and payload byte against the authenticated original,
and calls `FindResourceExA`, `SizeofResource`, `LoadResource`, and `LockResource`
for all ten leaves under Wine. It also calls `DialogBoxParamA` with resource 102;
a fixture callback closes the dialog during initialization. This proves that the
generated object can supply those original payloads and initialize that dialog
template in the probe. It does not execute the reconstructed dialog procedure
or establish native game startup, interactive menus, audio or playable races.

Diagnostic `8adbde1d4507405a9f1e204f0f3fe949` also supplied the generated
resource object to an attempted executable link with the real 32-bit CRT and
SDK. The link still failed on 45 distinct unreconstructed game symbols, so no
reconstructed executable was produced. The network object was freshly compiled;
the other production objects were reused only after source and object hash checks.

## Production reconstruction with VC4.2

The multiplayer setup entry at VA 459D40 passes dialog ID 102 to
DialogBoxParamA. Identity-first, discard-only Ghidra inspection covers the
complete setup entry and its caller. The original readonly resource section
starts at RVA 250000. Its directory covers 28,076 virtual bytes and the
file-backed section occupies 28,160 bytes.

The production recipe extracts only the ten identified asset payloads from
the authenticated PE. It emits ordinal Win32 resource records in original
payload order. The German, English, French, Italian and Swedish dialogs come
first, followed by the two icons, group icon, bitmap and Spanish dialog.
The pinned CVTRES 4.00 converter rebuilds the directory, alignment and ten
image-relative data references. The recipe restores the ten evidenced
directory timestamps in the generated readonly tree. The original COFF file
timestamp is unknown and the converter retains its own file timestamp.

Completion rebuilds the object and compares every resource byte at the
original RVA, including file padding. Pinned production LINK consumes it as
a sixth code-free metadata object. The linked comparison adjusts the ten
payload RVA fields in the expected data to the actual section placement and
checks the complete readonly section. The diagnostic retains the separate
whole-image comparison, all code, import and companion-image checks.

A separate VC4.2 observer opened both the authenticated executable and the
resource-bearing production diagnostic with LoadLibraryExA as data files under
Wine. FindResourceExA, SizeofResource, LoadResource and LockResource returned
all ten leaves. Every one of the 27,582 payload bytes agreed. This exercises
resource lookup without executing either game's entry point.
