# Whole pinned aligned byte-string members

Authenticated IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The user authorized pinned default libraries and removal of superseded runtime
code. This batch replaces the entire remaining byte-string source owner with
three complete locked members. Every established logical range, fingerprint,
entry and ABI remains unchanged; all four existing matches remain protected.

| Logical entry | Immutable logical bytes | Complete physical comparison |
| --- | --- | --- |
| strlen at0x77400 |123 contiguous |123 |
| strcpy at0x77480 |7 at0x77480 plus127 at0x774f1 |240 at0x77480 |
| strcat at0x77490 |224 contiguous |the same240-byte copy group |
| strncat at0x6a850 |291 contiguous |291 |

The copy group has its seven-byte public entry at0, nine native self-MOV alignment
bytes at7..15, the concat API at+16 and the127-byte shared copy tail at+113.
The jump at477485 targets4774f1. The concat scan has three more jumps and a final
fall-through to that same tail. All literal short displacements remain inside one
complete member; no independently ordered tail or synthesized padding is needed.
The union of logical code is645 bytes; complete physical code is654 bytes. The
logical sum772 double-counts the shared127-byte tail. Reports distinguish these
scopes and never count the alias as a second physical code contribution.

## Identity-first original evidence

Fresh discard-only Ghidra inspection reads every byte of all three physical groups
and cross-references for the four public entries and shared tail. The13-response,
910-byte receipt at `/tmp/ignition-vendor-byte-strings-evidence.json` has SHA-256
`eebe66cc7588f3839a016a1eb13a25e2c0d4833d5830f151c721b32cb799ddc6`.
Every returned byte agrees with the authenticated PE. Complete independent
Capstone decoding covers all654 bytes with no undecoded instruction bytes.

The __strdup caller at4773d8 calls strlen, reloads its argument/length state and
later calls strcpy at4773ec. The bounded caller at4635bf calls strncat and resumes
with its original local-buffer/stack schedule. The project reports no incoming
xref for the concat API; its authenticated FPO and presence in the whole shared
member establish the entry, not an invented caller. Native strncat's zero count
branches before any destination/source access. Word detectors, rereads, high-bit
false positives, partial stores, argument reloads, inherited flags and original
fault behavior stay in the unchanged native instructions.

## Locked members and metadata-only conversion

Pinned LIBC.LIB SHA-256:
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.

- intel/strlen.asm, archive offset719244,456 bytes, SHA-256
  `8404d2e581425ab99197ddcac39b02d17f9913f1bbdfa500e35aeed5b4d96c8f`.
  Complete123-byte code, empty data and one native16-byte FPO row.
- intel/strcat.asm, offset716118,590 bytes, SHA-256
  `e034a40008e66736c60f36861e8b1c70dfc075b9de159c6a535c9b5ccceb2c8c`.
  Complete240-byte code, empty data and the native FPO targeting strcat at+16.
- intel/strncat.asm, offset719760,624 bytes, SHA-256
  `f4d29d4098e3b1add5faa9cf84b3e8f954eb0e17621be7dd927705f6d6b5c978`.
  Complete291-byte code, empty data and one native16-byte FPO row.

All three code sections match every corresponding original byte without any
instruction relocation. Checkpoint metadata adds NODUPLICATES COMDAT selection
and moves each public whole-section key immediately after its section record.
Relocation symbol indexes follow their moved records. The concat public name is
a code label at its unchanged +16 value; strcpy remains the whole-section key.
Every original value, FILE scope, alignment, payload, FPO target and relocation
site/kind/addend stays intact. Raw and derived hashes remain separately reported.

Explicit whole-contribution proofs retain both immutable logical copy inventories.
Both comparisons cover all240 bytes using the unchanged strict COFF reader and
comparator. Code ordering emits that group only once through its strcpy owner.
The nonzero concat label cannot be clipped into a separate224-byte COFF function.
The two other members use their ordinary complete123/291-byte COMDATs.

The native frames describe strlen123/one parameter, strcat224/two parameters and
strncat291/three parameters, with zero native locals/flags. There is no native
strcpy FPO row. A narrowly registered complete-group check retains strcat's
entry-relative native row at+16. All old compiler placeholders disappear with the
redundant source; native frame quirks are preserved instead of repaired.
Both links check all654 bytes, all three exact frames, no phantom prefix frame,
the public+16 coordinates and absence of raw HIGHLOW sites in the entire groups.
The default vendor link requires the actual LIBC strlen/strcat/strncat owners.

## Removed unused code and stronger coverage

The duplicate byte-string C owner and its now-unused declaration header are
removed. Game consumers retain their unchanged declarations from the pinned
string header. The named CrtStringWord type and all four width assertions move
verbatim into the code-free compiler ABI unit, whose fresh object/log is bound to
every archive owner. The character-search archive no longer retains an unused
header declaration in its module metadata.

The obsolete sliced-copy object/link checker is removed, along with its imports,
private tail order key and shared-suffix mapping. Complete group comparison and
linked checks now require all231 computational bytes plus all nine alignment
bytes. All20 CRT assembler-alignment bytes have complete pinned producers after
this batch and the preceding search adoption. The unused gap classifier and its
Capstone dependency are removed: those self-MOV bytes now fail gap classification
rather than being accepted as unproduced padding. Remaining175 renderer fragment
bytes still have no producer. No target instruction array, emit directive,
comparison weakening, discarded native body or original-code patch is used.

These are archive-backed matching and physical-ownership improvements. Original
absolute layout, the remaining differing functions, full executable equality,
two clean certified release builds and native game acceptance remain unfinished.
