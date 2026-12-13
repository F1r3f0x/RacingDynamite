# Whole pinned substring and character-search contributions

Authenticated IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The user authorized pinned default libraries and removal of superseded CRT code.
This batch adopts both complete search members. All established logical inventory
entries, hashes, ranges and ABIs remain unchanged. Physical contribution mappings
now include the whole character-search member rather than slicing its public body.

| Logical entry | Original logical ranges | Whole physical backing |
| --- | --- | --- |
| strstr at0x69ca0 | 0x69ca0/128 plus0x6f6a0/5 | substring128 plus character group204 |
| strchr at0x6f6b0 | 0x6f6b0/188 | character group at0x6f6a0/204 |

The character group contains its five-byte EBX-restoring return at offset0,
eleven original assembler alignment bytes at5..15, public strchr at+16 and the
private ___from_strstr_to_strchr label at+22. Its short JZ at46f6cd targets the
return at46f6a0. The standalone substring procedure tail-jumps to that +22 label
at469d0e, after restoring its saved registers and preparing AL. It therefore
shares the actual character-search body/return; no extra return implementation
is needed in the substring source.

## Fresh original evidence and native members

Identity-first, discard-only Ghidra reads cover both complete128/204-byte groups,
the existing length/copy/concatenation contexts and caller windows at456134,
457b38 and477356. Cross-references to both entries, the return and private entry
were inspected. The19-response,1532-byte receipt at
`/tmp/ignition-vendor-search-evidence.json` has SHA-256
`e20a4a60c445a8d33e5c4952989b86fa51bedf546d9d3cd20a1b457cf8693682`.
Independent full decoding confirms the prefix return, every alignment instruction,
the original branch to it, the six-byte public-only argument preparation and the
one cross-member REL32. Existing logical-range/caller evidence is retained in
windows_crt_shared_search_abi_matching.md and windows_crt_substring_schedule_matching.md.

Pinned LIBC.LIB SHA-256:
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.

- intel/strstr.asm at archive offset724040:411 whole bytes, SHA-256
  `5d4af355270f45ebf6a53fd280b9ec6a9d06408c38c92ff76c4fa039cbb3f3d2`.
  Its complete128-byte code has one REL32 at111 to the private label; empty data
  is retained, and there is no native FPO contribution.
- intel/strchr.asm at716768:579 whole bytes, SHA-256
  `0352cc8fc0af4813e98f40cc376b4ecb23008e4dea5b323344bcbe8973dd6c02`.
  All204 code bytes, its empty data section and its native16-byte FPO row remain.
  The public/private entry values are16/22. No code HIGHLOW relocation exists.

Both complete physical regions match the authenticated target after binding the
sole cross-member reference. That address derives from the actual public label
at+22 in the complete, matching provider, never from an instruction operand.
Signed byte comparisons, ordered reads, unaligned prefixes, word detection and
fault/return behavior remain the original instructions. No copied target opcodes,
replacement C routines, padding arrays or weakened instruction comparison is used.

## Stronger physical comparisons without changing logical extents

matching.json explicitly selects the registered whole-contribution proof for
both immutable logical entries. Code ordering emits the128-byte substring COMDAT
and204-byte character COMDAT once. The ordinary isolated-COMDAT reader and strict
relocation comparator remain unchanged; the real nonzero strchr label cannot be
passed to Coff.function or clipped to an188-byte substitute.

The strstr comparison requires both fresh complete objects. It compares all332
physical bytes, including every one of its original133 logical bytes, the entire
188-byte character body and eleven alignment bytes. Missing/stale/corrupt provider
objects block the match. Its report distinguishes logical inventory bytes from
physical comparison bytes and binds the provider object/log/compiler ABI artifacts.
The strchr comparison covers all204 bytes around its unchanged +16 API entry.
This adds coverage; no old logical range, hash or previously checked byte is removed.

The two archive objects remain independent complete translation units. Metadata
adds NODUPLICATES COMDAT selection and puts each actual whole-section order key
immediately after its section record. Symbol-record moves update relocation
indexes while preserving sites, kinds, names and addends. The character object
adds one public physical-group key at0 and represents the existing public strchr
entry as a code label at16. The private label stays at22. Every instruction,
alignment byte, empty data section, original entry value and FPO payload remains.
Raw archive and derived object hashes are reported separately.

The native FPO still refers to strchr at+16 and describes188 bytes. A narrow
whole-group owner check validates that entry-relative row without changing its
payload or relocation target. It requires the complete204-byte group, exact
public label/coordinates and original native frame. The substring and prefix
return's old naked-source FPO placeholders disappear; the original and locked
substring member have no frame row. Both link modes check full332-byte code,
all entries, the cross-member edge, eleven alignment bytes, exact native FPO and
raw absence of HIGHLOW sites. Original FPO coverage quirks are not repaired.

The redundant substring source/private header and character-search definition
are removed. Both substring width assertions move verbatim into the code-free
compiler ABI unit. All byte-string declarations, named word types, four width
assertions, length/copy/concatenation code and their layout checks remain intact.
The obsolete private return correspondence is removed with its duplicate source.
Eleven of the previously unproduced20 CRT alignment bytes now have their complete
pinned producer; the other nine and175 renderer-fragment bytes remain unproduced.
Absolute original placement, remaining differences, original executable equality
and native release certification remain unfinished.
