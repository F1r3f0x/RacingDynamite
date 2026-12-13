# Native locale-dependent character conversions

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline08baf59:248 relocation-aware matches,412 different,1 blocked among661
reconstructed functions. Owner crt_locale, complete decomp/src/crt_locale.c and
named layout assertions in decomp/include/crt_locale.h. Preflight covers wctomb
RVA71f70/146 bytes and mbtowc73060/259. No original extent is changed.

The formatter46c2f0 directly calls wctomb for wide characters and wide strings.
Read-only Ghidra get_program_info precedes disassembly/xrefs of both conversions
(build/crt-locale-conversion-ghidra.json). Independent original decoding and
callers, plus initialized-data comparison, are retained under build/crt-locale-*.
The public cdecl signatures follow pinned stdlib.h. Legacy _wctomb/_mbtowc
inventory names become actual C names; no prior correspondence is displaced.

## State and import correspondence

Native code loads C-type locale selector4bc6d8 (DWORD0), maximum multibyte width
4bc584 (signed DWORD1), locale code page4bc6e8 (DWORD0) and classification pointer
4bc378 (DWORD4bc382). The selector is one recovered locale-category cell; other
locale arrays and setlocale lifecycle remain unreconstructed. It is not an
invented alternate locale implementation or automatically initialized code page.

The original classification backing at4bc380 is257 WORDs: EOF0 followed by
256 byte classifications. Reconstruct its C-locale semantic flags using named
upper/lower/digit/space/punctuation/control/blank/hex flags. Bytes128..255 are0;
byte0..31 and127 control;9..13 control+space;32 space+blank; ASCII punctuation
10h, digits84h, A..F81h, G..Z1, a..f82h, g..z2. The source pointer targets
entry1 at4bc382. No locale mutation, dynamic replacement or lead-byte state is
fabricated; future locale recovery must reuse these cells/backing. Assertions
retain514-byte backing, four-byte cells/pointers/size_t/BOOL and two-byte wchar_t.

The authenticated imports recipe identifies MultiByteToWideChar IAT64c384 and
WideCharToMultiByte IAT64c394, matching both original indirect calls and pinned
Win32 stdcall signatures. Shared errno4bb0b0 remains owned by crt_stdio; both
conversions write42 (EILSEQ), leave doserrno untouched and never GetLastError.

## Native behavior

wctomb with null destination returns0 without inspecting locale or character.
C locale accepts WCHAR0..255, stores its low byte and returns1; larger WCHARs set
errno42 and return-1. Other locales call WideCharToMultiByte with current codepage,
flags220h, address of original WCHAR parameter, input count1, original output,
current maximum byte width, null default-char pointer and a local BOOL initialized0.
Zero API result or nonzero used-default sets errno42 and returns-1; otherwise
return the API count. Do not undo output bytes already written on rejected defaults.

mbtowc with null source or zero count returns0 without touching destination;
source NUL optionally stores WCHAR0 and returns0. C locale optionally stores the
first source byte unsigned and returns1. Other locales use the mutable class
pointer and first unsigned byte to test8000h lead-byte flag. For lead bytes, only
call MultiByteToWideChar if maximum width>1 and signed(int)count>=maximum. Use
flags9, maximum input width and output capacity(destination!=NULL). Successful
conversion returns the current maximum width. After failure/skip, an unsigned
count<maximum or NUL second source byte sets errno42 and returns-1; otherwise
return the maximum width even after API failure. Preserve this native fallthrough.
Non-lead bytes call the same API with input count1 and optional output capacity;
API0 sets errno42/returns-1, otherwise return1. No UTF-8 substitution or normalized
validation is introduced. Partial writes, ordered pointer/byte accesses, signed
and unsigned count tests and live state reloads remain visible.

The full formatter, locale mutation/lifecycle, other differing routines, Lisa
multi-region mapping, production link/layout and exact executable equality remain
unfinished. Complete comparisons and all existing layout checks remain strict.

## Current complete-unit result and initialized data

All five read-only Ghidra requests succeed; independent inventory-range decoding
finds three direct call sites, including two in the formatter. Focused complete
build/matching/3260f4040c92489dbd15db31f8e8f3f3/comparison.json records wctomb as
a146-byte relocation-aware match and mbtowc as259 bytes with four differing
instruction/branch bytes. At offsets6b/71 native CMP EDI,[maximum] / JL becomes
CMP [maximum],EDI / JG; offsets9a/a0 similarly use native CMP EDI,[maximum] / JB
versus rebuilt reversed operands / JA. Correspondences and all other bytes agree.
mbtowc remains DIFFERENT and unfinished matching reconstruction.

The first source form with independent success returns emitted267 bytes;
expressing the native shared success return via nested failed-conversion handling
recovers259. Volatile maximum-width reads, reversing function definition order,
and a local count cursor all emit the same remaining four differing bytes and
are discarded. No assembly or comparison relaxation is used to force orientation.

build/crt-locale-data-check.json compares all530 initialized original bytes:
514-byte semantic classification backing and four4-byte state/pointer cells.
Resolve the object's single actual DIR32 relocation to table VA4bc380 plus addend2;
the pointer then equals4bc382. All other initialized bytes compare directly.
The import recipe authenticates all78 configured IAT correspondences after adding
the two conversion APIs. Full-queue and staged builds must preserve248 HEAD
matches and record these actual results in DB, inventory and both dashboards.

## Inspection alongside the string-type wrapper follow-up

Fresh readonly identity-first bytes and caller xrefs recheck the full259-byte
mbtowc body and its inventoried _input call47028F. Independent complete decoding
confirms the same four CMP/Jcc operand/orientation differences at6B/71 and9A/A0.
The source, all conversion semantics, globals and assertions remain unchanged.
This routine is still different; its result is not upgraded with the independently
matched291-byte string-type wrapper in windows_crt_string_type_zero_matching.md.

Later complete-unit schedule work is recorded in [windows_crt_mbtowc_schedule_matching.md](windows_crt_mbtowc_schedule_matching.md). The historical results above remain unchanged.

## Narrow and wide classification pointers

The member defining `__pctype` in the pinned LIBC archive places
`__pctype`, `__pwctype` and `__ctype` in the same section at offsets 0,
4 and 8. Both pointer initializers reference the first ordinary character
entry, two bytes after the EOF cell. The original has HIGHLOW relocations
at RVAs 0xBC378 and 0xBC37C. Both point to VA 0x4BC382. The earlier
production image had only the narrow pointer, located after the array.

The 257 classification words occupy 514 bytes. Two alignment bytes
follow them. The initial maximum multibyte width is the DWORD 1 at
VA 0x4BC584, followed by the decimal-point byte at VA 0x4BC588. The
linked-image check covers this 529-byte span, the two relocated pointer
values, and the linked addresses of the individual writable fields.
