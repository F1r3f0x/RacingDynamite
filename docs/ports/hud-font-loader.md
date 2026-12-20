# HUD font loader verification

`Race_LoadHudFonts` (RVA `0x1AC40`) already has an assembly-free C implementation in
`decomp/src/race_hud_load.c`. This change verifies that existing body; it does
not convert another assembly body or claim a byte match. Its production owner
also contains the historically matched 997-byte overlay loader. The original qualification also checked its overlay sibling. Both remain in the complete production owner.

The authenticated original font body is 802 bytes (SHA-256
`a59011dd676d333f6ce11e167ee404d11b14ab782c70157220ca29b6152ffa2a`). The C body
is 801 bytes. The original and C choose different registers for the file and
length; the original also contains a NOP. These code-generation differences
remain explicit. Original track loading (`Race_LoadTrackAssets`) calls the font loader
at VA `0x41923A`, immediately before the overlay loader. The fixture checks that
original call's target directly.

The differential fixture executes each complete original and candidate body
with identical initialized data, service results and ordinary cdecl ABI inputs.
It compares all PE and fixture-arena memory, ordered externally visible writes,
service arguments and call order, termination, and stack, callee-saved and x87
control/tag state. Its ten deterministic service boundaries are sprintf, open,
filelength, allocation, fatal allocation, read, close, Font_Load, logging and
normal exit. Paths include the original doubled separator. No production
service is replaced for native testing.

All 48 cases pass; 43 detect the wrong destination. Modeled services explicitly
clobber cdecl arithmetic flags. The cases cover raw lengths and accounting wrap, allocation-side mutations,
publication before accounting, duplicate pointer publication, partial and failed
reads, ignored close errors, every font failure, and accepted zero/negative
non-minus-one font handles. Hypothetically returning exit/fatal boundaries are
model-only cases that check the original fallthrough and pointer reload. They
make no claim about the real termination services returning.

The native caller initializes real memory pools/handles and invokes the complete
C owner. It reads a generated 32-byte IGNITION.FNT and nine valid LFT version-100
headers through production CRT IO, File_LoadToMemory, Font_Load and Font_Parse.
The fonts have distinct header values/widths and all glyph offsets -1. The caller
checks loaded payload, wrapping accounting, the nine destination handle cells,
parsed font metadata and untouched handle cells. This tests real file/heap/parser
integration, but does not exercise present-glyph graphics allocation or drawing.

The negative control changes only the first publication destination from handle
slot 17 to 16 in the named function. Its first differing observable event is that
write (VA `0x528624` versus `0x528620`). It must be rejected by the differential
fixture and by the native caller with exit 42. The positive native caller must
return 0. Both control and candidate use complete production owners and pinned
VC4.2 /TC. The gate independently compares the tested positive instructions and
relocations to the fresh production object.

Excluded coverage: path overflow, faulting/unreadable or arbitrary aliased data,
concurrent state changes, actual resource exhaustion, present glyphs, display
presentation and end-to-end gameplay. The contract proves only its recorded
scope; whole-image equality and the remaining pure C work remain open.
