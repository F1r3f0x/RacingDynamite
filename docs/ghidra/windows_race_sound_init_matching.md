# Windows race sound initialization

The authenticated IGN_WIN.EXE SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The new `race_sound_init` module owns the complete routine at RVA1F9B0,
called at VA418C21 by Race_LoadStage2. Its1193 original bytes have SHA256
`156c2f7219d0bed00311bda04ae29a01d7fef85dcebb1cc0323c144c1b1a1fa5`.
Original filename unknown. `build/race-start-init-next-ghidra.json` retains
program identity, instructions, decompilation and callers. Ghidra omits27 bytes
of stack cleanup after nine normal exit calls; those bytes remain in the complete
comparison. No code-region split, skipped bytes or original instruction blob is used.

## Observed behavior and ownership

The initializer reads two race-owned settings before writing the sound config at
5530D0. Channels receive a DWORD, max voices only a WORD, and latency a DWORD10.
The reserved upper word is preserved. Failed initialization or sample-group loads
log their original diagnostic and call normal exit1. Six initial groups load the
five GENERAL sound banks and the current track bank. Each live racer then loads
its car sound group and800-byte ENGINE.INF curves through File_LoadToMemory.
The car ID and player pointer are reloaded after the group callback. Four curves
are copied one byte at a time with fresh racer-pointer reads for each store;
Mem_Free uses pool0, and the racer count is read again after freeing.

Audio_InitSoundRequest initializes the existing shared32-byte request at5532D0.
The master volume uses the low32 bits of setting601668 times655; failure is ignored.
Each racer gets four nine-argument Race_PlaySpatialSound calls. The first two
convert z then x through the actual CRT integer conversion and then to float32,
retaining their cached racer destination across the callback. The last two reload
the global racer pointer after the callback before publishing their handles.
The optional voice603AD8 is assigned only when ordering mode equals1, retaining
its previous value otherwise. No validation of IDs, curves, handles or lengths
is added. The partial racer view asserts every used field offset; it does not
pretend to establish the complete0x484C-byte record ABI.

Three newly owned data objects are the12-byte COMMON configuration,4-byte COMMON
optional voice and99-byte initialized11-by9 car-directory table. Their addresses
come from original absolute operands. Both COMMON intervals lie within the original
loader-zero data tail; neither invents initialized payload. The car names, order,
record widths and zero termination agree with all99 authenticated data bytes.
Existing player/racer pointers and race-owned settings/request/track directory
retain their established owners. `build/race-sound-bindings-next.json` records22
new correspondences: nine canonical objects/views and13 string literals, totaling
209 literal bytes including NUL. Literal targets and contents are authenticated;
compiler-generated symbol spelling is not used to infer addresses.

## Validation and limits

The pinned complete VC++4.2 translation unit emits1201 code bytes, compared with
1193 original bytes. It remains **different**, with no match claim or manufactured
padding. All original bytes participate in strict comparisons. The batch material
audit checks every prior complete unit's code, non-debug data/relocations and COMMON
extents against HEAD, plus unique canonical ownership and the new data extents.

`build/race-sound-component/dd46188a12c14f7f9f7308a03de88558/result.json`
records75 original/compiled component pairs and233 checks. These compare ordered
service arguments, all racer-buffer writes, final buffers/global state, exit paths,
stack and nonvolatile registers. Cases include negative/zero/positive racer counts,
all eight group-load failure positions, initialization/file failures, hypothetical
exit returns, pointer swaps inside callbacks, changes to counts, volume wrap,
reserved configuration bytes and finite/nonfinite/out-of-range coordinates under
four masked x87 rounding modes. The compiled path executes the existing complete
source-built ftol body and is prohibited from entering original executable code.
All other called services are modeled, including sound devices and file loading.
NULL curve loading is tested as a terminal exit, not as speculative recovery.

These are component checks, not native audio-device or complete-game acceptance.
The production linker should resolve the previously missing sub_0041F9B0 definition;
remaining game/CRT definitions, full executable layout and two reproducible native
builds are still unfinished. Relocation-aware function matches do not establish
whole-executable equality.
