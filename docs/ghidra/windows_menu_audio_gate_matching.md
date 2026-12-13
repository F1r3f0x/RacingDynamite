# Menu audio gate reconstruction

Existing menu owner: Menu_UpdateAudio RVA3e70/15 and Menu_PollAudio11630/15.
These ordinary C wrappers read one volatile signed32-bit flag, return that cached
zero when disabled, and otherwise tail-call the real Audio_MixCallback57890/64.
Returning the cached local keeps the actual MOV/TEST/conditional RET/tail JMP
schedule. The previous C spelling returned a separate literal0 and emitted17
bytes with a memory CMP and an extra XOR. No assembly, profile override, header,
layout assertion, range, substitute audio implementation or instruction bytes
are added. All other production menu functions and runtime data are preserved.

Identity-first read-only evidence is retained in build/menu-cached-state-ghidra.json
and build/menu-cached-state-callers-ghidra.json. Original SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Complete original gates and actual64-byte audio callback are read, alongside
all nine direct caller contexts of the gates and neighboring model-buffer helper.
The enabled flag is the actual DWORD loaded by403e70 and written/read by menu
state code at4036b7/4036cd/4036d7 and403912/403cf7/403d14/403d41.
The new _g_menuAudioEnabled correspondence is4be874, backed by those actual
operands and the complete four zero-initialized original/source bytes; it does not
claim the allocation extent of adjacent menu state. PollAudio uses the existing
canonical g_menuPageRuntime.audio_active view at4c50f4; no duplicate flag is added.
Existing Audio_MixCallback and PageRuntime correspondences remain unchanged.

## Compiler context preservation

The initial cached-local IF spelling produced the desired two gates, but also
changed23 unrelated menu instruction arrays and shifted a private constant ID,
introducing an unrelated notification blocker. Its honest full comparison is
retained as historical evidence. It is superseded by the cached conditional
expression: return enabled ? Audio_MixCallback() : enabled. Complete-unit trials
show both15-byte gates agree while all112 sibling instruction arrays, data and COMMON state remain intact.
Thirteen sibling reference lists rename private compiler constant/label IDs;
each resolves to the same payload, section flags and actual definition offset.
The existing explicitly mapped notification constant retains its real identity. No dummy declarations,
opaque bytes, profile changes or unrelated source edits are used to compensate
for compiler context. Switch-only forms remained17 bytes; other equivalent
cached IF/loop/goto forms still perturbed unrelated emission and are rejected.
All source/object/command/result receipts remain under the candidate directory.

## Focused results

The complete menu/audio owners compile under the pinned profile, and both15-byte
gates plus the real64-byte callback pass strict relocation-aware comparison.
/tmp/probe-menu-audio-gates.py executes796 paired cases:782 returns and14 guarded
memory faults. All29 instruction starts across the three functions execute.
Per-instruction GPR/flags, ordered accesses, full stack/data/input, faults and
physical x87 agree, with no original-code fallback in the source lane. Independent
result/service/read-count oracles cover all782 returns. Four mutations immediately
after the flag load confirm the cached gate result. The real callback reaches308
lock,174 mix and174 unlock modeled entries across disabled/uninitialized gates,
nonzero signed/high-bit flags, and zero/one/three lock cycles. These are controlled
service schedules, not real sound-output execution. Manifest-bound receipts are
menu-audio-gates-paired.json in the corresponding build directories.

## Scoped validation

Focused and full comparisons must bind both complete production owners when the
real audio callback executes. Paired execution uses the actual source-built gates
and callback, with explicit lock/mix/unlock service models. It does not establish
execution of real DirectSound, the mixer dependency closure, audibility, complete
frontend/game execution, original linker layout or exact executable equality.
Fresh completion, preserved-match/data/provenance audits, tests, current SQLite
and both dashboards, production linking and the actual-index gate remain required.

## Independent unfinished investigations

Authenticated shared substring/search scheduling trials are retained in
build/crt-substring-schedule-candidates and build/crt-substring-schedule-ghidra.json.
C labels restore the full128-byte strstr entry, but five register-byte CMPs still
have differing direction encodings (ten bytes differ). The five-byte live shared
return remains unchanged. No search candidate is installed, no region is sliced
and neither strstr nor strchr gains a match. The external short prefix branch,
shared copy adapter and memmove inline-table producer remain reconstruction work.

Full menu-unit model-buffer trials are retained in build/menu-cached-state-candidates.
The original10210 reads the parameter, then caches the maximum before dereferencing
chunk[1]. Ordinary C local/direct/register spellings still produce23 rather than25
bytes; an empty assembly barrier gives25 with differing load/CMP order. The volatile
expression trial produces28 and reloads the chunk. None is installed. The complete
original25-byte range and existing production source are retained without a new
address binding or matching claim for that helper.
