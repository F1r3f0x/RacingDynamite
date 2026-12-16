# Writable VGA tables and default driver names

The authenticated Windows image has five tables of DWORD triples beginning
at VAs 0x47c050, 0x47c180, 0x47c2b0, 0x47c3e0 and 0x47c510. Each triple
contains a VGA port, index and byte value. Each table starts with a misc
output write to port 0x3c2 and includes indexed writes to the CRTC, sequencer,
graphics and attribute ports. The first four tables have 25 writes each and
the fifth has 30. Each ends with a zero DWORD. The four-byte gap before the
first table is zero. No original HIGHLOW relocation targets these five tables
and no base relocation occurs inside them. Their historical source owner and
screen-mode names remain unknown. Color owns their storage in the reconstruction.

RVA 0x2260 initializes the square-table pointer at VA 0x47c67c, immediately
after the fifth table. Both nearest-color searches (0x26c0 and 0x28a0) load
it at each pruning stage. Its initial value is zero in file-backed data.
The eleven four-byte strings from 0x47c680 through 0x47c6ab have eleven
corresponding HIGHLOW pointer slots at 0x47e560 through 0x47e588 in reverse
order. The indexed load at 0x4048f3 uses the table base 0x47e560. The loader
fixups and the first, second and final entries independently distinguish this
table from the text and records following it. The linked verifier checks all
fields, every pointer and relocation, owner symbols, the writable section and
placement of the contiguous span. The driver pointer table's absolute placement
remains a separate layout dependency.

## Menu_ApplySettings, RVA 0x4800

The original reads 25 menu selections and then publishes the selected cars.
The first name-copy loop (0x4048ec) advances EBX by four through the car IDs
and EDX by fifteen through the name buffers. Its indexed load uses the complete
default-name table. Both name-copy paths scan for NUL and copy DWORDs followed
by the remaining bytes, including the terminator. The pinned compiler emits
these instructions from strcpy on each path. The previous hand-written C loops
produced a 656-byte body. Explicit cursors and strcpy recover the 606-byte
extent and the original destination-based loop end.

The original at 0x40489a reads split-screen mode, compares it and preserves
the flags across the map lookup and first car publication. At 0x4049fd it
reads difficulty before publishing the wrapped lap result at 0x404a03. Complete
C translation-unit trials with common or duplicated assignments, cursor order,
cached map values, volatile lvalues and condition variants still changed the
registers or reordered those reads and writes. The retained two local assembly
blocks preserve those schedules against the existing typed and layout-checked
settings object. The surrounding settings logic and inline string copies are C.

The menu translation unit renumbered its readonly constants. Whole-COMDAT
relocation positions and cell contents agree with the prior bindings. Original
instructions at 0x4043a5, 0x40abbf, 0x403e40, 0x40c524 and 0x40c564 identify
the same cells previously documented in windows_menu_data_prefix.md.

| New menu label | Original cell VA |
| --- | --- |
| $T28628 | 0x479140 |
| $T28629 | 0x479200 |
| $T28630 | 0x479128 |
| $T28854 | 0x479278 |
| $T28855 | 0x479280 |

## Apply-settings C review

The two schedule assembly blocks described above are historical. The
[complete C review](../ports/menu-apply-settings.md) preserves their observable
operand/publication order with volatile captures, without requiring matching
registers, size or instruction hashes. Actual `/TC /G5` model and native
comparisons cover both DF values. The eleven tag bytes/pointers stay unchanged
and are authenticated in the native image; modeled authentic-data cases also
cover backward reads into the preceding square-table pointer.

The fifteen-byte name destination stride does not bound copying. Five modeled
long-default-string cases overwrite the custom source before its later copy;
the live changed source is checked. The native matrix uses authentic short
tags, not these synthetic long strings. DF1 scans backward and subtracts its
count from the advanced pointer before copying, preserving the original
preceding-data reads. Selected faults establish partial-state behavior, not
Windows exception PC/frame recovery or arbitrary name histories.
