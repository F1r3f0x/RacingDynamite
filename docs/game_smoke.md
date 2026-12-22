# Windows gameplay smoke tests

These tests run the unmodified qualified executable or the original Windows
control under Wine. They are independent of per-function acceptance. Use the
authenticated GOG data track, a Wayland session with Xwayland and xrandr, and the
workspace launcher with a private Wine prefix. The runner verifies the disc
and executable, copies data to disposable scratch, and starts a dedicated 1024×768 Xwayland server.
It checks both 640×480 and 320×200 before launch. On X11, the fallback
`--display wine` uses Wine’s virtual desktop. Some hosts reject the second
display mode there. The runner never writes to the game installation or a
shared prefix.

```sh
disc=../instaladores/extraido-linux/data/game.gog
python ../run-build-scratch.py --private-wine -- uv run --frozen python tools/port_smoke.py --disc "$disc" --original --through menu
python ../run-build-scratch.py --private-wine -- uv run --frozen python tools/port_smoke.py --disc "$disc" --through menu
python ../run-build-scratch.py --private-wine -- uv run --frozen python tools/port_smoke.py --disc "$disc" --original --through race --start-race
python ../run-build-scratch.py --private-wine -- uv run --frozen python tools/port_smoke.py --disc "$disc" --through race --start-race
python ../run-build-scratch.py --private-wine -- uv run --frozen python tools/port_smoke.py --disc "$disc" --through return --start-race
python ../run-build-scratch.py --private-wine -- uv run --frozen python tools/port_smoke.py --disc "$disc" --through finish --seconds 1200
```

Pass `--cd-cue ../instaladores/IGNITION.CUE` to bind the CDEmu disc to
the private Wine prefix. With `--start-race`, the runner retains the
settings written at the end of menu selection as `race-settings.btz`.
Use that file as the argument to `port/tests/replay_sdl.py --race-settings`
to compare it with the default Championship start in the native app.

For a repeatable race start, `--start-race` clears Num Lock on the private
display and sends literal XTest key events. Wine can otherwise add a Num Lock
event when it synchronizes the initial keyboard state, which can skip the
intro or dismiss the idle screen. Use `port/tests/replay_sdl.py --windows-smoke DIR`
with the Windows report directory to compare the launch and return route.
The runner sends Return while the menu is active and stops at menu exit
or after eight attempts. With `--through return` it also exercises the
English pause and quit menu while the race is active. This does not count
as completing a race. The runner keeps the input trace and the game's
`Default.fil` log. Vehicle `SOUND/ENGINE.INF` files are binary engine curves
required by [race sound initialization](../decomp/src/race_sound_init.c).
Only the disc autorun instruction file is excluded among the INF files.

Use `--drive-start --through return` to hold Up from the countdown for
1.7 seconds after the first observed green frame. This implies
`--start-race` and adds `race-samples.ndjson` with the race clock and six
racers' positions, velocities, gears, RPM, headings and track sections.
Use the Windows report directory in the SDL replay to perform the same
input sequence and measure the opening positions on the race clock.

```sh
python ../run-build-scratch.py --private-wine -- uv run --frozen python tools/port_smoke.py --disc "$disc" --cd-cue ../instaladores/IGNITION.CUE --original --through return --drive-start --seconds 36
python ../run-build-scratch.py -- uv run --frozen python port/tests/replay_sdl.py --windows-smoke "$report_dir" --trajectory-out "$native_samples"
```

The Windows observer reads a running process across several reads. The
SDL replay takes a single-frame snapshot. The comparison interpolates the
positions and velocities between observations. Use these measurements to
locate divergence for frame-level investigation.

For a frame-synchronized comparison, build `rd_camera_tests` and capture a
new reference with the opening-clock replay. The Windows recorder uses a
hardware breakpoint at Race_RenderViewportFrame, after physics and local
controls. It samples the x87 control word, exact binary64 timer state,
throttle cache and racer states. The replay feeds the captured frame times
and throttle into the native engine after starting the race through its menus.
Each report identifies the first frame with a different physics-step count
and the first position difference past the native trace's rounding.

```sh
python ../run-build-scratch.py --private-wine -- uv run --frozen python port/tests/replay_opening_clock.py "$report_dir" --capture
python ../run-build-scratch.py -- uv run --frozen python port/tests/replay_opening_clock.py "$report_dir" --out "$replay_dir"
```

Add `--pixels` to a fresh `--capture` to sample the original indexed
framebuffer immediately after the viewport returns at `0x4179d0`. Keep
`windows.pixels` alongside `frames.ndjson`. A replay of that reference
also saves `native.pixels` and reports exact frames, the first differing
frame and the largest pixel difference in `comparison.json`. Use
`--require-pixels` when any differing indexed byte should fail the replay.

Use `--resolution 640x480` or `--resolution 800x600` to seed a fresh
Windows profile with that race resolution. The menu and loading path
still starts the race. `--screen-size` selects one of the four viewport
sizes independently. Keep `starting-settings.btz` with the capture so
the Linux replay starts from the same profile. The comparison checks the
actual framebuffer dimensions before comparing any bytes.

Use `--track CARIB` to start a Single Race on a specific course. The
capture seeds the menu cursors and the minimum unlocked tier required
for that course. Both builds still load the race through their normal
menu selection. Use `--mode time-trial` or `--mode pursue` to compare
that mode's opening. Both default to Canada when no course is specified.
The report checks the selected mode, track and roster. Pursue also
compares the remaining racer count on every sampled frame. Time Trial
compares the recording cursor. Add `--ghost /path/to/recording.GST` to a
solo Time Trial capture to seed both builds with the same opponent.
Keep `starting-ghost.gst` with that reference.

Combine `--split` with `--capture` to take the local Multiplayer route.
The recorder confirms the menu choice and holds Up for the first
driver and F for the second. The saved clock includes both throttle
inputs. With `--vertices`, the comparison keeps both arrays for each
frame in draw order, right viewport then left.

Add `--vertices` alongside `--capture --pixels` to compare projected
scene coordinates on the same updates. The Windows tracer reads the
coordinates at `0x44673d` before the renderer reuses that memory for draw
command pointers. Keep `windows.vertices` and `frames.ndjson` together.
The replay saves `native.vertices` and reports the first differing vertex
and the count of differing vertices in each affected frame. Use
`--require-vertices` to fail the replay on any difference in those arrays.

Pass `--ai-controls` on a fresh capture to record the four inputs chosen
by each Windows AI decision, its physics half-step and its recovery
counter. The replay compares the last decision for each driver in each
captured frame. Steering before integer conversion and lateral track
progress are included in the first difference for diagnosis. Use
`--require-ai-controls` to require a match on the sampled decisions.

Use `--drive-ms 8500` on a fresh capture to extend the held-accelerator
run through 8.5 seconds after green. The default is 1.7 seconds. The
report directory records the requested interval and observed end timestamp.
Both runs use the actual Windows timestamps and captured throttle.

To compare independently timed live launches, pass the synchronized
reference to the SDL replay along with the Windows smoke report. The two
Windows captures must have identical starting settings. The SDL replay
keeps the initial countdown frame and counts consecutive race updates
separately from any missed snapshots. The clock replay then feeds each
session's timestamps into the original timer and half-step coordinator.

```sh
python ../run-build-scratch.py -- uv run --frozen python port/tests/replay_sdl.py --windows-smoke "$smoke_dir" --windows-clock "$report_dir" --trajectory-out "$native_samples"
python ../run-build-scratch.py -- uv run --frozen python port/tests/replay_sdl_clock.py "$report_dir/frames.ndjson" "$native_samples"
```

