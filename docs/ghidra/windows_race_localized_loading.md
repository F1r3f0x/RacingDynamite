# Race text and loading progress

Race owns the loading screen (RVA 0x18650), progress update (0x18a60), pause
menu (0x383b0) and confirmation dialog (0x38880). The authenticated image
contains six rows of seven 15-byte track names from VA 0x494ae0. The sixth
row starts at 0x494ced. The progress and loading-screen routines both select
30-byte labels from 0x4953b8. The French label at 0x49544e is CHARGEMENT.
The loading-screen operand at RVA 0x187a4 identifies the track table base.

The pause grid at VA 0x494d58 has six rows of seven 30-byte cells. Quit and
restart prompts occupy six 30-byte cells each at 0x495248 and 0x495300.
The confirmation dialog has separate references to each base for measurement
and drawing. The production linker orders the five writable contributions by
subsection. Its verifier checks the full span including alignment bytes,
original relocated operands, linked owners and absence of internal fixups.

## Progress update

RVA 0x18a60 restores 191 pixels on each of 27 rows. The original loads the
background pointer inside the pixel loop and adds the live screen width after
each row. At 0x418abf it multiplies the measured label width plus 20 by the
caller’s progress, keeping the low DWORD. FILD consumes this signed stack
word. FMUL at 0x418acc reads VA 0x479818, whose binary64 representation is
0x3f885f06f6944673. The previous decimal literal 0.0119 compiled one ULP
higher. The real CRT conversion consumes the x87 result.

The first shade call uses a single width read for its stride and its signed
division by three. After that call, VA 0x418b16 reloads width for division.
The code reads the shade table, then reads width again for the second stride.
The quotient feeds both horizontal coordinates of the second blit. The
original ends with a presentation call and restores EDI, ESI and EBX.

The [C implementation](../../decomp/src/race.c) restores columns 104
through 294 inclusive. It samples the medium font and language after the
last row. The label measurement affects the split even when the coordinates
fall outside the 320-pixel source. This function passes the coordinates
through without clipping them.

The [comparison](../../tests/race_loading/progress.py) checks ordered reads
and writes, including overlapping rows, a picture change within a row and
a width change between the second division and the stride read. It covers
all six language slots and stage-two progress values, signed wrap, several
x87 precision settings and faults during the copy. The comparison observes
draw arguments at controlled call boundaries. Synthetic language indices
outside the six slots are never dereferenced by the controlled font call.

The [native check](../../tests/race_loading/progress.c) runs the
[font and presentation fixture](../../tests/font_scan/width.c) with a real
measurement and both shade passes. At progress 50 the split is column 142.
The check covers all 25 shaded rows at width 320. It does not verify every
font, pixel format or video driver.
