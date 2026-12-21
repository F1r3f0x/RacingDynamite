# Windows Global Variable & Memory Map (`IGN_WIN.EXE`)

Authoritative summary of key global variables in the authenticated Windows PE executable `IGN_WIN.EXE` (image base `0x00400000`). Every VA and identifier below matches the post-remediation pure C port in [`decomp/`](../../decomp).

* **Complete machine-readable inventory (2,675 globals):** [`decomp/matching.json`](../../decomp/matching.json)
* **Shared loader-zero views:** [`decomp/zero_fill.json`](../../decomp/zero_fill.json)
* **Historical rename map (`456` symbols):** [`tracking/renames.json`](../../tracking/renames.json) and [symbol_renames.md](../symbol_renames.md)

---

## 1. Platform, Window & Frame Timer

| VA | Type | Canonical Symbol | Purpose |
| :--- | :--- | :--- | :--- |
| `0x004799B8` | `double[]` | `g_timerDeltaFactors` | Frame timer scaling constants |
| `0x004799F0` | `double` | `g_timerMaximumDelta` | Frame delta upper cap |
| `0x00493720` | `uint32_t` | `g_nativePerfFrequencyAvailable` | `1` when `QueryPerformanceCounter` is supported |
| `0x00493728` | `int32_t` | `g_nativeFullscreen` | Fullscreen vs. windowed flag |
| `0x0049372C` | `int32_t` | `g_nativeIsChangingDisplayMode` | Re-entrancy guard during display-mode transitions |
| `0x00493734` | `int32_t` | `g_nativeStage` | Master app stage (`0` = Init, `1` = Running, `2` = Shutdown) |
| `0x00493738` | `HWND` | `g_nativeSurfaceWindow` | DirectDraw surface target window handle |
| `0x00493740` | `char[]` | `g_nativeWindowClassName` | Win32 window class name |
| `0x00493778` | `char[]` | `g_nativeWindowTitle` | Win32 window title |
| `0x00494984` | `int32_t` | `g_timerFrameRateEstimate` | Smoothed FPS integer estimate |
| `0x004BA6E0` | `int32_t` | `g_nativeSurfaceWidth` | Requested surface width (`320`, `640`, `800`) |
| `0x004BA6E4` | `int32_t` | `g_nativeSurfaceHeight` | Requested surface height (`200`, `480`, `600`) |
| `0x004BA6E8` | `int32_t` | `g_nativeSurfaceBitDepth` | Requested color depth (`8` bpp) |
| `0x004BA6EC` | `int32_t` | `g_nativeBackbufferCount` | Flip-chain backbuffer count |
| `0x004C5348` | `int64_t` | `g_nativePerfFrequency` | `QueryPerformanceFrequency` result |
| `0x004C5360` | `HCURSOR` | `g_nativeCursor` | Active Win32 cursor handle |
| `0x004C5368` | `int64_t` | `g_nativeStartCounter` | Initial performance counter timestamp |
| `0x004C5398` | `HINSTANCE` | `g_nativeWindowInstance` | Win32 module instance handle |
| `0x004C539C` | `HWND` | `g_nativeWindow` | Main application window handle |
| `0x0054F970` | `int32_t` | `g_gameGraphicsInitErrorFlag` | Set to `1` on graphics mode creation failure |
| `0x00553000` | `int32_t` | `g_gameWidth` | Active game framebuffer width |
| `0x00563C10` | `int32_t` | `g_gameHeight` | Active game framebuffer height |
| `0x00563DB0` | `uint8_t*` | `g_gameSurfaceBuffer` | Active 8bpp framebuffer pointer |
| `0x006035F0` | `char[256]` | `g_gameErrorMessage` | Fatal graphics/startup error text buffer |

---

## 2. Master Game State & Persistent Settings

