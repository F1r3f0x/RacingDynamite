# Windows race spatial sound request

The authenticated `IGN_WIN.EXE` SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
with preferred image base `0x00400000`. Local Ghidra MCP identifies the root
at VA `0x0043E710`, RVA `0x3E710`. Its 673-byte FPO extent has record
`(673, 6, 9, 15)` and SHA-256
`bd0ebb9ee30780cc545b831f80df4a96fb526a4482c8266e07fd9a29cfe4ae23`.
The weather root at RVA `0x1CEA0` passes nine DWORD slots and cleans 36 bytes;
the final two slots are single-precision coordinates. The historical DOS
seven-argument function and Ghidra's displayed prototype are not evidence for
this Windows ABI.

The root selects a listener from racer state or, after the original timer and
active-racer conditions, the cinematic camera table. It computes absolute X/Z
distances, applies the original binary64 0.8 scale when either is nonzero,
uses the original x87 square-root/zero path and 1500-unit attenuation, and
clamps only the first listener's negative result. In the original split-screen
branch it computes the second listener and selects the greater factor. It stores
seven ordered DWORDs into the shared 32-byte sound request at VA `0x005532D0`,
leaves the eighth word untouched, and returns the result of the existing
`Audio_PlaySoundRequest`. The menu and race callers now share the same verified
32-byte `SoundRequest` C type and the original audio callee. The 105-float camera table at VA `0x00498538` is
initialized from the authenticated Windows image and compared byte for byte.

The direct GCC/i686 component build uses binary64 memory constants and x87
extended intermediates; its square-root input in the nonzero ordered branch is
a sum of squares and is therefore nonnegative. The branch invariant permits
inline FSQRT without a replacement square-root interface. Clang behavior for
this root, unmasked x87 exceptions and floating-point status flags have not
been validated.

The component verifier compares 624 original/C cases with a modeled audio
request boundary, including all twelve masked x87 precision/rounding modes,
zero and threshold distances, timer/camera and split-screen selection, extreme
and quiet/signaling NaN inputs, complete request bytes, original store order,
untouched retention word and returned status. Nine further original/C cases
execute the actual spatial root, actual audio request allocator and actual
sample lookup using synthetic bank, sample and voice state. They compare the
request, selected voice, generation IDs and result, including disabled and
uninitialized audio, missing samples, pool exhaustion and generation wrap.
The independently recovered audio path is described in [loaded-sample evidence](windows_audio_loaded_samples.md).

These bounded emulation checks do not establish audible output, native startup,
out-of-range camera/global adjacency, stack or concurrent alias/fault behavior,
whole-game integration or a playable race. Legacy DOS FX declarations remain separately unmigrated.
