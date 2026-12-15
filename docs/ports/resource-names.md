# Windows resource names and secondary slots

The complete implementations live in [graphics_resources.c](../../decomp/src/graphics_resources.c).

- Secondary cleanup remembers the starting slot while it searches for a free
  cursor. On growth it copies and zeros a replacement allocation, leaves the old
  table installed and increases the recorded capacity by 1,000. It then frees the
  starting slot and reloads the old root before clearing that slot.
  [Original control flow](../ghidra/windows_primitive_replacement_control.md)
- Stem selection stops measuring a query at a dot, a NUL or 256 bytes. An empty
  stem uses the default descriptor. A nonempty stem uses exact, case-sensitive
  matching and copies every matching slot in order. An earlier descriptor copy
  can affect subsequent searches through the live table.
  [Original selection evidence](../ghidra/windows_resource_named_selection.md)
- The formatter samples the incoming scratch word four bytes below its entry
  stack pointer, after loading the primitive records root and before fetching the
  slot. The slot still gets fetched when the word is zero. For a nonzero gate,
  each component reads its name at the current output position, including prior
  dots. Separators and the final terminator can extend beyond the 255-byte
  character-copy limit.
  [Original formatter evidence](../ghidra/windows_resource_manager.md)

## Verification

The [scope tests](../../tests/resource_names/) compare authenticated original
instructions with complete VC4.2 C owners. They track ordered table and scratch
accesses, callback arguments, output bytes, fault addresses, preserved registers
and cdecl returns. The gate is supplied as incoming stack bits. The harness also
changes that word after the slot read to check that the formatter sampled it
earlier. The [behavior records](../../tracking/behavior/) identify the retained
results for RVAs `0x5f950`, `0x60be0` and `0x607d0`.

The native fixture exercises real allocation and descriptor copying and calls the
formatter with both zero and nonzero seeded scratch words. Each replay rejects a
function-scoped mutation. The gate's position relies on the pinned compiler and
is checked on every replay. Arbitrary caller stack contents, faulting instruction
addresses and private saved-register layout are outside this review. Earlier
caller searches located no direct stock entry edges for these three functions,
so the native fixture covers the entry points with controlled state.