| VA | Type | Canonical Symbol | Purpose |
| :--- | :--- | :--- | :--- |
| `0x004BF580` | `MenuPersistentSettings` | `g_menuPersistentSettings` | Menu copy of 1,431-byte `ign_win.btz` |
| `0x00525E5C` | `int32_t` | `g_gameInRace` | `1` during active race loop |
| `0x00527F6C` | `int32_t` | `g_gameMode` | `0` = Championship, `1` = Single, `2` = Time Attack, `3` = Knock-Out |
| `0x00552FC0` | `int32_t` | `g_gameResolutionMode` | Resolution preset index (`0` = 320×200, `1+` = hi-res) |
| `0x00553290` | `int32_t` | `g_gameRaceLoadStage` | Race loading stage (`1` → `2` → `3` → `0`) |
| `0x00563C3C` | `int32_t` | `g_gameMenuState` | `1` when interactive menu loop is active |
| `0x00563D9C` | `int32_t` | `g_gameMenuSelected` | Menu transition / selection trigger flag |
| `0x00639394` | `int32_t` | `g_gameMainState` | `2` = CD prompt, `1` = init menus, `0` = normal dispatch |
| `0x006393A0` | `MenuPersistentSettings` | `g_gameSavedSettings` | Race copy of 1,431-byte `ign_win.btz` |

*(Derived aliases inside `g_gameSavedSettings`: `g_AudioCdTrackMode` `+0x0F7`, `g_savedCdAudioEnabled` `+0x0FB`, `g_raceTrackResults` `+0x1BB`, `g_gameLanguageId` `+0x593`.)*

---

## 3. Menu UI, `.CDP` Video & `.PFM` Script Player

| VA | Type | Canonical Symbol | Purpose |
| :--- | :--- | :--- | :--- |
| `0x0047C030` | `MenuBackgroundStorage` | `g_menuBackgroundStorage` | Background region list head + `"MenuBkg.dat"` |
| `0x0047E940` | `MenuSettingsText` | `g_menuSettingsText` | `"ign_win.btz"`, `"baltazar\\data\\menu.col"`, sound prompts |
| `0x0047EA50` | `MenuGhostFilenames` | `g_menuGhostFilenames` | Seven `GHOSTS\*.GST` paths deleted on reset |
| `0x004937BC` | `void*` | `g_menuSpatialGridBuffer` | Loaded `<TRACK>.SRF` buffer pointer |
| `0x00498730` | `MenuRasterContext` | `g_menuRasterContext` | Menu 3D raster context & clip bounds |
| `0x00499B95` | `uint32_t[256]` | `g_menuCdpDispatchTable` | Writable `.CDP` RLE opcode dispatch offsets |
| `0x004BCD50` | `void*` | `g_menuBackgroundBuffer` | Loaded 37,720-byte `MENUBKG.DAT` buffer |
| `0x004BE570` | `void*` | `g_menuModelObjects` | Menu 3D car preview object descriptors |
| `0x004BE5B0` | `uint8_t*` | `g_menuActivePalette` | Active 768-byte menu palette |
| `0x004BE5B8` | `MenuCdpStream` | `g_menuCdpStream` | Active `.CDP` intro playback stream |
| `0x004BE610` | `uint8_t*` | `g_menuShadeTablePtr` | Menu 64 KB shade/lookup table (`MENU.TAB`) |
| `0x004BE660` | `uint8_t*[]` | `g_menuTexturePages` | Menu preview texture page pointers |
| `0x004BE730` | `int32_t` | `g_menuResolutionMode` | Active menu resolution mode |
| `0x004BE818` | `LisaCamera*` | `g_menuCameraObject` | 3D menu preview camera |
| `0x004BE860` | `uint8_t*[]` | `g_menuShadeLookupPages` | Menu preview shade lookup pages |
| `0x004BE880` | `uint8_t*[6]` | `g_menuCdpFileBuffers` | Loaded `IGN1`, `IGN2`, `IGN3_0..3.CDP` buffers |
| `0x004C4C50` | `void*` | `g_menuModelChunkTable` | 12-byte `.PFM` `li00` descriptor table |
| `0x004C4C58` | `void*` | `g_menuModelChunkLi03Table` | Expanded `.PFM` `li03` records (32 B each) |
| `0x004C4C64` | `void*` | `g_menuModelChunkLi02Table` | Expanded `.PFM` `li02` records (28 B each) |
| `0x004C4C68` | `uint32_t[16]` | `g_menuModelSprites` | Sprite ID table referenced by `li03` |

