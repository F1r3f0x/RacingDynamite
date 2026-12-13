# Substring block schedule and remaining CMP encoding difference

Baseline c086316:636 relocation-aware matches,428 differences,one blocker.
Owner crt_substring; original scope remains the complete128-byte strstr entry
at RVA69CA0 plus the live five-byte shared character-search return at6F6A0.
No original region, object mapping, callee binding, header or assertion changes.
Target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first read-only evidence in
build/crt-substring-final-schedule-ghidra.json authenticates the entire entry,
shared return, real188-byte strchr, substring callers456134 and457B38,
character-search caller477356 and the real46F6CD branch to the shared return.
The existing documented private+6 character-search ABI remains unchanged; see
windows_crt_shared_search_abi_matching.md for ownership and compiler evidence.

Two existing semantic labels become C labels between inline-assembly blocks.
They constrain compiler block order without inserting instructions, locals,
filler or additional control flow. The main COMDAT shrinks136 to128 bytes;
the live shared return stays five bytes, so the full comparison shrinks141 to133.
Every decoded instruction and branch target agrees after verified relocation.
Five register-register CMP instructions still use equivalent alternate encodings:
two AL/DL comparisons, one AL/DH and two AL/AH comparisons. Ten instruction bytes
therefore differ. The strict whole-region comparison remains DIFFERENT.

Seven fresh complete-unit trials are retained in
build/crt-substring-final-schedule-candidates/result.json: the136-byte control,
the128-byte ordered labels, three rejected register size-qualification forms,
and two parenthesized register forms which retain the ten differing bytes.
The retained earlier16 anchor trials also remain in
build/crt-substring-schedule-candidates/result.json. No arbitrary opcode syntax,
raw bytes, comparison normalization, padding or region truncation is installed.

Fresh /tmp/probe-crt-substring-schedule.py reports bind the actual complete
substring and character-search objects. The paired component execution checks
independent search results, full input-read order, volatile results/flags,
callee-saved registers, stack, DF, immutable inputs, guard boundaries and faults.
The real private entry and shared return execute; no callee is modeled and source
cannot fall back to original code. The native observer
/tmp/test-ignition-substring.py links both complete production units using pinned
VC4.2, Kernel32 and /NODEFAULTLIB; its independent byte oracle, ABI checks,
read-only boundaries and seven access violations exercise source behavior.
Reports retain fresh hashes and counts. Neither validation turns a ten-byte
instruction difference into a function match. The unchanged character search
also remains different (192 source versus188 original) because its cross-COMDAT
conditional branch expands. Native component execution is not game execution or
exact executable equality.
