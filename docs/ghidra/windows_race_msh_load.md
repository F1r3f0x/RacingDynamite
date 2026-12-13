# Windows race mesh file loading

The standard Windows PE has SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782` and base `0x00400000`. The cdecl void routine at RVA `0x19BD0` / VA `0x00419BD0` has 320 bytes, FPO `(320, 13, 0, 521)` and SHA-256 `5d9af046fcff87f36b7f45d7761e2ea31bafc086b43eab705d83dabbe72f2ef1`. Identity, decompilation, original instructions, caller and literals were checked in the local Ghidra workflow and binary.

The track-assets parent RVA `0x18DD0` calls this helper. It formats `LEVELS\\%s%s.MSH` from the existing track prefix and suffix, then `CARS\\CARS.MSH`; each file is opened with flag `0x8000`, its original 32-bit length passed to `Mem_Alloc`, the corresponding base pointer published, and the wrapping allocation counter updated. It calls the original fatal allocator boundary if allocation fails, repeats the pointer publication before `_read`, ignores read and close return values, and logs the failed path before exit when open fails. The resulting track pointer is the same `g_pActiveMSH` consumed by RVA `0x20090`. The parent and actual OS file composition are not reconstructed or certified by this helper alone.

The component differential contract models formatting, CRT file operations, allocation, fatal handling, logging and exit. It compares 60 original/C executions with ordered calls, return-dependent failure paths, allocation state and repeated pointer writes. In 36 successful cases it then executes the real model-group root against the loaded shared MSH pointer, with its group children still modeled. Aliasing and fault identity, unbounded path overflow, actual filesystem and whole-game execution require separate evidence.

## Writable format strings and allocation accounting

The CALL at VA 41917F in the 1,156-byte track asset loader enters this
320-byte routine. Its first sprintf pushes 498BA4 at 419BE3. The second
pushes 498B98 at 419C7B. These are adjacent strings in writable .data.
The 28-byte aggregate contains the car format and its zero alignment byte
followed by the complete track format. The race owner supplies both fields
and the compiler emits their two addresses as one symbol plus offsets 12
and 0. The existing car-directory and read-error correspondences are reused.

At both allocation sites the original adds the file size directly to the
memory counter before testing EAX. The 336-byte complete-unit C version
splits each update into a load and store with the test between them.
An empty VC4.2 assembly block at each C sequencing boundary makes the
compiler emit the single memory ADD. The barriers emit no instructions.
The full object comparison still checks register selection, instruction
order and all relocations. C declaration, register and lifetime trials
retain EDI for the file handle and ESI for length. The original uses ESI
and EDI respectively. This loader remains unfinished.

## Writable asset directories

The authenticated .data span at VA 494A30 contains two 32-byte records.
The first holds the CARS directory prefix and the second holds the FONTS
prefix. Each includes a trailing backslash and zero padding. Eleven
nine-byte car-name records immediately follow at VA 494A70.

HIGHLOW operand RVAs 19C77, 19D97, 1A5C3, 1FBBB and 1FC0E select
the first prefix. The HUD loader selects the second at 1AC4A, 1ACE2,
1AD29, 1AD70, 1ADB7, 1ADFE, 1AE45, 1AE8C, 1AED3 and 1AF1A.
The sound loader also references the car names at 1FBB5 and 1FC08.
The three translation units use views of the same writable storage.
