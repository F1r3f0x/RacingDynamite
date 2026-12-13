# Platform clock storage

The authenticated PE has SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`. All addresses below are preferred VAs. The platform module owns the four procedures at RVAs `0x120A0`, `0x12230`, `0x122D0` and `0x12460`. The three direct calls from the frame loop to `Game_GetTime` are at `0x41224D`, `0x41227A` and `0x412298`.

| Platform object | Original VA | Bytes | Instruction evidence |
|---|---|---:|---|
| Performance frequency | `0x4C5348` | 8 | `0x412140` passes the destination to QueryPerformanceFrequency. The division path reads the two words at `0x4124A0` and `0x4124A6`. |
| Initial counter | `0x4C5368` | 8 | `0x41215B` passes the destination to QueryPerformanceCounter. The subtraction reads both words at `0x412482` and `0x412488`. |
| Current counter | `0x4C5378` | 8 | `0x41246C` passes the destination to QueryPerformanceCounter. The subsequent two loads at `0x412477` and `0x41247C` consume its result. |
| Application active | `0x4C5384` | 4 | The window procedure stores its message argument at `0x412393`. The clock reads the flag at `0x4124C9` before testing whether to accumulate time. |
| Frequency available | `0x493720` | 4 | Startup publishes the result at `0x412151`. The frame loop reads it at `0x4122AC`, and the clock selects the performance-counter path at `0x412461`. |
| Accumulated active time | `0x4937AC` | 4 | The clock reads the total at `0x4124DB`, writes it at `0x4124E5` and reloads it for return at `0x4124F1`. |
| Previous tick | `0x4937B8` | 4 | The clock reads the tick at `0x4124BD`, publishes the selected prior tick at `0x4124CF` and writes the current tick at `0x4124EC`. |

The three counter pairs and the active flag fall in the virtual zero tail of the original writable section. The production zero-fill recipe places four typed labels in its existing storage. The native offsets from the frequency to the initial counter, current counter and active flag are 32, 48 and 60 bytes. The intervening bytes also contain other platform state. The other three DWORDs each occupy four zero bytes in the file-backed part of the original section.

The direct calls at `0x41249B` and `0x4124B0` multiply the signed counter difference by 1000 and divide by the frequency. Their existing targets are `0x469730` and `0x469680`. The fallback calls the timeGetTime import at `0x4124B7`. The full-function comparison continues to cover both paths.

## Clock instruction and publication order

VC++ 4.2 emits the full 152-byte routine when the start counter, current counter, application-active flag and previous tick use ordinary storage. The counter API writes directly into its destination. The 64-bit subtraction reads the current low and high words, then both initial words. The frequency and accumulated time retain their volatile accesses. The complete platform object preserves the other procedures when the elapsed value stays a named signed 64-bit local.

The compiler keeps the prior tick in EDX on both clock paths. When it was zero, EDX takes the current tick from EAX. After reading the active flag the routine writes EDX back to the previous-tick cell even when the selected value equals its old contents. For an active application it then adds the unsigned tick difference to the accumulated time. It publishes the current tick at the common exit and reloads the accumulator for return.

A paired native probe fixes only the two imported clock readings and runs the real linked clock and its arithmetic callees. An independent oracle checks 900 combinations of timer selection, active state, signed counter differences, prior tick and accumulated time. Four write-protection cases capture the first attempted publication. With a nonzero prior tick and an active application, the previous build tried to update the accumulator first. The original first touches the previous-tick cell in all four cases.
