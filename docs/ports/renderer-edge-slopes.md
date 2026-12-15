# Windows triangle edge slopes

Both raster workspaces use the same signed slope calculation. When the
Y endpoints are equal, the routine returns `0x80010000` for a descending
X edge and `0x7fff0000` otherwise. For unequal Y it subtracts the X and Y
words with 32-bit wraparound, shifts the wrapped X numerator left by eight
bits, and divides the resulting signed numerator by the signed Y
difference. The quotient truncates toward zero. The signed overflow case
still reaches the x86 divide exception.

The original cdecl callers remove their four argument words before
using the quotient. The
[differential comparison](../../tests/raster_slope/oracle.py)
authenticates the original call sites and checks both slopes across
horizontal, wrapped, overflow and guarded argument inputs. A
[native fixture](../../tests/raster_slope/caller.c) calls both entries
and observes the divide exception. Transient scratch registers and
condition flags are outside the caller's result contract. This review
covers the slope and its calling boundary.
[Original renderer evidence](../ghidra/windows_renderer_slope_native_matching.md) ·
[Ordinary slope](../../tracking/behavior/0x5d7a0.json) ·
[Workspace A slope](../../tracking/behavior/0x5e5d0.json)
