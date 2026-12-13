# Menu background and file mode at the start of writable data

The authenticated Windows image has eleven CRT pointer slots at RVA 0x7c000.
The first menu-owned storage starts at section offset 0x30. In Menu_InitBackground
(VA 0x401000), the store at 0x40104f clears the node head at 0x47c030.
The store at 0x401064 gives the tail the address of the head. The next two
pushes pass 0x47c040 ("rb") and 0x47c034 ("MenuBkg.dat") to fopen.
Menu_ClearBackgroundNodes at 0x4010f0 reads and clears the same head and
resets the tail. File_ReadAt and File_LoadToMemory share the mode at 0x47c040.
Menu_ClearItemGroups at 0x401850 uses the group list at 0x47c044 and
count at 0x47c048. All three pointer/count slots initially contain zero.

The source represents the adjacent head and filename as a layout-checked
aggregate. A complete VC4.2 menu translation unit with separate definitions
aligned the twelve-byte filename to eight bytes and left an extra four-byte
gap. The aggregate preserves its observed four-byte displacement. The named
subsections order this storage, the shared file mode and the group variables
after the CRT slots. These are reconstruction choices. The linked section's
base address depends on the remaining read-only data layout.

Adding the menu storage renumbers five VC4.2 numeric labels in menu.obj.
The complete consumers retain the same raw instructions and relocation
positions. The table records the original instruction that identifies each
readonly cell. Menu_GetDeltaTime uses immediates for the 0.01 return value;
the page-frame FADD identifies the shared 0.01 cell independently.

| Old label | Current label | Original instruction VA | Original data VA |
| --- | --- | --- | --- |
| $T28655 | $T28658 | 0x4043a5 | 0x479140 |
| $T28656 | $T28659 | 0x40abbf | 0x479200 |
| $T28657 | $T28660 | 0x403e40 | 0x479128 |
| $T28892 | $T28895 | 0x40c524 | 0x479278 |
| $T28893 | $T28896 | 0x40c564 | 0x479280 |

## Background initializer at RVA 0x1000

The automatic remap array holds eight byte pairs and a single zero key.
The VC4.2 signed byte initializer emits the original signed immediate for
0xbd, and the indexed key is explicitly converted to an unsigned byte.
The store at VA 0x40104b sets the sole terminator, with no second zero store.
After calloc, VA 0x401095 publishes EAX to the volatile background pointer.
VA 0x4010a2 pushes the same EAX to fread. Keeping the allocation result local
preserves that original access order. Against all 233 original bytes, the
complete menu translation unit now matches after resolving its references.