---

## 4. Track Assets, Spatial Grid & AI Splines

| VA | Type | Canonical Symbol | Purpose |
| :--- | :--- | :--- | :--- |
| `0x00497EB8` | `int32_t[7]` | `g_raceCdTrackTable` | Default Red Book CD-DA track per circuit |
| `0x004984A0` | `int32_t[28]` | `g_raceTrackSequence` | Championship stage → track index lookup |
| `0x00498538` | `float[7][3][5]` | `g_TrackFlybyCameras` | Preset cinematic viewpoints (`X,Y,Z,pitch,yaw`) |
| `0x004C53A4` | `int32_t*` | `g_menuSpatialGridPtrsA` | Active `.SRF` `table1` pointer array |
| `0x004C53A8` | `int32_t*` | `g_menuSpatialGridNodes` | Active `.SRF` 24-byte `SrfTriangle` array |
| `0x004C53B4` | `int32_t` | `g_menuSpatialGridWidth` | `.SRF` grid cell count X |
| `0x004C53B8` | `int32_t` | `g_menuSpatialGridCellW` | `.SRF` cell width (`512`) |
| `0x004C53C0` | `int32_t*` | `g_menuSpatialGridPtrsB` | Active `.SRF` `table2` pointer array |
| `0x004C53C8` | `int32_t` | `g_menuSpatialGridCellH` | `.SRF` cell height (`512`) |
| `0x004C53D0` | `int32_t` | `g_menuSpatialGridHeight` | `.SRF` grid cell count Z |
| `0x004C53D4` | `int32_t*` | `g_menuSpatialGridCells` | Active `.SRF` 12-byte `MenuSpatialRaycastCell` grid |
| `0x004C53E0` | `MenuSpatialRaycastResult` | `g_menuSpatialRayResult` | Last 64-byte surface raycast hit |
| `0x00525E60` | `uint32_t*` | `g_pActiveMSH` | Loaded `<TRACK>.MSH` buffer |
| `0x00527F34` | `uint32_t*` | `g_pCarsMSH` | Loaded `CARS\CARS.MSH` buffer |
| `0x00527F74` | `uint8_t*` | `g_raceTrackShading` | 64 KB aligned `<TRACK>.SHD` buffer |
| `0x005287F8` | `int32_t` | `g_TrackSplineCount` | Active road-sequence section count |
| `0x0054F900` | `uint8_t*` | `g_pTrackCOL` | Loaded 776-byte `<TRACK>.COL` buffer |
| `0x0054F908` | `LisaObjectDescriptor*` | `g_posAnimatedDescriptors` | Per-`.PLC` object pose descriptors (32 B each) |
| `0x0054F9CC` | `uint32_t*` | `g_pActivePLC` | Loaded `<TRACK>.PLC` buffer |
| `0x00552E40` | `int32_t*` | `g_TrackSegmentTable` | Unpacked `.PLC` flag words (12 B per record) |
| `0x00552F40` | `char[12]` | `g_currentTrackBaseName` | Track file stem (`CANADA`, `AUSTRIA`, …) |
| `0x00552F60` | `void*` | `g_pTrackRoadSequence` | Ordered road chunk pairs (24 B per entry) |
| `0x00552FC4` | `int32_t` | `g_CurrentTrackIndex` | Active circuit index (`0..6`) |
| `0x00552FC8` | `uint32_t*` | `g_trackCarsPlacements` | Loaded `CARS\CARS.PLC` buffer |
| `0x00553064` | `uint8_t*` | `g_raceTrackPositions` | Loaded `<TRACK>.POS` keyframe animation buffer |
| `0x005530F0` | `uint8_t*` | `g_raceTrackTexture` | 64 KB aligned base of track `.TEX` pages (`+0x4..0x1C` hold `CARS`, `DIVSPR`, `LIGHT`, `SMOKE`, `DARKSMOK`, `BOOM`, `EXSMOKE`) |
| `0x005532A0` | `char[12]` | `g_raceTrackDisplayName` | Ghost/display stem (`MOOSEJAW`, `YODELPEA`, …) |
| `0x00553790` | `char[]` | `g_currentTrackDir` | Track subdir (`CANADA\\`, …) |
| `0x00563BE4` | `uint8_t*` | `g_pActiveTAB` | 256-byte aligned 64 KB `<TRACK>.TAB` buffer |
| `0x00639C08` | `uint8_t**` | `g_trackSplineTriLookup` | Row pointers into loaded `.TRI` records |
| `0x00639C0C` | `uint8_t*` | `g_trackSplineTriData` | Loaded `<TRACK>.TRI` buffer |
| `0x0063A018` | `uint8_t*` | `g_pRacerStats` | Per-racer AI tuning/tracking array (124 B each) |
| `0x0063A01C` | `uint8_t*` | `g_pTrackSplineNodes` | 75-byte `TrackSplineNode` pool |
| `0x0063A024` | `void**` | `g_pTrackSplinePointers` | Per-section spline node pointer lists |
| `0x005DFE64` | `uint8_t*` | `g_pShadeTable` | 64 KB aligned `<TRACK>.PAN` panorama buffer |

