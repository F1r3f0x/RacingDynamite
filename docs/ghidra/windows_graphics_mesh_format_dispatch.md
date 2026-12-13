# Mesh filename and format dispatch

The authenticated filename loader spans RVA `0x61a90..0x61b93`. Its one
direct format-dispatch call is at VA `0x461b47`. Ghidra reports no incoming
direct calls to the filename entry. The 448-byte format dispatcher at
RVA `0x61ba0` includes its native five-entry switch table.

The filename loader reserves 64 bytes for the file pointer and three
five-DWORD records. It calls the real file-buffer loader with the empty
string at VA `0x47dab0`. Original data pointers elsewhere also use this
empty string. The four writable NUL-terminated extensions, each four bytes,
start at VA `0x4bad00` in l3d, 3ds, tmp, geo order. Four calls to _strcmpi
test them in reverse order. The scan examines at most 512 bytes and retains
the offset after the last dot. If no dot occurs it uses the previously
unwritten first count DWORD. A failed file open can leave the file pointer
unwritten. The original cleanup still reads it.

The filename C trial produced 268 bytes and reserved 88 stack bytes. Its
different input and count slots changed which caller-stack contents were
used on failure. The inline assembly exception restores the 64-byte native
frame, input lifetime and hidden five-word result. VC4.2 emits a shorter
initial stack-address LEA in the 259-byte contribution.

The format dispatcher initializes local list and count records. Formats 1,
3, 4 and 5 select the text, legacy binary, 3DS and chunk readers. The unused
table entry for format 2 takes the default return. The text and 3DS cdecl
calls place both trailing transform arguments on the stack even though
those callees ignore them. Each selected case calls the secondary-resource
transform and copies its five-word result to the hidden return pointer.
A C implementation with one shared transform and return emitted 272 bytes.
Separate returns in the four cases reproduce all 448 bytes after verified
relocations, including the switch entry targeting the default block.
