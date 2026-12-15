# Results text and platform messages

The race results helpers (RVA 0x3c3c0), results UI (0x38a60), CD prompt
(0x182d0) and host-event handler (0x17d20) consume writable text from a single
run of tables following the loading labels. Each table has six languages.
At VA 0x495be8 there are three 50-byte messages per language. The former
750-byte backing omitted the French row at 0x495ed6. Its three strings are
"%s A QUITTE LA PARTIE", "LE CLIENT A QUITTE LA PARTIE" and
"LE CLIENT REDEMARRE LA PARTIE". The spelling and use of CLIENT are original.
The two CD messages each have a 50-byte cell per language. All of these
strings share the native game encoding, including its unusual glyph bytes.

The original host handler uses a single quitting-player index read through
its flag test and player-name lookup. After the notification it reloads that
index separately for both racer writes, the host test and final flag store.
The original multiplies the language index by 150. The three indexed address
operands at RVAs 0x17d50, 0x17d91 and 0x17e00 select offsets 50, 100 and 0.
Pinned whole-platform compiler trials compare the original default processor
candidate and /G5. The /G5 candidate recovers the register comparisons,
Pentium scheduling and original stack saves used by this routine.

The 366-byte host handler still differs in six operand bytes in its player-name
lookup. VC++ 4.2 assigns ECX and EDX in the opposite order. The original and
rebuilt code both scale the same player index by 76 and use name offset 60.

[The qualified C prompt](windows_game_process_cd_prompt.md#reviewed-windows-behavior) preserves live reads and loading flag publication. The following records describe the earlier byte-matching trial.

The original CD prompt at RVA 0x182d0 uses a 56-byte local frame and saves EDI. It
formats each localized line directly, reads the current language, dimensions
and font again between draws, resets alignment, and updates the loading flag
on the Escape path. C trials varying buffer size and coordinate temporaries
generated 544 or 549 bytes and spilled x87 values across integer conversion.
The native implementation expresses the three draws with symbolic operands,
direct signed FILD and calls to the CRT conversion helper. Its full 496-byte
extent agrees after relocation resolution. The original relocated operands
at RVAs 0x18320, 0x18332 and 0x18379 select the three consecutive binary64
values at VA 0x479800. RVA 0x183f1 identifies the native stage word at VA
0x493734. The PUSH operand at 0x18441 selects the eight bytes of "LOADING"
including NUL at VA 0x47d814. Subtracting the existing padded menu storage
field offset 0xd814 gives the arithmetic base 0x470000. This correspondence
describes that operand's addend. The linked storage still uses its own .mntxt
section and absolute executable layout remains unresolved.

The production link measures 21 consecutive tables spanning 10,012 bytes from
VA 0x494ae0 through 0x4971fb in the original. The check verifies the map owner
of each table, all inter-table offsets, writable file-backed bytes and original
relocated consumer operands. Results UI and helper ownership follows the named
object next to each table in tools/race_localized_text.py.

The shared declaration changes VC++ private menu constant names. Comparing
unchanged raw COFF bodies and relocation sites identifies the current names
$T28629..31 and $T28855..56. Menu_DrawNotifications +0x27 points to VA
0x479140, Menu_GetDeltaTime +0x3d and +0x4b retain VAs 0x479200 and
0x479128, and Menu_FormatLapTime +0x06 and +0x46 retain VAs 0x479278 and
0x479280. The dispatch literal validator retains its original values.
