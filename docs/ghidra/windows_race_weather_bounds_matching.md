# Windows per-view weather bounds

The authenticated target is IGN_WIN.EXE SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The direct `race_weather_bounds` unit owns the complete 703-byte routine at
RVA 34580, called at VA 417787 by Game_StateDispatcher. Original filename unknown.
`build/race-link-leaves-next-ghidra.json` retains fresh program identity,
metadata, complete instructions, decompilation and caller references.

The instructions test types 1, 3 and 2 in order. Only a matching type enters
its pair of tests. The second type read then occurs even on a track mismatch. For type 1,
track 0, a signed racer position strictly between 45 and 120 enables weather;
positions outside that interval disable it. Type 3, track 1 uses native signed
magnitude strictly between 0 and 30. Type 2, track 4 uses magnitude strictly
between 28 and 100. The CDQ/XOR/SUB operation wraps: INT_MIN remains negative.
Each clearing predicate reloads weather type, track, active racer index, racer
pointer and position independently of the enabling predicate. These are not
three cached if/else decisions. A qualifying predicate writes the first view
only when the active index is zero, or the second view only when a fresh index
read equals one and split-screen equals one. Other view flags retain their values.

Position is the observed DWORD at offset 364 of a racer with stride 484C.
A partial named record view asserts that field offset without claiming the full
racer ABI. Unsigned arithmetic preserves native index multiplication and magnitude
wrapping. No added index validation, saturation or conventional abs(INT_MIN)
behavior is introduced.

The routine defines no new data or callees. Race retains ownership of weather type
VA 553774, two flags at 552F30/34, active vehicle index 5285C0 and split-screen
55306C; menu owns track index 552FC4 and platform owns racer pointer 5DAFFC.
The new active-index correspondence is established by repeated original absolute
loads and the existing unique race definition. The other five correspondences
already exist. No duplicated backing or inferred source-level address is used.

A function comparison must cover the full original extent. Differing or blocked
results remain unfinished; source-built function correspondence does not establish
whole-executable equality, original linking layout or native complete-game behavior.

## Historical matching trials

The complete original body has SHA256
`5065ac8fda911b620a9f3c990a45114d8db3a7db04759f31540770b672c92425`.
The pinned default VC++4.2 unit emits 710 bytes versus 703 original bytes, so this
is a **different** reconstruction. `build/weather-bounds-profile-trials-next.json`
records complete-unit /G3, /G4, /G5 and /GB experiments: 710, 710, 735 and 710 bytes.
None matches and no processor override is retained. The seven-byte extent
mismatch is not hidden by trimming, padding, splitting or an assembly exception.

`build/weather-bounds-component/ccdce43c751f457e9c801eb2cf3fd000/result.json`
records 1,652 original/compiled entry pairs and 3,240 checks, with no modeled
callees. They compare the ordered global/position reads, ordered flag stores,
complete final global state, ABI preservation and faults. Boundary grids include
INT_MIN/INT_MAX, every interval edge, wrong tracks and weather types, negative and
wrapped active indices, and split-screen values other than one. An independent
range-table oracle checks ordinary flag results and retention of the other view.

Twelve real position/flag aliases exercise publication changing the next position
read. In particular, types 1 and 2 can write one and then zero to the same view in
one call; consolidating the predicates would change that behavior. Controlled
live-read fixtures execute 33 mutations of shared state. Three invalid racer
pointer cases fault at the original access, while irrelevant weather/track gates
avoid that access. The compiled entry cannot execute original instructions.
These are component-emulation checks, not native complete-game certification.

The batch audit binds all complete runtime sections, relocations and COMMON
extents in the other 75 units, and all 805 pre-existing code definitions. It also
checks the six canonical storage owners and the absence of new data, callees or
code-region mappings. The new definition should remove Race_UpdateWeatherBounds from the
production-link unresolved set; final executable layout and the remaining missing
code stay unfinished.

## Windows C port

The [review](../../tracking/behavior/0x34580.json) compares 326 cases against
the complete original. The [runner](../../tests/weather_bounds/run.py) checks
read and write order, including a change of active view after publication.
A redirected racer base can clear a just-enabled flag on the second test.
With position aliased to the flag, enabling at 46 on track 0 writes 1 then 0.
Moving the lower threshold to 46 changes 12 final states and fails the
[native caller](../../tests/weather_bounds/caller.c). These controls exercise
the flag routine directly, without rendering weather or running the dispatcher.
