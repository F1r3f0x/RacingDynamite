# Sprite creation on Windows

`Gfx_CreateSpriteDescriptor` (RVA `0x61210`) makes a new sprite with its own name and pixels. The [shallow descriptor copy](resource-lookup.md) follows a different path. Both start with 16 forward word transfers. [Production C](../../decomp/src/graphics_resources.c) · [Original constructor instructions](../ghidra/windows_gfx_sprite_creation_matching.md)

## Selecting the source

An ID inside the signed capacity range triggers a table lookup, including ID zero. A null entry changes the index to zero. The constructor reloads both the table pointer and the selected slot before choosing the default for index zero. Even ID zero can fault on a null table with positive capacity. The second lookup of a live ID can also yield a null pointer that goes unchecked. The negative and out-of-range paths read a discarded stack word before using the default. [Constructor review](../../tracking/behavior/0x61210.json)

## Name and pixel ownership

`Gfx_CopyAllocatedString` (RVA `0x60480`) writes a null pointer for a null name. An empty string gets a one-byte allocation. For other strings the scan includes the terminator in the requested size. The helper publishes the new pointer before copying the captured number of bytes. If the pointer store overlaps the source, the copy sees the changed bytes. Forward overlap can even remove the terminator. The original preserves the incoming EAX on the null path. The pinned compiler's bare return produces warning C4033 and retains that value in the tested calls. [String review](../../tracking/behavior/0x60480.json)

After publishing the owned name in word 6, the constructor requests the low 32 bits of height times width in bytes. It reads the width again for the new stride after allocation. It publishes the pixel address and stride before copying. Only when copying returns does the constructor reread the pixel address to set ownership word 7. Allocation failures can therefore leave a partially updated descriptor.

`Gfx_CopySpriteDescriptorPixels` (RVA `0x612A0`) captures both pixel addresses before reading the source height. Only the source dimensions govern copying. Each byte moves forward and each store precedes the next width test. Changes to the dimensions or strides can affect later reads. A changed address field does not replace a cached row address. The return register retains the source descriptor. [Pixel review](../../tracking/behavior/0x612a0.json)

## Coverage

[Direct and caller fixtures](../../tests/sprite_creation/contract.py) compare the original and each C replacement on identical inputs. The fixtures check ordered reads and writes, selected fault prefixes, cdecl preservation and the results of changing storage between reads. They substitute deterministic CRT allocation replies. The [native wrapper](../../tests/sprite_creation/caller.c) creates and frees both live and default sprites using the real heap. Its controls corrupt a name byte, use the wrong source stride or discard the owned pixel address.

The evidence is specific to the pinned 32-bit compiler. It excludes exception resumption, arbitrary simultaneous changes, scans covering the entire address space, the separate packing caller and screen output.
