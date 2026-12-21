"""Print one Linux review row per reconstructed Windows function as TSV."""
from collections import Counter
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
# Each subsystem is a review destination. Individual evidence takes precedence.
GROUPS = {
    'audio': 'audio audio_voice_mixer race_sound_init',
    'formats': 'chunk_input file graphics_mesh_reader graphics_text_mesh resources screenshot',
    'gfx': 'color font graphics_dispatch graphics_id_list graphics_resources graphics_sine graphics_sprite graphics_table_walk lisa3d lisa_object_visibility lisa_palette_filters renderer surface',
    'input': 'input joystick',
    'math': 'math3d scalar_math random vector_math',
    'engine.cpp': 'game_state platform log mem',
    'menu': 'menu',
    'race': 'pos_animation track_placements track_spline_load weather_init',
    'network': 'network network_transport',
}
REVIEWS = {
    'Random_GetUnitFloat': ('partial', 'foundation/random.cpp', 'skids environment weather music'),
    'Color_AverageRGB': ('partial', 'gfx/color.cpp', 'color'),
    'Color_AverageRGBPair': ('partial', 'gfx/color.cpp', 'color'),
    'Color_InterpolateRGB': ('partial', 'gfx/color.cpp', 'color'),
    'Color_InitTableOfSquares': ('partial', 'gfx/color.cpp', 'color lisa'),
    'Color_FindNearestColor': ('partial', 'gfx/color.cpp', 'color lisa'),
    'Color_ClassifyPaletteBands': ('partial', 'gfx/color.cpp', 'color'),
    'Color_FindNearestColorBanded': ('partial', 'gfx/color.cpp', 'color'),
    'Color_GenerateTransparencyTable': ('partial', 'gfx/color.cpp', 'color'),
    'Color_BuildBlendTable': ('partial', 'gfx/color.cpp', 'color'),
    'Color_BuildShadingTableExact': ('partial', 'gfx/color.cpp', 'color'),
    'Color_BuildShadingTableBanded': ('partial', 'gfx/color.cpp', 'color'),
    'Color_ComputeScanlineSteps': ('partial', 'gfx/color.cpp', 'color'),
    'Color_StepPalette': ('partial', 'gfx/color.cpp', 'color'),
    'Color_BlendPalette': ('partial', 'gfx/color.cpp', 'color intro'),
    'Math_SignDouble': ('partial', 'math/scalar_math.cpp', 'math pairs walls'),
    'Math_SignInt': ('partial', 'math/scalar_math.cpp', 'math'),
    'Math_NormalizeAngleDegrees': ('partial', 'math/scalar_math.cpp', 'math'),
    'Math_NormalizeAngleRadians': ('partial', 'math/scalar_math.cpp', 'math vehicles capture'),
    'Math_WrapRange': ('partial', 'math/scalar_math.cpp', 'math signs driving'),
    'Vec3d_NormalizedDiffDot': ('partial', 'math/vec3.cpp', 'math'),
    'Vec3d_DotProduct': ('partial', 'math/vec3.cpp', 'math'),
    'Vec3d_ComputeNormal': ('partial', 'math/vec3.cpp', 'math'),
    'Vec3d_CrossProduct': ('partial', 'math/vec3.cpp', 'math'),
    'Vec3d_Distance': ('partial', 'math/vec3.cpp', 'math'),
    'Vec3d_DistanceSquared': ('partial', 'math/vec3.cpp', 'math'),
    'Vec3d_Length': ('partial', 'math/vec3.cpp', 'math'),
    'Vec3d_Normalize': ('partial', 'math/vec3.cpp', 'math'),
    'Vec3d_ScaleDiv': ('partial', 'math/vec3.cpp', 'math'),
    'Vec3d_ScaleMul': ('partial', 'math/vec3.cpp', 'math'),
    'Vec3d_Subtract': ('partial', 'math/vec3.cpp', 'math'),
    'Vec3d_Add': ('partial', 'math/vec3.cpp', 'math'),
    'Menu_PlaySound': ('partial', 'engine.cpp', 'sound intro'),
    'Menu_InitAudio': ('partial', 'engine.cpp', 'sound'),
    'Menu_UpdateAudio': ('partial', 'engine.cpp', 'music'),
    'Menu_PollAudio': ('partial', 'engine.cpp', 'music'),
    'Menu_CdpOpenFile': ('partial', 'formats/cdp_video.cpp', 'intro'),
    'Menu_CdpDecodeFrame': ('partial', 'formats/cdp_video.cpp', 'intro'),
    'Menu_DrawCarModel': ('partial', 'menu/models.cpp', 'models'),
    'Menu_DrawTransitionWave': ('partial', 'gfx/transition.cpp', 'wave'),
    'Menu_DrawBackground': ('partial', 'gfx/menu_panel.cpp', 'menu_panels'),
    'Menu_DrawTrackRecords': ('partial', 'menu/draw.cpp', 'pages records'),
    'Menu_InitDefaultSettings': ('partial', 'menu/settings.cpp', 'settings'),
    'Menu_RenderScriptPlayerFrame': ('partial', 'menu/backdrop.cpp', 'backdrop'),
    'Menu_BuildScriptFrameCommands': ('partial', 'menu/backdrop.cpp', 'backdrop'),
    'Menu_LoadTexturePages': ('partial', 'menu/backdrop.cpp', 'backdrop'),
    'Menu_NetworkLobbyTick': ('missing', 'NullNetworkTransport', ''),
    'Menu_SyncMultiplayerTransition': ('missing', 'NullNetworkTransport', ''),
    'Menu_InitConfiguration': ('partial', 'menu/settings.cpp', 'settings'),
    'Menu_Tick': ('partial', 'engine.cpp', 'menu intro'),
    'Menu_DrawPageBackground': ('partial', 'menu/draw.cpp', 'menu_panels'),
    'Menu_DrawPageWidgets': ('partial', 'menu/draw.cpp', 'pages'),
    'Menu_DrawWidgetElement': ('partial', 'menu/draw.cpp', 'pages'),
    'Menu_TransitionPage': ('partial', 'menu/controls.cpp', 'menu'),
    'Menu_ProcessPageKey': ('partial', 'menu/controls.cpp', 'menu'),
    'Menu_DrawPageFrame': ('partial', 'menu/draw.cpp', 'pages backdrop'),
    'Menu_ProcessControls': ('partial', 'menu/controls.cpp', 'menu'),
    'Menu_ApplySettings': ('partial', 'menu/settings.cpp', 'race_start'),
    'Menu_UpdateCheatCodes': ('missing', 'menu/controls.cpp', ''),
    'Race_IntegrateVehicleDynamics': ('partial', 'race/dynamics.cpp', 'dynamics'),
    'Race_ResolveVehiclePairResponse': ('partial', 'race/collisions.cpp', 'pairs'),
    'Race_FindVehiclePairContacts': ('partial', 'race/collisions.cpp', 'pairs'),
    'Race_FindSegmentQuadContacts': ('partial', 'race/collisions.cpp', 'walls'),
    'Race_ApplySceneCollisionResponse': ('partial', 'race/collisions.cpp', 'walls'),
    'Race_DrawLoadingScreen': ('partial', 'race/loading.cpp', 'loading'),
    'Race_DrawLoadingProgress': ('partial', 'race/loading.cpp', 'loading'),
    'Race_InitTrackSegments': ('partial', 'race/road.cpp', 'road'),
    'Race_BuildRoadSequence': ('partial', 'race/road.cpp', 'road'),
    'Race_LoadTrackSplines': ('partial', 'race/road.cpp', 'splines'),
    'Race_InitSceneryObjects': ('partial', 'race/scene.cpp', 'scene'),
    'Race_InitSkidObjects': ('partial', 'race/scene.cpp', 'scene'),
    'Race_InitSceneAndCars': ('partial', 'race/scene.cpp', 'scene'),
    'Race_LoadTexturePages': ('partial', 'race/scene.cpp', 'scene'),
    'Race_InitVehicleConfigs': ('partial', 'race/vehicles.cpp', 'vehicles'),
    'Race_SetupAiOpponents': ('partial', 'race/vehicles.cpp', 'vehicles'),
    'Race_SetupVehicles': ('partial', 'race/vehicles.cpp', 'vehicles'),
    'Race_BuildTorqueCurve': ('partial', 'race/vehicles.cpp', 'vehicles'),
    'Race_UpdateVehiclePowertrain': ('partial', 'race/vehicles.cpp', 'powertrain'),
    'Race_ResetRacerTiming': ('partial', 'race/timing.cpp', 'timing'),
    'Race_UpdateCountdown': ('partial', 'race/timing.cpp', 'timing'),
    'Race_RecalculateStandings': ('partial', 'race/timing.cpp', 'standings'),
    'Race_UpdateElimination': ('partial', 'race/timing.cpp', 'elimination'),
    'Race_IntegrateVerticalBody': ('partial', 'race/driving.cpp', 'vertical'),
    'Race_HandleVehicleLanding': ('partial', 'race/driving.cpp', 'vertical'),
    'Race_ClampBodyAcceleration': ('partial', 'race/driving.cpp', 'lean'),
    'Race_ApplyVehicleControlSink': ('partial', 'race/driving.cpp', 'driving'),
    'Race_StepPhysicsFrame': ('partial', 'race/driving.cpp', 'driving skids math'),
    'Race_UpdateCameraSmoothing': ('partial', 'race/driving.cpp', 'driving'),
    'Race_TransformFourPoints': ('partial', 'race/collisions.cpp', 'pairs walls'),
    'Race_UpdateWrongWayWarning': ('partial', 'race/hud.cpp', 'signs'),
    'Race_ResolveVehicleContacts': ('partial', 'race/ground.cpp', 'contact driving'),
    'Race_UpdateVehicleEffects': ('partial', 'race/particles.cpp', 'skids'),
    'Race_DispatchVehicleEffects': ('partial', 'race/driving.cpp', 'skids smoke dirt landing'),
    'Race_SpawnEnvironmentalParticles': ('partial', 'race/particles.cpp', 'environment'),
    'Race_SpawnScenerySourceParticles': ('partial', 'race/particles.cpp', 'hazards'),
    'Race_SpawnDirtParticles': ('partial', 'race/particles.cpp', 'dirt'),
    'Race_SpawnLandingPuffParticles': ('partial', 'race/particles.cpp', 'landing'),
    'Race_SpawnTireSmokeParticles': ('partial', 'race/particles.cpp', 'smoke'),
    'Race_UpdateSpriteParticleType1': ('partial', 'race/particles.cpp', 'smoke'),
    'Race_SpawnPeriodicExhaustParticles': ('partial', 'race/particles.cpp', 'exhaust'),
    'Race_PublishSceneryParticle': ('partial', 'race/particles.cpp', 'smoke fragments environment'),
    'Race_UpdateSceneryParticles': ('partial', 'race/particles.cpp', 'smoke fragments environment'),
    'Race_UpdateWeatherGeometry': ('partial', 'race/weather.cpp', 'weather'),
    'Race_UpdateWeatherBounds': ('partial', 'race/scene.cpp', 'weather scene'),
    'Race_ResetVehicleToRoad': ('partial', 'race/recovery.cpp', 'recovery'),
    'Race_CaptureGhostFrame': ('partial', 'race/replay.cpp', 'capture'),
    'Race_UpdateGhostMotion': ('partial', 'race/replay.cpp', 'ghost rival'),
    'Race_SaveGhostAndStandings': ('partial', 'race/replay.cpp', 'save_trial'),
    'Race_UpdateVehicleObjects': ('partial', 'race/replay.cpp', 'lean'),
    'Race_UpdateEngineVoice': ('partial', 'race/sound.cpp', 'sound'),
    'Race_InitSoundSystem': ('partial', 'race/sound.cpp', 'sound'),
    'Race_FormatLapTime': ('partial', 'race/hud.cpp', 'dial'),
    'Race_QueryGroundSurface': ('partial', 'race/ground.cpp', 'ground'),
    'Race_CollectClearanceEdges': ('partial', 'race/ground.cpp', 'walls'),
    'Race_UpdateLapTimes': ('partial', 'race/ground.cpp', 'timing'),
    'Race_UpdateResultsUi': ('partial', 'race/results.cpp', 'results awards retry'),
    'Race_DrawResultsPrompt': ('partial', 'race/results.cpp', 'results'),
    'Race_UpdateAiController': ('partial', 'race/ai.cpp', 'ai'),
    'Race_RenderViewportFrame': ('partial', 'race/camera.cpp', 'views video_modes'),
    'Race_LoadStage1': ('partial', 'race/startup.cpp', 'race_start loading'),
    'Race_LoadTrackAssets': ('partial', 'race/startup.cpp', 'race_start loading'),
    'Race_ResolveTrackNames': ('partial', 'race/startup.cpp', 'race_start loading'),
    'Race_LoadTrackPlacements': ('partial', 'race/startup.cpp', 'race_start loading'),
    'Race_LoadMeshFiles': ('partial', 'race/startup.cpp', 'race_start loading'),
    'Race_LoadStage2': ('partial', 'engine.cpp', 'loading race_start'),
    'Race_LoadStage3': ('partial', 'engine.cpp', 'loading race_start'),
    'Race_LoadSavedSettings': ('partial', 'race/startup.cpp', 'race_start music'),
    'Race_LoadHudFonts': ('partial', 'race/camera.cpp', 'video_modes panels'),
    'Race_LoadHudOverlays': ('partial', 'race/camera.cpp', 'video_modes panels'),
    'Race_InitTransparencyTable': ('partial', 'race/camera.cpp', 'color scene'),
    'Race_UpdateChaseCamera': ('partial', 'race/camera.cpp', 'views flyby camera'),
    'Race_UpdateLeader': ('partial', 'race/camera.cpp', 'flyby'),
    'Race_ExecuteRasterCommands': ('partial', 'race/camera.cpp', 'lisa views'),
    'Race_TestSegmentIntersection': ('partial', 'race/collisions.cpp', 'pairs walls'),
    'Race_ComputeHeadingAngle': ('partial', 'race/collisions.cpp', 'pairs walls'),
    'Race_SolveCollisionImpulse': ('partial', 'race/collisions.cpp', 'pairs walls'),
    'Race_FindPolygonEdgeContacts': ('partial', 'race/collisions.cpp', 'pairs walls'),
    'Race_UpdateMeshParticleType8': ('partial', 'race/particles.cpp', 'dirt'),
    'Race_UpdateSnapshotQuadParticleType9': ('partial', 'race/particles.cpp', 'water'),
    'Race_UpdateWreckParticleType7': ('partial', 'race/recovery.cpp', 'water'),
    'Race_SpawnWaterSplashParticles': ('partial', 'race/recovery.cpp', 'water'),
    'Race_UpdateMovingParticleType3': ('partial', 'race/recovery.cpp', 'recovery'),
    'Race_LookupEasingSample': ('partial', 'race/recovery.cpp', 'recovery'),
    'Race_UpdateFlyingPartParticleType5': ('partial', 'race/recovery.cpp', 'fragments'),
    'Race_UpdateWreckParticle': ('partial', 'race/recovery.cpp', 'hazards'),
    'Race_UpdateAttachedSpriteParticleType11': ('partial', 'race/particles.cpp', 'recovery'),
    'Race_UpdateVehicleVisualEffects': ('partial', 'race/driving.cpp', 'lean'),
    'Race_SelectAutomaticGear': ('partial', 'race/driving.cpp', 'driving powertrain'),
    'Race_UpdateVehicleCamera': ('partial', 'race/driving.cpp', 'driving powertrain'),
    'Race_DrawConfirmDialog': ('partial', 'race/pause.cpp', 'pause'),
    'Race_InitGraphicsScene': ('partial', 'race/scene.cpp', 'scene'),
    'Race_InitWeather': ('partial', 'race/scene.cpp', 'scene'),
    'Race_UpdateSurfaceVoice': ('partial', 'race/sound.cpp', 'sound'),
    'Race_PlaySpatialSound': ('partial', 'race/sound.cpp', 'sound'),
    'Race_UpdateVehicleTransitionParent': ('partial', 'race/vehicles.cpp', 'turbo'),
    'Race_UpdateVehicleTransition': ('partial', 'race/vehicles.cpp', 'turbo'),
    'Race_PlayAttachedBurstVoice': ('partial', 'race/particles.cpp', 'exhaust'),
    'Race_SpawnEliminationParticles': ('partial', 'race/particles.cpp', 'elimination'),
    'Race_ShadeBlit': ('partial', 'race/results.cpp', 'boards awards'),
    'Race_PresentScreen': ('partial', 'engine.cpp', 'sdl'),
    'Race_PresentScreenThunk': ('partial', 'engine.cpp', 'sdl'),
    'Race_ResetState': ('partial', 'race/timing.cpp', 'timing race_start'),
    'Race_Teardown': ('partial', 'race/pause.cpp', 'retry pause'),
    'Race_LoadGhostData': ('partial', 'race/replay.cpp', 'ghost rival'),
    'Race_SaveSettings': ('partial', 'race/results.cpp', 'profile records'),
    'Race_FindGroundTriangle': ('partial', 'race/ground.cpp', 'ground hazards'),
    'Race_UpdateVehiclePhysics': ('partial', 'race/ground.cpp', 'contact vertical'),
    'Race_DrawTransitionWave': ('partial', 'gfx/transition.cpp', 'wave'),
    'PosAnim_UpdatePlayback': ('partial', 'race/scene.cpp', 'scene'),
    'PosAnim_PrepareKeyframes': ('partial', 'race/startup.cpp', 'scene'),
    'Race_CaptureImpactParticles': ('missing', 'race/particles.cpp', ''),
    'Race_UpdatePointParticleType2': ('missing', 'race/particles.cpp', ''),
    'Race_UpdatePaletteParticleType6': ('missing', 'race/particles.cpp', ''),
    'Race_UpdateCheckpointCollisions': ('missing', 'race/scene.cpp', ''),
    'Race_ReflectVelocityOnNormal': ('missing', 'race/scene.cpp', ''),
    'Race_UpdateDynamicSourceVolumes': ('missing', 'race/sound.cpp', ''),
    'Race_DrawTelemetryOverlay': ('missing', 'race/hud.cpp', ''),
    'Race_DrawDebugCoords': ('missing', 'race/hud.cpp', ''),
    'Race_AddNotification': ('missing', 'race/hud.cpp', ''),
    'Race_UpdateNotifications': ('missing', 'race/hud.cpp', ''),
    'Race_DrawNotifications': ('missing', 'race/hud.cpp', ''),
    'Race_MirrorViewportH': ('missing', 'race/camera.cpp', ''),
    'Race_DrawImmediateFlatLine': ('missing', 'race/camera.cpp', ''),
    'Race_DrawImmediatePoint': ('missing', 'race/camera.cpp', ''),
    'Race_UpdateRacerMidpoint': ('missing', 'race/driving.cpp', ''),
    'Race_ReleaseHudAssets': ('partial', 'race/pause.cpp', 'pause retry'),
    'Race_UpdateCameraTracking': ('missing', 'NullNetworkTransport', ''),
    'Race_CollisionFloatSignBits': ('partial', 'race/collisions.cpp', 'pairs walls'),
    'Race_UpdateSpriteParticleType4': ('partial', 'race/particles.cpp', 'hazards'),
    'Race_UpdateIntroCamera': ('missing', 'race/camera.cpp', ''),
    'Race_SceneReset': ('partial', 'race/camera.cpp', 'scene views'),
    'Race_RestorePalette': ('partial', 'race/scene.cpp', 'scene weather'),
    'Race_FadePalette': ('partial', 'race/weather.cpp', 'weather'),
    'Race_InitTrackModelGroups': ('missing', 'race/scene.cpp', ''),
    'Race_ResetVehicleMesh': ('partial', 'race/replay.cpp', 'lean pairs'),
    'Race_DrawPauseMenu': ('partial', 'race/pause.cpp', 'pause'),
    'Race_ConfigureScreenResolution': ('partial', 'race/camera.cpp', 'video_modes'),
    'Race_SelectHudLayout': ('partial', 'race/camera.cpp', 'video_modes'),
    'Race_InitHudAssets': ('partial', 'race/camera.cpp', 'video_modes'),
    'Race_RebuildHudAssets': ('partial', 'race/camera.cpp', 'video_modes'),
    'Race_DrawPlayerHud': ('partial', 'race/hud.cpp', 'panels signs video_modes'),
    'Race_DrawSpeedometer': ('partial', 'race/hud.cpp', 'dial'),
    'Menu_RestoreSettingsCallback': ('partial', 'menu/controls.cpp', 'menu'),
    'Menu_ResetGhostsCallback': ('partial', 'engine.cpp', 'menu'),
}


