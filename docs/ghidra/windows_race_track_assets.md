# Windows race track asset loader

The authenticated Windows PE body at RVA `0x18DD0` has 1,156 bytes, SHA-256
`317e8474f65af14343ffea2e34d6fbd86cfb2d84a544237491c768aa7d61922d`.
It loads the track COL, PAN, PIC, SHD, TAB and POS assets, sets the low
resolution display and dispatches track setup, mesh loading, texture loading,
HUD resources and progress draws. It retains the original alignment and
allocation accounting. The stage-one caller tail-jumps here at VA `0x418bd7`. The cdecl function
takes no arguments and returns no result.

## Pure C review

The [105-case comparison](../../tracking/behavior/0x18dd0.json) follows
that jump and checks ordered external calls, writes and return state.
COL and POS charge the file length. PAN and SHD each charge another
65,536 bytes and TAB another 256, even when already aligned. Each raw
pointer is published before charging the allocation and again after the
null check. The aligned files then publish the rounded pointer used for
reading. The loader ignores short reads and read or close errors. A
failed display rebuild records the graphics error and returns before SHD.
The model changes the pool and file stem during loading-screen setup to
check that subsequent loads use the new values.

The [native stage-one caller](../../tests/track_assets/caller.c) reads
synthetic Canada COL and PAN files and checks their data and accounting
on exit with PIC absent. Reducing PAN alignment to 512 fails this
check and changes 84 modeled outcomes. File contents beyond those two
native reads, actual graphics, child internals, overflowing paths and
returning fatal handlers are outside this review.

## Historical diagnostics

Original-versus-production component comparisons model the file, graphics,
allocator and child-call boundaries. The differential verifier exercises 432
original/production pairs, including each file-open and allocation failure,
PIC failure, display failure, varied lengths, ordered global writes, child
calls and preserved registers. It does not establish arbitrary path overflow,
returning fatal handlers or actual filesystem behavior. The caller ignores the
routine's incidental success-path EAX value.

An isolated native diagnostic used original disc assets and a production
fixture with 41 explicit nonreturning missing-function traps. After selecting
Single Race, it executed this loader through its low-resolution display setup
and stopped at its first unresolved child, RVA `0x18650`. This is bounded
integration evidence, not a completed or playable race.
