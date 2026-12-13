# Windows race track asset loader

The authenticated Windows PE body at RVA `0x18DD0` has 1,156 bytes, SHA-256
`317e8474f65af14343ffea2e34d6fbd86cfb2d84a544237491c768aa7d61922d`.
It loads the track COL, PAN, PIC, SHD, TAB and POS assets, sets the low
resolution display and dispatches track setup, mesh loading, texture loading,
HUD resources and progress draws. It retains the original alignment and
allocation accounting. The five unresolved children are declared as external
boundaries and remain incomplete.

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