Use `--capture-grid` to compare frames drawn by both live executables.
The runner pauses the default Championship near countdown 148, saves
the 320×200 frame via F12, then returns through Pause and Quit. It retains
the TGA, racer positions, camera pose, projection and scene counts.
The opening-clock replay also compares the chase view at each matched
update for a synchronized chase-camera capture.

```sh
python ../run-build-scratch.py --private-wine -- uv run --frozen python tools/port_smoke.py --disc "$disc" --cd-cue ../instaladores/IGNITION.CUE --original --through return --capture-grid --seconds 36
python ../run-build-scratch.py -- uv run --frozen python port/tests/replay_sdl.py --windows-smoke "$smoke_dir" --grid-out "$replay_dir"
```

Start with the reference and repeat the same scenario on the qualified
build. Choose the same track, vehicle and race type on each run. Use a
single-player race and steer through the finish. After the results, return
to the menu and quit normally. The terminal asks for observations of menu
navigation, rendering, sound and completion. Answer yes only for effects you
actually observed. For shorter diagnostics choose a checkpoint with
`--through`. The default is `startup`.

| Checkpoint | Evidence required |
| --- | --- |
| startup | A visible, responsive Ignition window and two frame times in the running stage |
| menu | Active menu after initialization |
| load | A sampled load stage after the menu |
| race | A non-demo race with racers present and advancing frames |
| return | Re-entry into the menu after the race |
| finish | All prior checkpoints, normal game exit and affirmative observations of track and vehicle selection, graphics and sound, race finish and results |

The [observer](../tests/game_smoke/observer.c) samples only its own game
child at roughly 40 ms intervals. It reads eight state words, using the
original addresses or symbols in the checked production map. See
[the frame dispatcher](ghidra/windows_game_state_dispatcher.md) and
[resource startup](ghidra/windows_platform_init_resources.md). Short states
can be missed. A sampled return also occurs when quitting a race early,
so it cannot establish a finish. No automatic checkpoint verifies audio,
visual fidelity or player control.

Reports, state traces, compiler and Wine logs stay under
`build/game-smoke/<tree>/<run>/`. A zero exit before the first advancing
frame fails. A deadline ends the owned run and can only pass a previously
observed automatic checkpoint. Use `--trace-display` on runs of at most 30
seconds to diagnose DirectDraw startup. If both images fail, compare the
recorded modes and environment before attributing the failure to game code.

## Reviewed triangle-parent integration

At `fafe6a2`, paired authenticated-original and qualified-image runs completed
one single-player Championship race on track 0 with Coop. Both sampled startup,
menus, loading, advancing racing, race finish/results and menu return, then
exited normally. Racing and results images were inspected. Captured PCM was
nonzero; no listening or audio fidelity verdict is implied. The last-place
results exercised quit/menu return, not Championship progression.
[Private retained pair record](../build/race-drive-review/fafe6a2-championship-pair.json)

This checks that commit's ordinary game integration after the four C triangle
parents. It does not establish timing or pixel equivalence, exhaustive tracks,
vehicles, multiplayer, later commits or general visual/audio fidelity. Function
contracts and live progress remain available through `python tools/port_status.py`.

The paired game children exited with code zero. Both outer launcher commands later returned 143; the cause remains unexplained. Separate display, Wine/display and original-menu exit probes returned zero. The game checkpoint result above is recorded separately from launcher teardown. [Private follow-up and revisit trigger](../build/race-drive-review/fafe6a2-launcher-followup.json)

## Reviewed raw-left integration

At `3144784`, paired authenticated-original and qualified-image runs completed
one Coop single-player Championship on track 0, sampled all game checkpoints,
recorded three completed laps and last-place results, returned to the menu and
exited normally. Both driver and outer launcher exits were also zero. Finish,
results and transition/menu-return images were inspected; nonzero PCM was
recorded without a listening verdict. Grid captures caught the transition;
there is no separate midrace image.
[Private retained pair](../build/race-drive-v3/3144784-championship-pair.json) and
[review, presentation difference and limits](../build/race-drive-v3/3144784-championship-review.json)

The original finish root capture is 320×200; the qualified capture is 1024×768
with game content in a 320×200 upper-left region. The same difference appears in
the retained `fafe6a2` pair, before the subsequent left-edge promotions. Display
mode/window/surface tracing is the revisit trigger; display equivalence remains
open. These runs do not establish progression, multiplayer, later commits,
timing, pixel or audio fidelity, or explain the older launcher-143 result.
The failed v2 runner attempts are excluded: a copied relative reference path
was absent, and v3 supplied and hashed the unchanged reference image.

## Reviewed clipped-left integration

At `2f1d3f1`, paired authenticated-original and qualified-image runs completed
one Coop single-player Championship on track 0. Both sampled startup, menus,
loading, racing, three completed laps, last-place results and menu return, then
exited normally. Game, driver and outer launcher codes were zero. Midrace,
finish, results and stable menu-return game regions were inspected; captured
PCM was nonzero without a listening verdict.
[Private retained pair](../build/race-drive-v4/2f1d3f1-championship-pair.json) and
[review, image transforms and display samples](../build/race-drive-v4/2f1d3f1-championship-review.json)

Both root captures and sampled xrandr current modes were 320×200 through the
first-lap midrace image. At finish and afterwards, the qualified mode/root was
1024×768 with 320×200 game content at the upper left; the original stayed
320×200. The mode-change interval is between those samples, without an exact
transition or cause. The presentation difference also occurs in the earlier
pairs. Trace mode/focus/activation and window/surface changes in that racing
interval, including serial controls, to revisit it. These samples do not
establish display equivalence, progression, multiplayer, exhaustive rendering,
timing, pixel or audio fidelity, or validate later commits.

## Reviewed ordinary-packet integration

At `5e036da`, paired authenticated-original and qualified-image runs completed
one Coop single-player Championship on track 0, including three laps,
last-place results/quit, stable menu return and normal exit. Both game, driver
and outer launcher codes were zero. Midrace, finish, results and menu game
regions were inspected; nonzero PCM was captured without a listening verdict.
The sampled midrace, finish and stable-menu root/current modes were 320×200
on both runs. The earlier presentation difference did not recur at these
samples; its cause and any brief changes between captures remain unobserved.
[Private retained pair](../build/race-drive-v4/5e036da-championship-pair.json) and
[review, transforms and display samples](../build/race-drive-v4/5e036da-championship-review.json)

This checks ordinary game integration after the packet-step/builder/emitter
ports. It does not establish progression, multiplayer, exhaustive rendering,
timing, pixel or audio fidelity, or validate later commits.

## Reviewed gradient integration

At `6b7eaf6`, paired authenticated-original and qualified-image runs completed
one Coop solo Championship on track 0, including three laps, last-place
results/quit, stable menu return and normal exit. Both game, driver and outer
launcher codes were zero. Midrace, finish, results and stable menu game regions
were inspected; nonzero PCM was recorded without a listening verdict.
[Private retained pair](../build/race-drive-v4/6b7eaf6-championship-pair.json) and
[review, transforms and display samples](../build/race-drive-v4/6b7eaf6-championship-review.json)

The earlier intermittent presentation difference recurred: both midrace roots
were 320×200, but the qualified finish/menu root and current mode were
1024×768 with game content at the upper left. Original samples stayed 320×200.
It predates these gradient changes and did not recur in the `5e036da` samples;
its cause remains open. Serial controls and mode/focus/window tracing between
first lap and finish are the revisit trigger. This integration checkpoint does
not establish display equivalence, progression, multiplayer, exhaustive
rendering, timing, pixel or audio fidelity, or validate later commits.

