# Whole pinned CRT file enumeration and pushback ownership

Target: authenticated IGN_WIN.EXE SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
This batch replaces redundant CRT source with the user's authorized default
runtime libraries. It does not claim an identical executable.

| Module | Original RVA | Logical name | Complete bytes |
| --- | --- | --- | ---: |
| crt_file_search | 0x6a1b0 | _findfirst | 321 |
| crt_file_search | 0x6a300 | _findnext | 309 |
| crt_file_search | 0x6a440 | _findclose | 34 |
| crt_file_search | 0x6a470 | __timet_from_ft | 137 |
| crt_pushback | 0x734a0 | ungetc | 136 |

The FILETIME helper's former semantic name `Crt_TimeFromFileTime` becomes the
actual library C spelling `__timet_from_ft`; its RVA and complete extent remain
unchanged. No external game caller used the retired semantic spelling.

## Authenticated instructions and callers

The separate Ghidra project reported the target hash before memory/xref reads.
Fresh inspection read all 937 body bytes, the 227-byte local-time callee, the
four-byte errno cell, and ten 64-byte caller windows. The 23-response session
contained 1,808 authenticated bytes; its local JSON receipt SHA-256 is
`0fe54a4dd621f07acafa381fa3979a2be6e3b75a9cba92aa773d9e5773ee7df1`.
Every memory read agreed with the authenticated PE. No analysis was saved.

The two enumeration callers are Sound_LoadWAV at VA 0x458e00 (calls at
0x458ebc/0x4590f9/0x45910e) and the routine at 0x459140 (calls at
0x4591e3/0x4592eb/0x4592fc). Enumeration uses a 320-byte WIN32_FIND_DATAA,
280-byte caller record, three internal FILETIME conversions, low file size,
and the compiler's inlined filename copy. The switch includes its complete
embedded address/index tables. Errors 2, 3 and 18 produce errno 2; error 8
produces 12; other failures produce 22. FindClose failure produces 22.
FILE_ATTRIBUTE_NORMAL alone maps to attribute zero. The FILETIME helper returns
-1 for two zero words or either Win32 conversion failure, otherwise forwards
year/month/day/hour/minute/second and -1 to __loctotime_t at RVA 0x6f9f0.

ungetc's observed caller is __un_inc (call at 0x4708ef). It preserves EOF rejection,
read/update flag rules, _getbuf at RVA 0x70e40, the base/counter special case,
_IOSTRG's matching-byte rule and pointer rollback, incremented count, separate
flag stores and unsigned-byte return. Neither stock function nor callee behavior
is replaced by a stub. Existing calendar and stream implementations remain owned
by their separate modules until independently replaced.

## Locked members and external correspondences

LIBC.LIB SHA-256 is
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.
The complete findfile.c member is at archive offset 0x208fa, 2,517 bytes, SHA-256
`a6633541e033b8557c7d3a3a9d99a2c1e18a5c4b035583548e1768f882082614`.
The complete ungetc.c member is at 0xa65ac, 420 bytes, SHA-256
`f2edec7861dc8544259ccdba9cb732a232b292950b108a8762a5bee33d4836fa`.
Both members are used unchanged, including every isolated code COMDAT, original
relocation and FPO contribution. No visibility or other metadata conversion is
needed. No target instructions are copied into the build.

Schema 5 is restricted to these two complete member profiles. External addresses
come from existing authenticated inventory, globals and import metadata:

- errno: VA 0x4bb0b0, four zero-initialized bytes in writable .data, existing
  windows_crt_file_callees_matching.md correspondence. Checkpoint owner crt_stdio;
  default-library owner LIBC:crt0dat.obj. Linked initialization may occupy the
  loader-zeroed .data tail and is checked as four zero bytes.
- __loctotime_t: RVA 0x6f9f0, 227 bytes, cdecl, crt_calendar source ownership,
  original extent/hash and windows_crt_local_time_order_matching.md evidence.
  Default-library owner LIBC:dtoxtime.obj.
- _getbuf: RVA 0x70e40, 75 bytes, void cdecl(FILE *), crt_stdio source ownership,
  original extent/hash and windows_crt_tell_matching.md evidence.
  Default-library owner LIBC:_getbuf.obj.
- Named KERNEL32.dll IAT slots: GetLastError 0x24c338, FindFirstFileA 0x24c344,
  FindNextFileA 0x24c348, FindClose 0x24c34c, FileTimeToSystemTime 0x24c350,
  FileTimeToLocalFileTime 0x24c354. The existing global VAs must equal authenticated
  import identities; shifted linked slots must agree with the complete semantic
  import reconstruction. No numeric address is inferred from a matching operand.

Only LABEL-class targets in each already size-checked, complete isolated section
are scoped to that function. They never become global correspondences. All
DIR32/REL32 operands and embedded switch-table entries remain checked.

## Cleanup and link proof

Remove crt_file_search.c, crt_pushback.c and their two now-unused private headers.
Move all thirteen enumeration layout assertions verbatim to the code-free pinned
compiler ABI unit. Its crt_stdio.h include retains the shared FILE/low-I/O/startup
layout assertions; the shared header remains in use. No game declarations,
assertions, behavior or assets are removed.

Both production paths check all five bodies against the unchanged members and
original, exact public ownership, independent callee identity/extent, semantic
IAT placement, writable errno initializer and every FPO field. They check the
entire 841-byte enumeration group including 40 bytes of native inter-function
padding, the 136-byte pushback group, and complete HIGHLOW site sets including
relocation kinds and duplicates. Callee correspondence/ABI ownership is separate
from transitive callee code equality; these new checks do not certify the latter.
Absolute original placement, complete executable equality and native release
acceptance remain unfinished.
