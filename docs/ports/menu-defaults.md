# Default menu settings

`Menu_InitDefaultSettings` (RVA `0xC810`, 578 original bytes) initializes the
existing 1,431-byte serialized settings object. Its complete C definition stays
in [menu.c](../../decomp/src/menu.c), with the existing void cdecl declaration,
packed storage and build inputs. The nine original compile-time layout guards
remain. The [behavioral record](../../tracking/behavior/0xc810.json) binds the
[replay](../../tests/menu_defaults/run.py) and private proof. Live progress is
reported by `python tools/port_status.py`.

The original performs exactly 100 public stores. It sets format version 30,
the initial car IDs `{0,2,3,4,5,7,8,8}`, selected cars zero, names PL1/PL2,
three laps, eight initial grid indices and the original sixteen key bytes.
It also writes G1 and 12 into their existing fifteen-byte fields. Unaddressed
bytes, including record data and name padding, retain their incoming contents.
The clear at offset `0x3C` is included. Individual byte/word stores retain
their original widths and order, including interleaved key/name writes.

Two string-store spans write **ones**: nine DWORDs starting at offset `0x48`,
then seven starting at `0x163`. Both inherit incoming DF. Backward execution
overwrites earlier car/settings fields and is preserved. The already reviewed
ordinary C `memcmp` direction probe selects a DWORD stride of four or minus
four; it does not clear DF. Scalar stores between the spans remain in order.
The pinned VC4.2 `/TC /G5` compilation and native controls verify this property.

The [oracle](../../tests/menu_defaults/oracle.py) runs the complete authenticated
original, repeated original and actual complete-owner C on identical inputs.
It compares every mapped image/RAM byte, ordered public accesses, cdecl return
guards and saved registers, DF and defined x87 state. There are 344 cases:
144 returns covering opaque seeds, both DF values and all 24 masked precision,
rounding and live-stack profiles, plus 200 protected-write cases. Each of the
100 original store positions faults under both DF values. These cases compare
the first fault address/width, ordered prefix and partial bytes, rather than
native exception PC, private frame layout or recovery.

[Independent controls](../../tests/menu_defaults/original_controls.py) freeze
the retail store values, widths and order, verify both DF spans, reconstruct
the entire opaque object and check all selected fault prefixes. The scoped
mutation changes format 30 to 31; 342 modeled final states detect it. The two
cases faulting before the first committed store keep the original bytes.

The [native fixture](../../tests/menu_defaults/caller.c) executes the complete
current `Menu_RestoreSettingsCallback`, including its real defaults CALL and
subsequent restoration/publication. There are 5,040 original/repeated-original/C
scenarios: opaque inputs, five event words including poisoned high bits,
seven control aliases, both DF values and 24 masked FP profiles. The independent
reference relocates the complete original initializer, auditing every data
operand against the PE HIGHLOW directory. Both complete original phases finish
before testing C. Settings, page runtime, control bytes, stack guards, saved
registers, DF and physical x87 registers/control/status/tags are checked. The
format mutation fails after those original phases.

Both original direct callers overwrite incidental EAX; this is a void routine.
Caller-saved arithmetic flags and EAX are outside its ABI. No absolute HIGHLOW
callback references to the initializer were found; computed entries are not
excluded by that inspection. The native fixture does not exercise the large
configuration caller, Windows exception recovery, arbitrary stack/code aliases
or every possible incoming state. The restore parent remains its separately
reviewed dependency. Whole-game coverage on `bcb7c5e` predates this initializer
port; [game smoke](../game_smoke.md) reports integration separately. No complete
game, timing, pixel or audio fidelity follows from this contract.
