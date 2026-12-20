# Windows animated POS playback

The current [C port](../../decomp/src/pos_animation.c) and
[POS format notes](../formats/pos.md) cover preparation, playback and
their limits. [Race_InitSceneAndCars](../../decomp/src/race_scene_init.c)
now allocates and publishes the descriptor array. The historical build
and matching notes below describe earlier source and evidence.

## Historical reconstruction

Owner pos_animation: PosAnim_UpdatePlayback, RVA357a0, complete317-byte FPO extent.
The existing193-byte preparation routine remains in this complete production
owner. Original source filename unknown. Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Updater complete original routine SHA256:
e793ad7dc5f4ef64bc1ad294ad6179df156425ca1dc6bf6fb99747daffb23823.

## Original instructions, callers and storage

Read-only build/pos-update-next-ghidra.json authenticates program identity before
metadata, complete instructions, decompilation, caller and data-xref queries.
Original417980 calls4357a0 from Game_StateDispatcher. It takes no arguments,
preserves EBX/ESI/EDI/EBP and ends in unadjusted RET. The real children are
Lisa_UpdateObjectSpatialGrid at446f30 (call4358a8) and Log_Printf at45b5c0
(call4358b9), with cdecl stack arguments and caller cleanup. There are no newly
invented helpers or successful replacement bodies.

PLC54f9cc and POS553064 retain their unique race-owned cells and established
correspondences. Original4357ca and later repeated loads use animated descriptor
pointer54f908. All55 Ghidra references are retained, including original scene
publication WRITE41b6e7: A308F95400 stores EAX into that cell. Its original
four-byte initial value is zero. No currently built unit defines that backing.
The POS owner now defines g_posAnimatedDescriptors as one volatile four-byte
pointer. Original scene publication still requires the unsourced6396-byte
Race_InitSceneAndCars, not an initialization shim. The excluded legacy DOS
fx/globals source is unchanged and is not used as Windows evidence or built.

The new public header reuses the existing packed LisaObjectDescriptor:32 bytes,
positionXYZ at4/8/12, parameterXYZ at16/20/24 and state at28. Compile-time size
and offset assertions remain. No alternative descriptor or duplicated PLC/POS
backing is introduced. Future scene reconstruction must publish to this cell.

The index's relative POS DWORD is skipped only for FFFFFFFF. Descriptor state
must equal1. Header playhead is reset only if exactly equal to its count;
negative or overshooting values are NOT clamped. Six-DWORD frame addresses and
XYZ subtraction retain DWORD wrap. Load the descriptor pointer separately for
each XYZ subtraction, each parameter publication, each angle check and the
actual spatial call. Header/playhead is retained across child calls, then its
live playhead DWORD is incremented, even after a rejected spatial update.
The outer PLC pointer/count is reloaded after every object.

Original435827/435834/435841 read frame parameter values BEFORE43582a/435837/
435844 load the descriptor pointer. A normal scalar trial allowed VC4.2 to move
the latter loads earlier. A volatile angle temporary preserves these three
observed sequences. Spatial XYZ subtraction retains the different original
base-before-frame order. Signed angles >=3600 subtract3600 once; negative values
and residual values >=3600 are retained. This is not modulo normalization.
The exact32-byte error literal at4994ac, including newline/NUL, is
"FEL VID LI_MOVEOBJECT ANIM OBJ\n". The logger result is ignored.

## Callee operand correspondences

The complete original/compiled spatial-grid decode is retained in
build/pos-update-spatial-original-next.txt. Original446f59 loads width63c608;
446f67 loads height63c60c before the signed coordinate checks. Existing Lisa
source owns these two zero-initialized DWORDs. Their new address correspondences
also serve the unchanged Lisa_InitSpatialGrid, whose original230-byte routine
publishes the same cells. Lisa_UpdateObjectSpatialGrid's original318 bytes
remain different from its complete341-byte source body. Its object code/data
and all existing assertions are unchanged. No comparison, extent, range map or
compiler profile is weakened to accept either function.

## Focused evidence and limitations

Whole-TU build ac3c4e7a1278439f996e36c39a2ef51d emits337 updater bytes versus317
original: still DIFFERENT. The complete POS object SHA256 is
4d04c4c43927a496974218c4b343e4b4aae94aaae23aeea4994f2ffd205e3587.
The prior164-byte initializer body and all its relocation targets are identical.
The additions are this code, the shared four-byte zero pointer and32-byte
error-string initializer; debug/type records are nonexecuting. No original
instructions are copied or emitted as numeric source data.

Fresh build/pos-update-component/6ad900feea914118a8df027de4578e59 retains429
original/compiled component pairs and4184 checks,9 guarded fault pairs,467 real
spatial-grid calls and312 real disabled-logger calls. Sixty pairs execute actual
preparation followed by actual playback. Complete production POS, race, LISA
and logger objects supply actual code/data/COMMON definition locations. Source
execution cannot enter original code. No child implementation or return value
is modeled. The logger is genuinely disabled through its actual active flag;
its complete body executes the actual early exit. Its inactive CRT references
and inactive data relocations are not executed or certified.

Whole fixture bytes (including grid lists and42-byte objects), actual child
arguments, ordered updater global/input reads/writes, fault kind/address/size,
normal-return registers/stack/DF agree. An independent oracle checks descriptor
subtractions, single-step angle adjustment, skipped states and playhead changes.
Fixtures include multiple/skipped objects, equal/overshooting playheads, signed
angle boundaries, coordinate wrap, same/cross-cell moves, rejected bounds and
NULL/truncated/overflowing input faults. Callee internal read order is not
asserted; their actual final state/faults are compared.

This is component emulation, not native game, enabled logging, original scene
publication, arbitrary overlapping/concurrent/private history, complete linking,
original layout or executable equality. Fresh full/staged runtime material must
match the actually emulated objects and preserve all341 established matches.
All67 other complete units/794 definitions must remain unchanged. Database and
both dashboards are regenerated from the same full comparison snapshot. The
remaining unresolved set, including scene initialization, stays unfinished.

## Native update frame and diagnostic

A fresh identity-first Ghidra inspection and PE decode cover all 90
instructions and the dispatcher call at VA `0x417980`. The pinned
complete-owner C build emits 337 bytes for the 317-byte original. The
symbolic implementation preserves repeated descriptor reads, signed
angle comparisons, and the original spatial-grid call and playhead update
order. Its FPO record describes an 11-byte prologue, four saved registers,
and no local or argument DWORDs.

The HIGHLOW operand at RVA `0x358b5` addresses the writable 32-byte
diagnostic string, including its terminating NUL, at VA `0x4994ac`.
The source initializes that complete string as a writable character
array. The linked check verifies the original string bytes and the
three-byte gap before the next routine at RVA `0x358e0`.
