# Windows CRT timezone setup and wide output

This batch owns calendar _tzset RVA729c0 (679 bytes), locale output wcstombs
RVA75650 (613), and wide string scans RVA72220 (24) and758c0 (49). Complete
production units are crt_calendar, crt_wide_output and crt_wide_string; original
filenames are unknown. Original whole instructions and six direct inventoried
caller contexts are retained in build/crt-timezone-wide-output-original.txt and
its callers JSON. The read-only Ghidra session in the matching JSON/log pair
checked program identity before inspecting all four entries. Actual operands,
branches and calls take precedence over inferred decompiler signatures.

Timezone setup resets native-mode and both cached transition years before querying
TZ at47b468. A missing environment value queries GetTimeZoneInformation through
IAT64c35c. The original accepts any nonzero return, including INVALID, while a
zero return leaves previous offsets/names untouched. Empty TZ returns without a
native query. Nonempty unchanged TZ returns after those cache/native resets.
Changed TZ frees the old cached string, allocates strlen+1 and copies it; allocation
failure returns after losing the old cache. No fallback, validation or new error
policy is added. Three unchecked bytes form the standard name. Optional signed
hours and colon minutes/seconds follow the original atol and byte scan rules;
the daylight flag is the signed first suffix byte, not normalized to one. The
existing DST bias remains unchanged on this environment path. Short/malformed TZ
strings retain the original unchecked accesses.

Native setup uses shared172-byte TIME_ZONE_INFORMATION and calendar state. Bias
is minutes converted to seconds; StandardBias applies only with a nonzero standard
month. DST requires both nonzero daylight month and DaylightBias. Native names use
the real wcstombs and force only byte63 to terminate. Its conversion errors are
ignored. Both name pointers remain writable:64-byte PST/PDT buffers at4bc718/758,
pointer table4bc798 and cached TZ pointer4bc7a0 are actual original backing.
The environment name is a three-byte constant. Original initializers are retained
under build/crt-timezone-setup-data-evidence.json, separately from executable code.

Wide output preserves the C-locale byte-range check, null terminator accounting,
errno42 failures, destination-null size queries and the initial nonnull/zero-count
short circuit. Locale queries use actual shared locale/codepage/width state and
WideCharToMultiByte flags220. A nonzero default-character result is rejected.
Single-byte mode counts source characters up to capacity including a terminator
only when encountered before the limit. Multibyte bulk ERROR_INSUFFICIENT_BUFFER
retries one wide character at a time with flags0 and the original two-byte stack
buffer, passing the shared maximum width unchanged. No wider buffer, new validity
checks or host conversion is substituted. Capacity addition and return counts keep
the original32-bit behavior.

The24-byte wide scan consumes the terminator and subtracts one. The49-byte bounded
count returns length+1 only when a terminator is seen before exhaustion; count0
and exhaustion do not read the next wide character. These semantics differ from
the byte counter reconstructed earlier. The same production scans serve locale
conversion and native timezone names. All comparisons use complete isolated code
extents. The subsequent environment batch supplies getenv and block/vector startup; real
wide-vector conversion and multibyte collation remain dependencies.
This work does not establish a native integrated timestamp path or exact EXE.

Focused comparisons match all four complete extents (1365 bytes), including all
native API/callee operands, and preserve the existing603-byte DST checker match.
Splitting counter declaration from initialization preserves both original register
allocation and load order. An assignment in the timezone-null condition reproduces
the original compare against the live zero flag; no volatile reads or fabricated
state are used. Whole-unit recompilation retains both scans and full conversion.

All463 calendar/timezone initializer bytes across fifteen records, including both
actual source DIR32 name-pointer relocations, agree with authenticated data or PE
loader zeros. build/crt-timezone-setup-data-check.json binds the compiled object.
The native probe in build/crt-wide-string-native/result.json links the entire real
wide-string production object plus Kernel32 with /NODEFAULTLIB:70848 cases and
139620 assertions pass. It covers non-ASCII16-bit values, four input alignments,
terminators at guarded page ends, unterminated limit exhaustion, UINT_MAX counts,
and zero-count NULL/unreadable input without access. The length call uses a volatile
function pointer to exercise the actual production entry rather than an intrinsic.
No replacement production helper or state is linked. The probe establishes scan
behavior under Wine, not original-binary differential execution or native locale,
timezone, full CRT startup or executable integration.
