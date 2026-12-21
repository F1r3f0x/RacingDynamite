"""Print one Linux review row per reconstructed Windows function as TSV."""
from collections import Counter
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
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
                   ' '.join(sorted(refs.get(row['rva'], ()))))
    if reviewed != REVIEWS.keys() or len(seen) != 803:
        raise ValueError((REVIEWS.keys() - reviewed, len(seen)))


if __name__ == '__main__':
    rows = list(inventory())
    print('RVA', 'owner', 'symbol', 'status', 'review location', 'related tests', 'address mentions', sep='\t')
    for item in rows:
        print(*item, sep='\t')
    print(len(rows), 'functions', dict(Counter(r[3] for r in rows)), file=sys.stderr)
