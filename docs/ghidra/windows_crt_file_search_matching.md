# Windows CRT file search

This batch owns RVAs6a1b0 (321 bytes),6a300 (309),6a440 (34) and6a470 (137)
in the complete crt_file_search unit. Original filename is unknown. Authenticated
instructions and12 direct inventoried caller contexts are retained in
build/crt-file-search-original.txt and its callers JSON. Read-only Ghidra sessions
verified program identity before inspecting the search, close and timestamp paths;
both crt-file-search and crt-file-search-support JSON/log pairs retain results.
The previously unnamed34-byte function is identified by its FindClose call,
return/error behavior and callers. The standard pinned IO.H supplies the actual
long handle ABI and280-byte _finddata_t; offsets and native buffer sizes are asserted.

Both enumeration entries preserve exact FILE_ATTRIBUTE_NORMAL equality: only80
becomes0; combined/other native attribute bits are copied verbatim. They store
creation/access/write timestamps, only nFileSizeLow (discarding high size bits),
and an unchecked copied name including its terminator. Success does not clear
errno. On failure, errors2/3/18 map to ENOENT2, error8 to ENOMEM12, all others to
EINVAL22; _doserrno is not updated. No general MapSystemError substitution or new
handle/output validation is used. Switch tables remain within each full code extent.
FindClose maps any native failure to EINVAL and returns -1, otherwise0.

Timestamp adaptation returns -1 for an all-zero FILETIME, failed native local-time
conversion or failed SYSTEMTIME conversion. Otherwise it passes year, month, day,
hour, minute, second and daylight=-1 to the real __loctotime_t at46f9f0. Milliseconds
are discarded, and calendar/year/DST behavior is delegated exactly as in the
original. That227-byte calendar routine was inspected; its subsequent source reconstruction
and remaining differences are tracked in windows_crt_calendar_matching.md. It
calls original timezone/DST setup. No
modern Unix timestamp arithmetic, host CRT, fixed timezone or guessed address is
substituted. Its verified address correspondence establishes only call identity.

Authenticated IAT operands agree with the import recipe: FindFirstFileA64c344,
FindNextFileA64c348, FindClose64c34c, FileTimeToSystemTime64c350 and
FileTimeToLocalFileTime64c354. Existing GetLastError and errno ownership remain
unchanged. Complete-unit comparisons determine matching results. Recovered source
and handle/data layouts are distinct from native integration, full executable
linking and byte-for-byte image equality.

Focused comparisons match all four complete extents (801 bytes total), including
both compiler-generated switch tables. The calendar source added subsequently remains different and does not claim
native integration.
The calendar dependency's complete227-byte original instructions and its one
direct inventoried caller context are retained separately under
build/crt-local-calendar-dependency-. No function is sliced, padded or comparison
weakened to obtain these matches. Native enumeration/timezone validation still
requires real local calendar conversion and complete production CRT state.
