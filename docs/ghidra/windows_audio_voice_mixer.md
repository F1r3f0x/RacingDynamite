# Windows real voice mixer and shared audio layout

Authentic standard IGN_WIN.EXE SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Ghidra MCP is reachable; the authentic active program is a user-provided
assumption. Local PE bytes, complete CFGs and concrete call operands below
independently corroborate the inspected Windows routines. No DOS evidence.

## Authenticated complete boundaries

| Reconstructed symbol | RVA | VA | Bytes | Instructions | SHA256 |
| --- | --- | --- | ---: | ---: | --- |
|Audio_MixVoiceKernel|0x68ee8|0x468ee8|246|70|`063375c1dabc4db1b17d090b5f79fdb3fd21cb0b8fbcb33fdd97f4646de710db`|
|Audio_MixVoiceChunk|0x68fde|0x468fde|87|30|`fe1828c505f7c27076d9863b11b36149981c1b28362ba58644fb1711423e4986`|
|Audio_MixSampleRow|0x69035|0x469035|190|51|`f798c9dbb7fb90848d6190d307b2ff35de9d67e5997e8b4a5e2e57b8ac76ece3`|

All instructions in each extent are reachable. These non-FPO routines are
bounded by complete original control flow, concrete internal calls and RETs,
not by an assumed adjacent symbol. Public wrapper RVA65DD0 is independently
28 bytes/12 instructions, SHA256
`700dda6ee9cd53980897929bca57345ae5f9640e75fb479892c0743032df8164`.
It calls VA468EE8 at465DE3. The kernel calls468FDE at468F8C/468F9B;
the chunk calls469035 at46901E; the row has no child call.

## Verified state and ABI

The public wrapper's four cdecl arguments become ESI voice, EBX destination,
EAX requested count and EDI mixer binding. The kernel saves these in the
32-byte scratch backing VA4BB06C..4BB08B: requested count, destination, voice,
binding, current chunk count, integer step, fractional step, source-data base.
All eight words initially contain zero in the original loaded image.

The EDI binding is one contiguous12-byte block at VA5203F8: volume-table
pointer, sample rate and master volume at offsets0/4/8, initially all zero.
Existing separate C globals cannot establish this original pointer contract
through linker placement. Reconstruction uses one owned shared backing
with field views. Header assertions and symbol resolution validate offsets; no
duplicate state or linker adjacency is assumed.

Voice offset14 is the remaining loop counter, not panning. Request offset0C
copies to it. Voice18 is the priority bias used by sorting;1C is the retention
mode, whose value1 keeps silent voices from reclamation. Samples contain loop
start/length at08/0C. Existing physical sizes remain request32, sample96,
voice36 and voice-pool10252. Original filename/packing directive remain unknown;
Win32 member offsets require independent compile-time assertions.

The original virtualized-voice loop at VA4671FE compares voice14, decrements
it at467216..46721A, and wraps sample08/0C. The prior C routine used
its old loop_mode field at18. This reconstruction error is corrected to14. The
older25-case unit corpus compared selected globals/calls rather than complete
voice heap contents, so it missed the difference. The new contract compares the
whole arena, retaining priority/retention and loop state across real children.
This corrects reconstructed behavior to Windows instructions; it does not repair
an original game behavior.

## Recovered processing requirements

Frequency/sample-rate unsigned division produces integer and fractional step;
the fraction is masked withFFFFFFF0. Original unsigned64/32 divisions may
fault on zero divisors or quotient overflow. The remaining distance calculation,
ceil/truncation and signed count selection must preserve32-bit wrapping.
Looping uses the verified14 counter and sample08/0C bounds. Completed nonlooping
voices clear frequency. No success boundary may replace real sample mixing.

Chunk mixing clamps only signed volume values at/above65536 to65535, uses the
low product with master volume, and derives the volume-table halfword index.
The real row advances fractional position with carry, reads8-bit sample values
and packed16-bit lookup values, and adds two samples as one DWORD. Carry from
the low output sample can affect the high sample; this original behavior must
not become independent saturating additions. Read/store/prefetch order and odd
sample tails matter for overlapping source, table and output buffers.

## Implemented C89 binding and original quirks

