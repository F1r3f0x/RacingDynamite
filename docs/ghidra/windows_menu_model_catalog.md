# Race menu model catalog

At VA 0x63c5c0 the original has a single loader-zero pointer. Lisa_InitSpatialGrid
writes its allocated slots pointer at operand RVA 0x46d0a and reads it back
at 0x46d1b. The two menu scans in Menu_AddItemGroup read that same cell at
operand RVAs 0x1cc1 and 0x1dd0. These are all four HIGHLOW references in the
authenticated executable. The mesh pointer and filter value use object offsets
4 and 8. Both loops terminate at the -1 sentinel or after 100,000 entries.

On the startup-table build, choosing a vehicle with the original disc assets
reached a null read at linked VA 0x401be8. The preceding instruction loaded a
private menu pointer which remained zero after LISA initialized its own slot
array. All 792 instruction bytes in the complete rebuilt menu function remain
the same across this fix. Its two DIR32 references now name the existing
LISA-owned loader-zero symbol. The original menu function spans 1,078 bytes
and its relocation-aware comparison remains different.
