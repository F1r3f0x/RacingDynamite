# Memory, file and small-math matching evidence

Authenticated target: IGN_WIN.EXE SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782,
image base VA 0x400000. Local Ghidra get_program_info confirmed identity
before instruction/caller inspection. Undefined functions were checked in
original PE disassembly, not inferred from failed decompiler requests.

## Memory-owned references

The 35-byte Mem_InitPools at RVA 0x5AD50 loads EDI=0x63C6A0 at
VA 0x45AD53, clears 256 DWORD roots with REP STOSD at 0x45AD5D,
pushes default-name VA 0x491F6C at 0x45AD5F and calls Mem_CreatePool
VA 0x45AD80 at 0x45AD64. Authenticated file bytes at VA 0x491F6C
are DEFAULT followed by NUL. The root-table operand and shared name
therefore correspond to _g_memPools and _g_memDefaultPoolName.
Existing windows_mem_pools.md, windows_mem_alloc.md and windows_mem_free.md
independently establish the 256-root extent, loader-zero storage and consumers.
Ghidra xrefs identify the initializer caller at 0x45B175, Mem_Free callers
in Sound_InitAndLoadPools, Track_LoadBinaryCache, Surface_FreeSRF and the
resource loader, and shutdown caller at 0x45B1A5. DestroyPool callers
include track/ghost loading, game shutdown and Mem_ShutdownPools at 0x45B150.

Creator's call VA 0x45ADAE targets the 20-byte CRT malloc wrapper at
VA 0x469400; free calls in the pool traversal target VA 0x4693B0.
The existing memory evidence and fresh Ghidra disassembly/call xrefs at
both targets establish _malloc and _free correspondences. These are
callee addresses only; neither library routine is claimed reconstructed.

## File-owned references

The original small wrapper instructions establish these direct-call targets:

| COFF symbol | Original VA | Example original call |
| --- | --- | --- |
| _ftell | 0x469DE0 | 0x4575F8 and 0x457610 |
| _fseek | 0x469D40 | 0x457607 and 0x45761E |
| _fopen | 0x469390 | 0x45763C and 0x4576BA |
| _fclose | 0x469100 | 0x457652 and 0x4576CD |
| _remove | 0x469F90 | 0x457665 |
| _rename | 0x469FD0 | 0x45768A |
| _fwrite | 0x469B20 | 0x4575BF |

GetSize and CheckReadable push the same string VA 0x4BA794 at
0x457636 and 0x4576B4; its authenticated bytes are 72 00 (r, NUL).
Write pushes VA 0x49C9C4 at 0x457596; its bytes are 77 62 00
(wb, NUL). Complete file.obj relocations name these literals
??_C@_01LHO@r?$AA@ and ??_C@_02NGAF@wb?$AA@ respectively.
The shared literal mappings are backed by the original operand addresses,
not by searching for an arbitrary occurrence of the same text.
Existing windows_file_read_write.md, windows_file_delete.md and
windows_file_rename.md record original call arguments and callers. Fresh
Ghidra caller/instruction inspection supplements those records; missing
function definitions are not treated as decompiler evidence.

## Math-owned expression

Math_SignInt at RVA 0x46220 has a complete 30-byte extent. Its positive
and zero return paths are unchanged. The final path at VA 0x446233 is
XOR EAX,EAX; TEST ECX,ECX; SETL AL; SUB EAX,2; RET. The C expression
(val < 0) - 2 preserves the original result for every signed 32-bit input,
but the pinned candidate compiles it to 34 bytes using a branch. An explicit
negative test also produces 34 bytes; initializing a separate Boolean local
does not recover the original sequence. The original 26-byte reconstruction
is retained: this function remains different and requires further compiler
or source analysis. No assembly exception or copied instruction data is used.

Every comparison uses complete production translation units, complete COFF
sections and the original ranges. Address correspondence does not establish
CRT reconstruction, historical compiler flags, linked layout or executable
equality. All established matches must survive the full workflow gate.

## Documented assembly exception: Mem_Calloc

RVA 0x5AFB0, memory owner, complete extent67. Fresh authenticated original
inspection confirms an EBP frame, a stack-resident pointer and a source-visible
flag-preserving zeroing block. VA 0x45AFCF contains PUSHF with a 16-bit operand,
followed by PUSH EDI, CLD, load pointer, zero EAX, DWORD count from size,
REP STOSD, byte remainder from size, REP STOSB, POP EDI and 16-bit POPF at
0x45AFE9. The compiler independently saves EDI in the outer prologue.
A normal C memset does not express saving/restoring the caller's low flags,
including DF; the existing optimized C wrapper produces only49 bytes.
The C allocation/null check/return remain in C, with that original block
expressed as named VC4.2 inline assembly instructions and C local operands.
No raw instruction bytes, compiler-generated prologue, call displacement,
return or padding are embedded. PUSHF/POPF deliberately preserve the observed
16-bit form rather than substituting PUSHFD/POPFD.
Existing windows_mem_calloc.md records the original block and its frame.
Fresh Ghidra caller evidence is retained in build/mem-calloc-evidence.json.

The complete Mem_Calloc COMDAT now matches all67 original bytes after resolving
the Mem_Alloc call. This includes the compiler-generated EBP frame and both
EDI saves. Assembly operands use allocation/byte_count because ptr and size
are reserved inline-assembler tokens in this compiler. No compiler flags
were changed. The current seven other focused matches are Mem_InitPools,
Mem_ShutdownPools, File_GetStreamSize, File_GetSize, File_Delete, File_Rename
and File_CheckReadable. Mem_Free and Mem_DestroyPool have matching extent
lengths but differing instructions after reference resolution and remain
unfinished. File_Write has84 bytes but seven differing register-operand bytes;
register storage and a local size capture both retained the same allocation,
so its prior source is retained. Math_SignInt caller lookup is undefined in
Ghidra; a bounded disassembly scan of inventoried code ranges found no direct
call to VA 0x446220. This is not proof that indirect/uninventoried callers
are absent.
