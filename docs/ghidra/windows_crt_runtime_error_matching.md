# Windows CRT runtime diagnostics and bounded copy

This batch owns RVAs69af0 (42 bytes),6f200 (61),6f240 (502),72240 (146)
and722e0 (254), in complete crt_runtime_error and crt_bounded_copy units.
Original source filenames remain unknown. Authenticated instructions and twelve
runtime-entry caller contexts are retained in build/crt-runtime-errors-original.txt
and build/crt-runtime-errors-callers.json. Five dependency caller contexts and
complete dependency instructions are retained under build/crt-runtime-error-dependencies-.
Read-only Ghidra sessions first verified program identity, then decompiled the
five entries; both JSON/log pairs use the same corresponding prefixes.

The fatal dispatcher calls the banner only for mode1, writes its requested
message and invokes the original callback at4bb158 with255. That callback initially
points to quick _exit at469800. It may return; no noreturn assumption is added.
Mode at4bb15c initially0 is separate from application type4bb160 (initial2),
which remains owned by crt_stdio. The banner emits252, invokes an optional callback
and emits255 only for mode1 or default mode with console application type1.

The18 code/text rows occupy4bc178..4bc207. Failed lookup still probes row18,
whose code aliases the callback at4bc208 and whose text aliases zero4bc20c.
A19-record union overlays the named18-row table/callback/trailing pointer; size,
stride and both trailing offsets are asserted. Code0 can therefore match a NULL
banner and proceed with a NULL text pointer, as in the original. No bounds guard
or NULL-message fallback is added. Data evidence JSON retains all codes, original
string addresses and exact ASCII/CRLF text. Source strings and numeric records
reconstruct data; no executable instructions are copied.

Console routing uses low-IO block0 descriptor2 if its handle is not -1; a missing
block or -1 handle selects GetStdHandle(-12). Other values, including NULL, are
passed through. WriteFile receives strlen bytes, and its result is ignored.
GUI routing suppresses252, requests260 program-path bytes, substitutes the original
unknown-program text only on API failure and preserves the original unbounded
strlen if the API leaves a nonterminated full buffer. If length+1 exceeds60,
the displayed pointer is advanced to the final59 characters and its first3 bytes
are replaced with dots without adding a terminator. A160-byte message buffer
combines the exact prefix, path, two newlines and runtime message. Named constant
prefix/fallback copies use their complete23/26-byte extents, corresponding to the
original fixed REP copies. Dialog flags remain12010.

The lazy wrapper caches MessageBoxA, GetActiveWindow and GetLastActivePopup at
4bc6ec/f0/f4, all initiallyNULL. It loads user32.dll and resolves the other two
functions only after MessageBoxA succeeds. Failed loads/resolution retry on the
next call; loaded modules are never freed. Active popup lookup requires a nonzero
active window. Existing caches are used unchanged; no new synchronization or
error handling is added. IAT operands and authenticated imports establish
LoadLibraryA64c3c0 and GetModuleFileNameA64c37c; existing GetProcAddress, GetStdHandle
and WriteFile correspondences remain protected.

Bounded copy returns the original destination, touches neither pointer for count0,
scans bytes until source alignment, then reads four-byte source words while count
permits. The original7efefeff/81010100 zero detector and byte-specific masks are
preserved before zero fill. Copy and padding advance forward; no overlap support,
NULL validation, forced terminator at count exhaustion or host CRT is substituted.
Current complete-extent comparisons determine instruction equality. Differences
and unresolved native integration remain unfinished; this is not executable-layout
reconstruction or whole-image equality.

Focused complete-unit results: fatal dispatcher42, banner61 and message writer502
are relocation-aware matches. The146-byte dialog wrapper differs in9 register
operand bytes; bounded copy emits240 versus254 original and remains different.
No code bytes, comparison masks or CPU/assembler overrides are introduced.

build/crt-runtime-errors-data-check.json authenticates936 compiled data bytes in
33 records, resolving19 DIR32 operands, including all18 message pointers and the
original quick-exit initializer. Constant strings are immutable non-code sections;
zero-filled COMMON definitions are checked with their actual sizes.

build/crt-bounded-copy-native/result.json records152064 disjoint-copy cases and
39080452 assertions using the complete pinned production object plus Kernel32,
without default CRT or substitute helpers. An independent byte-contract oracle
checks every destination byte and untouched guards across source/destination
alignments, counts0..95 and all tested terminator positions.32 source positions
ending at an inaccessible page additionally verify no page-crossing read after
termination; zero-count NULL/invalid pointers are tested. Overlap behavior and
original-binary differential execution are not established by this receipt.
Runtime diagnostics still require the real quick-exit and stdio dependency closure
for native integration; relocation matches and data checks do not substitute for
release startup/menu/race checks or exact executable equality.

## Dialog register follow-up

The complete146-byte __crtMessageBoxA now matches with a documented symbolic
assembly exception after16 unsuccessful complete-TU C variants. Its four sibling
bodies and all data remain unchanged. Fresh220-case caller/callback/fault proof
and the honest native whole-CRT link limitation are documented in
windows_crt_runtime_dialog_matching.md. Earlier nine-byte difference above is
historical; no native game, API implementation or executable equality is claimed.