The real public wrapper,246-byte kernel,87-byte chunk and190-byte row now
compile directly from the whole audio module. No successful child placeholder
remains. DEV-012 adapts private register inputs and PUSHAD-protected calls to
ordinary C arguments plus a20-byte row cursor. Only the source-position and
fraction outputs actually consumed by the chunk are exposed; other incidental
private registers/flags and private fault contexts are not C API promises.
Public nonvolatile registers and caller stack ownership are checked separately.

The32-bit unsigned long-division macro implements exact original quotients and
remainders. Zero divisors and overflowing quotients deliberately reach a real
integer DIV fault through volatile C operands/result, preserving original data
publication prefixes. No guard returns silence or success. Fractional step retains
its low-four-bit truncation. Frequency0, truncated-zero steps, integer-step
nibble truncation and signed requested/chunk comparisons keep original behavior.

The row retains separate DWORD destination reads/stores and the original WORD
read-modify-write tail. A volatile local stages the former so the current Clang
binding cannot combine it into a different faulting operation. Paired sums carry
from low to high sample exactly as the original DWORD ADD. The initial count
subtraction wraps: INT_MIN/INT_MIN+1 can execute an odd tail despite negative
input. No clamp conceals this quirk. The kernel consumes raw8-bit sample bytes;
it does not invent16-bit format processing based on unrelated header metadata.

The existing volume-table constructor now publishes WORDs explicitly; its old
nonvolatile C pointer let Clang vectorize stores, losing original access widths.
The existing virtualized caller now reads/decrements the verified14 counter,
with original live loads, wrapping arithmetic and publication order. Other
request/voice/sample consumers retain physical behavior while replacing false
panning/loop labels with independently corroborated names.

## Reproducible validation

`uv run tools/verify_audio_voice_mixer.py --record` compiles whole audio C89
through the shared COFF builder. All unavailable boundaries must disappear from
the map and the final focused DLL has no imports. Three newly inventoried
non-FPO candidates are tracked by the exact extents/hashes above. The original
public wrapper and existing43-byte advance,106-byte table constructor and
189-byte voice-list caller are independently fingerprinted too.

341 original/C emulated and341 paired native roots cover real live and
virtualized lists, looping/negative-loop counters, signed count quirks,32-bit
fraction carries, volume/master product/clamp boundaries, full raw8-bit sample
sweep, overlapping sources/active lookup/output data, a changing binding between
chunks, and a child-overwritten next pointer.29 real access/division faults retain
partial outputs and selected state;154,994 ordered arena/publication/child-entry
events compare.182 independent arithmetic oracles compare complete arenas using
fixed-point/count math and packed DWORD sums rather than the pipeline algorithm.
Four actual constructors feed real mixing. Twelve masked x87 modes check caller
control preservation. Unhandled CPU exceptions use fresh Unicorn instances to
avoid leaked emulator exception state between fixtures.

Actual emulated entry counts:311 wrapper and kernel each,358 chunk and row each,
65 voice-list,46 advance,4 volume-table constructor. Native uses owned Win32
threads, relocated original/rebuilt images, complete1MiB arena/64 selected state
bytes, actual access operation/address and integer faults, ABI, x87/MXCSR checks.
Four hardware slots observe selected roles per fixture;1,357 observed entries per
image are checked against real original execution. All seven roles are traced in
emulation. Constructor/root handoff is explicit host orchestration; the real
voice-list/public/private mixer calls themselves are not intercepted.

The synthetic12-byte binding can live in RAM; the production binding occupies
one true object. Only the scratch binding pointer exactly identifying the known
production object is normalized symbolically to5203F8. Arbitrary pointer values
and all arena bytes are compared unchanged. The archive preserves DLL/probe,
generated cases, commands, map, discarded-boundary manifest and native output.
Existing1,461 audio-unit trials and central build/call-graph checks also pass;
the full registered suite, audits, exports and staged gates remain required.

## Limits and next work

The provisional native binding is Clang i386; the general C build/unit contracts
also compile with GCC. Original compiler/ABI code generation, Windows95,
raw/instruction/linked equality, arbitrary image/stack aliases, concurrency,
unmasked x87/private state and incidental fault registers/EIP remain unproven.
There is no intentional sound change or original bug-fix toggle. Synthetic sample
fixtures and selected real constructors are not loaded-resource or audible-device
acceptance. Actual DirectSound initialization/device/streaming, sample lifetime,
complete menu frame/audio and native whole-game startup/menus/rendering/input/
audio/representative races remain open.
