# General floating formatter register and publication order

Owner crt_float_format, complete production decomp/src/crt_float_format.c.
Scope _cftog RVA6BFF0/176 bytes, cdecl char *(double *, char *, int, int).
Authenticated Windows SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original source/TU names remain unknown. Identity-first readonly Ghidra bytes and
xrefs are in build/crt-cftog-order-ghidra.json; independent complete instructions
and the full101-byte dispatcher caller (call46C13F) are in
build/crt-cftog-order-original.json. Existing record, pointer and state assertions
remain intact. No range, correspondence, compiler flag or comparator changes.

The previous C emits175 bytes. Native input lives in EBP, buffer in ESI; native
code reads both binary64 words before pushing either. It reloads the published
digit-record pointer before publishing the initial exponent, retains DL for the
rounded flag and EAX for the final exponent, and uses the original signed branch
orientation. These are real scheduling/register/state differences, not one byte
of missing padding. The EBP-based low-word load naturally needs its zero
displacement in the native176-byte body.

Sixteen complete-TU C publication/cursor/sign/relation trials remain175 bytes.
Thirty-two further C input/alias/representation trials emit175/184/185 bytes;
18 also regress the established _shift match. No C trial is installed. Exact
commands, full sources, objects and comparisons are retained under
build/crt-cftog-order-candidates and build/crt-cftog-input-candidates. The selected
symbolic assembly exception emits176 complete bytes with all verified references
agreeing, preserving the other14 function tuples and all unit data. It has no
byte directives, padding, instruction blob or new storage. Existing local type
declarations remain without runtime initialization. All15 functions in this
production unit now compare as relocation-aware matches.

The original behavior remains: call real _fltout with the input binary64 words,
publish its record, compute/reload/publish the initial exponent in native order,
round through real _fptostr, reload the live record, publish rounded and final
exponent, and select fixed only for -4 <= exponent < precision. A rounded fixed
result loses its final digit through the original scan/write, without adding an
empty-buffer guard. Real _cftof_g/_cftoe_g receive the original pointer/precision/
uppercase arguments. No precision cap, record caching across publication, output
bound, overflow fix, private digit generator or substitute formatter is added.

Fresh /tmp/probe-crt-cftog-order.py has372 paired component states. Eight entry
runs stop at a declared _fltout callee-entry trap before executing its body;
all eight binary64 argument pairs have independent oracles. Other entry cases
cover input-word, argument and call-stack faults. Continuation fixtures explicitly
start after a supplied _fltout return, with the original four saved registers,
parameter words and actual canonical floating-output record. They do not execute
or validate upstream digit generation.

There are324 continuation returns and40 memory faults. All324 final format
strings and shared digit/exponent/rounded/mode publications have independent
integer/decimal-string oracles. The component executes eight actual functions
from two complete code units: general176, rounder129, scientific310, fixed251,
adapters43/38, shift43 and source memory-move373. It records336 rounder entries,
142 scientific,182 fixed,504 shift and504 memory-move entries. Ordered accesses,
faults, GPR/EIP/EFLAGS, x87, stack and data agree for original-root/new-source
comparisons. Prior-root binary states differ in368 cases, including register and
dead stack material; normal fixture output differences are zero. These counts
are not a claim of368 previous formatting bugs.

The373-byte source memmove is an explicit common child on both comparison sides;
its original334-byte instruction match remains unfinished. All other supplied
child bodies are complete relocation-aware matches. There is no original-code
fallback in the source lane, no API or CRT callee-return model, and no fabricated
_fltout implementation. The continuation seed and callee-entry stop are explicit
limits, not end-to-end original-CRT execution. Four complete source objects bind
the code/data owners. Seven actual data records authenticate33 bytes:13 file-backed
bytes and20 original loader-zero bytes (general pointer4 and output record16).
Fixture record contents are supplied state, not a new data recipe or backing.

A fresh pinned native fixture archives all59 production CRT objects and remains
link-blocked at _Menu_InitModelDataThunk and _WinMain@16. It does not execute, so
there is no native floating-format/game acceptance claim. Full and actual-index
comparisons must preserve all543 prior matches, add only6BFF0, and record544
matches/484 differences/one blocker among1029 reconstructed. Original whole-file
layout, missing production definitions and exact executable equality remain open.