---

## 5. Race Session, Vehicles, Physics, HUD & Ghost

| VA | Type | Canonical Symbol | Purpose |
| :--- | :--- | :--- | :--- |
| `0x00494980` | `int32_t` | `g_raceMemoryBytesAllocated` | Running race-pool allocation tally |
| `0x00494990` | `int32_t` | `g_racePaused` | `1` when race is paused |
| `0x004949A4` | `int32_t` | `g_leaderVehicle` | Current race leader vehicle index |
| `0x004949A8` | `int32_t` | `g_leaderDebounceTimer` | Leader banner debounce counter |
| `0x004949BC` | `int32_t` | `g_ShowDebugCoords` | Toggles `Race_DrawDebugCoords` overlay |
| `0x004949C8` | `uint32_t` | `g_screenshotSequence` | Counter for `IGN%d.TGA` screenshots |
| `0x00525E44` | `int32_t` | `g_ghostBestTime` | Stored best ghost time in centiseconds |
| `0x00525E48` | `int32_t` | `g_racePauseElapsedMilliseconds` | Pause duration accumulator |
| `0x00525E58` | `uint8_t*` | `g_pHudFontData` | Loaded `FONTS\IGNITION.FNT` (5,400 B) |
| `0x00525E6C` | `RaceSceneryParticleSource*` | `g_raceSceneryParticleSources` | Active scenery particle emitters (16 B each) |
| `0x00525E94` | `uint8_t*` | `g_pLoadingScreenPicture` | Loaded track loading `.PIC` buffer |
| `0x00527F28` | `int32_t` | `g_ScreenSizeSetting` | Viewport size preset (`0..3`) |
| `0x00527F2C` | `int32_t` | `g_raceHudFontLayoutIndex` | Selected HUD font/layout slot |
| `0x005285C0` | `int32_t` | `g_ActiveVehicleIndex` | Currently focused vehicle index |
| `0x005285C4` | `int32_t` | `g_CameraViewportWidth` | Active 3D viewport width |
| `0x005285D8` | `double` | `g_raceOrderingElapsedTime` | Standings elapsed-time branch input |
| `0x005287E8` | `GfxSpriteHandle*` | `g_pCreditIconSprite` | Championship retry-credit icon sprite |
| `0x0054F904` | `RaceCheckpointRecord*` | `g_raceCheckpointRecords` | Active checkpoint/gate records (152 B each) |
| `0x0054F954` | `int32_t` | `g_raceCheckpointCount` | Number of active checkpoint records |
| `0x0054F98C` | `int32_t` | `g_WeatherViewportCount` | Weather viewport count (`1` or `2`) |
| `0x0054F9D4` | `int32_t` | `g_ActiveFontColor` | Selected HUD font palette color index |
| `0x00552E54` | `int32_t` | `g_CurrentCdTrackNumber` | Active Red Book CD-DA track number |
| `0x00552F24` | `RaceNotification*` | `g_pRaceNotifications` | Up to 5 floating HUD notices (120 B each) |
| `0x00552F28` | `int32_t` | `g_ChampionshipCredits` | Remaining Championship retry credits |
| `0x00552F30` | `int32_t[2]` | `g_WeatherActive` | Weather active flags per viewport |
| `0x00552F50` | `int32_t` | `g_CameraViewportHeight` | Active 3D viewport height |
| `0x00552F54` | `int32_t` | `g_raceOrderingTrackIndex` | Ghost frame count / standings track index |
| `0x00552F58` | `int32_t` | `g_SplitScreenMode` | Split-screen orientation |
| `0x00552F78` | `int32_t` | `g_raceWeatherParticleCount` | Active scenery weather-emitter count |
| `0x00552FD0` | `GfxSpriteHandle*[]` | `g_SystemFonts` | Loaded system/HUD `.LFT` font handles |
| `0x00552FFC` | `uint8_t*` | `g_pGamePlayers` | Per-player slot array (stride `0x4C` = 76 B) |
| `0x00553068` | `int32_t` | `g_raceOrderingModeFlag` | Ghost/ordering mode trigger (`1` = active) |
| `0x0055306C` | `int32_t` | `g_IsSplitScreen` | `1` when 2P split-screen is active |
| `0x0055307C` | `int32_t` | `g_raceMemoryPool` | Active `MemPool` ID for race assets |
| `0x00553090` | `double` | `g_raceTime` | Active race elapsed time (seconds) |
| `0x005530B8` | `int32_t` | `g_ghostDisabledFlag` | Disables `.GST` ghost saving when nonzero |
| `0x00553288..C0` | `double` | `g_CameraPosZ/Y/X` | Active 3D camera world position |
| `0x00553770` | `int32_t*` | `g_SpeedoPosition` | Selected 8-int HUD layout coordinates |
| `0x00553774` | `int32_t` | `g_WeatherType` | Active weather effect mode |
| `0x00563C34` | `int32_t*` | `g_pRainMesh_P2` | Rain mesh buffer pointer |
| `0x00563C68` | `RaceEnvironmentalSource*` | `g_raceEnvironmentalSources` | Environmental triggers (12 B each) |
| `0x00563CF0` | `int32_t` | `g_raceDopplerCount` | Active doppler source count |
| `0x00563D20` | `int32_t` | `g_CinematicCameraAngleState` | Flyby camera angle index (`0..3`) |
| `0x00563D54` | `uint8_t*` | `g_pVehicleCameraStates` | Per-racer physics/dynamics block (stride `0x1D0` = 464 B) |
| `0x00563D78` | `int32_t` | `g_raceEnvironmentalCount` | Number of environmental source entries |
| `0x00563D7C` | `uint8_t*` | `g_pRaceOrderingTrackRecords` | Active track high-score record table pointer |
| `0x00563DA0` | `int32_t` | `g_TimeTrialActive` | Time Attack mode active flag |
| `0x005DAFF0` | `int32_t` | `g_IsAttractDemoMode` | Attract/demo race flag |
| `0x005DAFF4` | `uint8_t*` | `g_pVehicleConfigs` | Per-vehicle chase camera configs (stride `0xC8` = 200 B) |
| `0x005DAFFC` | `uint8_t*` | `g_pGameRacerStates` | Per-racer state array (stride `0x484C` = 18,508 B) |
| `0x005DB040` | `SceneryParticle[200]` | `g_SceneryParticles` | Fixed particle simulation pool (100 B each) |
| `0x006035E0` | `int32_t` | `g_raceOrderingResult` | Standings/finish output code (`1` or `2`) |
| `0x006192F0` | `int32_t` | `g_NumRacers` | Total racers in the current race |
| `0x006192F8..318` | `double` | `g_CameraAngleX/Z/Y` | Active 3D camera Euler angles |