## Reviewed compositing integration

At `29ae98a`, serial authenticated-original and qualified-image runs completed
one Coop solo Championship on track 0. Both recorded three laps, last-place
results/quit, stable menu return and normal exit. Game, observer, driver and
outer launcher codes were zero. Midrace, finish, results and menu images were
inspected directly at their native 320×200 resolution; no transform was used.
Captured PCM was nonzero without a listening verdict.
[Private retained pair](../build/race-drive-v6/29ae98a-championship-pair.json) and
[review, sampling limits and exclusions](../build/race-drive-v6/29ae98a-championship-review.json).

Both sampled root/current modes stayed 320×200 from grid through stable menu,
with 254 original and 259 qualified interval samples, at gaps no larger than
about 1.04 seconds. The earlier intermittent 1024×768 presentation difference
did not recur in these serial controls; its cause remains open. Focus queries
reported PointerRoot without useful window geometry or EWMH properties, so
those observations do not resolve activation or surface behavior. Revisit a
recurrence with meaningful focus/window/surface tracing and state correlation.

This checks integration after the compositing span and complete C triangle
parent. It does not establish Championship progression, multiplayer, exhaustive
tracks/assets, timing, pixel or audio fidelity, or validate later commits.
The earlier missing-tool and guard-timeout attempts remain retained and are
excluded from this passing pair.

## Reviewed point/line integration

At `3238a90`, serial authenticated-original and qualified-image controls each
completed one Coop solo Championship on track 0: three laps, last-place
results/quit, stable menu return and normal exit. Game, observer, driver,
launcher and foreground supervisor statuses were zero. Midrace, finish, results
and stable-menu images were inspected directly at native 320×200 resolution.
Captured PCM was nonzero without a listening or audio fidelity verdict.
[Private retained pair](../build/race-drive-v7/3238a90-championship-pair.json) and
[review and exclusions](../build/race-drive-v7/3238a90-championship-review.json).

Sampled root/current modes stayed 320×200 from grid through stable menu, across
256 original and 250 qualified interval samples. A separate read-only native
observer recorded Wine outer/client rectangles `(0,0,320,200)` in all 254
original and 249 qualified racing samples. Each identified the game window as
Wine foreground and not iconic. These observations do not establish host
Wayland activation or DirectDraw surface internals. The earlier intermittent
1024×768 presentation difference did not recur; its cause remains open.

An earlier original v7 attempt returned normally in the game, observer and
driver, but its enclosing command ended with 143 before recording a launcher
status. It is retained and excluded from this passing pair. The passing controls
used the documented default game runtime and isolated foreground supervision;
neither is established as the cause or fix of that earlier outcome. On
recurrence, capture the signal sender and launcher teardown phase alongside the
window/mode/state observations. No evidence was discarded.

This checks integration after the five point/line producer ports. It does not
establish Championship progression, multiplayer, exhaustive tracks/assets,
timing, pixel/audio fidelity or later commits. Live counts remain available
through `python tools/port_status.py`.

## Reviewed indexed-triangle integration

At `688be15`, serial authenticated-original and qualified-image controls each
completed one Coop solo Championship on track 0: three laps, last-place
results/quit, stable menu return and normal exit. Game, observer, driver,
launcher and foreground supervisor statuses were zero. Midrace, finish,
results and stable-menu images were inspected directly at native 320×200
resolution. Captured PCM was nonzero without a listening verdict.
[Private retained pair](../build/race-drive-v7/688be15-championship-pair.json)
and [review and limits](../build/race-drive-v7/688be15-championship-review.json).

Sampled root/current modes stayed 320×200 from grid through stable menu,
across 245 original and 250 qualified mode samples. Wine outer/client
rectangles were `(0,0,320,200)` in all 243 original and 249 qualified racing
window samples; each identified the game window as Wine foreground and not
iconic. The older intermittent presentation difference did not recur, and its
cause remains open. These samples do not establish host Wayland activation
or DirectDraw surface internals, or explain earlier launcher-143 outcomes.

This checks ordinary integration after the two indexed-triangle producers.
It does not establish Championship progression, multiplayer, exhaustive
tracks/assets, timing, pixel/audio fidelity or later commits. On recurrence
of the presentation or teardown issue, retain window/mode/state correlation
and capture the signal sender and launcher teardown phase.

## Reviewed depth-blend integration

At `3de9ae4`, serial authenticated-original and qualified-image controls each
completed one Coop solo Championship on track 0: three laps, last-place results
and quit, stable menu return and normal exit. Game, observer, driver, launcher
and foreground supervisor statuses were zero. Both midrace, finish, results
and stable-menu image sets were inspected directly at native 320×200 resolution.
Captured PCM was nonzero, without a listening or audio fidelity verdict.
[Private retained pair](../build/race-drive-v7/3de9ae4-championship-pair.json)
and [review and limits](../build/race-drive-v7/3de9ae4-championship-review.json).

All 245 original and 255 qualified grid-through-menu mode samples were 320×200.
All 244 original and 254 qualified racing window samples had Wine outer/client
rectangles `(0,0,320,200)`, identified the game as Wine foreground and were not
iconic. The earlier intermittent presentation difference did not recur; its
cause and earlier launcher-143 outcomes remain unexplained. These samples do
not establish host Wayland activation or DirectDraw surface internals.

This checks integration after the depth-blend helper. It predates the shadow
and billboard producer ports and does not establish Championship progression,
multiplayer, exhaustive tracks/assets, timing or pixel/audio fidelity. On
recurrence, retain window/mode/state correlation and capture the actual signal
sender and launcher teardown phase.

## Reviewed shadow/billboard integration

At `fb8f379`, serial authenticated-original and qualified-image controls each
completed one Coop solo Championship on track 0: three laps, last-place results
and quit, stable menu return and normal exit. Game, observer, driver, launcher
and foreground supervisor statuses were zero. Both midrace, finish, results
and stable-menu image sets were inspected directly at native 320×200 resolution.
Captured PCM was nonzero without a listening or audio fidelity verdict.
[Private retained pair](../build/race-drive-v7/fb8f379-championship-pair.json)
and [review and limits](../build/race-drive-v7/fb8f379-championship-review.json).

All 245 original and 253 qualified grid-through-menu mode samples were 320×200.
All 243 original and 251 qualified racing window samples had Wine outer/client
rectangles `(0,0,320,200)`, identified the game as Wine foreground and were not
iconic. The older intermittent presentation difference did not recur; its cause
and earlier launcher-143 outcomes remain unexplained. These samples do not
establish host Wayland activation or DirectDraw surface internals.

This checks integration after the shadow and billboard producer ports. It
predates the object-grid conversion and does not establish Championship
progression, multiplayer, exhaustive tracks/assets, timing or pixel/audio
fidelity. On recurrence, retain window/mode/state correlation and capture the
actual signal sender and launcher teardown phase. Live function progress is
available through `python tools/port_status.py`.

## Reviewed object-grid integration

At `2eae20b`, serial authenticated-original and qualified-image controls each
completed one Coop solo Championship on track 0: three laps, last-place results
and quit, stable menu return and normal exit. Game, observer, driver, launcher
and foreground supervisor statuses were zero. Both midrace, finish, results
and stable-menu images were inspected directly. Captured PCM was nonzero without
a listening or audio fidelity verdict.
[Private retained pair](../build/race-drive-v7/2eae20b-championship-pair.json)
and [review, mode-change interval and limits](../build/race-drive-v7/2eae20b-championship-review.json).

