# Windows PCM converter: complete switch-layout investigation

Owner audio, RVA66150+4036, authentic target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
This function remains different. Its existing619-byte production C is unchanged
by this investigation; no successful matching result is claimed for it.

This receipt describes the earlier investigation. The subsequent
[live-format C recovery](windows_audio_live_output_c_recovery.md) replaces that
generic implementation with eight C switches, recovers the known image-cell alias
and caller-argument behavior, and still remains byte-different. Its current validation
scope and remaining DF/read-order limitations are recorded separately there.

Identity-first read-only/discard Ghidra evidence is retained in
build/audio-output-matching-ghidra.json, including the full converter and122-byte
pool caller465F20. The independent complete listing is
build/audio-output-original.txt. The original extent includes3778 instruction
bytes, two compiler alignment bytes and eight32-byte jump tables at467014..467113.
All64 words target authenticated instruction starts and have HIGHLOW entries.
Those table/alignment bytes remain inside the strict4036-byte comparison.

The original caches three input pointers and its active selector, then performs
eight independently tested format blocks. It reloads format globals after each
block, and some cases reuse/advance private pointers. The current generic C
reads format fields once. Older bounded modern-compiler behavioral receipts did
not certify arbitrary image-cell aliases or private frame/register equivalence.

A fresh original/baseline-source counterexample in
build/audio-output-format-alias.json executes the full original4036-byte body
and actual complete pinned-compiler objects under Unicorn emulation, not native
CPU execution. Destination aliases the sign cell
520404; count1,16-bit stereo,unsigned,selector7,common0,first8001,second8000.
The original unsigned pass writes sign1, enabling the signed pass. Final sign
is80008001, whereas the current generic C leaves1. A rejected specialized C
trial reproduces this particular two-pass result; that does not validate all
private pointer/stack aliases or make its code a function match.

Complete-unit experiments retain source/object/command/log hashes under:

- build/audio-output-specialized-trials: six64-case/eight-switch C variants emit
  3972,3980,4012,4396,4472,4416 bytes, each with all72 jump/table label references.
  None equals the complete original4036-byte layout. Volatile/ordinary accesses,
  pointer/index loops and countdown loops retain different schedules/frames.
- build/audio-output-switch-trials: symbolic inline DD is rejected. ALIGN4 is
  supported and emits the same two-byte alignment form without byte directives;
  alignment itself is not the unresolved table-emission issue. Naked C switches
  emit EBP-relative accesses to formal/local values, incompatible with the
  original register/private-frame contract as tried.
- build/audio-output-ordinary-switch-trials: ordinary C/asm EBP and scoped FPO
  variants insert a frame pointer and different selector allocation.
- build/audio-output-register-switch-trials: empty register-return inline-helper
  experiments trigger pinned C1001; __forceinline is unsupported. No such helper
  or no-op instruction is installed. These diagnostics establish only those
  reproduced limitations, not impossibility of a future complete C producer.

No opcode arrays, copied table bytes, guessed bindings, added padding, trimmed
ranges, altered layout assertions or comparison exceptions are used. A supported
complete C/assembly producer must recover all original instructions, live state,
alignment and symbolic table targets together. Further converter reconstruction
is unfinished. Independent progress continues with the actual envelope producer
59580; see windows_audio_envelope_matching.md. This investigation does not certify
original image equality or native game acceptance.
