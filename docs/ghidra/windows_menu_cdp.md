# Windows CDP delta frame decoder

The authoritative standard Windows `IGN_WIN.EXE` has SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
and image base VA `0x00400000`. Local Ghidra identity and original instructions
are retained in `build/workflow/resume-20261103-cdp-identity1.json` and
`build/workflow/resume-20261103-cdp-disassembly1.json`.

## Boundary and ownership

`Cdp_DecompressRLE` starts at RVA `0x99ABC` / VA `0x00499ABC`.
Its 217-byte contiguous body ends at RET VA `0x00499B94`; body SHA256 is
`289cb4298058ba41dbf0b927496ffb4832d4652985bc0fffed7f6908547402e7`.
The body is file-backed `.data`, whose PE flags lack execute permission. This
is an observed original call target, not data guessed to be code: the existing
48-byte `Menu_CdpDecodeFrame` at RVA `0x12610` loads its stream into EAX and
calls VA `0x00499ABC` at VA `0x0041262F`. Ghidra independently reports that
xref (`resume-20261103-cdp-xrefs1.json`). Both returns and all opcode handlers
are within the 217-byte extent. The following 256-DWORD dispatch table starts
at VA `0x00499B95`; its last byte precedes saved-stream storage VA `0x00499F95`.
The table and storage are not counted as instructions. The old Ghidra completion
comment is not validation evidence. This entry was absent from the FPO inventory.

Menu owns this decoder and its sole saved-stream pointer, as the child of its
existing packed 34-byte CDP stream wrapper. Original source filename is unknown.
Input is EAX, result is EAX, stack arguments are absent. PUSHAD/POPAD preserve
EBX, ECX, EDX, ESI, EDI and EBP. The provisional GCC implementation requires
`regparm(1)`, `no_caller_saved_registers` and function-local
`target("general-regs-only")`; this is a tested C ABI binding, not original
compiler or instruction equivalence. No handwritten assembly is used.

## Recovered behavior

Opcodes 0..245 write themselves; 246 escapes one literal byte; 247..250 skip
2..5 destination bytes; 251 skips an unsigned byte count; 252 skips an unsigned
WORD count. Opcode 253 reads one WORD containing byte count and color; 254 reads
a WORD count followed by color. Both write before decrementing, so counts zero
produce 256 and 65536 bytes respectively. Opcode 255 ends the frame. No buffer
length checks, clipping, malformed-stream recovery or allocation are added.

At entry the global stream pointer is stored, then source at +30 and destination
at +4 are loaded. At termination the saved global is reloaded, the source cursor
is published, and the WORD frame counter at +20 increments with wrapping. The
WORD frame total at +8 is loaded before the counter is reread. On equality the
cursor resets from +26 and counter becomes zero; return is zero unless the WORD
loop flag at +10 equals exactly one. Otherwise return is one. Output aliasing
stream fields and the reloaded global must not be replaced with cached state.

## Validation status

Original-only opcode execution passed 263 cases. The isolated C candidate3
passed 293 original/C pairs: 263 opcode cases, 24 loop/wrap combinations and six
output/stream-header aliases, comparing full fixture memory, ordered accesses,
return value, stack and all six preserved registers. Candidate1 declaration
failure and candidate2 reordered frame-count read failure remain retained.
A volatile frame-count local preserves the original read order. Evidence lives
under `build/workflow/cdp-candidate3`, with an integrity manifest.

The registered production contract `tools/verify_menu_cdp.py --record` now
compiles the complete menu module with actual scene bindings and passes 302
pairs: the 293 component cases plus nine actual wrapper-to-decoder cases,
including closed streams and final-frame return propagation. It authenticates
the original body, all 256 dispatch entries and the direct call bytes. The saved
stream has one production owner; both former decoder fixture definitions were
removed. Compilation and emulation records are separate from native evidence.
Full completion, fidelity/export gates and commit are still required.
No installed CDP assets were found in the inspected asset paths. This does not
certify native CDP playback, interactive menus or a playable reconstructed game.
Mutable dispatch-table/code corruption, arbitrary unmapped aliases and complete
CPU flag equality are not certified by the isolated cases.