Original grid-through-menu mode samples stayed 320×200 (250 samples). The
qualified run recorded 235 samples at 320×200 and 16 at 1024×768. Growth occurred
between the finish capture and first results capture; later results/menu roots
contained 320×200 game content at the upper left. All successful native Wine
window/client queries, including after finish and menu return, stayed
`(0,0,320,200)`. All 248 original and 249 qualified racing window samples were
foreground/not iconic. Host focus queries reported PointerRoot/BadWindow and
EWMH properties were absent, so they do not resolve activation or surface causes.

The same intermittent presentation pattern is documented in pre-grid pairs;
its cause remains open. On recurrence, correlate original/qualified DirectDraw,
display-mode, activation and surface-call traces across finish/results with
native state/window and host mode observations. Earlier launcher-143 causes
also remain open; no 143 occurred here. This checkpoint verifies the ordinary
object-grid game path, not display equivalence, Championship progression,
multiplayer, exhaustive assets, timing or pixel/audio fidelity. It predates the
two physics helper conversions. Live progress: `python tools/port_status.py`.

## Reviewed landing/tracking integration

At `6247ff8`, serial authenticated-original and qualified-image controls each
completed one Coop solo Championship on track 0: three laps, last-place results
and quit, stable menu return and normal exit. Game, observer, driver, launcher
and foreground supervisor statuses were zero. Both midrace, finish, results
and stable-menu images were inspected directly at native 320×200 resolution.
Captured PCM was nonzero without a listening verdict.
[Private retained pair](../build/race-drive-v7/6247ff8-championship-pair.json)
and [review, excluded attempt and limits](../build/race-drive-v7/6247ff8-championship-review.json).

All 256 original and 244 qualified grid-through-menu mode samples were 320×200.
All 254 original and 243 qualified racing window samples reported Wine outer/
client rectangles `(0,0,320,200)`, foreground and not iconic. The older
intermittent presentation growth did not recur; its cause remains open. These
observations do not establish host Wayland activation or DirectDraw internals.

An earlier qualified attempt received SIGTERM while racing and is excluded.
Its signal sender was not captured. The passing retry's Linux signal-info
supervisor recorded no signals; this does not identify the earlier cause or
establish a fix. On recurrence retain the sender and launcher teardown phase;
on presentation recurrence correlate display/activation/surface calls with
state, window and mode traces. This checkpoint predates the point-transform
conversion and does not establish full physics, Championship progression,
multiplayer, exhaustive assets, timing or pixel/audio fidelity. Live progress:
`python tools/port_status.py`.

## Reviewed four-point integration

At `17b8f0c`, serial authenticated-original and qualified-image controls each
completed one Coop solo Championship on track 0: three laps, last-place results
and quit, stable menu return and normal exit. Game, observer, driver, launcher
and foreground supervisor statuses were zero; neither supervisor captured a
signal. Both midrace, finish, results and stable-menu image sets were inspected
directly at native 320×200 resolution. Nonzero PCM was captured without a
listening or audio fidelity verdict.
[Private retained pair](../build/race-drive-v7/17b8f0c-championship-pair.json)
and [review and limits](../build/race-drive-v7/17b8f0c-championship-review.json).

All 252 original and 248 qualified grid-through-menu mode samples were 320×200.
All 250 original and 246 qualified racing window samples reported Wine outer/
client rectangles `(0,0,320,200)`, foreground and not iconic. The older
intermittent presentation growth did not recur; its cause and prior interrupt
causes remain open. These samples do not establish Wayland activation or
DirectDraw surface internals. Revisit a recurrence with display/activation/
surface calls correlated with state/window/mode samples, and capture a signal
sender and teardown phase on interruption.

This checks the ordinary game path after the four-point transform. It predates
the vehicle-state/smoothing pair and does not establish full physics,
Championship progression, multiplayer, exhaustive assets, timing or pixel/audio
fidelity. Live progress: `python tools/port_status.py`.

## Reviewed vehicle-state/smoothing integration

At `6c76db2`, serial authenticated-original and qualified-image controls each
completed one Coop solo Championship on track 0: three laps, last-place results
and quit, stable menu return and normal exit. Game, observer, driver, launcher
and foreground supervisor statuses were zero; neither supervisor captured a
signal. Midrace, finish, results and stable-menu images were inspected directly
at native 320×200 resolution. Nonzero PCM was captured without a listening or
audio fidelity verdict.
[Private retained pair](../build/race-drive-v7/6c76db2-championship-pair.json)
and [review and limits](../build/race-drive-v7/6c76db2-championship-review.json).

All 260 original and 256 qualified grid-through-menu mode samples were 320×200.
All 259 original and 255 qualified racing window samples reported Wine outer/
client rectangles `(0,0,320,200)`, foreground and not iconic. The older
intermittent presentation growth did not recur; its cause and prior interrupt
causes remain open. These observations do not establish Wayland activation or
DirectDraw surface internals. Revisit presentation recurrence with display/
activation/surface calls correlated with game state, window and mode samples;
capture signal sender and teardown phase on interruption.

This checks one ordinary game path after the vehicle-state/smoothing pair. It
does not establish full physics, Championship progression, multiplayer,
exhaustive assets/tracks, timing, pixel/audio fidelity or later commits. Live
progress: `python tools/port_status.py`.

## Reviewed wrong-way timer integration

At `701206f`, serial authenticated-original and qualified-image controls each
completed one Coop solo Championship on track 0: three laps, last-place results
and quit, stable menu return and normal exit. Game, observer, driver, launcher
and foreground supervisor statuses were zero; neither supervisor captured a
signal. Midrace, finish, results and stable-menu images were inspected directly
at native 320×200 resolution. Nonzero PCM was captured without a listening or
audio fidelity verdict.
[Private retained pair](../build/race-drive-v7/701206f-championship-pair.json)
and [review and limits](../build/race-drive-v7/701206f-championship-review.json).

All 247 original and 259 qualified grid-through-menu mode samples were 320×200.
All 245 original and 257 qualified racing window samples reported Wine outer/
client rectangles `(0,0,320,200)`, foreground and not iconic. Earlier intermittent
presentation growth did not recur; its cause and prior interruption causes
remain open. These observations do not establish Wayland activation or
DirectDraw surface internals. Revisit presentation recurrence with display/
activation/surface calls correlated with game state, window and mode samples;
capture signal sender and teardown phase on interruption.

This checks one ordinary game path after the wrong-way timer recovery. It does
not establish warning presentation, full physics, Championship progression,
multiplayer, exhaustive assets/tracks, timing, pixel/audio fidelity or later
commits. Live progress: `python tools/port_status.py`.


## Reviewed spline-helper integration

At `612d05b`, serial authenticated-original and qualified-image controls each
completed one Coop solo Championship on track 0: three laps, last-place results
and quit, stable menu return and normal exit. Game, observer, driver, launcher
and foreground supervisor statuses were zero; neither supervisor captured a
signal. Midrace, finish, results and stable-menu images were inspected directly
at native 320×200 resolution. Nonzero PCM was captured without a listening or
audio fidelity verdict.
[Private retained pair](../build/race-drive-v7/612d05b-championship-pair.json)
and [review and limits](../build/race-drive-v7/612d05b-championship-review.json).

All 249 original and 248 qualified grid-through-menu mode samples were 320×200.
All 247 original and 246 qualified racing window samples reported Wine outer/
client rectangles `(0,0,320,200)`, foreground and not iconic. Earlier intermittent
presentation growth did not recur; its cause and prior interruption causes
remain open. These observations do not establish Wayland activation or
DirectDraw surface internals. Revisit presentation recurrence with display/
activation/surface calls correlated with game state, window and mode samples;
capture signal sender and teardown phase on interruption.

