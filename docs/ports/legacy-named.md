# Windows legacy named resource records

Automatic legacy registration accepts the first live descriptor with a
name pointer when the query is nonempty. It compares characters
up to the first mismatch or the measured length, but uses the query
length to decide whether to select the record. Existing string and
parameter copies run in place after the slot is selected.

Legacy removal accepts positive IDs without reading the capacity. For
nonpositive IDs it accepts an ID strictly below capacity. After the
free calls the function clears the entire records root and leaves the
old slot word in the detached table. Its automatic growth path uses
the existing pointer-table grower and delegates registration to the
ordinary named operation.
[Original legacy manager evidence](../ghidra/windows_resource_legacy_named.md)

The [differential comparison](../../tests/resource_manager/legacy.py)
checks both selection paths, table and record access order, root changes
during calls, forward overlapping copies and selected partial faults.
The [native fixture](../../tests/resource_manager/legacy_caller.c) uses
the real heap and cloning helpers for a mismatching-name replacement
and the subsequent root clear. Earlier call searches located no direct
stock entry edge. The review covers ordinary cdecl direction-flag state
and supplied record layouts.
[Reviewed behavior record](../../tracking/behavior/0x60f90.json)
