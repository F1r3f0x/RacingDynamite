# Native formatting emission and argument helpers

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline414bc38:242 relocation-aware matches,412 different,1 blocked among655
reconstructed functions. Owner crt_stdio; complete decomp/src/crt_stdio.c.
Preflight covers write_char RVA6cca0/65 bytes, write_multi_char6ccf0/49,
write_string6cd30/55, get_int_arg6cd70/15, get_int64_arg6cd80/21 and
get_short_arg6cda0/16. Existing extents and original hashes remain unchanged.

Read-only Ghidra get_program_info precedes disassembly and caller inspection of
all six helpers. All13 requests succeed (build/crt-format-helpers-ghidra.json).
Independent authenticated decoding is build/crt-format-helpers-original.txt;
22 direct call sites with surrounding instructions are saved in
build/crt-format-helpers-callers.json. The common formatter46c2f0 calls these
helpers with cdecl stack arguments. The repetition/string loops also call the
single-character helper. No new globals or guessed address bindings are needed.

write_char decrements FILE count and publishes it before branching. Nonnegative:
store the low character byte via the current FILE pointer, reload the FILE pointer,
read the stored byte unsigned, then advance that pointer. These separate accesses
preserve alias effects of a buffer overlapping its FILE record. Negative count:
call _flsbuf with the original full int character and FILE pointer. Compare the
result with exactly-1; on failure overwrite the output count with-1, otherwise
increment its existing value. The output-count pointer is not read before the
stream operation, and preexisting-1 does not suppress the first write.

write_multi_char and write_string test the old signed count while decrementing
it on every loop test. For each positive iteration, call write_char, then stop
if the current output count equals-1. There is no initial output-count error
check. The string pointer advances before calling write_char and its byte is
sign-extended to int; do not turn it into an unsigned source or a bulk copy.
Zero/negative lengths perform no stream writes. Stream/count/text aliases and
partial effects on error remain observable; no validation or cleanup is added.

The argument helpers use the pinned STDARG.H va_arg expansion. get_int_arg
advances the caller cursor4 and reads a DWORD from the previous slot into EAX.
get_int64_arg advances8, reads low/high DWORDs into EAX/EDX; the original also
subtracts8 from ECX before return. get_short_arg advances4 and reads only the
low WORD into AX; caller upper EAX bits are not a defined return value. Its
caller passes the low16 bits to the wide-character conversion path. Width
assertions retain four-byte va_list/int, two-byte short and eight-byte __int64.
No promotion fix, bounds check, modern va_list or host adapter is introduced.

The formatter body, other different routines, Lisa multi-region mapping,
production linking/layout and exact executable equality remain unfinished.
All established matches and complete-extent comparison rules stay protected.

## Complete-unit result

Focused build/matching/f4a2d0700e1b4569bdf850baef13781a/comparison.json records
six relocation-aware matches on the first complete production-unit compilation,
covering all221 original bytes. Direct C stream accesses, signed loop/string
operations and the pinned va_arg expansion reproduce all six complete COMDATs;
no assembly, padding, trimming, comparison exceptions or copied bytes are used.
In particular the native incidental ECX subtraction in the21-byte argument
reader emerges from the real compiler rather than being injected separately.
Full-queue and staged builds must preserve all242 HEAD matches while exporting
the actual current states to the database, inventory and both dashboards.

## Superseding low-IO initialization and lookup evidence

windows_crt_lowio_init_lookup_matching.md records the accepted coupled complete-unit
schedules, two additional matches and five preserved helper outputs. Earlier C,
rejected context and matching results above remain historical and unaltered.