This checks one ordinary game path after the centroid and spline-lookup
conversions. It does not establish complete loader/AI behavior, Championship
progression, multiplayer, exhaustive assets/tracks, timing, pixel/audio fidelity
or later commits. Live progress: `python tools/port_status.py`.

## Menu car drawing control on `06f41c2`

The authenticated original and the qualified car-draw executable completed a
single-player Coop Championship race on track 0: three laps, sixth-place PL1
results, stable main-menu return and normal exit. The completed original and
qualified runs each used four Return sends under the same adaptive input policy.
The selected menu, mid-race, finish, results and return images were inspected
at their native 320×200 size, including the three-car selector. Both runs retained
nonzero PCM; it was not listened to and supplies no audio-fidelity verdict.

The [paired evidence](../build/race-drive-v7/06f41c2-championship-pair.json) and
[direct image review](../build/race-drive-v7/06f41c2-championship-review.json)
bind inputs, captures, traces, output hashes, native Wine window samples and
normal observer/driver/launcher/supervisor statuses. Completed racing/menu samples
remained 320×200 with no observed iconic window. This is one scenario per image,
not exhaustive assets, timing, multiplayer, pixel or audio equivalence.

Two earlier qualified attempts were interrupted by SIGTERM. A direct Python
supervisor attributed the sender to the Codex process host; the earlier outer
`uv` relay had obscured that attribution. Their partial files and nonnormal
statuses remain linked in the paired evidence. Collecting completed tool handles
and using foreground supervision preceded the completed retry; a causal fix is
not established. These interruptions are not normal race completions.

Those partial attempts used five Return sends and captured an extra main menu;
one first captured the language caption without flags. Later captures show flags
normally in the same image. Startup/held-key transition timing and its cause
remain open, with a controlled startup timeline/frame trace as the revisit
trigger. Prior display-growth/interruption observations are not declared fixed.
This pair predates the subsequent script-frame C port.

## Menu script-frame integration on `dc336ea`

Serial authenticated-original and qualified controls each completed three laps
of one Coop solo Championship on track 0 and displayed sixth-place PL1 results.
The qualified control returned to the main menu using the ordinary adaptive
driver policy. The original remained at Retry/Quit beyond that policy's return
deadline. Separately logged assistance focused its owned Ignition X window and
sent Down, without an additional Return. A later raw capture showed the main
menu; the final two captures showed credits with menu-active state. Both game,
observer, driver, launcher and supervisor exits were zero. The original return
is an assisted diagnostic, not an unassisted policy success or identical key
sequence comparison.
[Retained pair](../build/menu-script-next/championship-pair-v1.json) and
[direct image review and limits](../build/menu-script-next/championship-review-v1.json).

The original root/current mode grew from 320×200 to 1024×768 before the finish
capture, retaining game content in the upper-left 320×200 region. Its grid-to-menu
samples included 218 at 320×200 and 314 at 1024×768. The qualified run's 259
samples and reviewed images remained 320×200. Native Wine window queries kept
reporting a 320×200 foreground, noniconic game window. Display growth therefore
also occurs in the authenticated original; this does not explain the mode
transition, host activation, input delay or DirectDraw surface behavior. Neither
the added focus nor Down is established as the cause of return. Revisit with
mode/activation/surface calls correlated with state and input timelines.

The original used five initial Return sends, including an extra main-menu
capture; the qualified run used four. This timing variation is not exclusive
to a qualified C image. Menu/car selection, midrace, finish, results and return
images were reviewed without cropping or resizing. Nonzero PCM was recorded
without listening. These controls do not establish full script/raster coverage,
Championship progression, exhaustive tracks/assets, multiplayer, timing, pixel
or audio fidelity, or validate later commits. Live progress is reported by
`python tools/port_status.py`.

## Automatic-gear integration on `8c62ecd`

Serial authenticated-original and qualified controls each completed one Coop
solo Championship on track 0: three laps, sixth-place PL1 results, quit and
stable main-menu return. Game, observer, driver, launcher and supervisor exits
were zero, with no captured signals or extra return assistance. Selected menu,
midrace, finish, results and menu-return images were reviewed directly at their
raw 320×200 resolution. Nonzero PCM was recorded without listening.
[Retained pair](../build/race-gear-next/championship-pair-v1.json) and
[direct image review and limits](../build/race-gear-next/championship-review-v1.json).

The original's 243 grid-through-menu mode samples and the qualified run's 255
samples remained 320×200. Their 241 and 254 racing window samples reported a
320×200 foreground, noniconic Wine window. Earlier intermittent display growth
and interruptions did not recur in these samples; their causes remain open.
These queries do not establish host activation or DirectDraw surface internals.

The original used six initial Return sends, including a white transition
sample, intro and main menu before Championship/Coop selection. The qualified
run used four. The complete input traces and unmodified captures are retained;
startup/input timing variation is not exclusive to a C image. This pair checks
one ordinary integration path after the gear conversion, without establishing
identical timing, full gear/physics coverage, progression, exhaustive tracks or
assets, multiplayer, pixel or audio fidelity. It predates the subsequent spatial
sound C work. Live progress: `python tools/port_status.py`.

## Reviewed spatial-sound integration

At `bdc1d53`, serial authenticated-original and qualified-game runs completed
one Coop solo Championship on track 0, including three laps, sixth-place
results/quit, stable main-menu return and normal game, driver and launcher
exits. Midrace, finish, results and menu captures were inspected directly at
320×200. PCM was nonzero; no listening or audio-fidelity verdict is implied.
[Private retained pair](../build/race-spatial-next/championship-pair-v2.json) and
[review and exclusions](../build/race-spatial-next/championship-review-v2.json).

The original needed five menu Returns and the qualified game four under the
same adaptive policy; one qualified capture is a white transition. Grid
captures show loading transitions. This does not establish identical inputs,
timing, presentation or physics. Sampled racing-through-menu display modes
stayed 320×200; Wine foreground/noniconic observations do not resolve host
activation or DirectDraw surfaces. Earlier intermittent display/input causes
remain open.

The first original attempt stalled before completing a lap and was stopped
with an explicitly recorded owned SIGTERM (launcher143). Its captures and
controls are retained, but the signal interrupted copying of raw game traces.
[Failed-control record](../build/race-spatial-next/championship-original-default-failure-v1.json).
It is excluded from the successful pair. Revisit a stall with retained raw
car/input/frame/window/surface traces and a controlled exit that preserves
those traces. These runs do not establish Championship progression,
multiplayer, exhaustive tracks/assets, pixel/timing/audio fidelity or later
commits. See `python tools/port_status.py` for live progress.

## Reviewed dynamic-volume integration

At `c23cf26`, serial authenticated-original and qualified-game controls completed
one Coop solo Championship on track0: three laps, sixth-place results/quit,
stable main-menu return and normal game, driver and launcher exits. Menus,
midrace, finish, results and menu return were inspected directly at320×200.
Nonzero PCM was captured without a listening or audio-fidelity verdict.
[Private retained pair](../build/race-doppler-next/championship-pair-v2.json) and
[review and limits](../build/race-doppler-next/championship-review-v2.json).

The first qualified control was interrupted before finishing. Its supervisor
recordedSIGTERM from the command-group leader; the upstream initiator/reason
remains unknown. A subsequent key-release failed during display teardown.
Raw states, car, window and input traces were retained. The retry directly
executed the same venv Python supervisor with parent/sender process names and
IDs plus foreground heartbeats; the inner launcher, v8 game driver, observer
and policy were unchanged. It completed without signals, which does not
explain the earlier interruption.
[Excluded interrupted control](../build/race-doppler-next/championship-linked-default-interruption-v1.json).

