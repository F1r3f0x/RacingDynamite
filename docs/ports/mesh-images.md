# Windows mesh image registration

The two [image loaders](../../decomp/src/graphics_resources.c) create a temporary sprite and a named primitive. The formats use different offsets and dimension rules. The [original instruction analysis](../ghidra/windows_file_image_loaders.md) records both file layouts and their callers.

## Legacy binary mesh

[The legacy loader](../../tracking/behavior/0x63250.json) reads width at offsets 6 and 7 and height at 8 and 9. Both bytes are signed independently. For example, low byte 255 and high byte 1 give 255. A high byte of zero with the same low byte gives −1. The row stride is the width, and pixels begin at offset `0x34E`. The [native binary mesh fixture](../../tests/mesh_images/legacy.c) links one face to a synthetic image and checks the registered pixels, texture packet and returned ID lists. The filename suffix in the fixture is arbitrary.

The legacy loader ignores the file read result and still attempts to read the buffer. The [differential tests](../../tests/mesh_images/contract.py) separate a zero result with a valid pointer from an untouched output slot on a zero-filled emulated stack. An actual missing file can leave an indeterminate pointer. The test does not predict a particular fault address on a real stack.

## Indexed TGA

For a material filename in a `0xA300` chunk, the [mesh reader](../../decomp/src/graphics_mesh_reader.c) rewrites the three characters after the dot to `TGA`. The [TGA loader](../../tracking/behavior/0x633a0.json) returns zero on a zero file result. It requires a color-map flag of one and a pixel depth of eight. It does not check the image type. Dimensions are unsigned little-endian words at offsets 12 and 14. The pixel offset is 18 plus the ID length plus the color map's bit count divided by eight, rounded down.

The loader caches the ID length and palette dimensions before constructing the descriptors. It reads the image dimensions from the current buffer afterward. A controlled replacement of the buffer pointer during construction exposed stale width and height in the previous C version. The comparison establishes reload order under that intervention. It does not show that the game normally replaces the pointer. The [native material test](../../tests/mesh_images/tga.c) checks the rewritten name, both rows of an image with a two-byte ID and two 24-bit palette entries, and both IDs.

## Publication and limits

Each loader registers the sprite, releases its temporary descriptor and file buffer, and requests a 16-byte parameter packet. Its words are 12, 1, the image ID and zero. After registering the named primitive, the loader releases its temporary fields and frees the current packet pointer. The named ID is appended before the image ID. The TGA path skips both appends if the list pointer is null. The legacy path attempts both unconditionally. Neither checks the count pointer separately.

The emulated cases control file, heap and registration services, use the original ID append routine and record accesses and faults. Both native callers use the linked heap and real file reads. Moving the pixel start one byte forward fails both tests. The fixtures exclude arbitrary malformed files, general allocator behavior, full mesh rendering and error recovery.
