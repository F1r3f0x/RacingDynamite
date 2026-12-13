# Menu frame and vehicle-preview timers

The complete 117-byte functions at RVAs 0x3df0 and 0x115b0 read the same
signed 32-bit clock at VA 0x49373c. Their previous timestamps are separate
binary64 cells at 0x4bf568 and 0x4c5290. The preview timestamp is at offset
0x2c8 of the existing menu page state. The original callers include Menu_Tick
and the vehicle-preview setup and update paths.

Both timers load the tick and prior timestamp before multiplying. They subtract
in extended precision, store the new timestamp, then spill the delta to a
binary64 stack slot. The integer zero test ignores its sign bit. The zero
case overwrites both words with 0.01. The upper clamp uses an x87 comparison
and two immediate word stores. This preserves the original NaN branch and
the frame timer's cap one ULP below the nearest double to decimal 10.8.

The existing MenuStoredDouble union describes the one stack slot. The clock
and prior-time reads use typed nonvolatile views for this pinned compiler:
volatile-qualified trial reads moved a clock word through a general register
and changed the x87 load order. Direct C assignments to the whole result
selected pooled constants and produced 103 bytes. Assigning its two words
restores the original inline immediates. There is no assembly in either timer.

The original DIR32 operands within each function are at offsets 2 (clock),
8 and 27 (previous timestamp), 16 (scale) and 82 (cap). The scale and cap
addresses are 0x479110 and 0x479128 for the frame timer, and 0x4793a8 and
0x4793c0 for the preview timer. The four private COFF numeric cells contain
the same eight bytes as their authenticated targets. The other renumbered
cells retain the notification zero comparison, page-frame centisecond
addition, and lap formatter operands.
