# First source-built production-link candidate

The coordinator reconstruction resolves the last reported production external,
_Race_StepPhysicsFrame. Pinned CL10.20.6166 and LINK4.20.6164 link all119 complete code
owners, the separate complete numeric zero producer, code-free zero/SEH metadata
and eight original-DLL import libraries. The diagnostic reports zero unresolved
symbols and zero duplicates, with /NODEFAULTLIB and real CRT_Entry. No original
instruction-byte patch, substitute helper or default CRT is used by this link.
This is a source-built candidate, not completion of the original executable.

The immutable first-link facts are in
[windows_first_source_link.json](../tracking/windows_first_source_link.json),
SHA256 `80c91642c4a768b33b406498f82b608c9405aeb79e0afd911ec64ab6e42bf6b6`.
That historical link binds manifest
`build/matching/d92bf021b9834400be6d43d4127c67b8/build.json`, report
`build/production-link/e1789d48441d4861832abb61688b33b6/result.json`,
and actual compiler/librarian/linker/support hashes and commands. Candidate
`IGN_WIN_DIAGNOSTIC.EXE` has SHA256
`ca4c1b90b4068a887c26d51b7f5e30fa62ac1903089f7984e37736a50686c2ee`.
The evidence was generated before this documentation freeze; subsequent full
completion and final/actual-index link receipts bind their own current inputs.
It must not be reused as a fresh comparison or reproducibility receipt.

## Checked source-to-image components

The complete3989-byte coordinator appears at453280. Every one of its210 COFF
DIR32/REL32 references resolves through actual linker-map symbols; every resulting
instruction byte agrees with the linked PE. All21 numeric constants (168 bytes)
retain their semantic values. All651 shared-zero labels retain original relative
offsets, with adjacent160-byte initialized prefix/tail at linked base4C9280.
The mapped CRT_Entry equals the PE entry point. These checks cover those
components, not all instructions or the complete image provenance/layout.

## Measured layout and metadata gaps

| Field | Authenticated original | First candidate |
| --- | ---: | ---: |
| File bytes |915968|943104|
| Image bytes |2547712|2871296|
| Entry RVA |69950|B060|
| .text virtual bytes |490380|461994|
| .rdata virtual bytes |9632|29160|
| .data virtual bytes |1900416|2237288|
| Imports |114|113|

Image base400000, file alignment512, section alignment4096 and1-MiB stack/heap
reserves agree. Entry/order/absolute state placement, timestamps and complete
non-code metadata do not. Original STACK/code/.rsrc sections are absent; candidate
.CRT/.mntxt sections are additional. The full recorded section table preserves
raw offsets, virtual/raw extents and flags without assigning guessed purposes.
Missing original import is KERNEL32!MoveFileA; no additional DLL lookup is found.
The whole-file diagnostic reports777421 differing bytes, including size excess.
These are measured differences, not a link-layout recipe or proposed byte patches.

## Remaining requirements

The430 differing functions, LISA complete-region blocker and unreviewed inventory
remain unfinished. A later [retention investigation](windows_link_retention.md)
proved that the already matched rename caller was discarded by default LINK
reference elimination; /OPT:NOREF restores all114 imports and all1086 compiled
functions. The first-link measurements above remain historical. Recover
resource/STACK/code/other metadata from authenticated evidence, then establish original function/data
placement and full source-to-image provenance. Two clean identical builds and
native startup/menu/input/audio/race/shutdown checks remain required. This
candidate has not been executed as a game, and exact executable equality is false.