def inventory():
    from port.configure_ninja import C_OWNERS
    cmake = (ROOT / 'port/CMakeLists.txt').read_text()
    cmake_owners = re.findall(r'^\s*\.\./decomp/src/(\w+)\.c$', cmake, re.M)
    if sorted(C_OWNERS) != sorted(cmake_owners):
        raise ValueError('C source lists disagree between Ninja and CMake')
    groups = {owner: group for group, owners in GROUPS.items() for owner in owners.split()}
    refs = {}
    for test in sorted((ROOT / 'port/tests').glob('replay_*.py')):
        for addr in re.findall(r'\b0[xX]0*([4-5][a-fA-F0-9]{5})\b', test.read_text()):
            refs.setdefault(int(addr, 16) - 0x400000, set()).add(test.stem[7:])
    seen = set()
    reviewed = set()
    for path in sorted((ROOT / 'tracking/records/functions').glob('*.jsonl')):
        for line in path.read_text().splitlines():
            row = json.loads(line)
            if row['analysis_stage'] != 'reconstructed':
                continue
            owner = Path(row['source_path']).stem
            group = groups.get(owner, 'race' if owner.startswith('race') else None)
            if not group or row['rva'] in seen:
                raise ValueError(row)
            seen.add(row['rva'])
            name = row['symbol_name']
            status, target, tests = 'unreviewed', group, ''
            if name in REVIEWS:
                status, target, tests = REVIEWS[name]
                reviewed.add(name)
            elif group == 'network':
                status, target = 'missing', 'NullNetworkTransport'
            if target != 'NullNetworkTransport' and not (ROOT / 'port/core/src' / target).exists():
                raise ValueError(target)
            for test in tests.split():
                if not (ROOT / f'port/tests/replay_{test}.py').exists():
                    raise ValueError(test)
            yield (f"0x{row['rva']:06x}", owner, name, status, target, tests,
                   ' '.join(sorted(refs.get(row['rva'], ()))),
                   row['source_path'] if owner in C_OWNERS else '')
    if reviewed != REVIEWS.keys() or len(seen) != 803:
        raise ValueError((REVIEWS.keys() - reviewed, len(seen)))


if __name__ == '__main__':
    rows = list(inventory())
    print('RVA', 'owner', 'symbol', 'status', 'review location', 'related tests', 'address mentions', 'direct C source', sep='\t')
    for item in rows:
        print(*item, sep='\t')
    print(len(rows), 'functions', dict(Counter(r[3] for r in rows)), file=sys.stderr)
