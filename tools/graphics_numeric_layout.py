"""Validate the contiguous read-only constants at original VA 0x47AEC8."""
import pefile

from race_localized_text import stored


ORIGINAL_VA = 0x47aec8
SIZE = 80
FIELDS = (
    ('_g_fontSpaceFactor', 0, 'font.obj'),
    ('_g_fontPixelReciprocal', 8, 'font.obj'),
    ('_g_nativeSpriteFixedScale', 16, 'graphics_sprite.obj'),
    ('_g_joystickPercentSpan', 24, 'joystick.obj'),
    ('_g_joystickAxisCenter', 32, 'joystick.obj'),
    ('_g_resourceRotationScale', 40, 'math3d.obj'),
    ('_g_math3dLightmapScale', 48, 'math3d.obj'),
    ('_g_resourceProjectCenterX', 52, 'math3d.obj'),
    ('_g_resourceProjectCenterY', 56, 'math3d.obj'),
    ('_g_resourceUvScale', 60, 'math3d.obj'),
    ('_g_resourceBakeZero', 64, 'math3d.obj'),
    ('_g_math3dUnitAndZero', 72, 'math3d.obj'),
)


def numeric_span(contents, address):
    image = pefile.PE(data=contents)
    rva = address - image.OPTIONAL_HEADER.ImageBase
    if address % 8 or any(entry.type and rva - 3 <= entry.rva < rva + SIZE
                          for block in image.DIRECTORY_ENTRY_BASERELOC for entry in block.entries):
        raise ValueError('Unexpected numeric span alignment or relocation')
    return stored(image, address, SIZE, b'.rdata')


def verify_linked(original, linked, symbols):
    start = symbols['_g_fontSpaceFactor']['address']
    for name, offset, owner in FIELDS:
        symbol = symbols[name]
        if symbol['function'] or symbol['owner'] != owner or symbol['address'] != start + offset:
            raise ValueError('Incorrect numeric field placement: ' + name)
    if numeric_span(original, ORIGINAL_VA) != numeric_span(linked, start):
        raise ValueError('Linked font, sprite, joystick or graphics constants differ')
    return dict(original_va=ORIGINAL_VA, linked_va=start, verified_bytes=SIZE,
                verified_fields=len(FIELDS))