Both successful controls used four menu Returns under the same adaptive
policy; actual timing and steering differed. Grid captures show loading
transitions. Sampled racing-through-menu modes stayed320×200. These samples
do not establish display/pixel/timing/physics/audio fidelity, host activation,
DirectDraw surfaces, progression, multiplayer, exhaustive assets or later
commits. On a recurrence retain raw car/input/frame/window/surface traces and
inspect the sender/parent chain before attribution. Live progress comes from
`python tools/port_status.py`.

## Reviewed quad and elimination-emitter integration

At `9544a83`, serial authenticated-original and qualified-image runs completed
one CooP single-player Championship on track 0. Both observed startup, menus,
loading, racing, three completed laps, PL1 sixth-place results/quit and stable
menu return. Game, observer, driver, launcher and supervisor then exited zero.
Menu, midrace, finish, results, retry/quit and menu-return/stable images were
inspected directly. Original results were 3:47:08; qualified results were
3:51:82. The same adaptive pilot was used; actual key counts, timing and
steering differed.
[Retained pair](../build/race-elimination-next/championship-pair-v1.json) and
[review and limits](../build/race-elimination-next/championship-review-v1.json).

Original required five menu Returns and qualified four; both selected
Championship and CooP. Grid captures caught black/iris transitions. Selected
root captures and 248 original/253 qualified racing-through-menu mode samples
stayed 320×200. Native Wine racing samples (246/251) were foreground/noniconic
with 320×200 rectangles; these do not establish host Wayland activation or
DirectDraw surface state. Both PCM captures were nonzero; no listening or
audio-fidelity verdict is implied.

The first original attempt was excluded after SIGTERM 15 from the Codex host
PID 12328 before finish. Raw traces and the sender/parent chain were retained.
Both successful controls used a foreground PTY shell waiting for the same
Python supervisor; inner launcher, driver, observer, input policy and runtime
were unchanged. No signal recurred, which does not explain its upstream trigger.
[Interruption evidence and revisit trigger](../build/race-elimination-next/championship-original-control1-interruption-v1.json).

This is integration after the quad and emitter ports. It does not establish
Pursue/Elimination gameplay, Championship progression, multiplayer, exhaustive
tracks/assets, actual target call counts, pixel/timing/physics/audio fidelity
or later commits. Function-level caller coverage remains separate.


## Reviewed attached-sprite and settings integration

At `a51db41`, serial authenticated-original and qualified controls each completed
one CooP solo Championship on track 0: three laps, PL1 sixth-place results,
one point, quit and stable main-menu return. Game, observer, driver, launcher
and foreground supervisor exited zero without signals. All selected menu,
loading-transition, midrace, finish, results and return images were inspected
directly at 320×200. Original results were 3:45:18; qualified results were
3:52:03. Both used four initial Returns under the same adaptive policy; actual
timing and driving differed. No extra return assistance was used.
[Retained pair](../build/race-settings-next/championship-pair-v1.json) and
[review and input-variation investigation](../build/race-settings-next/championship-review-v1.json).

Both race Quit selections were visible. The stable original main menu appeared
to highlight Single Player, while the qualified capture appeared to highlight
Quit. This was an image interpretation; logical selection was not recorded.
Driver code and raw controls/capture/state traces were reviewed; they do not
record the complete postfinish key-state and menu-selection timeline. The later
chunk integration repeat below sampled equal logical selections. The cause remains open, with
no regression or fix attributed from these unequal-input controls. Revisit with
a controlled original/qualified menu-return repeat recording those values and
all keydown/up events alongside captures and state transitions.

All 246 original/254 qualified grid-through-menu mode samples stayed 320×200.
All 245/251 racing Wine samples were foreground/noniconic with 320×200 outer
and client rectangles. These observations do not establish host activation or
DirectDraw surface internals. Both PCM samples were nonzero without listening.
Earlier intermittent interruption/display/input causes are not declared fixed.

This covers one ordinary integration path after attached sprite and settings
persistence. It does not establish full network/teardown behavior, Championship
progression, multiplayer, exhaustive tracks/assets, instrumented target call
counts or pixel/timing/physics/audio fidelity. Live progress comes from
`python tools/port_status.py`.


## Reviewed chunk resource integration

At `a698688`, serial authenticated-original and qualified controls each completed
one CooP solo Championship on track 0: three laps, sixth-place PL1 results, one
point, quit and stable main-menu return. Game, observer, driver, launcher and
foreground supervisor exited zero without signals or extra return assistance.
All 13 original and 14 qualified menu, loading-transition, midrace, finish,
results and return captures were inspected directly at their raw 320×200 size.
Original results were 3:58:78; qualified results were 3:45:67. Both recorded
nonzero PCM without listening or an audio-fidelity verdict.
[Retained pair](../build/chunk-parser-next/championship-pair-v1.json) and
[direct review and limits](../build/chunk-parser-next/championship-review-v1.json).

The original used four initial Returns and qualified five under the same
adaptive policy. The qualified captures include a main-menu page between title
and Championship; the original advances directly to Championship. Actual input
timing and driving differed. All 260 original/246 qualified grid-through-menu
mode samples remained 320×200. All 256/243 racing Wine samples were foreground,
noniconic, with 320×200 outer/client rectangles. These observations do not
establish host activation or DirectDraw surface state.

A read-only observer additionally sampled menu selection/page fields and the
actual held, press-event, edge and latch keyboard arrays, with host command
begin/end bounds and capture times. Both returned menus sampled logical
selection 0 and page saved-selection 0; all sampled postfinish menu-active key
arrays were clear. The apparent outline/highlight variation in captures does
not establish a different logical selection. This repeat does not recover
state from the earlier uninstrumented images.
[Sampled timeline and command/capture correlation](../build/chunk-parser-next/menu-input-review-v1.json).

Samples were non-atomic, nominally 40 ms apart, with maximum elapsed gaps of
256/230 ms. Command bounds are not exact OS-event timestamps. The appearance
cause remains open; revisit with per-frame widget selected-slot/handle/surface
observations correlated with logical state and exact input delivery. Earlier
interruption/display/input causes are not declared fixed.

This covers one ordinary integration path after the chunk loader/parser ports.
It does not establish full malformed-input/asset coverage, Championship
progression, multiplayer, exhaustive tracks, instrumented target call counts,
pixel/timing/physics/audio fidelity or later commits. Live progress comes from
`python tools/port_status.py`.

## Reviewed model-loader integration

At `955703d`, serial authenticated-original and qualified-image controls completed
one Coop solo Championship on track 0: three laps, sixth-place PL1 results,
one point, quit, stable menu return and normal game/observer/driver/launcher/
supervisor exits. Neither supervisor captured a signal. Every actual initial
menu image, grid, midrace, finish, results, selected-quit and returned-menu image
was directly inspected at 320×200. Grid and first return captures caught iris
transitions. Both used four initial Returns under the same adaptive policy;
race times and actual key timings differ. Nonzero PCM was retained without a
listening or audio-fidelity verdict.
[Private pair](../build/menu-model-load-next/championship-pair-v1.json),
[review and limits](../build/menu-model-load-next/championship-review-v1.json),
[menu/input samples](../build/menu-model-load-next/menu-input-review-v1.json).

