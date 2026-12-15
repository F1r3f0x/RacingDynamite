# LISA clipped textured packets

The complete C builder rejects Y1 at/above the top or Y0 at/below the bottom
with a count-only zero store. Those exits issue no separate header-word-zero
store or continuation clear. After viewport clipping it publishes workspace+8,
then reads Y0 and Y1 and writes their signed-integer row difference. Only zero
skips emission. After the first step call it rereads count and starting V, X, U
in that order, using workspace+8 without rereading the shared cursor.

Only enabled word one enters continuation. Endpoint copies load/store XY as a
pair, then UV as a pair, before loading and publishing saved XY/UV pairs. After
the right-bound clamp it reads Y1 before Y0, publishes the continuation count,
adds it to the header and initializes the next steps. Count, starting V/X/U and
the saved cursor are then reread in order. The advanced first-emission cursor
is published; the second is deliberately not published. All nine clipped
packet sites in the three game parents now call the C builder. The previous
register/cursor adapters and fixed-displacement branch are gone.
[Builder comparison](../../tests/lisa_uv_clip/builder.py) and
[review](../../tracking/behavior/0x24e270.json)

Vertical viewport clipping updates V, U and X before Y. Ratios preserve the
original paired unsigned division, including zero/quotient-overflow faults;
differences double with 32-bit wrap before signed high-word multiplication.
The right plane has two paths: an edge crossing saves continuation and
interpolates U/V/Y, while endpoints wholly beyond it use the shared gradients
for U/V compensation. From-right saves alternate each endpoint read and store;
the final crossing captures XY and UV pairs before their stores. Required bound
and endpoint rereads remain, including the final equal numerator/span
`0x7fffffff` shortcut.
[Viewport comparison](../../tests/lisa_uv_clip/viewport.py) and
[review](../../tracking/behavior/0x24e530.json)

The endpoint clamp returns on signed X1 <= right bound. Otherwise it rereads X1
and the bound, caches their wrapped difference, then compensates U1 and V1 in
that order. Each signed product selects bits 16 through 47. V gradient is read
after the U store, and the final X store uses a fresh bound. This differs from
the viewport's wholly-outside path, which still performs its zero-distance
endpoint writes. [Clamp comparison](../../tests/lisa_uv_clip/clamp.py) and
[review](../../tracking/behavior/0x24e74b.json)

The [native fixture](../../tests/lisa_uv_clip/caller.c) checks all 84 frozen
original parent pixel planes and 21 gradient/correction words per frame. Three
additional [original full-builder controls](../../tests/lisa_uv_clip/original_direct.py)
check final endpoints, all 128 workspace words, the full 96-byte state with a
normalized cursor offset, continuation fields and count. Their row counts are
16, 32 and 16; they include a true UV clamp, from-right/top clipping and wholly
outside compensation, with signed gradient extremes. Each function-scoped
mutation fails its native pixel or exact-payload check. The pinned multiply and
logical-shift providers and production packet-loop binding remain unchanged.

Comparisons check ordered shared reads/writes, complete caller storage and the
supplied state/bounds windows, aliases, changed bounds, child-return callbacks,
random words, protection/pointer faults and division failures. Builder tests
execute unchanged original children through test-only C ABI adapters; reviewed
leaf contracts and native calls cover the C closure. Malformed long builder
paths compare prefixes through 1,536 shared accesses, with two-page state and
bounds windows. Private cursor/frame/code aliases, scratch flags/registers,
exception recovery, concurrency, exhaustive assets and general texture,
compositing, timing or whole-game fidelity are excluded.

The left and textured packet/viewport families now have C interfaces. The composited triangle parent now calls the
[C compositing span](lisa-composited-spans.md) directly and has its own
[reviewed parent contract](lisa-composited-triangle.md).
The other two parents remain hybrid because their opaque span-row interface
still contains assembly and required dispatch targets. Revisit each complete
parent with its own contract after its remaining dependencies, replaying these
pixel, gradient and payload controls.
