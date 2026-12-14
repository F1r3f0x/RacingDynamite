# Windows input-tick dispatch schedule

See [the C port and behavioral checks](../ports/keyboard.md) for current evidence.

Owner input,RVA20E60,complete65-byte region in authenticated IGN_WIN.EXE,
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first discard-only local Ghidra inspection reads the whole routine,
all three real callees and the complete inventoried caller. Independent PE
decoding authenticates all23 instructions. No global correspondence changes.

Eight complete-owner C trials test register/volatile device locals and disabled
global optimization; extents remain60/75/105 instead of65. The documented native
schedule exception preserves saved EBX before the first global read,three ordered
global loads,wrapped19-DWORD player addressing,device load into EBX,signed-positive
joystick selection,unconditional keyboard call and four zero arguments on pause.
The original call/return and failure-stack behavior is retained; no caller frame
is removed by a tail jump. Checked prefix/frame views add no runtime storage or
guessed player allocation bound. No padding or instruction arrays are introduced.

The unchanged complete-region comparator matches all65 bytes. Full completion
preserves all831 prior matches. Fresh production linking retains and verifies
all1108 complete source bodies. The linked65-byte body and following15 natural
CC bytes reproduce the original80-byte prefix to Input_ProcessRaceHotkeys;
that following function's entire differing body is not claimed as a match.

Fresh native validation includes fourteen access violations at the original
pause/index/base/device read PCs,including an unaligned cross-page DWORD and
wrapped indices0/1/80000000/FFFFFFFF. Eight terminal hardware-breakpoint
observations stop at the first real linked keyboard/joystick/race-control callee
entry. They check signed device selection,nonzero pause avoidance of protected
player globals,original saved-EBX frame,caller return slot,four paused zero
arguments,unchanged input state,both DF values and seeded x87 under12 masked
controls. No callee is replaced; these observations terminate before its body.
No completed-dispatch return,callee execution or native-device claim is made.
All prior17078669 normal cases and216 terminal scenarios are rebuilt and rerun;
the22 new bounded observations raise terminal scenarios to238. All331 tests pass.

Separate full-owner Lisa pre-body pragma trials retain matching575/1069/567-byte
leaves with alignment-one sections. Moving speed optimization before the body
instead emits576/1070/568 bytes with alignment16. Those trials restore the source
and leave the original one/three-byte gap assertions failed,without filler or
object patches. Inverse-trig7-byte foreign short-jump entries also remain
unfinished under the documented cross-COMDAT expansion limit. No existing layout
assertion,comparison,header,global correspondence or backing recipe is removed.
The joystick,keyboard and race-control sink remain differing dependencies;
whole-game input/device behavior and exact executable equality remain unfinished.
