# Second x87 domain return

The seven-byte entry at RVA 0x6D29D calls the same helper as the preceding
ten-byte entry at 0x6D293. Both calls enter RVA 0x6D359, where the original
code writes the domain status into the inherited EBP frame. The second entry
then jumps back three bytes from its own start to the FSTP ST(0) and RET at
0x6D29A. The top-domain entry exchanges the two stack values before reaching
that return. The second-domain path discards ST(0) directly. Both retain the
lower x87 values and the flags left by the helper.

The complete inverse-trig translation unit uses a one-byte-aligned second
entry for the original short jump. The production link verifies both call
destinations, the actual distance between entries and all 17 code bytes after
resolving the calls. Ghidra reads cover the entries, the helper and their
incoming references. The region and private ABI follow the
[locked CRT component evidence](windows_crt_power_dependency_boundaries.md).

## LINK debug paths

Two complete primary links with basename-only output arguments left the ASCII
bytes 61 6D 65 in the three reserved bytes of IMAGE_DEBUG_MISC. Both failed
the existing overlay check. The authenticated MISC record names
`d:\projects\ignition/Ign_win.exe`. Its NB10 record names
`d:\projects\ignition\Ign_win.pdb`. Passing those paths directly to LINK
in an isolated Wine drive reproduced both path strings and all 272 MISC bytes.
The Wine build checks the complete paths, including case and slash direction.
The linker produces the executable and PDB directly in the build directory.
The COFF companion still uses its separate diagnostic output paths. Native
Windows retains its existing output arguments. PDB age, signature, timestamps
and final executable layout still require reconstruction.

### Production LINK build time

The original COFF header and all three debug-directory records contain
`0x3405B651` (1997-08-28 17:33:05 UTC). Two complete links of the point
rasterizer reconstruction differed only in ten bytes spread across those four
fields and the NB10 signature. The locked linker ignored SOURCE_DATE_EPOCH,
warned that /timestamp was unrecognized and emitted 0xFFFFFFFF for /Brepro.

On Linux, the production link supplies the authenticated COFF time to LINK in
its private Wine prefix. The host C compiler builds a temporary clock library
for Wine. The library supplies the specified time for the realtime clocks and
passes other clock queries to the kernel. Wine services start with the host
clock. VC++ 4.2 compiles every production translation unit, and LINK writes the
EXE and PDB directly. Verification checks the COFF time against the original
and all three debug-directory times against the COFF header.

The original NB10 record and the new PDB have different histories. The
original signature is 0x338AD983 and its age is 1356. A fresh PDB takes the
link time as its signature and starts at age zero. The Windows-native link
still uses its environment's clock.


### CodeView database identity

The authenticated NB10 record stores the little-endian signature and age at
offsets 8 and 12. The matching recipe takes both from that record. An isolated
trial with the pinned MSPDB41.DLL showed that PDBOpen accepts the creation
signature, creates an empty MSF 2 database at age zero, and advances the age
on each subsequent writable open. The full nonincremental LINK invocation
also advances an existing database by one.

The VC++ 4.2 helper prepares a fresh database through PDBOpen, PDBCommit and
PDBClose. The build checks its info stream for signature 0x338AD983 and age
1355 before giving LINK a copy. LINK writes the source-built debug information
and emits the final age 1356 into both the PDB and EXE. The repeated database
operations reconstruct the recorded age. The historical build sequence and
the contents of the developer's PDB remain unknown.

The production audit checks the generated PDB identity against the executable,
then compares the signature and age with the authenticated record. Under Wine,
the existing original-path check also establishes equality of the complete
49-byte NB10 payload. The full FPO table and executable layout have separate
comparisons.
