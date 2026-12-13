# Windows race loading-screen presentation

The authenticated RVA `0x18650` body has 1,027 bytes and SHA-256
`cabd279c10dcc379b2c3d4af719f21ec8ce7d3367b4b17f6435db3e23fb6bc4e`.
It copies the track PIC into the low-resolution framebuffer, draws the border,
composes track and loading labels using the palette lookup, and presents the
initial progress screen. The localized track table consists of six identical
sets of seven 15-byte strings at VA `0x00494AE0`.

The medium-font ID at VA `0x00552FD4` is the second member of the resource
initializer's eight-entry font array, not a separate variable. The loading
screen and existing race consumers use that shared backing.

The component comparison executes the original and compiled bodies with real
pixel-copy, scratch-clear and palette-composition loops. Graphics and font
calls are modeled; cases cover all language and track combinations, a full
320-by-200 surface, and zero or negative dimensions. It checks the ordered
calls, resulting buffers, font identity and callee-saved registers. Arbitrary
overflow, invalid pointers and unbounded strings remain outside that coverage.

In a separate isolated native diagnostic, a production fixture with 40
nonreturning traps used original disc assets, passed through this loading
screen and stopped at the next missing child, RVA `0x19A90`. The fixture does
not establish complete native races or a playable executable.
