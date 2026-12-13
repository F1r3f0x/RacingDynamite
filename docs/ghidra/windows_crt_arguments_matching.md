# Windows process argument construction

Authenticated target SHA256: 7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original source filename unknown. The complete new `crt_arguments` owner contains
`_setargv` (RVA6e620,155 bytes, SHA256
6dc59c11f07e1fbad21829757265bcae6e524ba0d6e95a77f0d70ff9bd11adf0)
and `parse_cmdline` (RVA6e6c0,466 bytes, SHA256
8728204f915af3ec158b2114b4998ca5d5c8da9160e13986ed1409126bd1fe03).
Both established extents are complete FPO records. No assembly or instruction
blob is used. Evidence: authenticated Ghidra get_program_info, function metadata,
full disassembly, decompile and xrefs in ignored
`build/crt-argv-entry-ghidra.json` and `build/crt-argv-parser-ghidra.json`.

## Call chain and storage

CRT_Entry calls46e620 at469a01. The initializer calls parse_cmdline at46e65d
and46e69d, malloc469400 at46e671 and _amsg_exit469af0 at46e681.
The parser has only these two direct callers. GetModuleFileNameA is called
through IAT64c37c at46e632, with NULL module, buffer525c40 and size260.
The initializer stores that buffer in the program-name slot4bb0e8 at46e63d;
reads the already-owned startup command pointer64bf74 at46e638/46e648;
and publishes argv4bb0d0 at46e6aa and argc4bb0cc at46e6b1.
These operands establish the new global correspondences. The executable path
buffer has the actual API-supplied260-byte writable extent. The parser directly
indexes the existing257-byte multibyte table4bbf58 with byte+1, testing bit4;
for example46e709/46e74d/46e832/46e853. No duplicate table is introduced.
The source C name `_setargv` supplies COFF `__setargv`; the former external-only
alias is removed when the inventory is normalized to that actual C name.

## Preserved behavior

Count includes the final NULL argv pointer, whereas published argc subtracts1.
Allocation combines count*4 and string bytes using original32-bit wraparound.
There is no overflow check, zero-initialization, return-value check on the module
filename API, or recovery after _amsg_exit returns. The original returns argc in
EAX after publication, rather than a conventional success status.

argv[0] uses a separate quoted/unquoted scanner. The unquoted scanner copies the
space/tab delimiter and replaces it with zero; at NUL it steps the input back.
The quoted scanner increments the byte count for a lead byte even in the count
pass, but advances over the lead byte inside the non-NULL output branch only
(46e756..46e762). This asymmetry is intentional in the reconstruction. Remaining
arguments preserve backslash parity, doubled quote consumption and quote-state
toggling, byte-count updates, lead/trail copying and the final NULL pointer.
No contemporary command-line API or host parser replaces this code.

Byte differences and native acceptance remain unfinished until measured with
fresh complete production objects. A relocation-aware function result does not
establish a linked executable or its layout.

## Focused results and execution limits

The complete owner compiles with the pinned default VC4.2 profile. Focused build
`81cb042daae64ea3a37a2da279660635` yields a155-byte relocation-aware match for
_setargv and a475-byte parser, versus466 original bytes. The latter remains
different; neither compiler output nor original ranges are trimmed. Reversing
the program-name branch layout and expressing the distinct count/copy increments
did not improve the parser extent. Register allocation/control-flow layout remain
unrecovered. No original code bytes enter the source.

The current complete object (SHA256
8fbf0fe1512a2d8967a8d00c7e3563e63a4a12d508df2f69ec920abebccaca29) was exercised
against the authenticated original parser with Unicorn:19,220 cases and210,220
checks. The saved probe/result under `build/crt-arguments-emulated/` compares
all4096 output bytes, including counts, vector pointers, strings and guards;
input immutability; read-fault outcomes; nonvolatile registers, stack and DF.
It covers both passes, SBCS and two mutable DBCS lead-byte classes, exhaustive
length0..4 strings from seven quote/slash/space/tab/ASCII/high-byte values,
2000 seeded random strings and explicit quoted lead-byte examples. Input is
read-only, with selected strings ending at an unmapped page. Source execution
uses its actual four table relocations. Original instructions are used only as
a differential execution oracle, never linked or copied into production output.

A native complete-object probe at
`build/crt-arguments-native/abd04bc6e1f04d6aa55d660ca918beb2` failed to link:
the complete argument and multibyte objects require _amsg_exit, malloc, the
startup command pointer and character classification. Their real transitive
startup closure still reaches missing runtime/game definitions. No substitute
helpers, storage stubs, default CRT, unresolved-link execution or partial-TU
build was introduced. The emulated parser checks do not establish native API,
heap, allocation-failure, initializer, whole startup or game acceptance. Native
validation remains unfinished alongside the parser byte difference and final
production link/layout.

Later full schedule matching and fresh component evidence: [windows_crt_arguments_schedule_matching.md](windows_crt_arguments_schedule_matching.md). The historical results above are retained.
