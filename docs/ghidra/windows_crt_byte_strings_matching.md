# Windows CRT aligned byte strings

Owner crt_byte_strings: length RVA77400/123, search RVA6f6b0/188, and
copy entry77480/7 plus tail774f1/127. Original filenames are unknown.
The complete original instructions, metadata and decompilation are retained in
build/crt-string-leaves-next-ghidra.json/log with get_program_info first;
its instruction regions were independently authenticated against the original
PE in build/crt-string-leaves-next-region-analysis.json. The copy entry is absent
from FPO: its JMP targets774f1, excluding the106-byte gap77487..774f0.
Both contiguous instruction regions, totaling134 bytes, are explicit; no gap,
truncated prefix or other function's intervening body is claimed as its code.
The current duplication source calls the real entries77400 and77480.

## Ownership and instruction evidence

Fresh read-only identity/disassembly/xref inspection is retained in
build/crt-byte-strings-ghidra.json/log. The saved project has no function object
at477490, so those four metadata/decompile/disassembly/xref requests fail explicitly.
Independent PE/Capstone inspection in build/crt-byte-strings-original.txt authenticates
its full224-byte FPO extent and proves the destination-NUL scan followed by the
copy tail. The same127 bytes774f1..7756f are shared by the copy and concatenation
entries. The copy's106-byte gap contains padding and the concatenation entry/scan;
it is not part of the copy's code. The raw scanner also retains three direct
inventoried calls and their push/cleanup contexts in its callers JSON.

The search's prefix-hit branch46f6cd targets an external five-byte private return
at46f6a0: the saved raw inspection in build/crt-byte-strings-shared-return.json
shows EDX-minus1 to EAX, restoration of saved EBX, then RET. This is borrowed
return code, not an ordinary C callee. Its existing188-byte FPO extent is unchanged;
no external bytes are silently appended or included as padding. The shared-search batch now recovers that live return and private+6 entry ABI;
complete character-search byte equality and original copy/search layout remain open. No compiler flags, layout assertions,
comparison rules, mappings or original bytes are changed to manufacture a match.

## Source behavior and unfinished mappings

Length remains C with DWORD/WORD/byte/pointer width assertions. Search now uses
the documented private-entry/return assembly exception in
windows_crt_shared_search_abi_matching.md; its prior C implementation and native
evidence below are historical. Copy uses the documented private shared-ABI assembly exception in
windows_crt_copy_regions_matching.md; the original C implementation is historical.
All three functions first read individual bytes until the source is DWORD-aligned
(or terminates), then use the original7efefeff/81010100 word test. Prefix byte reads
are not replaced with the decompiler's apparent unaligned DWORD dereferences.
Length reloads the candidate DWORD after a positive detector result. Copy reads
both a detector DWORD and a distinct payload DWORD before advancing; the detector
can differ from the actual copied payload if memory changes. Search reloads a
candidate word only after a target detector hit. Length/search volatile read expressions preserve their observed reloads. The
shared copy assembly issues its detector and payload reads explicitly.

Search truncates the int target to its low byte, replicates that byte across a
DWORD, and checks for a matching byte before checking for NUL at each position.
A NUL target therefore returns the terminator; negative/high targets retain their
original low-byte meaning. The no-target-hit path retains the separate zero-detector
and high-bit false-positive checks. It does not use host strchr or an ASCII stub.
Copy preserves whole DWORD writes for no-NUL words, and final byte, WORD,
WORD-plus-zero-byte or DWORD writes according to the first NUL. It returns the
original destination and performs no extra validation or overlap handling.

Focused full-unit reports6285638c61b64156865cfce914307cde and
57b2c44616f84dc5bfcde556ef9d4b3b show length100 versus123 bytes and search235
versus188. Those initial reports blocked copy because the complete C function was
one isolated COMDAT for two original regions. The copy-regions batch now maps
two complete COMDATs, resolving that blocker;139 versus134 bytes remain different.
No COMDAT is sliced, padded or falsely assigned to an original region. The
compiler-generated block-order and jump-size differences remain explicit.

## Native validation and remaining scope

The historical C-copy probe in
build/crt-byte-strings-native-validated/result.json binds four actual complete
production units: byte strings, string duplication, heap and small-block heap.
The pinned compiler links them with actual kernel32 and /NODEFAULTLIB. No replacement
production helper, synthetic backing, default CRT or original instruction bytes
are included. The original failed probe is preserved separately: it incorrectly
required native heap allocations to have the small-block heap's16-byte alignment.
The corrected check uses actual __sbh_find_block to distinguish small-block16
from native8 alignment; all byte/guard comparisons remain intact.

The native probe passes3349 cases and7586244 assertions: all four source/destination
alignments, lengths0..256, mixed nonzero bytes, repeated80/ff words, all256 target
bytes plus negative/high target integers, full destination canaries, guarded source
NULs in each final-word byte, guarded exact destination ends, real duplicated
strings and479/480/481/1023/8191-byte heap boundaries. Five separate runs observe
actual access violations for protected-pointer length and unterminated length,
search, copy and duplication. The copy-regions batch reruns an expanded13923712-assertion probe for the
current shared-ABI implementation and binds its fresh complete object contents.

This is native testing under Wine with independent byte-oriented expected results;
original-binary differential execution and full environment/startup integration
remain unproven. Full workflow completion preserves all330 HEAD matches and exports
the database and both dashboards. The combined production link must still report
remaining CRT/game dependencies and missing DINPUT.LIB/DPLAYX.LIB, without stubs.
Two clean complete production links, original layout and exact EXE equality remain
open. These three routines are unfinished despite being source-built and tested.

## Aligned length follow-up after e36de28

The complete123-byte strlen now matches through the authenticated intel/strlen.asm
algorithm and recovered loop ALIGN16 directive. The previous C length implementation
and its native evidence above are historical. See windows_crt_aligned_length_matching.md
for full instruction/read/fault evidence,4378 fresh component cases and new complete-
unit native checks. Source width assertions and all other bodies/references remain;
character search and the shared copy parent still differ. Original executable layout
and complete image equality remain unfinished.