The sampled X modes and native Wine racing rectangles stayed 320×200;
foreground queries succeeded and racing samples were noniconic. Returned menus
sampled logical selection zero on both images. The final original keyboard
sample retained index 69 in three arrays while the qualified final arrays were
clear; the raw values and command bounds remain recorded without a causal
interpretation. These non-atomic samples can miss events and do not establish
exact OS key timing, surface/display equivalence or explain earlier display,
input or interruption observations. This covers ordinary integration after the
model loader and its helpers; it does not measure their call counts, establish
Championship progression, multiplayer, exhaustive assets/tracks, timing,
pixel/audio fidelity or validate later commits.

## Reviewed record-menu integration

At `3733b20`, serial authenticated-original and qualified controls each completed
one Coop solo Championship on track 0: three laps, sixth-place PL1 results,
one point, quit and stable main-menu return. Both then selected Best Times,
displayed the Total records for Moosejaw Falls, and returned to a stable main
menu. All game, observer, driver, launcher and supervisor exits were zero,
without signals or extra focus assistance. All 17 actual captures per image
were inspected directly at their raw 320×200 size. Original results were
3:44:40; qualified results were 3:48:21. Nonzero PCM was retained without
listening or an audio-fidelity verdict.
[Retained pair](../build/menu-input-batch-next/championship-pair-v1.json) and
[direct image review and limits](../build/menu-input-batch-next/championship-review-v1.json).

Both used four initial Returns under the same adaptive race policy. The added
records policy observed main-menu selection 0, sent Down three times to logical
selection 3, then Return and Escape. Both sampled a different two-item records
page at depth 2 and the original main page at depth 1 with selection 3 afterward.
The displayed five record rows and times agreed in this direct UI observation;
this is not pixel or timing equivalence. Grid and initial menu-return captures
show iris transitions. Actual race inputs and timing differed.

All 250 original and 255 qualified grid-through-records-return mode samples
stayed 320×200. Their 242 and 245 native racing window samples were foreground,
noniconic and 320×200. These non-atomic queries do not establish host activation,
DirectDraw surface internals or explain earlier intermittent display, input or
interruption observations; those causes remain open. This pair covers ordinary
integration after the script-command and record-rendering ports. It does not
measure target call counts, certify later input ports, Championship progression,
multiplayer, exhaustive assets/tracks, physics, timing, pixel or audio fidelity.
Live progress comes from `python tools/port_status.py`.

## Reviewed preview and page-key integration

At `bcb7c5e`, serial authenticated-original and qualified controls each completed
one Coop solo Championship on track 0: three laps, PL1 sixth-place results,
one point, quit and stable main-menu return. Both then visited Best Times,
displayed Total records for Moosejaw Falls, and returned to a stable main menu.
Game, observer, driver, launcher and foreground supervisor exited zero, with no
captured signals or extra return assistance. All 17 actual captures per image
were directly inspected at their raw 320×200 size. Original results were
4:06:57; qualified results were 3:54:72. Bounded nonzero PCM was retained without
listening or an audio-fidelity verdict.
[Retained pair](../build/menu-input-batch-next/championship-pair-v2.json) and
[direct image review and limits](../build/menu-input-batch-next/championship-review-v2.json).

Both used four initial Returns under the same adaptive policy; actual timing,
steering and race outcomes beyond PL1 differed. The grid and first menu-return
captures show iris transitions. Both sampled logical main selection 0 before
three Down sends, then Return into records and Escape back to selection 3.
The five visible record rows/times agreed. These observations do not establish
pixel or timing equivalence. The copied retry-reference image is an input
template and is excluded from the 17 new captures.

All 272 original and 261 qualified grid-through-records-return mode samples
stayed 320×200. Their 264 and 252 native Wine racing-window samples were
foreground, noniconic and 320×200. Non-atomic samples do not establish host
Wayland activation or DirectDraw surface state; earlier intermittent display,
input and interruption causes remain open. This pair checks ordinary integration
after the preview/page-key C changes, without instrumented target call counts,
complete parent coverage, Championship progression, multiplayer, exhaustive
assets/tracks, full physics, timing, pixel or audio fidelity. It predates the
subsequent defaults/apply-settings ports. Live progress comes from
`python tools/port_status.py`.

## Settings integration game controls

At `a9ae24d`, serial authenticated-original and qualified controls each completed
one Coop solo Championship on track 0: three laps, PL1 sixth place, one point,
quit and stable menu return. Both visited Best Times for Moosejaw Falls and
returned to a stable menu. Original finished in 3:46:57 and qualified in
3:58:76. All 17 actual 320×200 captures per run were directly inspected; the
copied retry reference is an input template. Game, observer, driver, launcher
and foreground supervisor exited zero with no captured signals. Bounded nonzero
PCM was retained but not listened to. [Pair evidence](../build/menu-input-batch-next/championship-pair-v3.json)
and [direct image review](../build/menu-input-batch-next/championship-review-v3.json).

Each run used four initial Returns and the same adaptive input policy; timing and
race outcomes differed. The grid and first menu-return images show iris
transitions. The visible Best Times rows agreed. All 253 original and
265 qualified grid-through-records-return mode samples were 320×200;
244 and 256 sampled Wine racing windows were foreground,
noniconic and 320×200. These non-atomic samples do not establish host Wayland
activation or DirectDraw surface state. Earlier intermittent display, input and
interruption causes remain open. This bounded route does not establish target
call counts, complete parent behavior, multiplayer, Championship progression,
all assets or tracks, physics, timing, pixel or audio fidelity. It predates the
pause-menu follow-up. Live counts: `python tools/port_status.py`.

## Automatic pause/quit return on `107f867`

The [authenticated original](../build/game-smoke/a9fd3547d9e976ffd4f429b2ea3f0643c0dc1f77/5e3df908c8394493996cea1698010bbc/result.json)
and [qualified game](../build/game-smoke/a9fd3547d9e976ffd4f429b2ea3f0643c0dc1f77/a3927596eae841d191e6b064a35ec2f3/result.json)
passed `--through return --start-race --seconds 40` in separate private Wine
prefixes on Xwayland. The observer recorded these first checkpoint times in ms:

| Image | Responsive startup | Active menu | Load | Advancing non-demo race | Menu return |
| --- | ---: | ---: | ---: | ---: | ---: |
| Original | 1405 | 1405 | 9303 | 9587 | 19112 |
| Qualified | 883 | 883 | 8740 | 8906 | 18535 |

Both traces show four Return inputs before racing, six racers and the
Escape, Down, Down, Return, Y quit sequence. Both runs ended at the observer
deadline after menu return. This is an early quit, without a finish, results,
normal-exit observation, visual or audio verdict. It checks one single-player
route after the pause and network changes. It does not exercise a live
multiplayer session or establish which network functions ran.

### Scene and sampler qualification, tree `60bd29feb722806af663407346094e8373909aee`

Private v10 Championship captures and telemetry:
[retail](../build/race-drive-v10-records/2b2401a54ace443188ad3e71d10081b9/inputs.json)
and [qualified](../build/race-drive-v10-records/e567fa4ef97445d3aa9a185705ab46a1/inputs.json).
Both used the same disc and keyboard pilot policy in isolated Wine sessions.
In each directory see `states.txt`, `driver-events.jsonl`, `finish-state.json`,
`best-times-route.json`, `audio.json`, `race-audio.s16le` and the PNGs.

