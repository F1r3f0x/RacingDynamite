# Windows primitive name-list registration

The primitive-list manager scans mutable dot-separated names. A stored
name whose NUL occurs at the first mismatch is accepted even when the
input component continues. A match increments the selected named
descriptor's reference word. At the capacity boundary, the manager
copies a default descriptor and restores the separator before calling
the named operation, so registration receives the whole remaining suffix.

The manager publishes a terminated ID list after freeing the old list.
Removal frees the old list, clears its slot and can lower the automatic
cursor. The original scratch array holds 100 IDs. In the controlled
101-component case, both images publish the complete list and reach the
same fault at return under the pinned compiler.
[Original parser and frame evidence](../ghidra/windows_primitive_name_list.md)

The [differential checks](../../tests/primitive_name_list/oracle.py) cover
the prefix decision, reference updates, separator stores, calls and their
order, table growth and selected faults. The [native caller](../../tests/primitive_name_list/caller.c)
registers and removes one list using the real allocator and checks the
accepted prefix and counters. Earlier caller scans located no direct stock
entry edge. Arbitrary private aliases, longer corrupted lists and fault
recovery remain outside this review.
[Reviewed behavior record](../../tracking/behavior/0x60860.json)
