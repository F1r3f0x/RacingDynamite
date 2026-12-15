# Windows race notices, viewport mirroring and menu preview reset

## Race notices

The HUD renders five notice slots and only considers slots whose active word
is exactly one. It reads elapsed ticks before the signed half-period. The
half-period doubles with 32-bit wrap before the linked x87 remainder helper
runs. A phase equal to the half-period draws. Greater or unordered phases
skip that slot. The zero-divisor cases use the original CRT path.

Broadcast notices center at half the screen width. Other notices center
within the target viewport. Vertical placement uses the first viewport's
bottom field, the actual slot number and a second read of the font layout
index. The code sets the selected font's alignment to centered before
drawing. It rereads the layout and font slots after drawing and clears the
alignment of that live font, which can differ from the font used for the
draw. The native fixture calls the production player HUD and captures the
resulting glyph draw after initializing the game rasterizer. [Original trace
and native fixture](../../tracking/behavior/0x41250.json)

## Horizontal mirroring

The routine swaps byte pixels within each row of a player viewport. It reads
the right pixel first, followed by the left. After its first store it rereads
the right bound before writing the second pixel. The original can change that
destination when pixels overlap the viewport record. The top row and player
record are captured at entry, and the live width and bottom are sampled as
the row advances. [Viewport cases and native fixture](../../tracking/behavior/0x38180.json)

## Car preview reset

The menu display callback reaches the reset after its two display rebuilds,
display initialization and palette application for event byte 6. The reset
zeros 23 DWORD slots in the incoming x86 string direction, then writes four
state words in the order 0, 0, −1 and 0. With the direction flag set,
the clear walks backward into preceding storage. The fixtures compare the
forward and backward paths and a protected destination. The differential
test also runs the authenticated display callback with controlled video and
sound calls. [Callback and reset cases](../../tracking/behavior/0xce90.json)

The HUD fixture uses controlled clip and sprite callbacks and synthetic
racer and font data. The mirroring and reset native tests invoke the
production code through fixture callers. The tests do not establish actual
fullscreen rebuilds, which game mode invokes mirroring, rendering fidelity,
or fault recovery from arbitrary corrupted frames.

[Original and candidate comparisons](../../tests/race_viewport_effects/contract.py)
