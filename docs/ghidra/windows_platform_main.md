# Windows application entry and frame dispatcher

Authentic input is `Ignition/Ignition/IGN_WIN.EXE`, 915,968 bytes, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
PE32 i386, preferred base VA `0x00400000`. Original assets are untouched.

## Routine Inventory

| Symbol Name | RVA / VA | Size | ABI | SHA-256 |
| --- | --- | --- | --- | --- |
| `WinMain` | `0x000120A0` / `0x004120A0` | 390 | `__stdcall (HINSTANCE, HINSTANCE, LPSTR, int) -> int` | `3460e40b77123335ede23ae49d122053a852b6398f037253ce07ca5520b2a88c` |
| `Game_ProcessFrame` | `0x00012230` / `0x00412230` | 154 | `__cdecl (void) -> int32_t` | `4c50ba4401d440b7c1caa09ce8d55047f8d9eb38b235b81ebe5edbfcfae8153f` |

## State Ownership and Data Layout

These state variables belong to the direct `platform` module (`decomp/src/platform.c`):

| Variable | VA / RVA | Size | Type | Description |
| --- | --- | --- | --- | --- |
| `g_nativeUnknownPlatformPtr` | `0x004C53A0` / `0xC53A0` | 4 | `const void *` | Pointer set by `WinMain` to `.rdata` address `0x00479558` |
| `g_nativeStage` | `0x00493734` / `0x93734` | 4 | `int32_t` | Top-level lifecycle stage: 0 = uninitialized, 1 = running, 2 = requested shutdown |
| `g_nativeInitGuard` | `0x004937B0` / `0x937B0` | 4 | `int32_t` | One-shot guard for stage 0 initialization (`Game_InitGame`) |
| `g_nativeShutdownGuard` | `0x004937B4` / `0x937B4` | 4 | `int32_t` | One-shot guard for stage 2 shutdown (`Game_ShutdownGame`) |
| `g_nativeLastFrameTime` | `0x0049373C` / `0x9373C` | 4 | `uint32_t` | Timestamp updated each frame via `Game_GetTime()` |

## Detailed Behavioral Analysis

### 1. WinMain (0x004120A0)
Authentic standard Win32 application entry point called from CRT startup with 4 arguments on stack, returning with `RET 16`:
1. Stores `.rdata` pointer `0x00479558` into `g_nativeUnknownPlatformPtr` (`0x004C53A0`).
2. Stores `hInstance` into `g_nativeWindowInstance` (`0x004C5398`).
3. Loads arrow cursor via `LoadCursorA(NULL, MAKEINTRESOURCEA(32512))` into `g_nativeCursor` (`0x004C5360`).
4. Constructs `WNDCLASSA` on stack:
   - `style = CS_DBLCLKS` (8)
   - `lpfnWndProc = Game_WindowProc` (`0x004122D0`)
   - `cbClsExtra = 0`, `cbWndExtra = 0`
   - `hInstance = g_nativeWindowInstance`
   - `hIcon = LoadIconA(NULL, MAKEINTRESOURCEA(32512))`
   - `hCursor = g_nativeCursor`
   - `hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH)` (4)
   - `lpszMenuName = NULL`
   - `lpszClassName = g_nativeWindowClassName` (`"Ignition"`)
5. Calls `RegisterClassA(&wc)`. If registration fails (returns 0), exits returning 0.
6. Calls `QueryPerformanceFrequency(&g_nativePerfFrequency)`. If successful:
   - Sets `g_nativePerfFrequencyAvailable = 1`.
   - Calls `QueryPerformanceCounter(&g_nativeStartCounter)`.
   Otherwise:
   - Sets `g_nativePerfFrequencyAvailable = 0`.
   - Calls `timeBeginPeriod(1)`.
7. Calls `Mem_InitSystem()` (`0x0045B170`).
8. Calls `Game_InitSubsystems()` (`0x00412500`). If subsystems fail to initialize, exits returning 0.
9. Enters the standard game message pump:
   - If `g_nativeIsAppActive != 0`:
     - Checks `PeekMessageA(&msg, NULL, 0, 0, PM_NOREMOVE)`.
     - If a message exists: calls `GetMessageA(&msg, NULL, 0, 0)`. If `GetMessageA` returns 0 (WM_QUIT), exits returning `(int)msg.wParam`. Otherwise translates and dispatches.
     - If no message exists: calls `Game_ProcessFrame()`. If it returns 0, calls `Game_PostClose()`.
   - If `g_nativeIsAppActive == 0`:
     - Blocks in `GetMessageA(&msg, NULL, 0, 0)`. If `GetMessageA` returns 0 (WM_QUIT), exits returning `(int)msg.wParam`. Otherwise translates and dispatches.

### 2. Game_ProcessFrame (0x00412230)
Frame dispatcher called during active idle loops:
1. Reads `stage = g_nativeStage`:
   - If `stage == 0`:
     - Checks `g_nativeInitGuard == 0`. If true, sets guard to 1, calls `Game_GetTime()` to update `g_nativeLastFrameTime`, calls `Game_InitGame()` (`0x00417270`), transitions `g_nativeStage = 1`, and returns 1.
   - If `stage == 1`:
     - Checks `g_nativeShutdownGuard == 0`. If true, calls `Game_GetTime()` to update `g_nativeLastFrameTime`, calls `Game_StateDispatcher()` (`0x004172B0`), and returns 1.
   - If `stage == 2`:
     - Checks `g_nativeShutdownGuard == 0`. If true, calls `Game_GetTime()` to update `g_nativeLastFrameTime`, calls `Game_ShutdownGame()` (`0x00417E90`), calls `Mem_ShutdownSystem()` (`0x0045B1A0`), conditionally calls `timeEndPeriod(1)` if `g_nativePerfFrequencyAvailable == 0`, sets `g_nativeShutdownGuard = 1`, and returns 0 (signaling `WinMain` to post close).
2. For all other conditions (including guards already active or unknown stage), returns 1.

## Shared guard reads and storage

The 154-byte `Game_ProcessFrame` at RVA `0x12230` reads the stage once into ECX. Stage zero checks the initialization guard at VA `0x4937B0`. A zero guard is set to one before the clock or game initializer is called. On success the function moves to stage one and returns. Every path that passes that startup block loads the shutdown guard at VA `0x4937B4` once, including an already-initialized stage zero and unknown stages. Stages one and two test the saved guard in EAX. A shared return of one at VA `0x412266` serves the startup and skipped-frame paths.

Stage one calls `Game_StateDispatcher` at VA `0x4172B0` after publishing the clock. Stage two publishes the clock, shuts down the game and memory system, rereads the timer-availability flag and calls `timeEndPeriod(1)` only when that flag is zero. It sets the shutdown guard after those calls, then returns zero.

The image contains sixteen file-backed zero bytes at VA `0x4937AC`. Four DWORDs in order hold accumulated active time, initialization guard, shutdown guard and prior tick. The guard reads at VAs `0x41223A` and `0x41226C` and the writes at `0x412243` and `0x4122BD` identify the middle words. The clock reads and writes the outside words. The complete platform data contribution places the four labels at offsets 0, 4, 8 and 12 relative to the accumulator.

A paired execution trace covers 180 combinations of stage, guards, activity and timer availability after shutdown. It executes the frame dispatcher and millisecond clock from the linked images, supplies a fixed imported tick, and records the calls to the game and memory subsystems at their boundaries. It checks state reads and writes, call order, results and stack balance. The previous routine differed in 96 access traces. Final state alone agreed in all 180 cases.