The observer marked menu/load/race/return at 638/10553/10787/262619 ms
and 794/8818/8972/269753 ms respectively; both exited normally (0).
In each, PL1 finished three laps, sixth of six (3:50.02 and 3:58.93).
The 18 and 17 inspected captures include language and car selection, racing
with HUD, finish, Track Results, Track Score, the unsuccessful championship
prompt, Quit, stable main menu, Best Times for Moosejaw Falls and menu return.
The grid shots are near-black transitions. The two game stream samples
contained 17,199 and 16,758 stereo frames at 22,050 Hz; signed 16-bit
absolute peaks 15,378 and 15,117, RMS 3,265.14 and 3,066.53. This checks
signal, not listening quality. The pilot reacts to telemetry; inputs, times
and rival order differ. These observations do not prove identical rendering,
audio, gameplay or timing, progression after a top-three finish, multiplayer
behavior or execution of either specific port during the race.

### Race packet qualification, tree `219df6447990c61a59e9061ed2fdd41ccff1ac01`

The same private v10 policy and disc produced isolated Wine runs
[retail](../build/race-drive-v10-records/0694e50a4f54448fa45818cee1e213f9/inputs.json)
and [qualified](../build/race-drive-v10-records/c152933a1c8e419ea1564836d52fcb88/inputs.json).
See each directory's `states.txt`, `driver-events.jsonl`, `finish-state.json`,
`best-times-route.json`, PNGs, `audio.json` and `race-audio.s16le`.
Menu/load/race/return were observed at 586/8729/8899/252093 ms and
725/9039/9266/273369 ms. Both processes exited 0. All 17 captures
per run were inspected: language/title, Championship, Coop car selection,
grid transition (almost black), racing with HUD, three-lap finish, results,
score, failed Championship prompt, Quit, stable menu, Moosejaw Falls Best
Times and return. PL1 placed sixth (3:41.08 and 4:00.54); rival order and
times differ under the telemetry-driven pilot. The two 22,050 Hz signed
16-bit stereo samples contained 17,199 and 16,758 frames, peaks 14,889
and 14,204, RMS 3,289.48 and 3,304.67. These are signal checks, not
listening tests. This is single-player integration, not packet-path
coverage, live multiplayer, identical gameplay, image or audio fidelity.

### Texture pipeline qualification, tree `cf5fd6de8f0ec19b9ee07db3528b7b39c738a951`

With the same v10 pilot and authorized disc, the
[original](../build/race-drive-v10-records/c653e5307d4d416bab28474c0eb31659/inputs.json)
and [qualified](../build/race-drive-v10-records/edb06b7835244b05bb5d0ed005116b40/inputs.json)
runs reached menu/load/race/return at 620/8802/8977/272291 ms and
629/8779/8999/261529 ms. Both exited 0. See `states.txt`,
`driver-events.jsonl`, `finish-state.json`, `best-times-route.json`,
`audio.json`, `race-audio.s16le` and the captures in each directory.
The 17 inspected PNGs per executable showed the language and title,
Championship and Coop selection, a narrow grid-transition aperture,
a rendered race with HUD, finish (three laps), results, score, failed
Championship prompt, Quit, main menu, Moosejaw Falls Best Times and
return. PL1 was sixth in 4:00.97 and 3:48.81. Other places, timings
and transition phases varied. Audio samples at 22,050 Hz stereo signed
16-bit contained 17,199 and 16,758 frames, peak 15,077 and 14,447,
RMS 3,241.93 and 3,378.34. This does not establish identical pixels,
gameplay, perceptual audio fidelity or use of every texture routine.

### Startup and menu setup, tree `9173ca19d0b1f087f15b6a461f5349a9729774a5`

The [original](../build/race-drive-v10-records/9daa2fa11d5b45f5b1a4b4de9944f644/inputs.json)
and [qualified repeat](../build/race-drive-v10-records/95ca3efd143f4d8fbed9b7a696403ffd/inputs.json)
used the same authorized disc, v10 pilot and observer in separate sessions.
Menu/load/race/return times were 585/8712/8877/253713 ms and
976/9026/9364/279641 ms (`states.txt`); both exited 0. The 17 inspected
captures per run showed language, title, Championship and Coop selection,
a small opening grid aperture, race and HUD, three laps, finish and results,
score, retry/quit, menu return, Moosejaw Falls Best Times and menu return
again. PL1 finished sixth in 3:42.55 and 4:07.71; other places, times,
controls and transition phases differed. See `finish-state.json`,
`driver-events.jsonl`, `best-times-route.json` and the PNGs in each run.
The `race-audio.s16le` samples match `audio.json`: 17,199 and 16,317 signed
16-bit 22,050 Hz stereo frames, peaks 14,204 and 13,296, RMS 3,360.18 and
3,270.68. This demonstrates signal and route coverage, not equivalent
pixels, listening quality, every setup path or identical gameplay.

**Excluded attempt.** The [first qualified run](../build/race-drive-v10-records/c33fe478c79848129ac3fe929e252386/controls.log)
stopped on the pilot's 32-second progress guard. Both binaries reported
155 → −156 → 157 on the 179-section track. The signed modular accumulator
in `drive.py` counted that as +47 then −45. The first qualified controls
thus show a temporary high of 382 at 167866 ms, not passed by lap index 2,
section 21 at 199938 ms. `driving.txt` still advances to section 22 at
200436 ms; `stalled.png` shows the active race. This is a pilot high-water
artifact, not evidence of a frozen game. The qualified repeat did not
change the guard, input policy, observer or executable.

## Interactive play and ghost recording

`port_smoke.py` enforces a 5–3600 s duration and runs inside `run-build-scratch.py`,
which deletes its scratch game folder (including any saved ghosts) on exit. For
open-ended play and recording persistent [`.GST` ghost files](formats/gst.md),
use [`tools/port_play.py`](../tools/port_play.py):

```sh
# Run the authenticated original IGN_WIN.EXE and archive recorded ghosts to build/ghosts/original/
uv run --frozen python tools/port_play.py

# Load those original ghosts into the qualified pure C build (archives new saves to build/ghosts/build/)
uv run --frozen python tools/port_play.py --target build --load-ghosts

# Compare matching .GST files between build/ghosts/original/ and build/ghosts/build/
uv run --frozen python tools/port_ghost_diff.py
# Or compare two explicit files (add --json for structured output)
uv run --frozen python tools/port_ghost_diff.py build/ghosts/original/MOOSEJAW.GST build/ghosts/build/MOOSEJAW.GST
```

- `port_play.py` stages disc assets once into `build/play-original/` (default) or
  `build/play/` (`--target build`), uses a dedicated Wine prefix
  (`build/play-wine`, refusing `runtime/wine-msvc420`), refuses to stage inside
  `build/port-proofs/`, and launches under nested 1024×768 Xwayland on Wayland
  (or `--display wine` for Wine's virtual desktop fallback).
- On normal exit or `Ctrl+C`, any new or modified `.GST` files in `GHOSTS/` are
  copied into `build/ghosts/<target>/` with size check (`0x49d4c` bytes),
  header summary (`car`, `track`, `time_seconds`, `name`), and SHA-256.
- Existing saves and ghosts are preserved across runs; pass `--restage` to
  re-extract from `game.gog`, `--load-from DIR` for a custom ghost folder, or
  `--stage-only` to prepare directories without launching Wine.
- Because `port_play.py --target build` verifies a receipt for `HEAD^{tree}`,
  commits made without a matching local receipt (for example with `--no-verify`)
  will be refused until a receipt exists for `HEAD^{tree}`; previously staged
  `build/play/IGN_WIN.EXE` remains runnable.
- The local `build/ghosts/original/MOOSEJAW.GST` recording (see
  [`gst.md`](formats/gst.md#recorded-original-sample)) loaded in the staged pure
  C build for tree `82515167f8a5159756136e5dfcc92c01d1bedfbc`; this does not
  verify full race parity or byte-identical ghost saving.