---

## 6. Lisa3D Rasterizer, DirectDraw Surfaces & Memory Pools

| VA | Type | Canonical Symbol | Purpose |
| :--- | :--- | :--- | :--- |
| `0x0049C8E0` | `void**` | `g_lisaScenePolygonDispatch` | Scene polygon handler jump table |
| `0x0049C9B4` | `int32_t` | `g_lisaTextureExpansionMode` | Expanded vs. direct lookup-triangle mode |
| `0x0049C9F8` | `uint8_t*` | `g_lisaRasterCommandLookup` | Active rasterizer lookup table pointer |
| `0x0049CA2C..38` | `int32_t[4]` | `g_lisaRasterClip{LeftFixed,TopBound,RightBound,BottomBound}` | Fixed-point 8.8 clip boundaries |
| `0x0049CA3C..40` | `int32_t[2]` | `g_lisaRasterizer{Width,Height}` | Active rasterizer target dimensions |
| `0x0050E688` | `GfxSurfaceRecord[5]` | `g_nativeType1Surfaces` | Secondary/backbuffer DirectDraw records |
| `0x0050E778` | `GfxSurfaceRecord` | `g_nativePrimarySurface` | Primary DirectDraw surface record |
| `0x0050E7A8` | `GfxSurfaceRecord[20]` | `g_nativeType2Surfaces` | Offscreen DirectDraw surface bank |
| `0x00512C50` | `LPDIRECTDRAW` | `g_nativeDirectDraw` | Active DirectDraw COM interface pointer |
| `0x0063B5E8` | `void**` | `g_lisaDepthBuckets` | 6,000-entry painter's depth-bucket array |
| `0x0063B5F0` | `uint8_t*` | `g_lisaActiveShadeTable` | Active 64 KB `.SHD` shadow/blend table |
| `0x0063C5BC` | `void**` | `g_lisaDrawCommands` | Flattened draw command list |
| `0x0063C5C8` | `uint8_t**` | `g_lisaTextureSheets` | Bound `.TEX` sheet pointers |
| `0x0063C5CC` | `void**` | `g_lisaVisibleObjects` | Culled visible object pointers |
| `0x0063C5DC` | `LisaSpatialObject*` | `g_lisaSpatialObjects` | 42-byte spatial object grid array |
| `0x0063C5F0` | `LisaCamera*` | `g_lisaCamera` | Active 168-byte Lisa3D camera |
| `0x0063C5FC` | `LisaVisibleSubmesh*` | `g_lisaVisibleSubmeshes` | Visible submesh array |
| `0x0063C6A0` | `MemPool*[256]` | `g_memPools` | Master pool allocator roots |
| `0x0063F2E0` | `FontSlot[30]` | `g_fonts` | Loaded `.LFT` v100 font slots (1,600 B each) |

