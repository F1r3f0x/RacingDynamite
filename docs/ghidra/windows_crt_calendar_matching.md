# Windows CRT local calendar conversion

This batch owns RVA6f9f0 (227 bytes),729a0 (21),72c70 (603) and72ed0 (395) in the complete
crt_calendar unit. Original filename is unknown. Authenticated whole instructions
and seven direct inventoried call contexts for calendar/setup/DST entries are in
build/crt-calendar-dst-original.txt and its callers JSON. The read-only Ghidra
session in build/crt-timezone-ghidra.json/log checked program identity first and
inspected lazy setup, native/environment setup and the DST checker. Earlier file
search evidence independently inspects the calendar helper and its caller.

The signed year offset is restricted to70..138 (1970..2038). Month and other fields
are unchecked. The original indexes cumulative month entries at4bc800 via
month-1, adds day, and uses a four-year leap test. Arithmetic retains the native
32-bit wraparound. The epoch offset is25567 days; timezone seconds are added.
Forced daylight1 adds bias even when the shared daylight flag is zero. Automatic
mode-1 calls the real _isindst only if the shared daylight flag is nonzero.

Only tm_yday, tm_year, tm_mon and tm_hour are written in the original36-byte tm.
Minutes and seconds remain uninitialized. The original _isindst at472c70 reads
those fields at transition boundaries. This behavior is preserved rather than
zeroing the structure or substituting the supplied minute/second arguments.
Invalid years return-1 before timezone setup. Lazy __tzset calls the real _tzset
at4729c0 only when its counter is zero, then increments it, including if setup
returns without changing defaults. It does not use a host CRT or fixed timezone.

Original mutable data: timezone4bc708=28800, daylight4bc70c=1, DST bias4bc710=-3600,
lazy counter4bc7c4=0, and month days4bc800={-1,30,58,89,119,150,180,211,242,272,303,333,364}.
These addresses follow actual instruction operands and original initializers.
The source preserves mutable backing and asserts long and tm sizes/field offsets.
The real _isindst and eleven-argument transition converter are source-defined.
The subsequent timezone setup batch adds the real _tzset and wide output; its
environment dependency chain is tracked in windows_crt_environment_matching.md.
This batch does not establish native timestamp integration or executable equality.

The DST checker caches each year's start/end, chooses actual native absolute or
relative SYSTEMTIME dates when the native flag is nonzero, and otherwise uses the
original first Sunday in April and last Sunday in October at02:00. These original
fallback rules are preserved, rather than updated to modern civil time rules.
It handles both orderings of start/end day and tests milliseconds only on boundary
days. The transition converter handles nth/last weekday and absolute month days,
using separate13-entry leap/nonleap cumulative tables (each includes year-end).
The leap table at4bc7c8 is {-1,30,59,90,120,151,181,212,243,273,304,334,365};
the nonleap table's thirteenth entry at4bc830 is364. No month validation is added.

The start cache at4bc7a8 and end cache at4bc7b8 each contain year=-1, day=0 and
milliseconds=0 in12 bytes; the intervening four-byte gaps are not claimed by these
structures. Native flag525d78=0 and172-byte TIME_ZONE_INFORMATION525d80 is loader
zero initialized. Native structure sizes and date offsets are asserted. Original
setup writes this same backing, so it must be linked before native integration.
The320 bytes across ten compiled mutable data records agree with original data
and PE loader zeros; build/crt-calendar-data-check.json binds the tested object.

The transition helper's end-time adjustment adds86400000 then decrements the
milliseconds field for a negative result, or subtracts86400000 then increments
that field for a result at least86400000. It does not adjust the day. The unusual
86399999 net adjustment is retained. Its read-only Ghidra session is retained in
build/crt-calendar-transition-ghidra.json/log and was checked against full original
instructions and all three inventoried calls from _isindst.

Focused comparison matches the complete603-byte _isindst with all real references.
The local calendar conversion remains226 vs227 bytes, lazy setup remains21 bytes
with seven differing instruction/operand bytes, and transition conversion remains
395 bytes with eleven differing operand/order bytes. Source-level expression and
scope experiments were compiled as whole units; no volatile accesses, assembly,
instruction bytes, extent trimming or comparison exceptions were added. The three
different functions remain unfinished. Native timestamp integration remains unproven while the real environment setup
needed by _tzset is missing; no substitute helper is linked.


## Transition schedule follow-up

The later [transition publication reconstruction](windows_crt_transition_order_matching.md)
recovers the complete395-byte helper with a documented symbolic schedule after96
whole-unit C trials. Four owner helpers now match1,698 bytes; all four sibling
tuples/data/layouts remain unchanged, including local timestamp conversion that
still differs. Service-free paired states preserve the original adjustment bug
and partial-fault stores/restores. Native calendar linkage still has actual game
dependencies; no native initialization or executable identity is claimed.


## Local timestamp C follow-up

The later [local-time load-order refinement](windows_crt_local_time_order_matching.md)
recovers the227-byte caller in C with staged arithmetic and a single volatile view
of its existing timezone cell. All five owner functions now match1,925 bytes;
all four sibling tuples, data, maps, layouts and headers remain unchanged. The
original partial tm and unchecked/wrapped behavior remain. Source function matching
is separate from native calendar/game linking and exact executable identity.
