# Dynamic Chase Camera & Viewport Subsystem (`IGN_WIN.EXE`)

## 1. Windows Camera Architecture

The Windows camera pipeline runs across [`decomp/src/race.c`](../../decomp/src/race.c), [`decomp/src/race_chase_camera.c`](../../decomp/src/race_chase_camera.c), [`decomp/src/race_dynamics.c`](../../decomp/src/race_dynamics.c), and [`decomp/src/lisa3d.c`](../../decomp/src/lisa3d.c):

* **`Race_UpdateVehicleCamera` (VA `0x00442D70`):** Updates per-vehicle camera state and view flags (`+0xD4` mode in `g_pVehicleCameraStates`; see [race-camera-state.md](../ports/race-camera-state.md)).
* **`Race_UpdateCameraSmoothing` (VA `0x00444C20`):** Filters racer `+0xB0` using per-model parameters and updates smoothed steering output at `+0xAC` in `g_pVehicleCameraStates`. (Contains an explicit VC4.2 `/O2` parenthesization pin noted in [symbol_renames.md](../symbol_renames.md#vc42-o2-ordering-pins).)
* **`Race_UpdateCameraTracking` (RVA `0x23F00`):** Advances tracked camera X/Z when the racer's `+0x4848` `tracking_gate` is zero, using the stored approximation of `1/72` ([race-dynamics-leaves.md](../ports/race-dynamics-leaves.md)).
* **`Race_RenderViewportFrame`** selects the finish camera from `g_TrackFlybyCameras[7][3][5]` (VA `0x00498538`, five floats per pose for position, pitch and yaw). Angle 3 follows the leader until the viewport falls back to angle 0.
* **`Race_UpdateIntroCamera` (VA `0x0043D410`)** smooths two position components using cosine and copies the heading. [The Windows call review](../ports/transition-wave.md#intro-camera) found no direct call, jump or relocated pointer to this routine.
* **`Lisa_UpdateCameraOrientation` (`lisa3d.c`):** Publishes rotation/projection parameters into the 168-byte `LisaCamera` struct (`g_lisaCamera`, VA `0x0063C5F0`).

---

## 2. Core Camera Structures & Globals

* **`LisaCamera` (`0xA8` = 168 bytes, [`lisa3d.h`](../../decomp/include/lisa3d.h#L15-L34)):** World position (`double[3]`), Euler rotation (`LisaCameraAngle[3]`), `zoom` (`+0x30`, set to **`-1.0` in Mirror mode** when `g_raceTrackStyle >= 3` in [`race_scene_init.c`](../../decomp/src/race_scene_init.c#L113-L119)), render pass options (`+0x58`), projection scales (`+0x80`/`+0x84`), depth bias (`+0x88`), screen center (`+0x9C`/`+0xA0`), and projection mode (`+0xA4`).
* **`VehicleConfig` (`0xC8` = 200 bytes, `g_pVehicleConfigs` VA `0x005DAFF4`):** Stores per-vehicle chase height, yaw/pitch lag angles, target look-at position, camera eye position, FOV preset, and elevation smoothing offset.
* **Split-screen & viewport scaling:** Configured by `Race_InitGraphicsScene` (`0x0043E2A0`) and `Race_ConfigureScreenResolution` (`0x0043DEA0`) using `g_viewportScreenScaleTable[4]` (VA `0x004949F0`), `g_IsSplitScreen`, `g_SplitScreenMode`, `g_CameraViewportWidth`, and `g_CameraViewportHeight`. See [windows_race_graphics_scene.md](../ghidra/windows_race_graphics_scene.md) and [windows_lisa_camera_viewport.md](../ghidra/windows_lisa_camera_viewport.md).

---

## 3. Verified `.rdata` Camera Smoothing Constants

Authenticated binary64 constants in `IGN_WIN.EXE` `.rdata` (`0x0047A700..0x0047A720`):

| VA | Value | Usage |
| :--- | :--- | :--- |
| `0x0047A700` | `150.0` | Lookahead clamp maximum. |
| `0x0047A708` | `0.0333…` (`≈ 1/30`) | Lookahead interpolation step. |
| `0x0047A710` | `6.2832` (`2π`) | Full-circle wrap constant. |
| `0x0047A718` | `-3.1416` (`-π`) | Half-circle shortest-path wrap boundary. |
| `0x0047A720` | `-0.125` (`-1/8`) | Shortest-path azimuth yaw lag damping factor. |