---

## 7. Audio, MCI CD-DA, DirectPlay Networking & Logging

| VA | Type | Canonical Symbol | Purpose |
| :--- | :--- | :--- | :--- |
| `0x00495BE8` | `char[6][150]` | `g_networkEventMessages` | Localized departure/restart messages |
| `0x004BA7A4` | `int32_t` | `g_soundInitialized` | Audio subsystem initialized flag |
| `0x004BAB00` | `uint32_t` | `g_networkSessionActive` | DirectPlay session active flag |
| `0x004BAB04` | `NetworkSession*` | `g_networkSession` | Active DirectPlay 2a session pointer |
| `0x004BAB88` | `char[32]` | `g_logFileName` | Active log path (default `"Default.fil"`) |
| `0x004BAC88..8A` | `uint8_t[3]` | `g_logActive`, `g_logEchoToStdout`, `g_logWriteToFile` | Logger enable flags |
| `0x004BB06C` | `AudioMixScratch` | `g_mixerVoiceScratch` | Active voice chunk mixing scratch (32 B) |
| `0x004BFB50` | `uint32_t[256]` | `g_menuLobbyPacket` | Lobby DirectPlay receive buffer (1,024 B) |
| `0x004C0B50` | `uint32_t[256]` | `g_menuNetworkPacketBuffer` | Transition DirectPlay buffer (1,024 B) |
| `0x004C1B50` | `uint32_t[256]` | `g_menuLoadReadyPacket` | Load-ready barrier buffer (types `9`/`10`) |
| `0x004C2B50` | `uint32_t[256]` | `g_menuStartReadyPacket` | Start-ready barrier buffer (types `3`/`4`) |
| `0x004C3B50` | `MenuRaceReceiveBuffer` | `g_menuIncomingRaceBuffer` | In-race sync receive buffer (1,024 B) |
| `0x0050EF4C` | `int32_t` | `g_cdAudioMediaPresent` | MCI CD media presence flag |
| `0x0050EF5C` | `int32_t` | `g_cdCurrentTrack` | Current MCI audio CD track |
| `0x0050EF60` | `int32_t` | `g_cdIsPlaying` | MCI playback active flag |
| `0x0050F070` | `int32_t` | `g_cdTrackCount` | Detected audio CD track count |
| `0x0050F074` | `int32_t[150]` | `g_cdTrackStartFrames` | MCI track start positions |
| `0x0050F2CC` | `int32_t[150]` | `g_cdTrackLengths` | MCI track lengths |
| `0x0050F528` | `SoundSample***[8]` | `g_soundSampleBanks` | 8 sound bank roots (`[bank][group][slot]`) |
| `0x0050F7A8` | `int32_t` | `g_networkPlayerCount` | Active DirectPlay peer count |
| `0x0050F7B0` | `uint32_t[23]` | `g_networkPlayerIds` | DirectPlay peer IDs |
| `0x0050F810` | `NetworkLocalState` | `g_networkLocalState` | Local player name, caps, ID, active flags (200 B) |
| `0x0050F9F0` | `NetworkPlayerRecord[23]` | `g_networkEnumRecords` | Enumerated DirectPlay player records (100 B each) |
| `0x005102F0` | `NetworkPlayerRecord[23]` | `g_networkPlayerRecords` | Joined DirectPlay player records (100 B each) |
| `0x00510BEC` | `int32_t` | `g_networkEnumCount` | Enumerated peer count |
| `0x005203D4..414` | mixed | `g_mixer*` | Software mixer buffers, rate, flags, `g_mixerBinding` (`0x005203F8`) |
| `0x0054F97C` | `int32_t` | `g_gameNetworkEventCode` | Event code (`100` quit, `101` restart, `102` player left) |
| `0x0054F9A8` | `int32_t` | `g_gameQuittingPlayerIndex` | Mapped departing player index |
| `0x00552F10` | `int32_t[3]` | `g_raceNetworkState` | `[0]` = `g_MultiplayerMode`, `[1]` = unclassified, `[2]` = `g_raceActivePhase` |
| `0x0063C670..84` | mixed | `g_mixerConfig*` | Configured mixer max voices, channels, rate, bits, flags |
| `0x0063C688` | `FILE*` | `g_logFileHandle` | Open `Default.fil` stream handle |
