# Windows CRT substring search

Owner: `crt_substring`, complete production unit
`decomp/src/crt_substring.c` and `decomp/include/crt_substring.h`. The existing
complete `crt_byte_strings` owner provides the actual character-search callee.
Original source filename is unknown. Target SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

## Authenticated extent and callers

Read-only project-local Ghidra queries, with `get_program_info` first, are retained
in `build/crt-strstr-next-ghidra.json/log`. Independent authenticated file inspection
in `build/crt-strstr-regions.json` checks every disassembled instruction byte and
both original caller contexts. There is no FPO record at RVA `0x69ca0`.
Ghidra reports 133 body bytes in two complete regions: `0x69ca0:128` and
`0x6f6a0:5`. The 128-byte entry ends at the RET at VA `0x469d1f`; the next
function starts at `0x469d20`. The five-byte borrowed return is LEA EAX,[EDX-1],
POP EBX, RET at `0x46f6a0..0x46f6a4`. No gap or intervening function is included.

Calls at `0x456134` and `0x457b38` target `0x469ca0` with two cdecl pointers.
The existing `_strstr` correspondence is already authenticated by input/file
reference evidence. The source definition supplies that actual symbol. Remove the former external-only
`_strstr` alias because the canonical inventory/source definition now establishes
the same address; duplicate explicit and canonical bindings fail closed.
The single-character branch pops ESI/EBX/EDI and jumps at `0x469d0e` to
`strchr+6` (`0x46f6b6`), retaining the character in EAX and the original first
stack argument. The shared character-search body can use the borrowed return.
It is not a normal call to the five-byte return or an extra source-level API.

## Source behavior

Read the first needle byte before accessing haystack memory. An empty needle
returns the original haystack pointer without dereferencing it. A one-byte
needle uses the actual production `strchr`, including its aligned DWORD
zero/target detectors and candidate reload. Longer needles search the first
two bytes, then compare the remainder in pairs. A mismatch restarts at the
second byte of the last two-byte candidate, retaining overlapping matches.
Read each needle byte before its corresponding haystack byte and return as
soon as the next needle byte is NUL. High-bit bytes compare by exact byte value.

Volatile byte reads retain the observed accesses and order. The speculative
two-byte cursor advance is unsigned pointer-width arithmetic, preserving x86
address wrapping without forming an out-of-object C pointer before a mismatch.
No locale conversion, allocation, host search, substitute callee or added
pointer validation is introduced. No owned global state is added.

## Historical C comparison

Both original ranges remain in authoritative tracking. The original C stage
could not supply the private five-byte return as a separate live COMDAT and
therefore remained blocked. The subsequent shared-ABI reconstruction in
windows_crt_shared_search_abi_matching.md keeps both ranges, supplies that live
return used by real character search, and maps two complete COMDATs. It resolves
the missing mapping while preserving explicit differences (141 source bytes
versus133 original). This is not a full substring match. No range is dropped,
source COMDAT sliced, dead helper manufactured or main-entry-only match claimed.
The source now uses the documented private-ABI assembly exception; the following
ordinary-C behavior/native evidence remains historical and is not reused as a
current success receipt.

The first grouping experiment appended the search to the byte-string unit.
VC4.2 changed the otherwise unedited differing `strchr` from 235 to 237 bytes.
That experiment is retained in `build/matching/c08e12a9a0ab48379f47de2bc6036b49`.
Restore the existing byte-string source/header exactly and place the independently
callable substring algorithm in its own complete owner. Its original filename is
unknown; no original function body or compiler COMDAT is split. This preserves
the existing byte-string code and keeps the real character-search dependency.

## Fresh native validation

`build/crt-substring-native/677e6c882422435ba785696c9d443f14/result.json`
records a fresh pinned-compiler link of the two actual complete production units
from `build/matching/9f449451103648eca67b901fe983ac0e`, with kernel32 and
`/NODEFAULTLIB`. No functions, globals, callees or runtime are substituted.
The source substring COMDAT is 173 bytes with one real `_strchr` call. The four
existing byte-string code/reference tuples remain unchanged. An unsupported,
ignored `#pragma function(strchr)` is removed after VC4.2 explicitly warns that
it has no such intrinsic; fresh whole code/data equivalence binds the final
build to the actual tested objects.

The native run passes 530,675 cases and 2,136,016 assertions: exhaustive binary
ASCII/high-byte strings with all 16 alignment pairs, random full-byte strings,
overlapping candidates, all single-byte values, cdecl stack/nonvolatile-register/
direction-flag checks, unchanged input buffers, read-only page-boundary strings,
and protected or NULL haystack pointers with an empty needle. The oracle is an
independent naive byte search, not a host library or a copy of the production
paired-byte algorithm.

Seven real access violations confirm exact read addresses and function locations:
NULL needle first, inaccessible second needle byte before haystack, NULL haystack
for a two-byte needle, inaccessible second haystack byte, inaccessible third
needle byte before haystack comparison, inaccessible third haystack byte, and
NULL haystack through the actual one-byte `strchr` path. Exit113 identifies a
validated expected fault, not a skipped test. This is source-native execution
under Wine, not original-binary differential execution or whole-game acceptance.

The first probe compiler observation timed out after producing a valid object;
authoritative process inspection found no live compiler. Its observation record
and object remain in the failed probe directory. Direct file logging avoids
inherited Wine service output pipes; the successful fresh run records actual
compiler/linker success. No live build was restarted because output was slow.

Full workflow completion, HEAD match protection, complete-object audits,
unit/fidelity/provenance/export checks and the actual-index gate remain required.
Whole production linking and executable layout/equality remain unfinished.
