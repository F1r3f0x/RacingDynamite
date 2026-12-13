# Windows sample envelope producer

Owner audio, complete decomp/src/audio.c. RVA59580+288 calls the existing matched
18-byte reciprocal58240. Authentic target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline5b300e1/run554 has717 relocation-aware matches,367 differences,zero
blockers and171929 unique matched code bytes. Original filename is unknown.

Identity-first read-only/discard original/caller evidence is retained in
build/audio-envelope-ghidra.json and build/audio-envelope-original-compiled.txt.
PAT/XI/raw/WAV loaders call the real producer. The original allocates256 bytes
for64 signed energies, saves EBX/ESI/EDI/EBP and retains its cdecl sample argument.
A checked private frame view derives all stack operands; it emits no new storage,
capacity, global, address correspondence or range. Existing sample96 and all
layout assertions remain unchanged.

Length-minus-one wraps before signed division by64. The actual reciprocal helper
uses two unsigned DIVs; zero chunk length faults before metadata publication.
Chunk length1 legitimately yields reciprocal0. Eight-bit input uses adjacent
signed BYTE differences, absolute values, wrapping sum then SHL8/IDIV. Every
other format uses adjacent signed WORDs and signed average. Input advances one
sample each difference, so each chunk reads its final next sample as well.
Nonpositive chunk counts skip reads but retain the original divisions/faults.

The maximum scan starts at zero and uses signed comparisons. Repeated signed
SAR-by-one reduces it to<=255, publishes shift8-count, then publishes64 envelope
bytes in order, reloading the argument pointer each time. Reciprocal publication,
partial frame writes, alias effects, live reads, integer overflow and division
faults remain original. No null/length/format validation or silence fallback is
introduced. The reciprocal, loaders and mixer state are not replaced by models.

Complete-unit C diagnostics are retained in build/audio-envelope-c-trials and
build/audio-envelope-layout-trials-v2. Abs/conditional forms reach288 bytes but
retain different source/temp registers and reversed maximum comparisons; the
closest form differs17 bytes. Mask/xor forms are293 bytes and max ternaries290.
Forty valid declaration-order, descriptive-name, pointer-hoisting and max-flow
trials remain different. Earlier malformed pointer substitutions are rejected
diagnostics and establish no compiler limitation. A documented symbolic assembly
exception therefore preserves the exact original frame/register/access contract.
No raw instruction bytes, padding, compiler changes or comparator changes occur.

The first full queue guard rejected an85-byte reclamation67120 register
allocation regression and recorded no run. Eight complete C declaration,
initialization and consumed-name variants remain different in this context.
An additional symbolic exception preserves its established85-byte tuple exactly,
including live free-count/index behavior and the post-publication next reload.
Original/caller evidence is retained in build/audio-envelope-reclaim-ghidra.json.

Focused comparison matches the complete288 bytes and the real reciprocal call.
The full queue preserves all717 established matches and adds this288-byte body:
718 relocation-aware matches,366 differences,zero blockers,172217 unique matched
code bytes. The reclamation85-byte code/reference tuple remains identical. Four
unedited C siblings57B50/57DA0/584D0/587D0 change scheduling but retain lengths and
reference targets and remain different. The converter619-byte tuple is unchanged.
All1082 other physical function/reference tuples, all runtime data/section flags,
public offsets, COMMON storage, headers, bindings, ranges and compiler flags remain.

Fresh paired emulation covers356 cases:229 returns,127 faults,219 independent
arithmetic/frame oracles,12 aliases and all114 instruction starts across the
producer and actual reciprocal. Native execution checks270 normal pairs and40
fault pairs,620 executions, including both DF states, raw registers/flags,
131072-byte fixture state, the256-byte temporary and fault context. Independent
energy/shift/reciprocal oracles retain chunk1 reciprocal0. No child model, source
fallback, default CRT or fault repair is used.

Reclamation is checked afresh:219 paired cases (203 returns,13 faults,two bounded
prefixes,one control escape),196 oracles,10 aliases and all33 instruction starts.
Prefixes and escapes are not successful-return claims. Native execution checks196
normal pairs and12 fault pairs,416 reclamation and416 actual pool-initializer
executions;192 independent list/free-stack oracles, all1634848 shared zero bytes,
65536 fixture bytes,8192 guard bytes, registers/flags and argument-read fault
ordering agree. Both native observers verify their exercised roots; six unrelated
private operand bindings remain explicit observer-link blockers.

The separate production diagnostic retains and verifies all1087 compiled bodies,
all114 original import lookups,122 complete translation units including both
numeric data producers, and three code-free metadata objects, with no unresolved
or duplicate definitions or unbound code operands. Required253 repository tests,
tracking/export audits, preservation/layout audits and the normal literal
actual-index staged gate are required for the commit. Generated database, SQL,
inventory, function registry and both dashboards share the current snapshot.
The converter66150 remains different and its concrete live-format alias gap is
recorded in windows_audio_output_matching.md; it is not silently counted as done.
Original absolute image layout, two clean identical builds and native complete
startup/menu/input/audio/race/shutdown acceptance remain open.
