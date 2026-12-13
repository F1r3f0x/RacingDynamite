# Native buffered stream positions and buffer lifecycle

Authenticated Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline f28a3a7:224 relocation-aware matches,402 different,1 blocked among627
reconstructed functions, with30 complete production units compiling.

Owner crt_stdio, existing complete decomp/src/crt_stdio.c and its established
FILE32/low-IO8 layouts. Targets ftell RVA69de0/431 bytes and semantic Crt_Tell64
RVA724d0/476 bytes. Original filenames/TU boundaries are unknown; authenticated
FPO extents and hashes are retained. Module ownership and both entries were
preflighted. Read-only Ghidra identity precedes disassembly/xrefs in
build/crt-tell-ghidra.json; complete authenticated PE instructions are in
build/crt-tell-original.txt and inventoried direct callers in
build/crt-tell-callers.json. Callers include File_GetStreamSize and fseek for
the32-bit entry, and the reconstructed buffered64-bit seek for Crt_Tell64.

Both cache the file descriptor, clamp a negative FILE count to zero, and call
the corresponding descriptor seek with zero offset and origin1. Any negative
signed position returns-1 (not just a result equal to-1). Without buffer bits
108h they subtract the live signed count. Otherwise they retain raw pointer
minus base, plus a separate adjusted offset that counts preceding LF bytes
when descriptor flag80h is set. Without read/write bits3 and without update
bit80h, they set errno22 and return-1. A zero physical position returns that
adjusted offset immediately. The64-bit return zero-extends the32-bit adjusted
offset; native arithmetic is retained through explicit unsigned intermediates.

A read-mode stream with zero unread count resets the adjusted offset to zero.
Otherwise raw pointer offset plus unread count determines the buffer extent.
In text mode the routines probe EOF through a descriptor seek. If the result
equals the saved position, they count LF bytes over the complete original
buffer extent and add one for FILE flag2000h. The scan endpoint is fixed before
incrementing the physical byte count. If EOF differs (including a failed probe),
they seek back to the saved position without checking success. The buffer size
is512 when the unsigned extent is at most512 and flag8 is set without flag400h;
otherwise it is the live _bufsiz. Descriptor flag4 adds one. They subtract that
extent from the saved position and finally add the adjusted offset. A failed
restore, descriptor EOF clearing, errno changes and other seek side effects are
not rolled back. No new bounds, null, error or newline-normalization guards are
introduced; data and flags are read in their observed phases.

The underlying _lseek/Crt_SeekFile64 bodies are source-built matches from the
previous batch. The explicit _ftell and _Crt_Tell64 correspondences are removed
only after checking they equal the authenticated new source entry addresses.
Source definitions establish those same symbols; no comparison policy changes.

## Buffer lifecycle extension

The same FILE owner is extended with _getbuf RVA70e40/75 bytes and _ftbuf
RVA6d150/73 bytes. Both entries and complete source/header were preflighted.
Authenticated instructions/callers are retained in build/crt-buffer-lifecycle-*
and read-only Ghidra identity/disassembly/xrefs in
build/crt-buffer-lifecycle-ghidra.json.

_getbuf increments the DWORD at VA4bb3f0 before every malloc4096 attempt. All
four original file-backed bytes are zero. This separately bound word directly
follows the established20-record _iob extent; it does not overlap that array.
The semantic name g_crtBufferRequests describes the unconditional increment,
including failure, without claiming the original symbol or concurrency policy.
A successful allocation sets flag8 and size4096. Failure sets flag4, points
_base at the existing FILE _charbuf offset20 and sets size2 (despite the field's
4-byte capacity). Both paths copy _base to _ptr and zero _cnt. Repeated requests
do not free any previous base or clear existing flag bits; no guard is added.

_ftbuf tests flag1000h and ignores the internal flush status. With a nonzero
mode it then clears mask1100h, sets size0, and clears _ptr then _base. With a
zero mode it only flushes. It does not free storage or clear _cnt itself.
The established Crt_FlushBuffer supplies its original pointer/count side
effects. No additional cleanup, status translation or null FILE check is added.

## Focused results and unresolved tell code generation

The complete25-function crt_stdio unit compiles and compares with18 matches
and7 differences. All16 HEAD matches are preserved. _getbuf and _ftbuf now
match their full75/73-byte extents with verified references, adding148 matching
code bytes. Their ordered FILE transitions use volatile views solely to retain
observed accesses, without asserting concurrency guarantees. The initial malloc
store/test uses its native ordinary access and result reuse; later fallback,
base readback, pointer/count reset and temporary cleanup writes retain the
original order. A volatile re-test added an extra memory read; a separate
allocation local allowed the stream load to move after malloc and removed its
saved register. Neither variant is adopted. No assembly or compiler switch is
used. The counter's four initialized COFF bytes independently agree with the
original file-backed zero and occupy writable non-executable data; its width
is asserted. Original global placement in a final linked image remains open.

Both tell bodies remain different:425 versus431 bytes for ftell and475 versus
476 for Crt_Tell64. The32-bit candidate computes more of its first descriptor
lookup in registers; the original spills both decode temporaries. Stream and
position register assignments, comparison orientation and epilogue scheduling
also differ. The64-bit candidate reuses the raw-offset register with ADD for
the unread extent; the original uses LEA into a separate accumulator, alongside
other register/comparison differences. No padding or truncated region is used.

Pointer declaration/load order, direct-field versus cached flags, signed versus
unsigned raw-offset temporaries, explicit descriptor decode and phase-local
scan scopes were inspected. Direct-field recomputation produced424/471-byte
variants and did not improve comparison. The retained source caches the raw
32-bit difference, uses unsigned modular arithmetic at the native arithmetic
boundaries, and keeps LF scan endpoints fixed. The original four direct tell
caller sites and five buffer-lifecycle caller sites are retained in the scans.
These are complete source-built bodies with known instruction differences,
not established function matches or evidence of executable equality.

The open/parser body, remaining stdio differences (including the error
translator), LISA code-region mapping, complete production linking and original
executable layout remain unfinished. All current matches require full workflow
completion and the independent staged gate before commit.

## Superseding tell/error schedule evidence

windows_crt_tell_error_schedules.md records the accepted coupled complete-unit
schedules, preserved existing matches, retained C getter limitation and fresh
comparison/execution scope. Historical rejected results above remain retained.
