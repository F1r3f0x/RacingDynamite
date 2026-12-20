"""Validate portable behavioral verdicts and replay their contracts on staged production code."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
from dataclasses import dataclass
import hashlib
import json
import os
import shutil
from pathlib import Path
from queue import Empty, SimpleQueue
import re
import subprocess
import sys
import tempfile
from threading import Barrier, BrokenBarrierError, Event, local
import time

from port_evidence import (
    BEHAVIOR_POLICIES,
    artifact,
    compress_auxiliary_outputs,
    find_receipt,
    read_receipt,
    replay_bytes,
    store_replay,
    verify_auxiliary_outputs,
    verify_replay_metadata,
)
from port_records import ROOT, encode, read_rows

@dataclass(frozen=True)
class Contract:
    rva: int
    coff_symbol: str
    runner: str
    fixtures: tuple[str, ...]
    evidence_dir: Path
    negative_exit: int


_LISA_LOOKUP_FIXTURES = (
    'tests/lisa_lookup/run_common.py', 'tests/lisa_lookup/dispatch.py', 'tests/lisa_lookup/cases.py',
    'tests/lisa_lookup/oracle.py', 'tests/lisa_lookup/caller.c', 'tests/lisa_left_clamp/native_binding.py',
    'tests/table_init/contract.py', 'tests/memory_digest.py', 'tools/lisa_command_tables.py',
    'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py',
    'tools/vendor_runtime.py', 'tools/windows_tracking.py',
)

_LISA_SCENE_FIXTURES = (
    'tests/lisa_scene/run_common.py', 'tests/lisa_scene/oracle.py', 'tests/lisa_scene/caller.c',
    'tests/table_init/contract.py', 'tests/memory_digest.py', 'tools/lisa_command_tables.py',
    'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py',
    'tools/vendor_runtime.py', 'tools/windows_tracking.py',
)

# A review selects a known contract. Only the registry supplies executable paths.
_NETWORK_MENU_FIXTURES = (
    'tests/network_menu/run_common.py', 'tests/network_menu/oracle.py',
    'tests/network_menu/caller.c', 'tests/table_init/contract.py',
    'tests/memory_digest.py', 'tools/port_leaf_contract.py',
    'tools/lisa_port_contract.py', 'tools/matching_core.py',
    'tools/vendor_runtime.py', 'tools/windows_tracking.py',
)


_RACE_PACKETS_FIXTURES = (
    'tests/race_packets/run_common.py', 'tests/race_packets/oracle.py',
    'tests/race_packets/caller.c', 'tests/table_init/contract.py',
    'tests/memory_digest.py', 'tools/port_leaf_contract.py',
    'tools/lisa_port_contract.py', 'tools/matching_core.py',
    'tools/vendor_runtime.py', 'tools/windows_tracking.py',
)


_TEXTURE_CUBE_FIXTURES = (
    'tests/texture_cube/run_common.py', 'tests/texture_cube/oracle.py',
    'tests/texture_cube/filters.c', 'tests/texture_cube/shading.c',
    'tests/table_init/contract.py', 'tests/memory_digest.py',
    'tools/lisa_command_tables.py', 'tools/port_leaf_contract.py',
    'tools/lisa_port_contract.py', 'tools/matching_core.py',
    'tools/vendor_runtime.py', 'tools/windows_tracking.py',
)


_TEXTURE_PRODUCER_FIXTURES = (
    'tests/texture_cube/run_producer.py', 'tests/texture_cube/producer.py',
    'tests/texture_cube/produce.c', 'tests/texture_cube/oracle.py',
    'tests/table_init/contract.py', 'tests/font_scan/contract.py',
    'tests/memory_digest.py', 'tools/lisa_command_tables.py',
    'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
    'tools/matching_core.py', 'tools/vendor_runtime.py',
    'tools/windows_tracking.py', 'tools/build_directplay_imports.py',
)


_MENU_SETUP_FIXTURES = (
    'tests/menu_setup/run_common.py', 'tests/menu_setup/caller.c',
    'tests/menu_setup/engine.py', 'tests/menu_setup/oracle.py',
    'tests/menu_setup/config.py', 'tests/table_init/contract.py',
    'tests/memory_digest.py', 'tools/lisa_command_tables.py',
    'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
    'tools/matching_core.py', 'tools/vendor_runtime.py',
    'tools/windows_tracking.py', 'tools/build_directplay_imports.py',
    'tools/menu_configuration_image.py', 'tools/menu_configuration_layout.py',
    'tools/import_thunks.py', 'tools/import_library_order.py',
    'tools/race_localized_text.py',
)


_MESH_INPUT_FIXTURES = (
    'tests/mesh_inputs/run_common.py', 'tests/mesh_inputs/reader.c',
    'tests/mesh_inputs/text.c', 'tests/mesh_inputs/parser3ds.py',
    'tests/mesh_inputs/text_oracle.py', 'tests/table_init/contract.py',
    'tests/font_scan/contract.py', 'tests/memory_digest.py',
    'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
    'tools/matching_core.py', 'tools/vendor_runtime.py',
    'tools/windows_tracking.py', 'tools/build_directplay_imports.py',
)


_TRANSITION_FIXTURES = (
    'tests/transition_wave/run_common.py', 'tests/transition_wave/caller.c',
    'tests/transition_wave/oracle.py', 'tests/table_init/contract.py',
    'tests/font_scan/contract.py', 'tests/memory_digest.py',
    'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
    'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/windows_tracking.py',
)
_FOCUS_FIXTURES = (
    'tests/transition_wave/run_focus.py', 'tests/transition_wave/camera.c',
    'tests/transition_wave/focus.py', 'tests/table_init/contract.py',
    'tests/memory_digest.py', 'tools/port_leaf_contract.py',
    'tools/lisa_port_contract.py', 'tools/matching_core.py',
    'tools/vendor_runtime.py', 'tools/windows_tracking.py',
)


CONTRACTS = {
    'menu-transition-wave-v1': Contract(
        0x43f0, '_Menu_DrawTransitionWave', 'tests/transition_wave/run_menu.py',
        _TRANSITION_FIXTURES, Path('build/menu-transition-wave'), 181),
    'race-transition-wave-v1': Contract(
        0x38210, '_Race_DrawTransitionWave', 'tests/transition_wave/run_race.py',
        _TRANSITION_FIXTURES, Path('build/race-transition-wave'), 181),
    'race-leader-v1': Contract(
        0x38050, '_Race_UpdateLeader', 'tests/transition_wave/run_leader.py',
        _FOCUS_FIXTURES, Path('build/race-leader'), 181),
    'race-intro-camera-v1': Contract(
        0x3d410, '_Race_UpdateIntroCamera', 'tests/transition_wave/run_intro.py',
        _FOCUS_FIXTURES, Path('build/race-intro-camera'), 181),
    'text-mesh-load-v1': Contract(
        0x61ea0, '_Gfx_TextMeshLoad', 'tests/mesh_inputs/run_text.py',
        _MESH_INPUT_FIXTURES, Path('build/text-mesh-load'), 181),
    'mesh-read-chunk-v1': Contract(
        0x62540, '_Gfx_MeshReadChunk', 'tests/mesh_inputs/run_reader.py',
        _MESH_INPUT_FIXTURES, Path('build/mesh-read-chunk'), 181),
    'lisa-engine-setup-v1': Contract(
        0x468d0, '_Lisa_InitEngineMemory', 'tests/menu_setup/run_engine.py',
        _MENU_SETUP_FIXTURES, Path('build/lisa-engine-setup'), 181),
    'menu-asset-setup-v1': Contract(
        0x3e80, '_Menu_InitAssets', 'tests/menu_setup/run_assets.py',
        _MENU_SETUP_FIXTURES, Path('build/menu-asset-setup'), 181),
    'menu-scene-setup-v1': Contract(
        0xca60, '_Menu_InitSceneResources', 'tests/menu_setup/run_scene.py',
        _MENU_SETUP_FIXTURES, Path('build/menu-scene-setup'), 181),
    'menu-configuration-v1': Contract(
        0x4a60, '_Menu_InitConfiguration', 'tests/menu_setup/run_config.py',
        _MENU_SETUP_FIXTURES, Path('build/menu-configuration'), 181),
    'texture-box-v1': Contract(
        0x47fb0, '_Lisa_FilterTexture2x2', 'tests/texture_cube/run_box.py',
        _TEXTURE_CUBE_FIXTURES, Path('build/texture-box'), 181),
    'texture-block-v1': Contract(
        0x481f0, '_Lisa_FilterTextureBlock', 'tests/texture_cube/run_block.py',
        _TEXTURE_CUBE_FIXTURES, Path('build/texture-block'), 181),
    'texture-cache-v1': Contract(
        0x48620, '_Lisa_LoadOrCreateShadingTable', 'tests/texture_cube/run_cache.py',
        _TEXTURE_CUBE_FIXTURES, Path('build/texture-cache'), 181),
    'palette-nearest-v1': Contract(
        0x48860, '_Lisa_FindNearestRGB24', 'tests/texture_cube/run_nearest.py',
        _TEXTURE_CUBE_FIXTURES, Path('build/palette-nearest'), 181),
    'texture-expand-v1': Contract(
        0x475c0, '_Lisa_GenerateTextureSpanTable', 'tests/texture_cube/run_expand.py',
        _TEXTURE_PRODUCER_FIXTURES, Path('build/texture-expand'), 181),
    'texture-mip-v1': Contract(
        0x47280, '_Lisa_GenerateMipmaps', 'tests/texture_cube/run_mip.py',
        _TEXTURE_PRODUCER_FIXTURES, Path('build/texture-mip'), 181),
    'race-packet-send-v1': Contract(
        0xe0a0, '_Menu_SendRaceState', 'tests/race_packets/run_send.py',
        _RACE_PACKETS_FIXTURES, Path('build/race-packet-send'), 181),
    'race-packet-receive-v1': Contract(
        0xd7a0, '_Menu_ReceiveRaceState', 'tests/race_packets/run_receive.py',
        _RACE_PACKETS_FIXTURES, Path('build/race-packet-receive'), 181),
    'network-poll-v1': Contract(
        0x59e80, '_Network_PollPlayers', 'tests/network_menu/run_poll.py',
        _NETWORK_MENU_FIXTURES, Path('build/network-poll'), 181),
    'menu-sync-v1': Contract(
        0xd200, '_Menu_SyncMultiplayerTransition', 'tests/network_menu/run_sync.py',
        _NETWORK_MENU_FIXTURES, Path('build/menu-sync'), 181),
    'menu-lobby-v1': Contract(
        0xcec0, '_Menu_NetworkLobbyTick', 'tests/network_menu/run_lobby.py',
        _NETWORK_MENU_FIXTURES, Path('build/menu-lobby'), 181),
    'lisa-render-scene-v1': Contract(
        0x466d0, '_Lisa_RenderScene', 'tests/lisa_scene/run_scene.py',
        _LISA_SCENE_FIXTURES, Path('build/lisa-render-scene'), 181),
    'lisa-touch-memory-v1': Contract(
        0x48910, '_Lisa_TouchRandomMemory', 'tests/lisa_scene/run_touch.py',
        _LISA_SCENE_FIXTURES, Path('build/lisa-touch-memory'), 181),
    'lisa-palette-point-v1': Contract(
        0x50630, '_Lisa_DrawRasterPoint', 'tests/lisa_lookup/run_point.py',
        _LISA_LOOKUP_FIXTURES, Path('build/lisa-palette-point'), 181),
    'lisa-lookup-point-v1': Contract(
        0x53790, '_Lisa_DrawRasterLookupPoint', 'tests/lisa_lookup/run_lookup.py',
        _LISA_LOOKUP_FIXTURES, Path('build/lisa-lookup-point'), 181),
    'lisa-rectangle-clear-v1': Contract(
        0x54548, '_Lisa_ClearRasterCommand', 'tests/lisa_lookup/run_clear.py',
        _LISA_LOOKUP_FIXTURES, Path('build/lisa-rect-clear'), 181),
    'lisa-lookup-triangle-v1': Contract(
        0x54604, '_Lisa_DrawRasterLookupTriangle', 'tests/lisa_lookup/run_triangle.py',
        _LISA_LOOKUP_FIXTURES, Path('build/lisa-lookup-tri'), 181),
    'lisa-lookup-rows-v1': Contract(
        0x547c8, '_Lisa_DrawLookupTriangleRows', 'tests/lisa_lookup/run_rows.py',
        _LISA_LOOKUP_FIXTURES, Path('build/lisa-lookup-rows'), 181),
    'lisa-lookup-left-v1': Contract(
        0x548c0, '_Lisa_InitLookupTriangleLeftEdge', 'tests/lisa_lookup/run_left.py',
        _LISA_LOOKUP_FIXTURES, Path('build/lisa-lookup-left'), 181),
    'lisa-lookup-right-v1': Contract(
        0x54926, '_Lisa_InitLookupTriangleRightEdge', 'tests/lisa_lookup/run_right.py',
        _LISA_LOOKUP_FIXTURES, Path('build/lisa-lookup-right'), 181),
    'menu-load-ready-v1': Contract(
        0xd3d0, '_Menu_WaitForLoadReady', 'tests/menu_ready/run_load.py',
        ('tests/menu_ready/run_common.py', 'tests/menu_ready/oracle.py', 'tests/menu_ready/native.py',
         'tests/menu_ready/caller.c', 'tests/table_init/contract.py', 'tests/memory_digest.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/menu-load-ready'), 181),
    'menu-start-ready-v1': Contract(
        0xd5c0, '_Menu_WaitForStartReady', 'tests/menu_ready/run_start.py',
        ('tests/menu_ready/run_common.py', 'tests/menu_ready/oracle.py', 'tests/menu_ready/native.py',
         'tests/menu_ready/caller.c', 'tests/table_init/contract.py', 'tests/memory_digest.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/menu-start-ready'), 181),
    'network-setup-v1': Contract(
        0x59d40, '_Network_ResetSetupDialogState', 'tests/network_setup/run.py',
        ('tests/memory_digest.py', 'tests/network_setup/oracle.py', 'tests/network_setup/original_controls.py', 'tests/network_setup/native_reference.py', 'tests/network_setup/native_controls.py', 'tests/network_setup/caller.c', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/network-setup'), 181),
    'race-pause-menu-v1': Contract(
        0x383b0, '_Race_DrawPauseMenu', 'tests/race_pause_menu/run.py',
        ('tests/memory_digest.py', 'tests/race_pause_menu/oracle.py', 'tests/race_pause_menu/original_controls.py', 'tests/race_pause_menu/native_reference.py', 'tests/race_pause_menu/native_controls.py', 'tests/race_pause_menu/caller.c', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/build_directplay_imports.py', 'tools/windows_tracking.py'),
        Path('build/race-pause-menu'), 181),
    'menu-defaults-v1': Contract(
        0xc810, '_Menu_InitDefaultSettings', 'tests/menu_defaults/run.py',
        ('tests/memory_digest.py', 'tests/menu_defaults/oracle.py', 'tests/menu_defaults/original_controls.py', 'tests/menu_defaults/native_reference.py', 'tests/menu_defaults/native_controls.py', 'tests/menu_defaults/caller.c', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/menu-defaults'), 181),
    'menu-apply-settings-v1': Contract(
        0x4800, '_Menu_ApplySettings', 'tests/menu_apply_settings/run.py',
        ('tests/memory_digest.py', 'tests/menu_apply_settings/oracle.py', 'tests/menu_apply_settings/original_controls.py', 'tests/menu_apply_settings/native_reference.py', 'tests/menu_apply_settings/native_controls.py', 'tests/menu_apply_settings/caller.c', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/menu-apply-settings'), 181),
    'menu-vehicle-update-v1': Contract(
        0x109d0, '_Menu_UpdateVehiclePreview', 'tests/menu_vehicle_update/run.py',
        ('tests/memory_digest.py', 'tests/menu_vehicle_update/oracle.py', 'tests/menu_vehicle_update/original_controls.py', 'tests/menu_vehicle_update/native_reference.py', 'tests/menu_vehicle_update/native_controls.py', 'tests/menu_vehicle_update/caller.c', 'tests/font_scan/contract.py', 'tests/menu_cheats/contract.py', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/menu-vehicle-update'), 181),
    'menu-page-key-v1': Contract(
        0x9610, '_Menu_ProcessPageKey', 'tests/menu_page_key/run.py',
        ('tests/memory_digest.py', 'tests/menu_page_key/oracle.py', 'tests/menu_page_key/original_controls.py', 'tests/menu_page_key/native_reference.py', 'tests/menu_page_key/native_controls.py', 'tests/menu_page_key/caller.c', 'tests/menu_page_key/native_reference_base.py', 'tests/menu_page_key/native_link.py', 'tools/build_directplay_imports.py', 'tests/font_scan/contract.py', 'tests/menu_cheats/contract.py', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/menu-page-key'), 181),
    'menu-records-v1': Contract(
        0xc1e0, '_Menu_DrawTrackRecords', 'tests/menu_records/run.py',
        ('tests/memory_digest.py', 'tests/menu_records/oracle.py', 'tests/menu_records/original_controls.py', 'tests/menu_records/native_reference.py', 'tests/menu_records/native_controls.py', 'tests/menu_records/caller.c', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/menu-records'), 181),
    'menu-script-build-v1': Contract(
        0x10440, '_Menu_BuildScriptFrameCommands', 'tests/menu_script_build/run.py',
        ('tests/menu_script_build/oracle.py', 'tests/menu_script_build/original_controls.py', 'tests/menu_script_build/native_reference.py', 'tests/menu_script_build/native_controls.py', 'tests/menu_script_build/caller.c', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/menu-script-build'), 181),
    'menu-model-load-v1': Contract(
        0xFFE0, '_Menu_LoadModelChunks', 'tests/menu_model_load/run.py',
        ('tests/menu_model_load/oracle.py', 'tests/menu_model_load/original_controls.py',
         'tests/menu_model_load/native_controls.py', 'tests/menu_model_load/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/model-load'), 181),
    'chunk-parser-v1': Contract(
        0x68300, '_ChunkInput_ParseResourceEntries', 'tests/chunk_parser/run.py',
        ('tests/memory_digest.py', 'tests/chunk_parser/oracle.py', 'tests/chunk_parser/original_controls.py',
         'tests/chunk_parser/native_controls.py', 'tests/chunk_parser/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/build_directplay_imports.py'),
        Path('build/chunk-parser'), 181),
    'chunk-resource-v1': Contract(
        0x68170, '_ChunkInput_LoadResources', 'tests/chunk_resource/run.py',
        ('tests/memory_digest.py', 'tests/chunk_resource/oracle.py', 'tests/chunk_resource/original_controls.py',
         'tests/chunk_resource/native_controls.py', 'tests/chunk_resource/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/chunk-resource'), 181),
    'race-settings-v1': Contract(
        0x225d0, '_Race_SaveSettings', 'tests/race_settings/run.py',
        ('tests/memory_digest.py', 'tools/port_oracle_vm.py', 'tests/race_settings/oracle.py', 'tests/race_settings/original_controls.py', 'tests/race_settings/native_controls.py', 'tests/race_settings/native_calls.py', 'tests/race_settings/caller.c', 'tests/race_elimination/oracle.py', 'tests/font_scan/contract.py', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/build_directplay_imports.py'),
        Path('build/race-settings'), 181),
    'race-attached-v1': Contract(
        0x32bb0, '_Race_UpdateAttachedSpriteParticleType11', 'tests/race_attached/run.py',
        ('tests/memory_digest.py', 'tools/port_oracle_vm.py', 'tests/race_attached/oracle.py', 'tests/race_attached/original_controls.py', 'tests/race_attached/native_controls.py', 'tests/race_attached/native_calls.py', 'tests/race_attached/caller.c', 'tests/font_scan/contract.py', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/build_directplay_imports.py'),
        Path('build/race-attached'), 181),
    'race-elimination-v1': Contract(
        0x44890, '_Race_SpawnEliminationParticles', 'tests/race_elimination/run.py',
        ('tests/memory_digest.py', 'tools/port_oracle_vm.py', 'tests/race_elimination/oracle.py', 'tests/race_elimination/original_controls.py', 'tests/race_elimination/native_controls.py', 'tests/race_elimination/native_calls.py', 'tests/race_elimination/caller.c', 'tests/font_scan/contract.py', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/build_directplay_imports.py'),
        Path('build/race-elimination'), 181),
    'race-quad-v1': Contract(
        0x31d00, '_Race_UpdateSnapshotQuadParticleType9', 'tests/race_quad/run.py',
        ('tests/memory_digest.py', 'tests/race_quad/oracle.py', 'tests/race_quad/original_controls.py', 'tests/race_quad/native_controls.py', 'tests/race_quad/native_calls.py', 'tests/race_quad/caller.c', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/build_directplay_imports.py'),
        Path('build/race-quad'), 181),
    'race-doppler-v1': Contract(
        0x2aa00, '_Race_UpdateDynamicSourceVolumes', 'tests/race_doppler/run.py',
        ('tests/memory_digest.py', 'tools/port_oracle_vm.py', 'tests/race_doppler/oracle.py', 'tests/race_doppler/original_controls.py', 'tests/race_doppler/native_controls.py', 'tests/race_doppler/native_calls.py', 'tests/race_doppler/caller.c', 'tests/font_scan/contract.py', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/build_directplay_imports.py'),
        Path('build/race-doppler'), 181),
    'race-spatial-sound-v1': Contract(
        0x3e710, '_Race_PlaySpatialSound', 'tests/race_spatial_sound/run.py',
        ('tests/memory_digest.py', 'tools/port_oracle_vm.py', 'tests/race_spatial_sound/oracle.py', 'tests/race_spatial_sound/original_controls.py', 'tests/race_spatial_sound/native_controls.py', 'tests/race_spatial_sound/native_calls.py', 'tests/race_spatial_sound/caller.c', 'tests/font_scan/contract.py', 'tests/table_init/contract.py', 'tools/spatial_sound_storage.py', 'tools/race_native_assets.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/race-spatial-sound'), 181),
    'race-gear-v1': Contract(
        0x44e20, '_Race_SelectAutomaticGear', 'tests/race_gear/run.py',
        ('tests/memory_digest.py', 'tools/port_oracle_vm.py', 'tests/race_gear/oracle.py', 'tests/race_gear/original_controls.py', 'tests/race_gear/native_calls.py', 'tests/race_gear/native_controls.py', 'tests/race_gear/caller.c', 'tests/font_scan/contract.py', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/build_directplay_imports.py'),
        Path('build/race-gear'), 181),
    'menu-script-frame-v1': Contract(
        0xc740, '_Menu_RenderScriptPlayerFrame', 'tests/menu_script_frame/run.py',
        ('tests/memory_digest.py', 'tests/menu_script_frame/oracle.py', 'tests/menu_script_frame/original_controls.py', 'tests/menu_script_frame/native_calls.py', 'tests/menu_script_frame/native_controls.py', 'tests/menu_script_frame/caller.c', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/menu-script-frame'), 181),
    'menu-car-draw-v1': Contract(
        0xc5a0, '_Menu_DrawCarModel', 'tests/menu_car/run.py',
        ('tests/memory_digest.py', 'tools/port_oracle_vm.py', 'tests/menu_car/oracle.py', 'tests/menu_car/original_controls.py', 'tests/menu_car/native_calls.py', 'tests/menu_car/native_controls.py', 'tests/menu_car/caller.c', 'tests/font_scan/contract.py', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/build_directplay_imports.py'),
        Path('build/menu-car-draw'), 181),
    'menu-track-centroid-v1': Contract(
        0x15ee0, '_Menu_ComputeTrackCentroid', 'tests/menu_spline/run_centroid.py',
        ('tests/menu_spline/run_common.py', 'tests/memory_digest.py', 'tests/menu_spline/oracle.py', 'tests/menu_spline/original_controls.py', 'tests/menu_spline/native_calls.py', 'tests/menu_spline/native_controls.py', 'tests/menu_spline/caller.c', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/menu-track-centroid'), 181),
    'menu-spline-lookup-v1': Contract(
        0x160b0, '_Menu_FindTrackSplineNode', 'tests/menu_spline/run_lookup.py',
        ('tests/menu_spline/run_common.py', 'tests/memory_digest.py', 'tests/menu_spline/oracle.py', 'tests/menu_spline/original_controls.py', 'tests/menu_spline/native_calls.py', 'tests/menu_spline/native_controls.py', 'tests/menu_spline/caller.c', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/menu-spline-lookup'), 181),
    'race-wrong-way-v1': Contract(
        0x3edf0, '_Race_UpdateWrongWayWarning', 'tests/race_wrong_way/run.py',
        ('tests/memory_digest.py', 'tools/port_oracle_vm.py', 'tests/race_wrong_way/oracle.py', 'tests/race_wrong_way/original_controls.py', 'tests/race_wrong_way/native_calls.py', 'tests/race_wrong_way/native_controls.py', 'tests/race_wrong_way/caller.c', 'tests/font_scan/contract.py', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py', 'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/game_state_numeric.py', 'tools/build_directplay_imports.py'),
        Path('build/race-wrong-way-contract'), 181),
    'race-vehicle-camera-v1': Contract(
        0x42d70, '_Race_UpdateVehicleCamera', 'tests/race_camera/run_vehicle.py',
        ('tests/race_camera/run_common.py', 'tests/memory_digest.py', 'tools/port_oracle_vm.py', 'tests/race_camera/oracle.py',
         'tests/race_camera/mutations.py', 'tests/race_camera/original_controls.py',
         'tests/race_camera/native_calls.py', 'tests/race_camera/native_controls.py',
         'tests/race_camera/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/race-vehicle-camera'), 181),
    'race-camera-smoothing-v1': Contract(
        0x44c20, '_Race_UpdateCameraSmoothing', 'tests/race_camera/run_smoothing.py',
        ('tests/race_camera/run_common.py', 'tests/memory_digest.py', 'tools/port_oracle_vm.py', 'tests/race_camera/oracle.py',
         'tests/race_camera/mutations.py', 'tests/race_camera/original_controls.py',
         'tests/race_camera/native_calls.py', 'tests/race_camera/native_controls.py',
         'tests/race_camera/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/race-camera-smoothing'), 181),
    'race-point-transform-v1': Contract(
        0xfee0, '_Race_TransformFourPoints', 'tests/race_point/run.py',
        ('tests/memory_digest.py', 'tests/race_point/oracle.py', 'tests/race_point/mutations.py',
         'tests/race_point/original_controls.py', 'tests/race_point/native_calls.py',
         'tests/race_point/native_controls.py', 'tests/race_point/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py'),
        Path('build/race-point-transform'), 181),
    'race-landing-v1': Contract(
        0x23ea0, '_Race_HandleVehicleLanding', 'tests/race_dynamics/run_landing.py',
        ('tests/race_dynamics/run_common.py', 'tests/memory_digest.py', 'tests/race_dynamics/oracle.py',
         'tests/race_dynamics/mutations.py', 'tests/race_dynamics/original_controls.py',
         'tests/race_dynamics/native_calls.py', 'tests/race_dynamics/native_controls.py',
         'tests/race_dynamics/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/race-landing'), 181),
    'race-camera-tracking-v1': Contract(
        0x23f00, '_Race_UpdateCameraTracking', 'tests/race_dynamics/run_tracking.py',
        ('tests/race_dynamics/run_common.py', 'tests/memory_digest.py', 'tests/race_dynamics/oracle.py',
         'tests/race_dynamics/mutations.py', 'tests/race_dynamics/original_controls.py',
         'tests/race_dynamics/native_calls.py', 'tests/race_dynamics/native_controls.py',
         'tests/race_dynamics/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py'),
        Path('build/race-camera-tracking'), 181),
    'lisa-object-grid-v1': Contract(
        0x46ca0, '_Lisa_InitSpatialGrid', 'tests/lisa_grid/run_grid.py',
        ('tests/memory_digest.py', 'tests/lisa_grid/oracle.py', 'tests/lisa_grid/native_calls.py',
         'tests/lisa_grid/native_controls.py', 'tests/lisa_grid/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tests/lisa_left_clamp/native_binding.py',
         'tools/lisa_command_tables.py'),
        Path('build/lisa-object-grid'), 181),
    'lisa-shadow-triangle-v1': Contract(
        0x4cf00, '_Lisa_EmitShadowTriangle', 'tests/lisa_shadow/run_shadow.py',
        ('tests/lisa_shadow/oracle.py', 'tests/lisa_shadow/original_controls.py',
         'tests/lisa_shadow/native_calls.py',
         'tests/lisa_visible_submeshes/dispatch.py',
         'tests/lisa_shadow/native_controls.py',
         'tests/lisa_shadow/caller.c', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/lisa_command_tables.py'),
        Path('build/lisa-shadow-triangle'), 181),
    'lisa-billboard-7-v1': Contract(
        0x4d0f0, '_Lisa_EmitShadedBillboard', 'tests/lisa_billboards/run_7.py',
        ('tests/lisa_billboards/run_common.py', 'tests/lisa_billboards/oracle.py',
         'tests/lisa_billboards/original_controls.py', 'tests/lisa_billboards/native_calls.py',
         'tests/lisa_visible_submeshes/dispatch.py',
         'tests/lisa_billboards/native_controls.py', 'tests/lisa_billboards/native_status_7.json',
         'tests/lisa_billboards/caller.c', 'tests/font_scan/contract.py',
         'tests/lisa_left_clamp/native_binding.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/lisa_command_tables.py'),
        Path('build/lisa-billboard-7'), 181),
    'lisa-billboard-8-v1': Contract(
        0x4d230, '_Lisa_EmitLookupBillboard', 'tests/lisa_billboards/run_8.py',
        ('tests/lisa_billboards/run_common.py', 'tests/lisa_billboards/oracle.py',
         'tests/lisa_billboards/original_controls.py', 'tests/lisa_billboards/native_calls.py',
         'tests/lisa_visible_submeshes/dispatch.py',
         'tests/lisa_billboards/native_controls.py', 'tests/lisa_billboards/native_status_8.json',
         'tests/lisa_billboards/caller.c', 'tests/font_scan/contract.py',
         'tests/lisa_left_clamp/native_binding.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/lisa_command_tables.py'),
        Path('build/lisa-billboard-8'), 181),
    'lisa-depth-blend-v1': Contract(
        0x4cb20, '_Lisa_EmitDepthBlendTriangle', 'tests/lisa_depth_blend/run_blend.py',
        ('tests/lisa_depth_blend/oracle.py', 'tests/lisa_depth_blend/original_controls.py',
         'tests/lisa_depth_blend/native_calls.py',
         'tests/lisa_visible_submeshes/dispatch.py',
         'tests/lisa_depth_blend/native_controls.py',
         'tests/lisa_depth_blend/native_status.json', 'tests/lisa_depth_blend/caller.c',
         'tests/font_scan/contract.py', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/lisa_command_tables.py'),
        Path('build/lisa-depth-blend'), 181),
    'lisa-indexed-15-v1': Contract(
        0x4b770, '_Lisa_EmitIndexedTriangle48', 'tests/lisa_indexed/run_15.py',
        ('tests/lisa_indexed/run_common.py', 'tests/lisa_indexed/oracle.py',
         'tests/lisa_indexed/original_controls.py', 'tests/lisa_indexed/native_calls.py',
         'tests/lisa_visible_submeshes/dispatch.py',
         'tests/lisa_indexed/native_controls.py', 'tests/lisa_indexed/caller.c',
         'tests/lisa_left_clamp/native_binding.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/lisa_command_tables.py'),
        Path('build/lisa-indexed-15'), 181),
    'lisa-indexed-16-v1': Contract(
        0x4b980, '_Lisa_EmitIndexedTriangle56', 'tests/lisa_indexed/run_16.py',
        ('tests/lisa_indexed/run_common.py', 'tests/lisa_indexed/oracle.py',
         'tests/lisa_indexed/original_controls.py', 'tests/lisa_indexed/native_calls.py',
         'tests/lisa_visible_submeshes/dispatch.py',
         'tests/lisa_indexed/native_controls.py', 'tests/lisa_indexed/caller.c',
         'tests/lisa_left_clamp/native_binding.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/lisa_command_tables.py'),
        Path('build/lisa-indexed-16'), 181),
    'lisa-primitive-1-v1': Contract(
        0x4b5e0, '_Lisa_EmitPointPacket', 'tests/lisa_primitives/run_1.py',
        ('tests/lisa_primitives/run_common.py', 'tests/lisa_primitives/oracle.py',
         'tests/lisa_primitives/original_controls.py', 'tests/lisa_primitives/native_calls.py',
         'tests/lisa_visible_submeshes/dispatch.py',
         'tests/lisa_primitives/caller.c', 'tests/lisa_primitives/caller_1.c',
         'tests/lisa_primitives/expected_1.h', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/lisa_command_tables.py'),
        Path('build/lisa-primitive-1'), 181),
    'lisa-primitive-2-v1': Contract(
        0x4dbb0, '_Lisa_EmitShadedPointPacket', 'tests/lisa_primitives/run_2.py',
        ('tests/lisa_primitives/run_common.py', 'tests/lisa_primitives/oracle.py',
         'tests/lisa_primitives/original_controls.py', 'tests/lisa_primitives/native_calls.py',
         'tests/lisa_visible_submeshes/dispatch.py',
         'tests/lisa_primitives/caller.c', 'tests/lisa_primitives/caller_2.c',
         'tests/lisa_primitives/expected_2.h', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/lisa_command_tables.py'),
        Path('build/lisa-primitive-2'), 181),
    'lisa-primitive-12-v1': Contract(
        0x4b690, '_Lisa_EmitZeroTailLinePacket', 'tests/lisa_primitives/run_12.py',
        ('tests/lisa_primitives/run_common.py', 'tests/lisa_primitives/oracle.py',
         'tests/lisa_primitives/original_controls.py', 'tests/lisa_primitives/native_calls.py',
         'tests/lisa_visible_submeshes/dispatch.py',
         'tests/lisa_primitives/caller.c', 'tests/lisa_primitives/caller_12.c',
         'tests/lisa_primitives/expected_12.h', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/lisa_command_tables.py'),
        Path('build/lisa-primitive-12'), 181),
    'lisa-primitive-11-v1': Contract(
        0x4d3a0, '_Lisa_EmitLinePacket', 'tests/lisa_primitives/run_11.py',
        ('tests/lisa_primitives/run_common.py', 'tests/lisa_primitives/oracle.py',
         'tests/lisa_primitives/original_controls.py', 'tests/lisa_primitives/native_calls.py',
         'tests/lisa_visible_submeshes/dispatch.py',
         'tests/lisa_primitives/caller.c', 'tests/lisa_primitives/caller_11.c',
         'tests/lisa_primitives/expected_11.h', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/lisa_command_tables.py'),
        Path('build/lisa-primitive-11'), 181),
    'lisa-primitive-13-v1': Contract(
        0x4d470, '_Lisa_EmitPayloadLinePacket', 'tests/lisa_primitives/run_13.py',
        ('tests/lisa_primitives/run_common.py', 'tests/lisa_primitives/oracle.py',
         'tests/lisa_primitives/original_controls.py', 'tests/lisa_primitives/native_calls.py',
         'tests/lisa_visible_submeshes/dispatch.py',
         'tests/lisa_primitives/caller.c', 'tests/lisa_primitives/caller_13.c',
         'tests/lisa_primitives/expected_13.h', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/lisa_command_tables.py'),
        Path('build/lisa-primitive-13'), 181),
    'lisa-default-batch-v1': Contract(
        0x4c2e0, '_Lisa_EmitDefaultTexturedBatch', 'tests/lisa_default_batch/run.py',
        ('tests/lisa_default_batch/oracle.py', 'tests/lisa_default_batch/caller.c',
         'tests/lisa_visible_submeshes/dispatch.py', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tests/memory_digest.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/lisa-default-batch'), 184),
    'lisa-perspective-sort-v1': Contract(
        0x512e0, '_Lisa_SortPerspectiveTriangle', 'tests/lisa_perspective_sort/run.py',
        ('tests/lisa_perspective_sort/caller.c', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tests/memory_digest.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/lisa-perspective-sort'), 185),
    'lisa-adaptive-batch-v1': Contract(
        0x4dc60, '_Lisa_EmitAdaptiveTexturedBatch', 'tests/lisa_adaptive_batch/run.py',
        ('tests/lisa_mip_batch/oracle.py', 'tests/lisa_adaptive_batch/caller.c',
         'tests/lisa_visible_submeshes/dispatch.py', 'tools/port_harness_v2.py',
         'tests/table_init/contract.py', 'tests/memory_digest.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/lisa-adaptive-batch'), 186),
    'lisa-op21-batch-v1': Contract(
        0x4d550, '_Lisa_EmitDefaultExtendedTexturedBatch', 'tests/lisa_op21_batch/run.py',
        ('tests/font_scan/contract.py', 'tests/lisa_mip_batch/oracle.py', 'tests/lisa_op21_batch/caller.c',
         'tests/lisa_visible_submeshes/dispatch.py', 'tools/port_harness_v2.py',
         'tests/table_init/contract.py', 'tests/memory_digest.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/lisa-op21-batch'), 187),
    'lisa-adaptive-17-v1': Contract(
        0x4e1b0, '_Lisa_EmitAdaptivePerspectiveBatch', 'tests/lisa_adaptive/run17.py',
        ('tests/font_scan/contract.py', 'tests/lisa_mip_batch/oracle.py', 'tests/lisa_adaptive/caller17.c',
         'tests/lisa_adaptive/caller.h', 'tests/lisa_adaptive/contract.py', 'tests/lisa_adaptive_batch/run.py',
         'tests/lisa_visible_submeshes/dispatch.py', 'tools/port_harness_v2.py',
         'tests/table_init/contract.py', 'tests/memory_digest.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/lisa-adaptive-17'), 187),
    'lisa-adaptive-21-v1': Contract(
        0x4e900, '_Lisa_EmitAdaptiveExtendedPerspectiveBatch', 'tests/lisa_adaptive/run21.py',
        ('tests/font_scan/contract.py', 'tests/lisa_mip_batch/oracle.py', 'tests/lisa_adaptive/caller21.c',
         'tests/lisa_adaptive/caller.h', 'tests/lisa_adaptive/contract.py', 'tests/lisa_adaptive_batch/run.py',
         'tests/lisa_visible_submeshes/dispatch.py', 'tools/port_harness_v2.py',
         'tests/table_init/contract.py', 'tests/memory_digest.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/lisa-adaptive-21'), 187),
    'lisa-mip-batch-v1': Contract(
        0x4c610, '_Lisa_EmitMipTexturedBatch', 'tests/lisa_mip_batch/run.py',
        ('tests/lisa_mip_batch/oracle.py', 'tests/lisa_mip_batch/caller.c',
         'tests/lisa_visible_submeshes/dispatch.py', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tests/memory_digest.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py', 'tools/matching_core.py',
         'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/lisa-mip-batch'), 184),
    'lisa-visible-submeshes-v1': Contract(
        0x4c1f0, '_Lisa_RenderVisibleSubmeshes', 'tests/lisa_visible_submeshes/run.py',
        ('tests/lisa_visible_submeshes/oracle.py', 'tests/lisa_visible_submeshes/dispatch.py',
         'tests/lisa_scene/caller.c',
         'tests/lisa_left_clamp/native_binding.py', 'tests/table_init/contract.py',
         'tests/memory_digest.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/lisa-visible-submeshes'), 183),
    'lisa-handler-select-v1': Contract(
        0x4b480, '_Lisa_SelectScenePolygonHandlers', 'tests/lisa_handler_select/run.py',
        ('tests/lisa_handler_select/oracle.py',
         'tests/lisa_handler_select/original_controls.py',
         'tests/lisa_handler_select/expected.h',
         'tests/lisa_handler_select/caller.c',
         'tests/lisa_batch/contract.py',
         'tests/lisa_batch/caller.c',
         'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py',
         'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py',
         'tools/lisa_command_tables.py',
         'tools/vendor_runtime.py',
         'tools/matching_core.py',
         'tools/verify_matching.py'),
        Path('build/lisa-handler-select'), 181),
    'lisa-composite-parent-v1': Contract(
        0x4ff60, '_Lisa_DrawRasterCompositedTriangle', 'tests/lisa_composite_parent/run.py',
        ('tests/lisa_composite_parent/oracle.py',
         'tests/lisa_composite_parent/caller.c',
         'tests/lisa_gradient/original_pixels.py',
         'tests/lisa_gradient/expected_gradients.h',
         'tests/lisa_left_edges/expected_pixels.h',
         'tests/lisa_left_clamp/native_binding.py',
         'tests/lisa_gradient/runtime.py',
         'tests/table_init/contract.py',
         'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py',
         'tools/lisa_command_tables.py',
         'tools/vendor_runtime.py',
         'tools/matching_core.py',
         'tools/build_directplay_imports.py',
         'tools/matching_build.py'),
        Path('build/lisa-composite-parent'), 201),
    'lisa-composite-span-v1': Contract(
        0x558c0, '_Lisa_DrawCompositedSpanRows', 'tests/lisa_composite/run.py',
        ('tests/lisa_composite/oracle.py',
         'tests/lisa_composite/original_vectors.py',
         'tests/lisa_composite/expected_vectors.h',
         'tests/lisa_composite/caller.c',
         'tests/lisa_gradient/original_pixels.py',
         'tests/lisa_gradient/expected_gradients.h',
         'tests/lisa_left_edges/expected_pixels.h',
         'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py',
         'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py',
         'tools/lisa_command_tables.py',
         'tools/vendor_runtime.py',
         'tools/matching_core.py'),
        Path('build/lisa-composite-span'), 161),
    'lisa-uv-clip-clamp-v1': Contract(
        0x24e74b, '_Lisa_ClipRasterEdgeAtRightBoundary', 'tests/lisa_uv_clip/run_clamp.py',
        ('tests/lisa_uv_clip/clamp.py', 'tests/lisa_uv_clip/original_direct.py',
         'tests/lisa_uv_clip/expected_direct.h', 'tests/lisa_uv_clip/caller.c',
         'tests/lisa_uv_clip/native_callers.py', 'tests/lisa_gradient/original_pixels.py',
         'tests/lisa_gradient/expected_gradients.h', 'tests/lisa_left_edges/expected_pixels.h',
         'tests/lisa_left_clamp/native_binding.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/lisa_command_tables.py', 'tools/vendor_runtime.py',
         'tools/matching_core.py', 'tests/lisa_gradient/runtime.py',
         'tools/build_directplay_imports.py', 'tools/matching_build.py'),
        Path('build/lisa-uv-clip-clamp'), 173),
    'lisa-uv-clip-viewport-v1': Contract(
        0x24e530, '_Lisa_ClipRasterEdgeToViewport', 'tests/lisa_uv_clip/run_viewport.py',
        ('tests/lisa_uv_clip/viewport.py', 'tests/lisa_uv_clip/original_direct.py',
         'tests/lisa_uv_clip/expected_direct.h', 'tests/lisa_uv_clip/caller.c',
         'tests/lisa_uv_clip/native_callers.py', 'tests/lisa_gradient/original_pixels.py',
         'tests/lisa_gradient/expected_gradients.h', 'tests/lisa_left_edges/expected_pixels.h',
         'tests/lisa_left_clamp/native_binding.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/lisa_command_tables.py', 'tools/vendor_runtime.py',
         'tools/matching_core.py', 'tests/lisa_gradient/runtime.py',
         'tools/build_directplay_imports.py', 'tools/matching_build.py'),
        Path('build/lisa-uv-clip-viewport'), 161),
    'lisa-uv-clip-builder-v1': Contract(
        0x24e270, '_Lisa_BuildClippedRasterPackets', 'tests/lisa_uv_clip/run_builder.py',
        ('tests/lisa_uv_clip/builder.py', 'tests/lisa_uv_clip/original_direct.py',
         'tests/lisa_uv_clip/expected_direct.h', 'tests/lisa_uv_clip/caller.c',
         'tests/lisa_uv_clip/native_callers.py', 'tests/lisa_gradient/original_pixels.py',
         'tests/lisa_gradient/expected_gradients.h', 'tests/lisa_left_edges/expected_pixels.h',
         'tests/lisa_left_clamp/native_binding.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/lisa_command_tables.py', 'tools/vendor_runtime.py',
         'tools/matching_core.py'),
        Path('build/lisa-uv-clip-builder'), 161),
    'lisa-gradient-v1': Contract(
        0x24e000, '_Lisa_InitRasterGradients', 'tests/lisa_gradient/run.py',
        ('tests/lisa_gradient/oracle.py', 'tests/lisa_gradient/runtime.py',
         'tests/lisa_gradient/original_pixels.py', 'tests/lisa_gradient/expected_gradients.h',
         'tests/lisa_gradient/caller.c', 'tests/lisa_gradient/native_callers.py',
         'tests/lisa_left_edges/expected_pixels.h', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py', 'tools/vendor_runtime.py',
         'tools/matching_core.py', 'tools/build_directplay_imports.py', 'tools/matching_build.py'),
        Path('build/lisa-gradient'), 171),
    'lisa-packets-emitter-v1': Contract(
        0x24e4e0, '_Lisa_EmitRasterPackets', 'tests/lisa_packets/run_emitter.py',
        ('tests/lisa_packets/emitter.py', 'tests/lisa_packets/original_pixels.py',
         'tests/lisa_left_edges/expected_pixels.h', 'tests/lisa_packets/caller.c',
         'tests/lisa_packets/native_callers.py', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py',
         'tools/vendor_runtime.py', 'tools/matching_core.py'),
        Path('build/lisa-packets-emitter'), 161),
    'lisa-packets-step-v1': Contract(
        0x24e790, '_Lisa_InitRasterEdgeSteps', 'tests/lisa_packets/run_step.py',
        ('tests/lisa_packets/step.py', 'tests/lisa_packets/original_pixels.py',
         'tests/lisa_left_edges/expected_pixels.h', 'tests/lisa_packets/caller.c',
         'tests/lisa_packets/native_callers.py', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py',
         'tools/vendor_runtime.py', 'tools/matching_core.py',
         'tools/build_directplay_imports.py', 'tools/matching_build.py'),
        Path('build/lisa-packets-step'), 161),
    'lisa-packets-builder-v1': Contract(
        0x24e200, '_Lisa_BuildRasterPackets', 'tests/lisa_packets/run_builder.py',
        ('tests/lisa_packets/builder.py', 'tests/lisa_packets/original_pixels.py',
         'tests/lisa_left_edges/expected_pixels.h', 'tests/lisa_packets/caller.c',
         'tests/lisa_packets/native_callers.py', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py',
         'tools/vendor_runtime.py', 'tools/matching_core.py'),
        Path('build/lisa-packets-builder'), 161),
    'lisa-clipped-left-emitter-v1': Contract(
        0x24e4a0, '_Lisa_EmitClippedRasterLeftEdge', 'tests/lisa_clipped_left/run_emitter.py',
        ('tests/lisa_clipped_left/emitter.py', 'tests/lisa_clipped_left/original_pixels.py',
         'tests/lisa_left_edges/expected_pixels.h', 'tests/lisa_clipped_left/caller.c',
         'tests/lisa_clipped_left/native_callers.py', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py',
         'tools/vendor_runtime.py', 'tools/matching_core.py'),
        Path('build/lisa-clipped-left-emitter'), 161),
    'lisa-clipped-left-viewport-v1': Contract(
        0x24e8a0, '_Lisa_ClipRasterLeftEdgeToViewport', 'tests/lisa_clipped_left/run_viewport.py',
        ('tests/lisa_clipped_left/viewport.py', 'tests/lisa_clipped_left/original_pixels.py',
         'tests/lisa_left_edges/expected_pixels.h', 'tests/lisa_clipped_left/caller.c',
         'tests/lisa_clipped_left/native_callers.py', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py',
         'tools/vendor_runtime.py', 'tools/matching_core.py',
         'tests/lisa_left_step/oracle.py', 'tests/lisa_left_clamp/original_pixels.py',
         'tests/lisa_left_clamp/expected_pixels.h', 'tools/build_directplay_imports.py',
         'tools/matching_build.py'),
        Path('build/lisa-clipped-left-viewport'), 161),
    'lisa-clipped-left-builder-v1': Contract(
        0x24e380, '_Lisa_BuildClippedRasterLeftEdges', 'tests/lisa_clipped_left/run_builder.py',
        ('tests/lisa_clipped_left/builder.py', 'tests/lisa_clipped_left/original_pixels.py',
         'tests/lisa_left_edges/expected_pixels.h', 'tests/lisa_clipped_left/caller.c',
         'tests/lisa_clipped_left/native_callers.py', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/lisa_command_tables.py',
         'tools/vendor_runtime.py', 'tools/matching_core.py'),
        Path('build/lisa-clipped-left-builder'), 161),
    'lisa-left-emitter-v1': Contract(
        0x24e470, '_Lisa_EmitRasterLeftEdge', 'tests/lisa_left_edges/run_emitter.py',
        ('tests/lisa_left_edges/emitter.py', 'tests/lisa_left_edges/original_pixels.py',
         'tests/lisa_left_edges/expected_pixels.h', 'tests/lisa_left_edges/caller.c',
         'tests/lisa_left_edges/native_callers.py', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/lisa_command_tables.py', 'tools/vendor_runtime.py', 'tools/matching_core.py'),
        Path('build/lisa-left-emit'), 161),
    'lisa-left-builder-v1': Contract(
        0x24e240, '_Lisa_BuildRasterLeftEdges', 'tests/lisa_left_edges/run_builder.py',
        ('tests/lisa_left_edges/builder.py', 'tests/lisa_left_edges/original_pixels.py',
         'tests/lisa_left_edges/expected_pixels.h', 'tests/lisa_left_edges/caller.c',
         'tests/lisa_left_edges/native_callers.py', 'tests/lisa_left_clamp/native_binding.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/lisa_command_tables.py', 'tools/vendor_runtime.py', 'tools/matching_core.py'),
        Path('build/lisa-left-build'), 161),
    'lisa-left-step-v1': Contract(
        0x24ea00, '_Lisa_InitRasterLeftSteps', 'tests/lisa_left_step/run.py',
        ('tests/lisa_left_step/oracle.py', 'tests/lisa_left_step/caller.c',
         'tests/lisa_left_clamp/original_pixels.py', 'tests/lisa_left_clamp/expected_pixels.h',
         'tests/lisa_left_clamp/native_binding.py', 'tests/lisa_left_clamp/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/lisa_command_tables.py', 'tools/vendor_runtime.py', 'tools/matching_core.py',
         'tools/build_directplay_imports.py', 'tools/matching_build.py'),
        Path('build/lisa-left-step'), 161),
    'lisa-left-right-clamp-v1': Contract(
        0x24e9da, '_Lisa_ClipRasterLeftEdgeAtRightBoundary', 'tests/lisa_left_clamp/run.py',
        ('tests/lisa_left_clamp/oracle.py', 'tests/lisa_left_clamp/original_pixels.py',
         'tests/lisa_left_clamp/expected_pixels.h', 'tests/lisa_left_clamp/native_binding.py',
         'tests/lisa_left_clamp/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/lisa_command_tables.py', 'tools/vendor_runtime.py', 'tools/matching_core.py'),
        Path('build/lisa-left-clamp'), 156),
    'triangle-parent-ordinary-v1': Contract(
        0x5ca50, '_Gfx_RasterizeTexturedTriangle', 'tests/triangle_parents/run_ordinary.py',
        ('tests/triangle_parents/oracle.py', 'tests/triangle_parents/caller.c',
         'tests/raster_gradients/caller.c', 'tests/raster_gradients/expected_pixels.h',
         'tests/raster_gradients/original_pixels.py',
         'tests/sprite_preparation/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/tri-ordinary'), 133),
    'triangle-parent-clipped-v1': Contract(
        0x5d170, '_Gfx_RasterizeClippedTriangle', 'tests/triangle_parents/run_clipped.py',
        ('tests/triangle_parents/oracle.py', 'tests/triangle_parents/caller.c',
         'tests/raster_gradients/caller.c', 'tests/raster_gradients/expected_pixels.h',
         'tests/raster_gradients/original_pixels.py',
         'tests/sprite_preparation/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/tri-clipped'), 132),
    'triangle-parent-workspace-v1': Contract(
        0x5d8a0, '_Gfx_RasterizeWorkspaceATriangle', 'tests/triangle_parents/run_workspace.py',
        ('tests/triangle_parents/oracle.py', 'tests/triangle_parents/caller.c',
         'tests/raster_gradients/caller.c', 'tests/raster_gradients/expected_pixels.h',
         'tests/raster_gradients/original_pixels.py',
         'tests/sprite_preparation/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/tri-workspace'), 133),
    'triangle-parent-workspace-clipped-v1': Contract(
        0x5dfb0, '_Gfx_RasterizeWorkspaceAClippedTriangle', 'tests/triangle_parents/run_workspace_clipped.py',
        ('tests/triangle_parents/oracle.py', 'tests/triangle_parents/caller.c',
         'tests/raster_gradients/caller.c', 'tests/raster_gradients/expected_pixels.h',
         'tests/raster_gradients/original_pixels.py',
         'tests/sprite_preparation/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/tri-workspace-clipped'), 132),
    'sprite-draw-v1': Contract(
        0x571b0, '_Gfx_DrawSpriteNative', 'tests/sprite_draw/run.py',
        ('tests/sprite_draw/oracle.py', 'tests/sprite_draw/native_indirect.py',
         'tests/sprite_draw/caller.c', 'tests/sprite_preparation/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py', 'tools/vendor_runtime.py', 'tools/matching_core.py'),
        Path('build/sprite-draw'), 144),
    'sprite-raster-v1': Contract(
        0x65bb5, '_Gfx_RasterizeSpritePacket', 'tests/sprite_raster/run.py',
        ('tests/sprite_raster/oracle.py', 'tests/sprite_raster/caller.c',
         'tests/sprite_preparation/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/sprite-raster'), 146),
    'sprite-submit-v1': Contract(
        0x57370, '_Gfx_SubmitSpriteRequest', 'tests/sprite_preparation/run_submit.py',
        ('tests/sprite_preparation/submit.py', 'tests/sprite_preparation/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/sprite-submit'), 144),
    'sprite-transform-v1': Contract(
        0x68c70, '_Gfx_PrepareTransformedSprite', 'tests/sprite_preparation/run_transform.py',
        ('tests/sprite_preparation/transform.py', 'tests/sprite_preparation/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/sprite-transform'), 145),
    'raster-emitter-raw-v1': Contract(
        0x24f1e0, '_Gfx_EmitRawTriangleEdgeRecords', 'tests/raster_builders/run_emitter_raw.py',
        ('tests/raster_builders/emitter.py', 'tests/raster_builders/caller.c',
         'tests/raster_gradients/original_pixels.py', 'tests/raster_gradients/expected_pixels.h',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/edge-emit-raw'), 138),
    'raster-emitter-corrected-v1': Contract(
        0x24f220, '_Gfx_EmitCorrectedTriangleEdgeRecords', 'tests/raster_builders/run_emitter_corrected.py',
        ('tests/raster_builders/emitter.py', 'tests/raster_builders/caller.c',
         'tests/raster_gradients/original_pixels.py', 'tests/raster_gradients/expected_pixels.h',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/edge-emit-fixed'), 139),
    'raster-builder-raw-v1': Contract(
        0x24ec40, '_Gfx_BuildRawTriangleEdge', 'tests/raster_builders/run_builder_raw.py',
        ('tests/raster_builders/builders.py', 'tests/raster_builders/caller.c',
         'tests/raster_gradients/original_pixels.py', 'tests/raster_gradients/expected_pixels.h',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/edge-build-raw'), 140),
    'raster-builder-corrected-v1': Contract(
        0x24ec00, '_Gfx_BuildCorrectedTriangleEdge', 'tests/raster_builders/run_builder_corrected.py',
        ('tests/raster_builders/builders.py', 'tests/raster_builders/caller.c',
         'tests/raster_gradients/original_pixels.py', 'tests/raster_gradients/expected_pixels.h',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/edge-build-fixed'), 141),
    'raster-builder-clipped-raw-v1': Contract(
        0x24f0c0, '_Gfx_BuildClippedRawTriangleEdge', 'tests/raster_builders/run_builder_clipped_raw.py',
        ('tests/raster_builders/builders.py', 'tests/raster_builders/caller.c',
         'tests/raster_gradients/original_pixels.py', 'tests/raster_gradients/expected_pixels.h',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/edge-clip-raw'), 142),
    'raster-builder-clipped-corrected-v1': Contract(
        0x24efa0, '_Gfx_BuildClippedCorrectedTriangleEdge', 'tests/raster_builders/run_builder_clipped_corrected.py',
        ('tests/raster_builders/builders.py', 'tests/raster_builders/caller.c',
         'tests/raster_gradients/original_pixels.py', 'tests/raster_gradients/expected_pixels.h',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/edge-clip-fixed'), 143),
    'raster-right-endpoint-v1': Contract(
        0x24f489, '_Gfx_ClampTriangleEdgeRightEndpoint', 'tests/raster_right_endpoint/run.py',
        ('tests/raster_right_endpoint/oracle.py', 'tests/raster_right_endpoint/caller.c',
         'tests/raster_gradients/original_pixels.py', 'tests/raster_gradients/expected_pixels.h',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-right-endpoint-contract'), 136),
    'raster-clip-split-v1': Contract(
        0x24f270, '_Gfx_ClipAndSplitTriangleEdge', 'tests/raster_clip_split/run.py',
        ('tests/raster_clip_split/oracle.py', 'tests/raster_clip_split/caller.c',
         'tests/raster_gradients/original_pixels.py', 'tests/raster_gradients/expected_pixels.h',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-clip-split-contract'), 137),
    'raster-edge-steps-v1': Contract(
        0x24f4d0, '_Gfx_InitializeTriangleEdgeSteps', 'tests/raster_edge_steps/run.py',
        ('tests/raster_edge_steps/oracle.py', 'tests/raster_edge_steps/caller.c',
         'tests/raster_gradients/original_pixels.py', 'tests/raster_gradients/expected_pixels.h',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-edge-steps-contract'), 134),
    'raster-texture-gradients-v1': Contract(
        0x24ea80, '_Gfx_ComputeTriangleGradients', 'tests/raster_gradients/run.py',
        ('tests/raster_gradients/oracle.py', 'tests/raster_gradients/caller.c',
         'tests/raster_gradients/original_pixels.py', 'tests/raster_gradients/expected_pixels.h',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-texture-gradients-contract'), 133),
    'raster-span-b-setup-v1': Contract(
        0x5c990, '_Gfx_SetTriangleSpanState', 'tests/raster_spans/run_b_setup.py',
        ('tests/raster_spans/replay.py', 'tests/raster_spans/oracle.py', 'tests/raster_spans/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-span-b-setup-contract'), 121),
    'raster-span-b-setup-core-v1': Contract(
        0x67f1c, '_Gfx_SetTriangleSpanCore', 'tests/raster_spans/run_b_setup_core.py',
        ('tests/raster_spans/replay.py', 'tests/raster_spans/oracle.py', 'tests/raster_spans/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-span-b-setup-core-contract'), 121),
    'raster-span-b-ordinary-v1': Contract(
        0x5c9b0, '_Gfx_DrawTriangleSpan', 'tests/raster_spans/run_b_ordinary.py',
        ('tests/raster_spans/replay.py', 'tests/raster_spans/oracle.py', 'tests/raster_spans/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-span-b-ordinary-contract'), 123),
    'raster-span-b-ordinary-core-v1': Contract(
        0x67f42, '_Gfx_DrawTriangleSpanCore', 'tests/raster_spans/run_b_ordinary_core.py',
        ('tests/raster_spans/replay.py', 'tests/raster_spans/oracle.py', 'tests/raster_spans/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-span-b-ordinary-core-contract'), 123),
    'raster-span-b-clipped-v1': Contract(
        0x5c9d0, '_Gfx_DrawClippedTriangleSpan', 'tests/raster_spans/run_b_clipped.py',
        ('tests/raster_spans/replay.py', 'tests/raster_spans/oracle.py', 'tests/raster_spans/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-span-b-clipped-contract'), 124),
    'raster-span-b-clipped-core-v1': Contract(
        0x67f97, '_Gfx_DrawClippedTriangleSpanCore', 'tests/raster_spans/run_b_clipped_core.py',
        ('tests/raster_spans/replay.py', 'tests/raster_spans/oracle.py', 'tests/raster_spans/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-span-b-clipped-core-contract'), 124),
    'raster-span-a-setup-v1': Contract(
        0x5d7e0, '_Gfx_SetWorkspaceATriangleSpanState', 'tests/raster_spans/run_a_setup.py',
        ('tests/raster_spans/replay.py', 'tests/raster_spans/oracle.py', 'tests/raster_spans/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-span-a-setup-contract'), 122),
    'raster-span-a-setup-core-v1': Contract(
        0x68030, '_Gfx_SetWorkspaceATriangleSpanCore', 'tests/raster_spans/run_a_setup_core.py',
        ('tests/raster_spans/replay.py', 'tests/raster_spans/oracle.py', 'tests/raster_spans/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-span-a-setup-core-contract'), 122),
    'raster-span-a-ordinary-v1': Contract(
        0x5d800, '_Gfx_DrawWorkspaceATriangleSpan', 'tests/raster_spans/run_a_ordinary.py',
        ('tests/raster_spans/replay.py', 'tests/raster_spans/oracle.py', 'tests/raster_spans/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-span-a-ordinary-contract'), 125),
    'raster-span-a-ordinary-core-v1': Contract(
        0x68050, '_Gfx_DrawWorkspaceATriangleSpanCore', 'tests/raster_spans/run_a_ordinary_core.py',
        ('tests/raster_spans/replay.py', 'tests/raster_spans/oracle.py', 'tests/raster_spans/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-span-a-ordinary-core-contract'), 125),
    'raster-span-a-clipped-v1': Contract(
        0x5d820, '_Gfx_DrawWorkspaceAClippedTriangleSpan', 'tests/raster_spans/run_a_clipped.py',
        ('tests/raster_spans/replay.py', 'tests/raster_spans/oracle.py', 'tests/raster_spans/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-span-a-clipped-contract'), 126),
    'raster-span-a-clipped-core-v1': Contract(
        0x680c6, '_Gfx_DrawWorkspaceAClippedTriangleSpanCore', 'tests/raster_spans/run_a_clipped_core.py',
        ('tests/raster_spans/replay.py', 'tests/raster_spans/oracle.py', 'tests/raster_spans/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-span-a-clipped-core-contract'), 126),
    'gfx-resource-primitive-list-v1': Contract(
        0x60860, '_Gfx_PrimitiveNameListOpNative', 'tests/primitive_name_list/run.py',
        ('tests/primitive_name_list/oracle.py', 'tests/primitive_name_list/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-resource-primitive-list-contract'), 114),
    'raster-ordinary-slope-v1': Contract(
        0x5d7a0, '_Gfx_ComputeTriangleEdgeSlope', 'tests/raster_slope/run_ordinary.py',
        ('tests/raster_slope/replay.py', 'tests/raster_slope/oracle.py', 'tests/raster_slope/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-ordinary-slope-contract'), 117),
    'raster-workspace-slope-v1': Contract(
        0x5e5d0, '_Gfx_ComputeWorkspaceATriangleSlope', 'tests/raster_slope/run_workspace.py',
        ('tests/raster_slope/replay.py', 'tests/raster_slope/oracle.py', 'tests/raster_slope/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/raster-workspace-slope-contract'), 118),
    'gfx-resource-bake-v1': Contract(
        0x63cd0, '_Gfx_BakeResourceLightmaps', 'tests/resource_manager/run_bake.py',
        ('tests/resource_manager/bake.py', 'tests/resource_manager/bake_caller.c',
         'tests/resource_manager/power.py', 'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/build_directplay_imports.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-resource-bake-contract'), 95),
    'gfx-resource-legacy-v1': Contract(
        0x60f90, '_Gfx_LegacyNamedPrimitiveOpNative', 'tests/resource_manager/run_legacy.py',
        ('tests/resource_manager/legacy.py', 'tests/resource_manager/legacy_caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-resource-legacy-contract'), 112),
    'gfx-resource-rotation-v1': Contract(
        0x5eb40, '_Gfx_BuildCombinedResourceRotation', 'tests/resource_queue/run_rotation.py',
        ('tests/resource_queue/rotation.py', 'tests/resource_queue/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-resource-rotation-contract'), 91),
    'gfx-resource-triangles-v1': Contract(
        0x5f030, '_Gfx_QueueProjectedResourceTriangles', 'tests/resource_queue/run_triangles.py',
        ('tests/resource_queue/triangles.py', 'tests/resource_queue/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-resource-triangles-contract'), 91),
    'gfx-resource-instance-v1': Contract(
        0x5e880, '_Gfx_DrawResourceInstance', 'tests/resource_instance/run_instance.py',
        ('tests/resource_instance/instance.py', 'tests/resource_instance/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-resource-instance-contract'), 91),
    'gfx-resource-projection-v1': Contract(
        0x5eea0, '_Gfx_ProjectResourceVertices', 'tests/resource_instance/run_projection.py',
        ('tests/resource_instance/projection.py', 'tests/resource_instance/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-resource-projection-contract'), 91),
    'gfx-names-clear-v1': Contract(
        0x5f950, '_Gfx_ClearSecondarySlotNative', 'tests/resource_names/run_clear.py',
        ('tests/resource_names/replay.py', 'tests/resource_names/oracle.py',
         'tests/resource_names/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-names-clear-contract'), 84),
    'gfx-names-stem-v1': Contract(
        0x60be0, '_Gfx_CopyNamedPrimitiveByStem', 'tests/resource_names/run_stem.py',
        ('tests/resource_names/replay.py', 'tests/resource_names/oracle.py',
         'tests/resource_names/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-names-stem-contract'), 85),
    'gfx-names-format-v1': Contract(
        0x607d0, '_Gfx_FormatPrimitiveNameList', 'tests/resource_names/run_format.py',
        ('tests/resource_names/replay.py', 'tests/resource_names/oracle.py',
         'tests/resource_names/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-names-format-contract'), 86),
    'gfx-scene-scene-v1': Contract(
        0x5e760, '_Gfx_DrawResourceScene', 'tests/resource_scene/run_scene.py',
        ('tests/resource_scene/replay.py', 'tests/resource_scene/leaves.py', 'tests/resource_scene/scene.py',
         'tests/resource_scene/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-scene-scene-contract'), 79),
    'gfx-scene-queue-v1': Contract(
        0x5f3e0, '_Gfx_FlushResourceDrawQueue', 'tests/resource_scene/run_queue.py',
        ('tests/resource_scene/replay.py', 'tests/resource_scene/leaves.py', 'tests/resource_scene/scene.py',
         'tests/resource_scene/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-scene-queue-contract'), 78),
    'gfx-scene-allocation-v1': Contract(
        0x5f4c0, '_Gfx_AllocTrackedBytes', 'tests/resource_scene/run_allocation.py',
        ('tests/resource_scene/replay.py', 'tests/resource_scene/leaves.py', 'tests/resource_scene/scene.py',
         'tests/resource_scene/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-scene-allocation-contract'), 81),
    'gfx-scene-rgb-v1': Contract(
        0x63c60, '_Gfx_ConvertRgb24To565', 'tests/resource_scene/run_rgb.py',
        ('tests/resource_scene/replay.py', 'tests/resource_scene/leaves.py', 'tests/resource_scene/scene.py',
         'tests/resource_scene/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-scene-rgb-contract'), 82),
    'audio-init-device-v1': Contract(
        0x67920, '_Audio_InitDirectSound', 'tests/audio_startup/run_device.py',
        ('tests/audio_startup/device.py', 'tests/audio_startup/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-init-device-contract'), 77),
    'audio-init-mixer-v1': Contract(
        0x65df0, '_Audio_InitMixerBuffers', 'tests/audio_startup/run_mixer.py',
        ('tests/audio_startup/mixer.py', 'tests/audio_startup/caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-init-mixer-contract'), 76),
    'cd-media-v1': Contract(
        0x57b50, '_Audio_CheckCDMediaPresent', 'tests/cd_transport/run_media.py',
        ('tests/cd_transport/replay.py', 'tests/cd_transport/contract.py', 'tests/cd_transport/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/cd-media-contract'), 66),
    'cd-tracks-v1': Contract(
        0x57da0, '_Audio_InitCDTracks', 'tests/cd_transport/run_tracks.py',
        ('tests/cd_transport/replay.py', 'tests/cd_transport/contract.py', 'tests/cd_transport/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/cd-tracks-contract'), 67),
    'cd-seek-v1': Contract(
        0x57d30, '_Audio_SeekCDTrack', 'tests/cd_transport/run_seek.py',
        ('tests/cd_transport/replay.py', 'tests/cd_transport/contract.py', 'tests/cd_transport/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/cd-seek-contract'), 69),
    'viewport-hud-v1': Contract(
        0x41250, '_Race_DrawNotifications', 'tests/race_viewport_effects/run_hud.py',
        ('tests/race_viewport_effects/replay.py', 'tests/race_viewport_effects/contract.py',
         'tests/race_viewport_effects/hud-caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/viewport-hud-contract'), 65),
    'viewport-mirror-v1': Contract(
        0x38180, '_Race_MirrorViewportH', 'tests/race_viewport_effects/run_mirror.py',
        ('tests/race_viewport_effects/replay.py', 'tests/race_viewport_effects/contract.py',
         'tests/race_viewport_effects/mirror-caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/viewport-mirror-contract'), 67),
    'viewport-preview-v1': Contract(
        0xce90, '_Menu_ResetCarPreviewState', 'tests/race_viewport_effects/run_preview.py',
        ('tests/race_viewport_effects/replay.py', 'tests/race_viewport_effects/contract.py',
         'tests/race_viewport_effects/preview-caller.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/viewport-preview-contract'), 68),
    'color-blend-v1': Contract(
        0x2450, '_Color_BuildBlendTable', 'tests/color_builders/run_blend.py',
        ('tests/color_builders/replay.py', 'tests/color_builders/contract.py', 'tests/color_builders/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/color-blend-contract'), 61),
    'color-exact-v1': Contract(
        0x2320, '_Color_BuildShadingTableExact', 'tests/color_builders/run_exact.py',
        ('tests/color_builders/replay.py', 'tests/color_builders/contract.py', 'tests/color_builders/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/color-exact-contract'), 62),
    'color-banded-v1': Contract(
        0x23b0, '_Color_BuildShadingTableBanded', 'tests/color_builders/run_banded.py',
        ('tests/color_builders/replay.py', 'tests/color_builders/contract.py', 'tests/color_builders/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/color-banded-contract'), 63),
    'color-scanlines-v1': Contract(
        0x22b0, '_Color_ComputeScanlineSteps', 'tests/color_builders/run_scanlines.py',
        ('tests/color_builders/replay.py', 'tests/color_builders/contract.py', 'tests/color_builders/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/color-scanlines-contract'), 64),
    'color-step-v1': Contract(
        0x46480, '_Color_StepPalette', 'tests/color_builders/run_step.py',
        ('tests/color_builders/replay.py', 'tests/color_builders/contract.py', 'tests/color_builders/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/color-step-contract'), 65),
    'game-host-events-v1': Contract(
        0x17D20, '_Game_ProcessNetworkHostEvents', 'tests/host_events/run_host_events.py',
        ('tests/host_events/host_events_contract.py', 'tests/host_events/host_events_caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/game-host-events-contract'), 55),
    'timer-delta-v1': Contract(
        0x20C00, '_Timer_GetDeltaTime', 'tests/timer_delta/run_timer_delta.py',
        ('tests/timer_delta/timer_delta_contract.py', 'tests/timer_delta/timer_delta_caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/timer-delta-contract'), 54),
    'game-cd-prompt-v1': Contract(
        0x182D0, '_Game_ProcessCDPrompt', 'tests/cd_prompt/run_cd_prompt.py',
        ('tests/cd_prompt/cd_prompt_contract.py', 'tests/cd_prompt/cd_prompt_caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/game-cd-prompt-contract'), 53),
    'game-init-resources-v1': Contract(
        0x17EA0, '_Game_InitResources', 'tests/startup_resources/run_init_resources.py',
        ('tests/startup_resources/init_resources_contract.py', 'tests/startup_resources/init_resources_caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/game-init-resources-contract'), 47),
    'named-init-v1': Contract(
        0x60B50, '_Gfx_InitNamedPrimitiveDefault', 'tests/named_init/run.py',
        ('tests/named_init/contract.py', 'tests/named_init/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/named-init-contract'), 42),
    'menu-clear-items-alt-v1': Contract(
        0x1950, '_Menu_ClearItemGroupsAlt', 'tests/menu_groups_alt/run.py',
        ('tests/menu_groups_alt/contract.py', 'tests/menu_groups_alt/caller.c',
         'tests/menu_groups/contract.py', 'tests/menu_triangles/contract.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-clear-items-alt-contract'), 42),
    'menu-restore-settings-v1': Contract(
        0x4740, '_Menu_RestoreSettingsCallback', 'tests/menu_settings_restore/run.py',
        ('tests/menu_settings_restore/contract.py', 'tests/menu_settings_restore/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-restore-settings-contract'), 42),
    'surface-open-v1': Contract(
        0x5B740, '_Gfx_SurfaceOpenNative', 'tests/surface_clear/run_open.py',
        ('tests/surface_clear/open_contract.py', 'tests/surface_clear/open_caller.c', 'tests/surface_clear/dispatch.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/surface-open-contract'), 48),
    'surface-rebuild-v1': Contract(
        0x5BD70, '_Gfx_SurfaceRebuildNative', 'tests/surface_clear/run_rebuild.py',
        ('tests/surface_clear/rebuild_contract.py', 'tests/surface_clear/rebuild_caller.c', 'tests/surface_clear/dispatch.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/surface-rebuild-contract'), 49),
    'surface-shutdown-v1': Contract(
        0x5C060, '_Gfx_SurfaceShutdownNative', 'tests/surface_clear/run_shutdown.py',
        ('tests/surface_clear/shutdown.py', 'tests/surface_clear/shutdown.c', 'tests/surface_clear/dispatch.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/surface-shutdown-contract'), 42),
    'surface-blit-v1': Contract(
        0x5C160, '_Gfx_SurfaceBlitNative', 'tests/surface_clear/run_blit.py',
        ('tests/surface_clear/blit.py', 'tests/surface_clear/blit.c', 'tests/surface_clear/dispatch.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/surface-blit-contract'), 42),
    'surface-copy-v1': Contract(
        0x5C1D0, '_Gfx_SurfaceCopyPixelsNative', 'tests/surface_clear/run_copy.py',
        ('tests/surface_clear/pixel_copy.py', 'tests/surface_clear/copy_present.c', 'tests/surface_clear/dispatch.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/surface-copy-contract'), 47),
    'surface-clear-v1': Contract(
        0x5C3D0, '_Gfx_SurfaceClearNative', 'tests/surface_clear/run.py',
        ('tests/surface_clear/contract.py', 'tests/surface_clear/caller.c', 'tests/surface_clear/dispatch.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/surface-clear-contract'), 42),
    'surface-lock-v1': Contract(
        0x5C530, '_Gfx_SurfaceLockNative', 'tests/surface_clear/run_lock.py',
        ('tests/surface_clear/lock.py', 'tests/surface_clear/caller.c', 'tests/surface_clear/dispatch.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/surface-lock-contract'), 15),
    'surface-restore-v1': Contract(
        0x5C730, '_Gfx_SurfaceRestoreNative', 'tests/surface_clear/run_restore.py',
        ('tests/surface_clear/restore.py', 'tests/surface_clear/restore.c', 'tests/surface_clear/dispatch.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/surface-restore-contract'), 42),
    'race-engine-sound-init-v1': Contract(
        0x1F9B0, '_Race_InitSoundSystem', 'tests/race_engine_audio/run_sound.py',
        ('tests/race_engine_audio/engine.py', 'tests/race_engine_audio/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-engine-sound-init-contract'), 43),
    'race-vehicle-config-v1': Contract(
        0x1E740, '_Race_InitVehicleConfigs', 'tests/race_camera_setup/run_config.py',
        ('tests/race_camera_setup/camera.py', 'tests/race_camera_setup/caller.c',
         'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-vehicle-config-contract'), 44),
    'input-keyboard-vehicle-v1': Contract(
        0x21BC0, '_Input_ApplyKeyboardVehicleControls', 'tests/keyboard_vehicle/run_vehicle.py',
        ('tests/keyboard_vehicle/controls.py', 'tests/keyboard_vehicle/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/input-keyboard-vehicle-contract'), 41),
    'input-buffered-poll-v1': Contract(
        0x55EF0, '_Input_PollNative', 'tests/keyboard/run_poll.py',
        ('tests/keyboard/keyboard.py', 'tests/keyboard/caller.c',
         'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/input-buffered-poll-contract'), 41),
    'input-reinitialize-v1': Contract(
        0x55EB0, '_Input_ReinitializeNative', 'tests/keyboard/run_reinit.py',
        ('tests/keyboard/keyboard.py', 'tests/keyboard/caller.c',
         'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/input-reinitialize-contract'), 42),
    'input-race-dispatch-v1': Contract(
        0x20E60, '_Input_DispatchActiveControl', 'tests/keyboard/run_tick.py',
        ('tests/keyboard/keyboard.py', 'tests/keyboard/caller.c',
         'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/input-race-dispatch-contract'), 43),
    'input-keyboard-init-v1': Contract(
        0x55AC0, '_Input_InitNative', 'tests/keyboard/run_init.py',
        ('tests/keyboard/device.py', 'tests/keyboard/caller.c',
         'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/input-keyboard-init-contract'), 50),
    'input-keyboard-timed-v1': Contract(
        0x55C60, '_Input_InitTimedNative', 'tests/keyboard/run_timed.py',
        ('tests/keyboard/device.py', 'tests/keyboard/caller.c',
         'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/input-keyboard-timed-contract'), 52),
    'race-load-stage3-v1': Contract(
        0x18C40, '_Race_LoadStage3', 'tests/race_phase/run_stage.py',
        ('tests/race_phase/stage_cases.py', 'tests/race_phase/stage.c',
         'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-load-stage3-contract'), 41),
    'race-state-reset-v1': Contract(
        0x1FE60, '_Race_ResetState', 'tests/race_phase/run_reset.py',
        ('tests/race_phase/reset_cases.py', 'tests/race_phase/reset.c',
         'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-state-reset-contract'), 41),
    'race-surface-grid-v1': Contract(
        0x12670, '_Menu_LoadSpatialGrid', 'tests/pos_cycle/run_grid.py',
        ('tests/pos_cycle/surface_grid.py', 'tests/pos_cycle/grid.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-surface-grid-contract'), 44),
    'pos-keyframes-prepare-v1': Contract(
        0x356D0, '_PosAnim_PrepareKeyframes', 'tests/pos_cycle/run_prepare.py',
        ('tests/pos_cycle/animation.py', 'tests/pos_cycle/caller.c',
         'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/pos-keyframes-prepare-contract'), 42),
    'pos-keyframes-play-v1': Contract(
        0x357A0, '_PosAnim_UpdatePlayback', 'tests/pos_cycle/run_play.py',
        ('tests/pos_cycle/animation.py', 'tests/pos_cycle/caller.c',
         'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/pos-keyframes-play-contract'), 43),
    'race-scenery-create-v1': Contract(
        0x1CD70, '_Race_InitSceneryObjects', 'tests/race_setup/run_scenery.py',
        ('tests/race_setup/setup_cases.py', 'tests/race_setup/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-scenery-create-contract'), 42),
    'race-timing-reset-v1': Contract(
        0x1F8F0, '_Race_ResetRacerTiming', 'tests/race_setup/run_timing.py',
        ('tests/race_setup/setup_cases.py', 'tests/race_setup/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-timing-reset-contract'), 44),
    'race-weather-init-v1': Contract(
        0x1CEA0, '_Race_InitWeather', 'tests/race_setup/run_weather.py',
        ('tests/race_setup/setup_cases.py', 'tests/race_setup/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-weather-init-contract'), 43),
    'race-stage-progress-v1': Contract(
        0x18A60, '_Race_DrawLoadingProgress', 'tests/race_loading/run_progress.py',
        ('tests/race_loading/progress.py', 'tests/race_loading/progress.c',
         'tests/font_scan/contract.py', 'tests/font_scan/width.c', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-stage-progress-contract'), 41),
    'race-stage-pool-v1': Contract(
        0x18B70, '_Race_LoadStage1', 'tests/race_loading/run_pool.py',
        ('tests/race_loading/loading.py', 'tests/race_loading/caller.c',
         'tests/table_init/contract.py', 'tests/race_loading/stage_link.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-stage-pool-contract'), 54),
    'race-stage-segments-v1': Contract(
        0x1B360, '_Race_InitTrackSegments', 'tests/race_loading/run_segments.py',
        ('tests/race_loading/loading.py', 'tests/race_loading/caller.c',
         'tests/table_init/contract.py', 'tests/race_loading/stage_link.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-stage-segments-contract'), 43),
    'race-stage-transparency-v1': Contract(
        0x1B400, '_Race_InitTransparencyTable', 'tests/race_loading/run_transparency.py',
        ('tests/race_loading/loading.py', 'tests/race_loading/caller.c',
         'tests/table_init/contract.py', 'tests/race_loading/stage_link.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-stage-transparency-contract'), 44),
    'lisa-raster-perspective-v1': Contract(
        0x53C33, '_Lisa_InitRasterizerPerspectiveTables', 'tests/raster_tables/run_perspective.py',
        ('tests/raster_tables/precision.py', 'tests/raster_tables/caller.c',
         'tests/table_init/contract.py', 'tools/lisa_command_tables.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lisa-raster-perspective-contract'), 71),
    'lisa-raster-steps-a-v1': Contract(
        0x51730, '_Lisa_InitRasterizerWidthStepsA', 'tests/raster_tables/run_steps_a.py',
        ('tests/raster_tables/setup_tables.py', 'tests/raster_tables/caller.c',
         'tests/table_init/contract.py', 'tools/lisa_command_tables.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lisa-raster-steps-a-contract'), 72),
    'lisa-raster-steps-b-v1': Contract(
        0x5498C, '_Lisa_InitRasterizerWidthStepsB', 'tests/raster_tables/run_steps_b.py',
        ('tests/raster_tables/setup_tables.py', 'tests/raster_tables/caller.c',
         'tests/table_init/contract.py', 'tools/lisa_command_tables.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lisa-raster-steps-b-contract'), 73),
    'lisa-raster-steps-c-v1': Contract(
        0x4F1E4, '_Lisa_InitRasterizerWidthStepsC', 'tests/raster_tables/run_steps_c.py',
        ('tests/raster_tables/setup_tables.py', 'tests/raster_tables/caller.c',
         'tests/table_init/contract.py', 'tools/lisa_command_tables.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lisa-raster-steps-c-contract'), 74),
    'lisa-raster-tables-v1': Contract(
        0x4F070, '_Lisa_InitRasterizerTables', 'tests/raster_tables/run_tables.py',
        ('tests/raster_tables/setup_tables.py', 'tests/raster_tables/caller.c',
         'tests/table_init/contract.py', 'tools/lisa_command_tables.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lisa-raster-tables-contract'), 75),
    'lisa-raster-bridge-v1': Contract(
        0x3E6A0, '_Lisa_InitRasterizerBridge', 'tests/raster_tables/run_bridge.py',
        ('tests/raster_tables/setup_tables.py', 'tests/raster_tables/caller.c',
         'tests/table_init/contract.py', 'tools/lisa_command_tables.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lisa-raster-bridge-contract'), 76),
    'menu-raster-bridge-v1': Contract(
        0x2BE0, '_Menu_InitRasterizer', 'tests/raster_tables/run_menu.py',
        ('tests/raster_tables/setup_tables.py', 'tests/raster_tables/caller.c',
         'tests/table_init/contract.py', 'tools/lisa_command_tables.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-raster-bridge-contract'), 77),
    'lisa-init-address-a-v1': Contract(
        0x50684, '_Lisa_InitRasterizerReciprocalAddressA', 'tests/raster_init/run_address_a.py',
        ('tests/raster_init/callbacks.py', 'tests/raster_init/caller.c',
         'tests/table_init/contract.py', 'tools/lisa_command_tables.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lisa-init-address-a-contract'), 61),
    'lisa-init-address-b-v1': Contract(
        0x52EBC, '_Lisa_InitRasterizerReciprocalAddressB', 'tests/raster_init/run_address_b.py',
        ('tests/raster_init/callbacks.py', 'tests/raster_init/caller.c',
         'tests/table_init/contract.py', 'tools/lisa_command_tables.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lisa-init-address-b-contract'), 62),
    'lisa-init-workspace-a-v1': Contract(
        0x4FF20, '_Lisa_InitRasterizerWorkspacePrimary', 'tests/raster_init/run_workspace_a.py',
        ('tests/raster_init/callbacks.py', 'tests/raster_init/caller.c',
         'tests/table_init/contract.py', 'tools/lisa_command_tables.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lisa-init-workspace-a-contract'), 63),
    'lisa-init-dispatch-v1': Contract(
        0x52770, '_Lisa_InitRasterizerDispatch', 'tests/raster_init/run_dispatch.py',
        ('tests/raster_init/callbacks.py', 'tests/raster_init/caller.c',
         'tests/table_init/contract.py', 'tools/lisa_command_tables.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lisa-init-dispatch-contract'), 64),
    'lisa-init-workspace-b-v1': Contract(
        0x52010, '_Lisa_InitRasterizerWorkspaceSecondary', 'tests/raster_init/run_workspace_b.py',
        ('tests/raster_init/callbacks.py', 'tests/raster_init/caller.c',
         'tests/table_init/contract.py', 'tools/lisa_command_tables.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lisa-init-workspace-b-contract'), 65),
    'lisa-camera-viewport-v1': Contract(
        0x471E0, '_Lisa_SetCameraViewport', 'tests/race_viewport/run_camera.py',
        ('tests/race_viewport/camera.py', 'tests/race_viewport/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lisa-camera-viewport-contract'), 52),
    'race-graphics-scene-v1': Contract(
        0x3E2A0, '_Race_InitGraphicsScene', 'tests/race_viewport/run_scene.py',
        ('tests/race_viewport/scene.py', 'tests/race_viewport/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-graphics-scene-contract'), 55),
    'race-palette-restore-v1': Contract(
        0x41360, '_Race_RestorePalette', 'tests/race_palette/run_restore.py',
        ('tests/race_palette/contract.py', 'tests/race_palette/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-palette-restore-contract'), 44),
    'race-palette-fade-v1': Contract(
        0x45F20, '_Race_FadePalette', 'tests/race_palette/run_fade.py',
        ('tests/race_palette/contract.py', 'tests/race_palette/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-palette-fade-contract'), 46),
    'race-palette-resolution-v1': Contract(
        0x3DEA0, '_Race_ConfigureScreenResolution', 'tests/race_palette/run_resolution.py',
        ('tests/race_palette/contract.py', 'tests/race_palette/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-palette-resolution-contract'), 49),
    'shutdown-game-v1': Contract(
        0x20B70, '_Game_CleanupResources', 'tests/shutdown/run_game.py',
        ('tests/shutdown/contract.py', 'tests/shutdown/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/shutdown-game-contract'), 58),
    'shutdown-lisa-v1': Contract(
        0x46C30, '_Lisa_FreeEngineMemory', 'tests/shutdown/run_lisa.py',
        ('tests/shutdown/contract.py', 'tests/shutdown/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/shutdown-lisa-contract'), 55),
    'menu-cdp-blend-v1': Contract(
        0x464F0, '_Color_BlendPalette', 'tests/menu_cdp/run_blend.py',
        ('tests/menu_cdp/blend.py', 'tests/menu_cdp/palette.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-cdp-blend-contract'), 41),
    'menu-cdp-open-v1': Contract(
        0x12580, '_Menu_CdpOpenFile', 'tests/menu_cdp/run_open.py',
        ('tests/menu_cdp/contract.py', 'tests/menu_cdp/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-cdp-open-contract'), 43),
    'menu-cdp-frame-v1': Contract(
        0x12610, '_Menu_CdpDecodeFrame', 'tests/menu_cdp/run_frame.py',
        ('tests/menu_cdp/contract.py', 'tests/menu_cdp/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-cdp-frame-contract'), 41),
    'menu-cdp-rle-v1': Contract(
        0x99ABC, '_Cdp_DecompressRLE', 'tests/menu_cdp/run_rle.py',
        ('tests/menu_cdp/contract.py', 'tests/menu_cdp/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-cdp-rle-contract'), 42),
    'audio-mix-buffer-v1': Contract(
        0x65DD0, '_Audio_MixVoiceIntoBuffer', 'tests/audio_voice/run_buffer.py',
        ('tests/audio_voice/contract.py', 'tests/audio_mixer/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-mix-buffer-contract'), 45),
    'audio-mix-kernel-v1': Contract(
        0x68EE8, '_Audio_MixVoiceKernel', 'tests/audio_voice/run_kernel.py',
        ('tests/audio_voice/contract.py', 'tests/audio_mixer/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-mix-kernel-contract'), 45),
    'audio-mix-chunk-v1': Contract(
        0x68FDE, '_Audio_MixVoiceChunk', 'tests/audio_voice/run_chunk.py',
        ('tests/audio_voice/contract.py', 'tests/audio_mixer/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-mix-chunk-contract'), 45),
    'audio-mix-row-v1': Contract(
        0x69035, '_Audio_MixSampleRow', 'tests/audio_voice/run_row.py',
        ('tests/audio_voice/contract.py', 'tests/audio_mixer/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-mix-row-contract'), 46),
    'race-standings-v1': Contract(
        0x40C90, '_Race_RecalculateStandings', 'tests/race_standings/run.py',
        ('tests/race_standings/contract.py', 'tests/race_standings/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-standings-contract'), 42),
    'lisa-object-create-v1': Contract(
        0x46D90, '_Lisa_CreateDynamicObject', 'tests/object_radius/run_create.py',
        ('tests/object_radius/radius.py', 'tests/object_radius/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py'),
        Path('build/lisa-object-create-contract'), 42),
    'lisa-object-mesh-v1': Contract(
        0x47070, '_Lisa_SetDynamicObjectMesh', 'tests/object_radius/run_replace.py',
        ('tests/object_radius/radius.py', 'tests/point_particle/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py'),
        Path('build/lisa-object-mesh-contract'), 43),
    'race-skid-objects-v1': Contract(
        0x1CE20, '_Race_InitSkidObjects', 'tests/object_radius/run_skid.py',
        ('tests/object_radius/skid.py', 'tests/object_radius/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py'),
        Path('build/race-skid-objects-contract'), 41),
    'lisa-particle-place-v1': Contract(
        0x46EB0, '_Lisa_MoveDynamicObject', 'tests/point_particle/run_place.py',
        ('tests/point_particle/visibility.py', 'tests/point_particle/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py'),
        Path('build/lisa-particle-place-contract'), 41),
    'lisa-particle-hide-v1': Contract(
        0x47150, '_Lisa_RemoveObjectFromCell', 'tests/point_particle/run_hide.py',
        ('tests/point_particle/visibility.py', 'tests/point_particle/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py'),
        Path('build/lisa-particle-hide-contract'), 42),
    'race-particle-1-v1': Contract(
        0x2E2E0, '_Race_UpdateSpriteParticleType1', 'tests/race_particles/run1.py',
        ('tests/race_particles/contract.py', 'tests/race_particles/caller1.c',
         'tests/race_particles/caller.h', 'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_harness_v2.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/race-particle-1'), 43),
    'race-particle-4-v1': Contract(
        0x2E5A0, '_Race_UpdateSpriteParticleType4', 'tests/race_particles/run4.py',
        ('tests/race_particles/contract.py', 'tests/race_particles/caller4.c',
         'tests/race_particles/caller.h', 'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_harness_v2.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/race-particle-4'), 43),
    'race-particle-8-v1': Contract(
        0x2EA60, '_Race_UpdateMeshParticleType8', 'tests/race_particles/run8.py',
        ('tests/race_particles/contract.py', 'tests/race_particles/caller8.c',
         'tests/race_particles/caller.h', 'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_harness_v2.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py',
         'tools/matching_core.py', 'tools/vendor_runtime.py', 'tools/windows_tracking.py'),
        Path('build/race-particle-8'), 43),
    'race-point-particle-v1': Contract(
        0x2E860, '_Race_UpdatePointParticleType2', 'tests/point_particle/run_point.py',
        ('tests/point_particle/point.py', 'tests/point_particle/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py'),
        Path('build/race-point-particle-contract'), 42),
    'menu-raycast-positive-v1': Contract(
        0x46578, '_Menu_TestSpatialPositiveDZ', 'tests/menu_raycast/run_positive.py',
        ('tests/menu_raycast/scan.py', 'tests/menu_spatial_height/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-raycast-positive-contract'), 42),
    'menu-raycast-negative-v1': Contract(
        0x465E1, '_Menu_TestSpatialNegativeDZ', 'tests/menu_raycast/run_negative.py',
        ('tests/menu_raycast/scan.py', 'tests/menu_spatial_height/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-raycast-negative-contract'), 42),
    'menu-raycast-query-v1': Contract(
        0x12FC0, '_Menu_RaycastSpatialGrid', 'tests/menu_raycast/run_ray.py',
        ('tests/menu_raycast/ray.py', 'tests/menu_raycast/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-raycast-query-contract'), 41),
    'lisa-spatial-update-v1': Contract(
        0x46F30, '_Lisa_UpdateObjectSpatialGrid', 'tests/lisa_spatial_update/run.py',
        ('tests/lisa_spatial_update/contract.py', 'tests/lisa_spatial_update/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lisa-spatial-update-contract'), 41),
    'menu-spatial-emit-v1': Contract(
        0x12D70, '_Menu_EmitSpatialTreeNodeTriangles', 'tests/menu_spatial_emit/run.py',
        ('tests/menu_spatial_emit/contract.py', 'tests/menu_spatial_emit/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-spatial-emit-contract'), 41),
    'menu-spatial-save-v1': Contract(
        0x127C0, '_Menu_SaveSpatialGrid', 'tests/menu_spatial_save/run.py',
        ('tests/menu_spatial_save/contract.py', 'tests/menu_spatial_save/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-spatial-save-contract'), 41),
    'menu-spatial-build-v1': Contract(
        0x129D0, '_Menu_BuildSpatialGrid', 'tests/menu_spatial_build/run.py',
        ('tests/menu_spatial_build/contract.py', 'tests/menu_spatial_cell/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-spatial-build-contract'), 43),
    'menu-spatial-cell-v1': Contract(
        0x12B50, '_Menu_PopulateSpatialGridCell', 'tests/menu_spatial_cell/run.py',
        ('tests/menu_spatial_cell/contract.py', 'tests/menu_spatial_cell/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-spatial-cell-contract'), 41),
    'menu-spatial-height-v1': Contract(
        0x13380, '_Menu_ComputeSpatialTriangleHeight', 'tests/menu_spatial_height/run.py',
        ('tests/menu_spatial_height/contract.py', 'tests/menu_spatial_height/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-spatial-height-contract'), 41),
    'menu-spatial-slope-v1': Contract(
        0x12640, '_Menu_Div16', 'tests/menu_spatial_slope/run.py',
        ('tests/menu_spatial_slope/contract.py', 'tests/menu_spatial_slope/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-spatial-slope-contract'), 41),
    'lightmap-modulate-v1': Contract(
        0x64C00, '_Math3d_ModulateTextureLightmap', 'tests/lightmap_modulate/run.py',
        ('tests/lightmap_modulate/contract.py', 'tests/lightmap_rgb/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lightmap-modulate-contract'), 46),
    'lightmap-clear-v1': Contract(
        0x64FF0, '_Math3d_ClearRGB', 'tests/lightmap_rgb/run_clear.py',
        ('tests/lightmap_rgb/contract.py', 'tests/lightmap_rgb/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lightmap-clear-contract'), 41),
    'lightmap-expand-v1': Contract(
        0x65030, '_Math3d_ExpandPaletteToRGB', 'tests/lightmap_rgb/run_expand.py',
        ('tests/lightmap_rgb/contract.py', 'tests/lightmap_rgb/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lightmap-expand-contract'), 42),
    'lightmap-quantize-v1': Contract(
        0x64B80, '_Math3d_QuantizeRGBToPalette', 'tests/lightmap_rgb/run_quantize.py',
        ('tests/lightmap_rgb/contract.py', 'tests/lightmap_rgb/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/lightmap-quantize-contract'), 43),
    'menu-model-descriptors-v1': Contract(
        0x10170, '_Menu_ParseModelChunks', 'tests/menu_model_descriptors/run.py',
        ('tests/menu_model_descriptors/contract.py', 'tests/menu_model_descriptors/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-model-descriptors-contract'), 41),
    'menu-model-li02-v1': Contract(
        0x10230, '_Menu_ParseModelChunkSingleTable', 'tests/menu_model_records/run_li02.py',
        ('tests/menu_model_records/contract.py', 'tests/menu_model_records/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-model-li02-contract'), 41),
    'menu-model-li03-v1': Contract(
        0x10330, '_Menu_ParseModelChunkDualTable', 'tests/menu_model_records/run_li03.py',
        ('tests/menu_model_records/contract.py', 'tests/menu_model_records/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-model-li03-contract'), 42),
    'menu-cheats-v1': Contract(
        0x9EF0, '_Menu_UpdateCheatCodes', 'tests/menu_cheats/run.py',
        ('tests/menu_cheats/contract.py', 'tests/menu_cheats/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-cheats-contract'), 41),
    'menu-page-draw-v1': Contract(
        0x10AF0, '_Menu_DrawPageWidgets', 'tests/menu_page_draw/run.py',
        ('tests/menu_page_draw/contract.py', 'tests/menu_page_draw/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-page-draw-contract'), 41),
    'menu-widget-refresh-v1': Contract(
        0x11B40, '_Menu_RefreshWidgetSprite', 'tests/menu_widgets/run_refresh.py',
        ('tests/menu_widgets/contract.py', 'tests/menu_widgets/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-widget-refresh-contract'), 41),
    'menu-widget-draw-v1': Contract(
        0x11960, '_Menu_DrawWidgetElement', 'tests/menu_widgets/run_draw.py',
        ('tests/menu_widgets/contract.py', 'tests/menu_widgets/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-widget-draw-contract'), 42),
    'menu-route-save-v1': Contract(
        0x11520, '_Menu_SaveVehiclePreviewState', 'tests/menu_routes/run_save.py',
        ('tests/menu_routes/contract.py', 'tests/menu_routes/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-route-save-contract'), 41),
    'menu-route-transition-v1': Contract(
        0x11640, '_Menu_TransitionPage', 'tests/menu_routes/run_transition.py',
        ('tests/menu_routes/contract.py', 'tests/menu_routes/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-route-transition-contract'), 42),
    'binary-mesh-v1': Contract(
        0x62110, '_Gfx_LoadLegacyBinaryMesh', 'tests/binary_mesh/run.py',
        ('tests/binary_mesh/contract.py', 'tests/binary_mesh/caller.c',
         'tests/font_scan/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/binary-mesh-contract'), 41),
    'primitive-publish-v1': Contract(
        0x60150, '_Gfx_PrimitiveResourceOpNative', 'tests/primitive_records/run_publish.py',
        ('tests/primitive_records/contract.py', 'tests/primitive_records/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/primitive-publish-contract'), 41),
    'primitive-copy-v1': Contract(
        0x5FE30, '_Gfx_CopyPrimitiveDescriptor', 'tests/primitive_records/run_copy.py',
        ('tests/primitive_records/contract.py', 'tests/primitive_records/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/primitive-copy-contract'), 42),
    'secondary-record-v1': Contract(
        0x5F7B0, '_Gfx_SecondaryResourceOpNative', 'tests/mesh_secondary/run_record.py',
        ('tests/mesh_secondary/contract.py', 'tests/mesh_secondary/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/secondary-record-contract'), 41),
    'secondary-transform-v1': Contract(
        0x61D60, '_Gfx_TransformMeshSecondaryResources', 'tests/mesh_secondary/run_transform.py',
        ('tests/mesh_secondary/contract.py', 'tests/mesh_secondary/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/secondary-transform-contract'), 42),
    'mesh-reader-v1': Contract(
        0x62440, '_Gfx_MeshRead3ds', 'tests/mesh_reader/run.py',
        ('tests/mesh_reader/contract.py', 'tests/mesh_reader/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/mesh-reader-contract'), 41),
    'mesh-image-legacy-v1': Contract(
        0x63250, '_Gfx_LoadLegacyImageResource', 'tests/mesh_images/run_legacy.py',
        ('tests/mesh_images/contract.py', 'tests/mesh_images/legacy.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/mesh-image-legacy-contract'), 41),
    'mesh-image-tga-v1': Contract(
        0x633A0, '_Gfx_LoadTgaImageResource', 'tests/mesh_images/run_tga.py',
        ('tests/mesh_images/contract.py', 'tests/mesh_images/tga.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/mesh-image-tga-contract'), 41),
    'viewport-configure-v1': Contract(
        0x56F60, '_Gfx_SpriteConfigureNative', 'tests/sprite_viewport/run_configure.py',
        ('tests/sprite_viewport/contract.py', 'tests/sprite_viewport/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/viewport-configure-contract'), 41),
    'viewport-clip-v1': Contract(
        0x57020, '_Gfx_SpriteSetClipNative', 'tests/sprite_viewport/run_clip.py',
        ('tests/sprite_viewport/contract.py', 'tests/sprite_viewport/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/viewport-clip-contract'), 42),
    'draw-list-submit-v1': Contract(
        0x572C0, '_Gfx_SubmitDrawListTriangleRequest', 'tests/draw_list/run_submit.py',
        ('tests/draw_list/contract.py', 'tests/draw_list/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/draw-list-submit-contract'), 41),
    'draw-list-walk-v1': Contract(
        0x57250, '_Gfx_SpriteDrawListNative', 'tests/draw_list/run_walk.py',
        ('tests/draw_list/contract.py', 'tests/draw_list/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/draw-list-walk-contract'), 44),
    'band-classify-v1': Contract(
        0x24E0, '_Color_ClassifyPaletteBands', 'tests/color_bands/run_classify.py',
        ('tests/color_bands/contract.py', 'tests/color_bands/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/band-classify-contract'), 41),
    'band-search-v1': Contract(
        0x26C0, '_Color_FindNearestColorBanded', 'tests/color_bands/run_search.py',
        ('tests/color_bands/contract.py', 'tests/color_bands/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/band-search-contract'), 41),
    'pool-calloc-v1': Contract(
        0x5AFB0, '_Mem_Calloc', 'tests/memory_pools/run_calloc.py',
        ('tests/memory_pools/contract.py', 'tests/memory_pools/calloc.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/pool-calloc-contract'), 41),
    'pool-destroy-v1': Contract(
        0x5B080, '_Mem_DestroyPool', 'tests/memory_pools/run_destroy.py',
        ('tests/memory_pools/contract.py', 'tests/memory_pools/destroy.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/pool-destroy-contract'), 41),
    'hud-layout-v1': Contract(
        0x1F3A0, '_Race_SelectHudLayout', 'tests/hud_layout/run.py',
        ('tests/hud_layout/contract.py', 'tests/hud_layout/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/hud-layout-contract'), 41),
    'hud-text-v1': Contract(
        0x133D0, '_Menu_DrawHUDText', 'tests/hud_text/run.py',
        ('tests/hud_text/contract.py', 'tests/hud_text/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/hud-text-contract'), 41),
    'font-parse-v1': Contract(
        0x56270, '_Font_Parse', 'tests/font_parse/run.py',
        ('tests/font_parse/contract.py', 'tests/font_parse/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/font-parse-contract'), 41),
    'font-width-v1': Contract(
        0x564D0, '_Font_GetTextWidth', 'tests/font_scan/run_width.py',
        ('tests/font_scan/contract.py', 'tests/font_scan/width.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/font-width-contract'), 41),
    'font-draw-v1': Contract(
        0x56660, '_Font_DrawText', 'tests/font_scan/run_draw.py',
        ('tests/font_scan/contract.py', 'tests/font_scan/draw.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/font-draw-contract'), 41),
    'menu-walk-v1': Contract(
        0x1190, '_Menu_DrawBackground', 'tests/menu_walk/run.py',
        ('tests/menu_walk/contract.py', 'tests/menu_walk/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-walk-contract'), 41),
    'menu-glyph-v1': Contract(
        0x1730, '_Menu_DrawGlyph', 'tests/menu_glyph/run.py',
        ('tests/menu_glyph/contract.py', 'tests/menu_glyph/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-glyph-contract'), 41),
    'menu-node-v1': Contract(
        0x11C0, '_Menu_DrawBackgroundNode', 'tests/menu_node/run.py',
        ('tests/menu_node/contract.py', 'tests/menu_node/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-node-contract'), 42),
    'race-present-v1': Contract(
        0x46410, '_Race_PresentScreen', 'tests/race_present/run.py',
        ('tests/race_present/contract.py', 'tests/race_present/caller.c',
         'tests/race_shade/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-present-contract'), 41),
    'race-shade-blit-v1': Contract(
        0x46240, '_Race_ShadeBlit', 'tests/race_shade/run.py',
        ('tests/race_shade/contract.py', 'tests/race_shade/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/race-shade-blit-contract'), 41),
    'audio-directories-group-v1': Contract(
        0x58E00, '_Audio_LoadSampleGroup', 'tests/audio_directories/run_group.py',
        ('tests/audio_directories/contract.py', 'tests/audio_directories/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-directories-group-contract'), 44),
    'audio-directories-bank-v1': Contract(
        0x59140, '_Audio_LoadSampleBank', 'tests/audio_directories/run_bank.py',
        ('tests/audio_directories/contract.py', 'tests/audio_directories/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-directories-bank-contract'), 46),
    'audio-wave-v1': Contract(
        0x587D0, '_Audio_LoadWavSample', 'tests/audio_wave/run.py',
        ('tests/audio_wave/contract.py', 'tests/audio_wave/caller.c',
         'tests/audio_sample/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-wave-contract'), 44),
    'audio-instrument-pat-v1': Contract(
        0x582B0, '_Audio_LoadPatSample', 'tests/audio_instrument/run_pat.py',
        ('tests/audio_instrument/contract.py', 'tests/audio_instrument/caller.c',
         'tests/audio_sample/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-instrument-pat-contract'), 47),
    'audio-instrument-xi-v1': Contract(
        0x584D0, '_Audio_LoadXiSample', 'tests/audio_instrument/run_xi.py',
        ('tests/audio_instrument/contract.py', 'tests/audio_instrument/caller.c',
         'tests/audio_sample/contract.py', 'tests/table_init/contract.py',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-instrument-xi-contract'), 48),
    'audio-sample-envelope-v1': Contract(
        0x59580, '_Audio_BuildSampleEnvelope', 'tests/audio_sample/run_envelope.py',
        ('tests/audio_sample/contract.py', 'tests/audio_sample/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-sample-envelope-contract'), 45),
    'audio-sample-raw-v1': Contract(
        0x586A0, '_Audio_LoadRawSample', 'tests/audio_sample/run_raw.py',
        ('tests/audio_sample/contract.py', 'tests/audio_sample/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-sample-raw-contract'), 44),
    'audio-buffer-lock-v1': Contract(
        0x67510, '_Audio_LockDirectSoundBuffer', 'tests/audio_buffer/run_lock.py',
        ('tests/audio_buffer/contract.py', 'tests/audio_buffer/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-buffer-lock-contract'), 42),
    'audio-buffer-unlock-v1': Contract(
        0x677F0, '_Audio_UnlockDirectSoundBuffer', 'tests/audio_buffer/run_unlock.py',
        ('tests/audio_buffer/contract.py', 'tests/audio_buffer/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-buffer-unlock-contract'), 45),
    'audio-mixer-clear-v1': Contract(
        0x660A0, '_Audio_ClearMixerScratchBuffers', 'tests/audio_mixer/run_clear.py',
        ('tests/audio_mixer/contract.py', 'tests/audio_mixer/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-mixer-clear-contract'), 41),
    'audio-mixer-pcm-v1': Contract(
        0x66150, '_Audio_ConvertScratchToOutput', 'tests/audio_mixer/run_pcm.py',
        ('tests/audio_mixer/contract.py', 'tests/audio_mixer/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-mixer-pcm-contract'), 43),
    'audio-mixer-voices-v1': Contract(
        0x67180, '_Audio_ProcessVoiceList', 'tests/audio_mixer/run_voices.py',
        ('tests/audio_mixer/contract.py', 'tests/audio_mixer/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-mixer-voices-contract'), 45),
    'audio-mixer-sort-v1': Contract(
        0x67240, '_Audio_SortVoicesByPriority', 'tests/audio_mixer/run_sort.py',
        ('tests/audio_mixer/contract.py', 'tests/audio_mixer/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-mixer-sort-contract'), 49),
    'menu-update-items-v1': Contract(
        0x1F00, '_Menu_UpdateItemGroups', 'tests/menu_animation/run.py',
        ('tests/menu_animation/contract.py', 'tests/menu_animation/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-update-items-contract'), 44),
    'menu-add-items-v1': Contract(
        0x1A50, '_Menu_AddItemGroup', 'tests/menu_groups/run_add.py',
        ('tests/menu_groups/contract.py', 'tests/menu_groups/caller.c', 'tests/menu_triangles/contract.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-add-items-contract'), 42),
    'menu-clear-items-v1': Contract(
        0x1850, '_Menu_ClearItemGroups', 'tests/menu_groups/run_clear.py',
        ('tests/menu_groups/contract.py', 'tests/menu_groups/caller.c', 'tests/menu_triangles/contract.py',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-clear-items-contract'), 43),
    'menu-group-v1': Contract(
        0x1E90, '_Menu_CountGroupItems', 'tests/menu_triangles/run_group.py',
        ('tests/menu_triangles/contract.py', 'tests/menu_triangles/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-group-contract'), 42),
    'menu-count-v1': Contract(
        0x20E0, '_Menu_CountMatchingTriangles', 'tests/menu_triangles/run_count.py',
        ('tests/menu_triangles/contract.py', 'tests/menu_triangles/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-count-contract'), 43),
    'menu-collect-v1': Contract(
        0x2050, '_Menu_CollectMatchingTriangles', 'tests/menu_triangles/run_collect.py',
        ('tests/menu_triangles/contract.py', 'tests/menu_triangles/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-collect-contract'), 44),
    'menu-bounds-v1': Contract(
        0x2170, '_Menu_TestTriangleInBounds', 'tests/menu_triangles/run_bounds.py',
        ('tests/menu_triangles/contract.py', 'tests/menu_triangles/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/menu-bounds-contract'), 45),
    'sprite-bucket-v1': Contract(
        0x616C0, '_Gfx_AddSpritePackingBucket', 'tests/sprite_packing/run_bucket.py',
        ('tests/sprite_packing/contract.py', 'tests/sprite_packing/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/sprite-bucket-contract'), 42),
    'sprite-assign-v1': Contract(
        0x61530, '_Gfx_AssignSpritePackingStorage', 'tests/sprite_packing/run_assign.py',
        ('tests/sprite_packing/contract.py', 'tests/sprite_packing/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/sprite-assign-contract'), 43),
    'sprite-release-v1': Contract(
        0x618B0, '_Gfx_ReleaseSpritePackingStorage', 'tests/sprite_packing/run_release.py',
        ('tests/sprite_packing/contract.py', 'tests/sprite_packing/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/sprite-release-contract'), 44),
    'sprite-image-v1': Contract(
        0x61360, '_Gfx_SpriteImageOpNative', 'tests/sprite_image/run.py',
        ('tests/sprite_image/contract.py', 'tests/sprite_image/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/sprite-image-contract'), 42),
    'primitive-kind1-v1': Contract(
        0x604D0, '_Gfx_CopyPrimitiveKind1Parameters', 'tests/primitive_kind1/run.py',
        ('tests/primitive_kind1/contract.py', 'tests/primitive_kind1/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/primitive-kind1-contract'), 42),
    'parameter-chain-v1': Contract(
        0x606D0, '_Gfx_CopyParameterChainSlots', 'tests/parameter_chain/run.py',
        ('tests/parameter_chain/contract.py', 'tests/parameter_chain/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/parameter-chain-contract'), 42),
    'primitive-packet-v1': Contract(
        0x60D70, '_Gfx_CopyPrimitiveParameters', 'tests/named_primitive/run_packet.py',
        ('tests/named_primitive/contract.py', 'tests/named_primitive/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/primitive-packet-contract'), 42),
    'name-pair-remove-v1': Contract(
        0x63860, '_Gfx_RemoveNamePair', 'tests/named_primitive/run_remove.py',
        ('tests/named_primitive/contract.py', 'tests/named_primitive/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/name-pair-remove-contract'), 43),
    'named-primitive-v1': Contract(
        0x60DE0, '_Gfx_NamedPrimitiveOpNative', 'tests/named_primitive/run_named.py',
        ('tests/named_primitive/contract.py', 'tests/named_primitive/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/named-primitive-contract'), 44),
    'named-default-v1': Contract(
        0x60CB0, '_Gfx_CopyNamedPrimitiveDefault', 'tests/named_primitive/run_default.py',
        ('tests/named_primitive/contract.py', 'tests/named_primitive/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/named-default-contract'), 47),
    'named-descriptor-v1': Contract(
        0x60CF0, '_Gfx_CopyNamedPrimitiveDescriptor', 'tests/named_primitive/run_descriptor.py',
        ('tests/named_primitive/contract.py', 'tests/named_primitive/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/named-descriptor-contract'), 48),
    'sprite-create-v1': Contract(
        0x61210, '_Gfx_CreateSpriteDescriptor', 'tests/sprite_creation/run_create.py',
        ('tests/sprite_creation/contract.py', 'tests/sprite_creation/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/sprite-create-contract'), 43),
    'sprite-pixels-v1': Contract(
        0x612A0, '_Gfx_CopySpriteDescriptorPixels', 'tests/sprite_creation/run_pixels.py',
        ('tests/sprite_creation/contract.py', 'tests/sprite_creation/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/sprite-pixels-contract'), 44),
    'gfx-string-copy-v1': Contract(
        0x60480, '_Gfx_CopyAllocatedString', 'tests/sprite_creation/run_string.py',
        ('tests/sprite_creation/contract.py', 'tests/sprite_creation/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-string-copy-contract'), 42),
    'gfx-table-growth-v1': Contract(
        0x5F560, '_Gfx_GrowPointerTable', 'tests/table_growth/run.py',
        ('tests/table_growth/contract.py', 'tests/table_growth/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-table-growth-contract'), 42),
    'name-pair-insert-v1': Contract(
        0x63950, '_Gfx_InsertNamePair', 'tests/name_rehash/run_insert.py',
        ('tests/name_rehash/contract.py', 'tests/name_rehash/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/name-pair-insert-contract'), 43),
    'name-pair-grow-v1': Contract(
        0x639A0, '_Gfx_GrowNamePairs', 'tests/name_rehash/run_grow.py',
        ('tests/name_rehash/contract.py', 'tests/name_rehash/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/name-pair-grow-contract'), 42),
    'resource-squares-v1': Contract(
        0x63B70, '_Gfx_InitResourceSquares', 'tests/resource_cube/run_squares.py',
        ('tests/resource_cube/contract.py', 'tests/resource_cube/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/resource-squares-contract'), 44),
    'resource-nearest-v1': Contract(
        0x63BC0, '_Gfx_FindNearestResourceColor', 'tests/resource_cube/run_nearest.py',
        ('tests/resource_cube/contract.py', 'tests/resource_cube/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/resource-nearest-contract'), 42),
    'sprite-descriptor-copy-v1': Contract(
        0x612E0, '_Gfx_CopySpriteDescriptor', 'tests/resource_lookup/run_sprite.py',
        ('tests/resource_lookup/contract.py', 'tests/resource_lookup/sprite.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/sprite-descriptor-copy-contract'), 42),
    'name-pair-lookup-v1': Contract(
        0x637E0, '_Gfx_FindNamePair', 'tests/resource_lookup/run_pair.py',
        ('tests/resource_lookup/contract.py', 'tests/resource_lookup/pair.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/name-pair-lookup-contract'), 42),
    'startup-backend-v1': Contract(
        0x56AF0, '_Gfx_SelectBackend', 'tests/startup_backend/run.py',
        ('tests/startup_backend/contract.py', 'tests/startup_backend/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/startup-backend-contract'), 42),
    'chunk-remaining-v1': Contract(
        0x68C00, '_ChunkInput_HasRemaining', 'tests/chunk_remaining/run.py',
        ('tests/chunk_remaining/contract.py', 'tests/chunk_remaining/caller.c',
         'tests/table_init/contract.py', 'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/chunk-remaining-contract'), 42),
    'window-proc-v1': Contract(
        0x122D0, '_Game_WindowProc@16', 'tests/window_proc/run.py',
        ('tests/window_proc/contract.py', 'tests/window_proc/caller.c',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/window-proc-contract'), 42),
    'color-square-table-v1': Contract(
        0x2260, '_Color_InitTableOfSquares', 'tests/table_init/run_squares.py',
        ('tests/table_init/contract.py', 'tests/table_init/squares.c',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/color-squares-contract'), 42),
    'gfx-packing-reset-v1': Contract(
        0x614D0, '_Gfx_InitSpritePackingState', 'tests/table_init/run_packing.py',
        ('tests/table_init/contract.py', 'tests/table_init/packing.c',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-packing-reset-contract'), 42),
    'gfx-aligned-allocation-v1': Contract(
        0x61840, '_Gfx_AllocAlignedBytes', 'tests/memory_cursor/run_aligned.py',
        ('tests/memory_cursor/contract.py', 'tests/memory_cursor/aligned.c',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/gfx-aligned-contract'), 42),
    'audio-voice-cursor-v1': Contract(
        0x65D90, '_Audio_AdvanceVoiceCursor', 'tests/memory_cursor/run_cursor.py',
        ('tests/memory_cursor/contract.py', 'tests/memory_cursor/cursor.c',
         'tests/memory_cursor/runtime_abi.py', 'tools/port_leaf_contract.py',
         'tools/lisa_port_contract.py'),
        Path('build/audio-cursor-contract'), 42),
    'color-rgb-pair-v1': Contract(
        0x2810, '_Color_AverageRGBPair', 'tests/color_rgb/run_pair.py',
        ('tests/color_rgb/contract.py', 'tests/color_rgb/shading.c',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/color-rgb-pair-contract'), 42),
    'color-rgb-interpolate-v1': Contract(
        0x2850, '_Color_InterpolateRGB', 'tests/color_rgb/run_interpolate.py',
        ('tests/color_rgb/contract.py', 'tests/color_rgb/blend.c',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/color-rgb-interpolate-contract'), 42),
    'color-transparency-v1': Contract(
        0x2940, '_Color_GenerateTransparencyTable', 'tests/color_transparency/run.py',
        ('tests/color_transparency/contract.py', 'tests/color_transparency/caller.c',
         'tools/port_leaf_contract.py', 'tools/lisa_port_contract.py'),
        Path('build/color-transparency-contract'), 42),
    'audio-reciprocal-v1': Contract(
        0x58240, '_Audio_ComputeReciprocal32', 'tests/audio_reciprocal/run.py',
        ('tests/audio_reciprocal/contract.py', 'tests/audio_reciprocal/caller.c',
         'tools/lisa_port_contract.py'),
        Path('build/audio-reciprocal-contract'), 42),
    'audio-mul-high-v1': Contract(
        0x65DC0, '_Audio_MulHighU32', 'tests/audio_mul_high/run.py',
        ('tests/audio_mul_high/contract.py', 'tests/audio_mul_high/caller.c',
         'tests/audio_mul_high/runtime_abi.py', 'tools/lisa_port_contract.py'),
        Path('build/audio-mul-high-contract'), 42),
    'gfx-table-next-v1': Contract(
        0x5f770, '_Gfx_NextOccupiedResourceId', 'tests/gfx_table_walk/run_next.py',
        ('tests/gfx_table_walk/run.py', 'tests/gfx_table_walk/contract.py',
         'tests/gfx_table_walk/caller.c', 'tools/lisa_port_contract.py'),
        Path('build/gfx-table-next-contract'), 42),
    'gfx-table-free-v1': Contract(
        0x5f5f0, '_Gfx_FreeTrackedBytes', 'tests/gfx_table_walk/run_free.py',
        ('tests/gfx_table_walk/run.py', 'tests/gfx_table_walk/contract.py',
         'tests/gfx_table_walk/caller.c', 'tools/lisa_port_contract.py'),
        Path('build/gfx-table-free-contract'), 42),
    'gfx-id-list-v1': Contract(
        0x636B0, '_Gfx_AppendResourceId', 'tests/gfx_id_list/run.py',
        ('tests/gfx_id_list/contract.py', 'tests/gfx_id_list/caller.c', 'tools/lisa_port_contract.py'),
        Path('build/gfx-id-list-contract'), 42),
    'hud-font-loader-v1': Contract(
        0x1AC40, '_Race_LoadHudFonts', 'tests/hud_fonts/run.py',
        ('tests/hud_fonts/contract.py', 'tests/hud_fonts/caller.c', 'tools/lisa_port_contract.py'),
        Path('build/hud-font-contract'), 42),
    'lisa-depth-buckets-v1': Contract(
        0x4B570, '_Lisa_FlattenDepthBuckets', 'tests/lisa_depth/run.py',
        ('tests/lisa_depth/contract.py', 'tests/lisa_depth/caller.c', 'tools/lisa_port_contract.py'),
        Path('build/lisa-depth-contract'), 42),
    'lisa-textured-batch-v1': Contract(
        0x4BB90, '_Lisa_EmitTexturedPolygonBatch', 'tests/lisa_batch/run.py',
        ('tests/lisa_batch/contract.py', 'tests/lisa_batch/caller.c', 'tools/lisa_port_contract.py'),
        Path('build/lisa-batch-contract'), 42),
}


_BUILTIN_CONTRACTS = CONTRACTS


def load_modular_contracts(root=ROOT, base=None):
    """Merge optional tracking/contracts/*.json manifests with built-in CONTRACTS."""
    merged = dict(_BUILTIN_CONTRACTS if base is None else base)
    contracts_dir = root/'tracking/contracts'
    if not contracts_dir.is_dir():
        return merged
    used_rvas = {spec.rva for spec in merged.values()}
    used_dirs = {spec.evidence_dir for spec in merged.values()}
    for path in sorted(contracts_dir.glob('*.json')):
        entries = json.loads(path.read_bytes())
        if not isinstance(entries, dict):
            raise ValueError('Modular contract file must map contract IDs: ' + path.name)
        for cid, raw in entries.items():
            if cid in merged:
                raise ValueError('Duplicate contract id in ' + path.name + ': ' + cid)
            rva = int(raw['rva'], 0) if isinstance(raw['rva'], str) else int(raw['rva'])
            evidence_dir = Path(raw['evidence_dir'])
            if rva in used_rvas or evidence_dir in used_dirs:
                raise ValueError('Colliding RVA or evidence_dir in ' + path.name + ': ' + cid)
            used_rvas.add(rva)
            used_dirs.add(evidence_dir)
            merged[cid] = Contract(
                rva=rva,
                coff_symbol=raw['coff_symbol'],
                runner=raw['runner'],
                fixtures=tuple(raw['fixtures']),
                evidence_dir=evidence_dir,
                negative_exit=int(raw['negative_exit']),
            )
    return merged


CONTRACTS = load_modular_contracts(ROOT, _BUILTIN_CONTRACTS)


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def tracked_functions(root):
    return {r['rva']: r for path in sorted((root/'tracking/records/functions').glob('*.jsonl'))
            for r in read_rows(path) if r['analysis_stage'] == 'reconstructed'}


def cpp_owners(functions):
    return {rva: row['source_path'] for rva, row in functions.items()
            if Path(row['source_path']).suffix == '.cpp'}


def resolved_coff_symbol(spec, record):
    """Derive COFF symbol name from the tracked C symbol, preserving stdcall suffix if present."""
    symbol = record.get('symbol') if record else None
    if not symbol:
        return spec.coff_symbol
    if '@' in spec.coff_symbol:
        return '_' + symbol + '@' + spec.coff_symbol.split('@', 1)[1]
    return '_' + symbol


def function_coff_digest(coff, coff_symbol):
    """Hash one COMDAT function's exact machine code bytes and relocations."""
    code, relocs = coff.function(coff_symbol)
    payload = {'symbol': coff_symbol, 'code': code.hex(), 'relocations': [list(r) for r in relocs]}
    return hashlib.sha256(encode(payload).encode()).hexdigest()


def contract_fixtures_digest(root, spec, *, sha_cache=None):
    """Hash the ordered fixture map (runner + fixtures) for one contract."""
    def digest_of(rel):
        if sha_cache is not None and rel in sha_cache:
            return sha_cache[rel]
        val = sha(root/rel)
        if sha_cache is not None:
            sha_cache[rel] = val
        return val

    mapping = {name: digest_of(name) for name in (spec.runner, *spec.fixtures)}
    return hashlib.sha256(encode(mapping).encode()).hexdigest()


def _git_batch_blobs(repo, revision, rel_paths):
    """Read multiple blobs at a Git revision in one git cat-file --batch call."""
    unique = sorted(set(rel_paths))
    if not unique:
        return {}
    query = ''.join(f'{revision}:{rel}\n' for rel in unique).encode('utf-8')
    proc = subprocess.run(['git', 'cat-file', '--batch'], cwd=repo, input=query,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE, check=True)
    data = proc.stdout
    pos = 0
    blobs = {}
    for rel in unique:
        nl = data.index(b'\n', pos)
        header = data[pos:nl].decode('ascii')
        pos = nl + 1
        parts = header.split()
        if len(parts) == 2 and parts[1] == 'missing':
            blobs[rel] = None
            continue
        size = int(parts[2])
        blobs[rel] = data[pos:pos + size]
        pos += size + 1  # trailing LF
    return blobs


def _is_sha256(value):
    return isinstance(value, str) and bool(re.fullmatch('[0-9a-f]{64}', value))


def _is_tree_sha(value):
    return isinstance(value, str) and bool(re.fullmatch('[0-9a-f]{40}', value))


def records(root, *, strict_fixtures=False):
    contracts = load_modular_contracts(root) if root != ROOT else CONTRACTS
    baseline = {r['rva']: r for r in read_rows(root/'tracking/baseline.jsonl')}
    current = tracked_functions(root)
    result = {}
    for path in sorted((root/'tracking/behavior').glob('*.json')):
        record = json.loads(path.read_bytes())
        rva = record['rva']
        spec = contracts.get(record['contract'])
        baseline_symbol = record.get('baseline_symbol', record['symbol'])
        if (not spec or spec.rva != rva or path.stem != hex(rva) or rva in result
                or rva not in baseline or rva not in current
                or record['verdict'] != 'accepted' or record['form'] != 'c'
                or record['owner'] != current[rva]['source_path']
                or baseline_symbol != baseline[rva]['symbol']
                or current[rva]['symbol_name'] != record['symbol'] or Path(record['owner']).suffix != '.c'
                or not record['scope'] or not record['exclusions']):
            raise ValueError(f'Invalid behavioral verdict in {path.name}')
        expected_files = (spec.runner, *spec.fixtures)
        if strict_fixtures:
            if record.get('fixtures') != {name: sha(root/name) for name in expected_files}:
                raise ValueError(f'Contract changed since review for {rva:#x}')
        else:
            if 'fixtures' in record and not isinstance(record['fixtures'], dict):
                raise ValueError(f'Invalid fixtures mapping in {path.name}')
            for name in expected_files:
                if not (root/name).is_file():
                    raise ValueError(f'Missing contract fixture {name} for {rva:#x}')
        review = record['review']
        cases = review.get('cases')
        detections = review.get('mutation_detections')
        if (type(cases) is not int or cases <= 0
                or type(detections) is not int or not 0 < detections <= cases
                or not _is_sha256(review.get('cases_sha256'))
                or review.get('native_exit_codes') != {'candidate': 0, 'negative': spec.negative_exit}):
            raise ValueError(f'Invalid behavioral oracle metadata in {path.name}')
        for field in ('result_sha256', 'owner_sha256', 'link_report_sha256'):
            if field in review and not _is_sha256(review[field]):
                raise ValueError('Invalid reviewed digest: ' + field)
        if 'commit' in review and not _is_tree_sha(review['commit']):
            raise ValueError('Invalid reviewed source commit')
        result[rva] = record
    return result


def check_result(record, evidence, target, owner_hash, link_hash, *, contracts=None):
    review = record['review']
    comparison = evidence['candidate_comparison']
    row = comparison['root']
    if (evidence['target'] != target or evidence['sources']['candidate'] != owner_hash
            or evidence['sources']['negative'] == owner_hash
            or evidence['production_link_sha256'] != link_hash
            or (row['rva'], row['symbol'], row['implementation']['form']) !=
            (record['rva'], record['symbol'], record['form'])):
        raise ValueError('Contract inputs or compiled target differ')
    cases = evidence['cases']
    failures = [c['case'] for c in cases if not all(
        c['comparisons']['candidate'][key] is True for key in ('final_equal', 'ordered_writes_equal'))]
    detected = sum(c['comparisons']['negative']['final_equal'] is False for c in cases)
    if (failures or len({c['case'] for c in cases}) != len(cases)
            or len(cases) != review['cases'] or not 0 < detected == review['mutation_detections']
            or hashlib.sha256(encode(cases).encode()).hexdigest() != review['cases_sha256']):
        raise ValueError(f'Differential cases, oracle, or mutation control differ: {failures}')
    codes = {name: outcome['exit_code'] for name, outcome in evidence['native'].items()}
    spec = (contracts or CONTRACTS)[record['contract']]
    expected = {'candidate': 0, 'negative': spec.negative_exit}
    if codes != expected or codes != review['native_exit_codes']:
        raise ValueError('Native caller or mutation control failed')


def verify_review(repo, record, target):
    contracts = load_modular_contracts(repo) if repo != ROOT else CONTRACTS
    review = record['review']
    relative = Path(review['result'])
    if (relative.is_absolute() or '..' in relative.parts or relative.name != 'result.json'
            or relative.parent.parent != contracts[record['contract']].evidence_dir):
        raise ValueError('Invalid private review path')
    path = repo/relative
    if sha(path) != review['result_sha256']:
        raise ValueError('Reviewed evidence changed')
    candidate = subprocess.check_output(['git', 'show', review['commit'] + ':' + record['owner']], cwd=repo)
    if hashlib.sha256(candidate).hexdigest() != review['owner_sha256']:
        raise ValueError('Reviewed source differs from candidate commit')
    data = json.loads(path.read_bytes())
    check_result(record, data, target.lower(), review['owner_sha256'], review['link_report_sha256'],
                 contracts=contracts)


def compiled_language(root, owner, manifest_path, manifest, compiler, config):
    """Check the executed VC4.2 argv, including its sole input and named output."""
    from matching_build import windows_path

    item = manifest['objects'][owner]
    mode = {'.c': '/TC', '.cpp': '/TP'}.get(Path(owner).suffix)
    flags = config['flags']
    # VC switches are case-sensitive. A global mode and a per-file override can coexist.
    switches = [flag.lstrip('/-').lower() for flag in flags]
    if (not mode or [flag for flag in flags if flag.lstrip('/-').lower().startswith(('tc','tp'))] != ['/TC']
            or any(not flag.startswith(('/', '-')) for flag in flags)
            or any('@' in flag for flag in flags)
            or any(flag.startswith(('b1','b2','bx','link')) for flag in switches)):
        raise ValueError('Ambiguous compiler frontend in production flags')
    expected = [str(compiler/'bin/CL.EXE'), *(mode if flag == '/TC' else flag for flag in flags)]
    processor = config.get('translation_units', {}).get(owner, {}).get('processor')
    if processor:
        expected.append(processor)
    obj = manifest_path.parent/(Path(owner).stem + '.obj')
    expected += ['/I' + windows_path(root/'decomp/include'), '/Fo' + windows_path(obj), windows_path(root/owner)]
    if os.name != 'nt':
        expected.insert(0, shutil.which('wine'))
    if (item['command'] != expected or item['exit_code'] != 0 or item.get('producer_kind') == 'vendor_archive'
            or root/item['object'] != obj or manifest.get('implicit_compiler_options') != {}
            or manifest['inputs'].get(owner) != sha(root/owner)
            or manifest['toolchain_lock'] != sha(root/'decomp/toolchain.lock.json')):
        raise ValueError('Unverified production compiler invocation for ' + owner)
    return 'C' if mode == '/TC' else 'C++'


_WORKER_STATE = local()


def build_contract_owner(root, owner):
    """Compile the independent complete owner once in this qualification."""
    env_override = getattr(_WORKER_STATE, 'wine_env', None)
    if env_override is not None:
        from port_compile import compile_units_parallel
        return compile_units_parallel(root, [owner], workers=1, env_override=env_override)
    from matching_build import build
    return build(root, [owner])


def owner_evidence(root, manifest_path, owner, rva):
    from matching_build import input_hashes, toolchain
    from source_forms import implementation_forms

    manifest = json.loads(manifest_path.read_bytes())
    if set(manifest['objects']) != {owner} or manifest['inputs'] != input_hashes(root):
        raise ValueError('Stale or unrelated complete owner')
    config = json.loads((root/'decomp/matching.json').read_bytes())
    if compiled_language(root, owner, manifest_path, manifest, toolchain(root), config) != 'C':
        raise ValueError('Expected a measured /TC owner')
    fn = tracked_functions(root)[rva]
    form = implementation_forms(root, [fn])[rva]
    if fn['source_path'] != owner or form['form'] != 'c':
        raise ValueError('Behavioral target requires an assembly-free C definition in its owner')
    return dict(manifest=manifest_path.relative_to(root).as_posix(),
                root=dict(rva=rva, symbol=fn['symbol_name'], implementation=form))


@contextmanager
def replay_environment():
    """Own one Wine server per worker. Only the staged source and completed builds are shared."""
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH'], prefix='replay-') as tmp:
        prefix = str(Path(tmp)/'wine')
        env = dict(os.environ, TMPDIR=tmp, RACING_BUILD_SCRATCH=tmp,
                   WINEPREFIX=prefix, IGNITION_MATCH_WINEPREFIX=prefix)
        try:
            yield env
        finally:
            if Path(prefix).is_dir():
                subprocess.run(['wineserver', '-k'], env=env, timeout=10, check=False)
                subprocess.run(['wineserver', '-w'], env=env, timeout=30, check=True)


def replay_costs(repo):
    """Use previous wall times only for scheduling. No previous result is reused."""
    try:
        tree = subprocess.check_output(['git', 'rev-parse', '--verify', 'HEAD^{tree}'],
                                       cwd=repo, text=True).strip()
        path = find_receipt(repo, tree)
        if not path:
            return {}
        receipt = read_receipt(path)
        costs = {}
        legacy = []
        for proof in receipt['behavioral_proofs']:
            if 'elapsed_ms' in proof:
                costs[proof['rva']] = int(proof['elapsed_ms'])
            else:
                name = Path(proof['result'])
                if not name.is_absolute() and '..' not in name.parts:
                    legacy.append((proof['rva'], Path(receipt['proof'])/name))
        # For older Linux receipts use directory birth to result write. Missing
        # birth times are unknown. Failing to read hints never skips a runner.
        if legacy and sys.platform == 'linux':
            births = subprocess.check_output(['stat', '-c', '%W', '--', *(p.parent for _, p in legacy)],
                                              text=True, timeout=10).splitlines()
            for (rva, result), birth in zip(legacy, births, strict=True):
                if int(birth) > 0:
                    costs[rva] = max(1, int((result.stat().st_mtime - int(birth)) * 1000))
        return costs
    except (OSError, KeyError, ValueError, TypeError, subprocess.SubprocessError):
        return {}


MAX_REPLAY_WORKERS = 16


def default_replay_workers():
    if 'RACING_REPLAY_WORKERS' in os.environ:
        return int(os.environ['RACING_REPLAY_WORKERS'])
    return min(MAX_REPLAY_WORKERS, max(1, min(8, os.cpu_count() or 6)))


def plan_incremental_replays(root, repo, tree, accepted, prod_manifest_path, *,
                             changed_verdict_rvas=(), force_full=False):
    """Select only contracts whose COFF body/relocations, fixtures, or verdict changed vs HEAD."""
    from matching_core import Coff

    if force_full or os.environ.get('RACING_FORCE_FULL_GATE') == '1':
        return set(accepted), {}
    contracts = load_modular_contracts(root) if root != ROOT else CONTRACTS
    parent = subprocess.run(['git', 'rev-parse', '--verify', '-q', 'HEAD'],
                            cwd=repo, capture_output=True, text=True)
    if parent.returncode != 0:
        return set(accepted), {}
    parent_rev = parent.stdout.strip()
    parent_tree = subprocess.check_output(
        ['git', 'rev-parse', '--verify', f'{parent_rev}^{{tree}}'], cwd=repo, text=True).strip()
    receipt_path = find_receipt(repo, parent_tree)
    if receipt_path is None:
        return set(accepted), {}
    try:
        parent_receipt = read_receipt(receipt_path)
    except (OSError, ValueError, KeyError, json.JSONDecodeError):
        return set(accepted), {}
    policy = parent_receipt.get('port_policy')
    if policy not in BEHAVIOR_POLICIES or parent_receipt.get('pending_behavioral_rvas'):
        return set(accepted), {}

    beh_paths = subprocess.check_output(
        ['git', 'ls-tree', '-r', '--name-only', parent_rev, '--', 'tracking/behavior'],
        cwd=repo, text=True).splitlines()
    beh_blobs = _git_batch_blobs(repo, parent_rev, beh_paths)
    parent_accepted = {}
    for rel in beh_paths:
        raw = beh_blobs.get(rel)
        if raw is None or not rel.endswith('.json'):
            continue
        rec = json.loads(raw)
        parent_accepted[rec['rva']] = rec
    try:
        verify_behavioral_proofs(parent_receipt, parent_accepted, verify_proof_tree=False)
    except (OSError, ValueError, KeyError, json.JSONDecodeError):
        return set(accepted), {}

    prod_manifest = json.loads(Path(prod_manifest_path).read_bytes())
    cur_coffs = {}
    cur_coff_shas = {}
    sha_cache = {}
    cur_fix_shas = {}
    for rva, rec in accepted.items():
        spec = contracts[rec['contract']]
        owner = rec['owner']
        item = prod_manifest['objects'].get(owner)
        if not item or not item.get('sha256'):
            continue
        if owner not in cur_coffs:
            cur_coffs[owner] = Coff((root/item['object']).read_bytes())
        try:
            cur_coff_shas[rva] = function_coff_digest(cur_coffs[owner], resolved_coff_symbol(spec, rec))
        except ValueError:
            continue
        cur_fix_shas[rva] = contract_fixtures_digest(root, spec, sha_cache=sha_cache)

    parent_proofs = {p['rva']: p for p in parent_receipt['behavioral_proofs']}
    changed_set = set(changed_verdict_rvas)

    def contract_key(rec):
        rev = rec['review']
        return (rec['contract'], rec['owner'], rec['symbol'],
                rev['cases_sha256'], rev['cases'], rev['mutation_detections'], rev['native_exit_codes'])

    if policy == 'behavior-v2':
        parent_meta = {}
        for rva, p in parent_proofs.items():
            parent_meta[rva] = dict(
                function_coff_sha256=p['function_coff_sha256'],
                fixtures_sha256=p['fixtures_sha256'],
                result_sha256=p['result_sha256'],
                native_images=p['native_images'],
                production_link_sha256=p['production_link_sha256'],
                verified_in_tree=p['verified_in_tree'],
                elapsed_ms=p.get('elapsed_ms', 0),
            )
    else:
        parent_proof_root = Path(parent_receipt['proof'])
        parent_inv = parent_proof_root / parent_receipt['inventory']
        parent_manifest_path = parent_inv.with_name('build.json')
        if not parent_manifest_path.is_file():
            return set(accepted), {}
        parent_manifest = json.loads(parent_manifest_path.read_bytes())
        parent_link_sha = sha(Path(parent_receipt['production_link']))
        parent_verified_tree = parent_receipt.get('proof_tree', parent_tree)

        parent_coffs = {}
        parent_coff_shas = {}
        needed_fixtures = set()
        for rva, rec in parent_accepted.items():
            if rva not in accepted or rva in changed_set:
                continue
            spec = contracts.get(rec['contract'])
            if spec is None or contract_key(rec) != contract_key(accepted[rva]):
                continue
            owner = rec['owner']
            item = parent_manifest.get('objects', {}).get(owner)
            if not item or not item.get('sha256'):
                continue
            if owner not in parent_coffs:
                obj_file = parent_proof_root / item['object']
                if not obj_file.is_file():
                    continue
                parent_coffs[owner] = Coff(obj_file.read_bytes())
            try:
                parent_coff_shas[rva] = function_coff_digest(
                    parent_coffs[owner], resolved_coff_symbol(spec, rec))
            except ValueError:
                continue
            if parent_coff_shas[rva] == cur_coff_shas.get(rva):
                needed_fixtures.update((spec.runner, *spec.fixtures))

        parent_blobs = _git_batch_blobs(repo, parent_rev, needed_fixtures)
        parent_blob_shas = {
            rel: hashlib.sha256(raw).hexdigest() if raw is not None else None
            for rel, raw in parent_blobs.items()
        }

        bridge_rvas = []
        parent_fix_shas = {}
        for rva in parent_coff_shas:
            spec = contracts[parent_accepted[rva]['contract']]
            names = (spec.runner, *spec.fixtures)
            if any(parent_blob_shas.get(n) is None for n in names):
                continue
            fmap = {n: parent_blob_shas[n] for n in names}
            fsha = hashlib.sha256(encode(fmap).encode()).hexdigest()
            parent_fix_shas[rva] = fsha
            if fsha == cur_fix_shas.get(rva):
                bridge_rvas.append(rva)

        def _extract_native(rva):
            p = parent_proofs[rva]
            native = verify_replay_metadata(parent_proof_root, p)['native']
            return rva, {v: native[v]['image_sha256'] for v in ('candidate', 'negative')}

        native_map = {}
        if bridge_rvas:
            with ThreadPoolExecutor(max_workers=min(8, os.cpu_count() or 4)) as pool:
                for rva, images in pool.map(_extract_native, bridge_rvas):
                    native_map[rva] = images

        parent_meta = {}
        for rva in bridge_rvas:
            p = parent_proofs[rva]
            parent_meta[rva] = dict(
                function_coff_sha256=parent_coff_shas[rva],
                fixtures_sha256=parent_fix_shas[rva],
                result_sha256=p.get('original_sha256', p['sha256']),
                native_images=native_map[rva],
                production_link_sha256=parent_link_sha,
                verified_in_tree=parent_verified_tree,
                elapsed_ms=p.get('elapsed_ms', 0),
            )

    to_replay = set()
    reused = {}
    for rva, rec in accepted.items():
        pm = parent_meta.get(rva)
        if (pm is not None
                and rva in parent_accepted
                and rva not in changed_set
                and cur_coff_shas.get(rva) == pm['function_coff_sha256']
                and cur_fix_shas.get(rva) == pm['fixtures_sha256']
                and contract_key(rec) == contract_key(parent_accepted[rva])):
            rev = rec['review']
            reused[rva] = dict(
                rva=rva,
                contract=rec['contract'],
                symbol=rec['symbol'],
                owner=rec['owner'],
                frontend='C',
                reused=True,
                verified_in_tree=pm['verified_in_tree'],
                elapsed_ms=pm['elapsed_ms'],
                function_coff_sha256=pm['function_coff_sha256'],
                fixtures_sha256=pm['fixtures_sha256'],
                result_sha256=pm['result_sha256'],
                cases=rev['cases'],
                cases_sha256=rev['cases_sha256'],
                mutation_detections=rev['mutation_detections'],
                native_exit_codes=rev['native_exit_codes'],
                native_images=pm['native_images'],
                production_link_sha256=pm['production_link_sha256'],
            )
        else:
            to_replay.add(rva)
    return to_replay, reused


def replay_contracts(root, accepted, production_manifest, link_report, *, workers=1, costs=None,
                     compact=False, verified_tree=None):
    if not 1 <= workers <= MAX_REPLAY_WORKERS:
        raise ValueError(f'Use 1 to {MAX_REPLAY_WORKERS} replay workers')
    rows = list(accepted.values())
    if not rows:
        return []
    workers = min(workers, len(rows))
    contracts = load_modular_contracts(root) if root != ROOT else CONTRACTS
    if workers > 1:
        outputs = {(root/contracts[row['contract']].evidence_dir).resolve() for row in rows}
        if len(outputs) != len(rows):
            raise ValueError('Parallel contracts need distinct evidence directories')
    unique_owners = list(dict.fromkeys(record['owner'] for record in rows))
    manifests = {}
    if workers <= 1 or len(unique_owners) <= 1:
        for owner in unique_owners:
            manifests[owner] = build_contract_owner(root, owner)
    replay_kwargs = dict(compact=True, verified_tree=verified_tree) if compact else {}
    if workers <= 1:
        return [replay(root, row, production_manifest, link_report, manifests[row['owner']], **replay_kwargs)
                for row in rows]

    pending = SimpleQueue()
    # Try new targets early, then run long jobs first to minimize the final wait.
    costs = costs or {}
    for item in sorted(enumerate(rows), key=lambda pair: -costs.get(pair[1]['rva'], float('inf'))):
        pending.put(item)
    failed = Event()

    owner_queue = SimpleQueue()
    owner_barrier = None
    if len(unique_owners) > 1:
        def _owner_size(owner):
            path = root/owner
            return path.stat().st_size if path.is_file() else 0
        for owner in sorted(unique_owners, key=lambda o: (-_owner_size(o), o)):
            owner_queue.put(owner)
        owner_barrier = Barrier(workers)

    def worker():
        results = []
        with replay_environment() as env:
            if owner_barrier is not None:
                _WORKER_STATE.wine_env = env
                try:
                    while not failed.is_set():
                        try:
                            owner = owner_queue.get_nowait()
                        except Empty:
                            break
                        try:
                            manifests[owner] = build_contract_owner(root, owner)
                        except BaseException:
                            failed.set()
                            owner_barrier.abort()
                            raise
                    try:
                        owner_barrier.wait()
                    except BrokenBarrierError:
                        if failed.is_set():
                            return results
                        raise
                finally:
                    _WORKER_STATE.wine_env = None
            while not failed.is_set():
                try:
                    index, row = pending.get_nowait()
                except Empty:
                    break
                try:
                    proof = replay(root, row, production_manifest, link_report,
                                   manifests[row['owner']], env=env, **replay_kwargs)
                except BaseException:
                    failed.set()
                    raise
                results.append((index, proof))
        return results

    # Join every worker even when another contract fails. Keep the ledger order.
    with ThreadPoolExecutor(max_workers=workers) as pool:
        jobs = [pool.submit(worker) for _ in range(workers)]
        results = dict(item for job in jobs for item in job.result())
    return [results[i] for i in range(len(rows))]


def replay(root, record, manifest, link_report, owner_manifest, *, env=None,
           compact=False, verified_tree=None):
    from matching_core import Coff
    from matching_build import toolchain

    contracts = load_modular_contracts(root) if root != ROOT else CONTRACTS
    contract = contracts[record['contract']]
    coff_symbol = resolved_coff_symbol(contract, record)
    started = time.monotonic()
    directory = root/contract.evidence_dir
    previous = set(directory.glob('*/result.json'))
    subprocess.run([sys.executable, contract.runner, '--production-link', str(link_report),
                    '--owner-manifest', str(owner_manifest)], cwd=root, env=env, check=True)
    evidence_path, = set(directory.glob('*/result.json')) - previous
    data = evidence_path.read_bytes()
    evidence = json.loads(data)
    target = json.loads((root/'decomp/target.json').read_bytes())['sha256'].lower()
    owner = record['owner']
    link_sha = sha(link_report)
    check_result(record, evidence, target, sha(root/owner), link_sha, contracts=contracts)
    compiler = toolchain(root)
    config = json.loads((root/'decomp/matching.json').read_bytes())
    def body(build_manifest):
        build = json.loads(build_manifest.read_bytes())
        if compiled_language(root, owner, build_manifest, build, compiler, config) != 'C':
            raise ValueError('Behavioral acceptance requires the C frontend')
        item = build['objects'][owner]
        obj = root/item['object']
        if sha(obj) != item['sha256']:
            raise ValueError('Owner object differs from build manifest')
        coff = Coff(obj.read_bytes())
        return coff, coff.function(coff_symbol)
    candidate = root/evidence['candidate_comparison']['manifest']
    native_data = evidence['native']
    del evidence
    if candidate != owner_manifest or candidate == manifest:
        raise ValueError('Replay did not use the fresh independent owner manifest')
    prod_coff, prod_fn = body(manifest)
    _, cand_fn = body(candidate)
    if prod_fn != cand_fn:
        raise ValueError('Production instructions or relocations differ from the tested callback')
    if compact:
        native_images = {}
        for variant in ('candidate', 'negative'):
            img = evidence_path.parent / variant / 'smoke.exe'
            expected_sha = native_data[variant]['image_sha256']
            if sha(img) != expected_sha:
                raise ValueError(f'Native {variant} image digest mismatch: {img}')
            native_images[variant] = expected_sha
        fn_coff_sha = function_coff_digest(prod_coff, coff_symbol)
        fix_sha = contract_fixtures_digest(root, contract)
        shutil.rmtree(evidence_path.parent, ignore_errors=True)
        rev = record['review']
        return dict(
            rva=record['rva'],
            contract=record['contract'],
            symbol=record['symbol'],
            owner=owner,
            frontend='C',
            reused=False,
            verified_in_tree=verified_tree,
            elapsed_ms=round((time.monotonic() - started) * 1000),
            function_coff_sha256=fn_coff_sha,
            fixtures_sha256=fix_sha,
            result_sha256=hashlib.sha256(data).hexdigest(),
            cases=rev['cases'],
            cases_sha256=rev['cases_sha256'],
            mutation_detections=rev['mutation_detections'],
            native_exit_codes=rev['native_exit_codes'],
            native_images=native_images,
            production_link_sha256=link_sha,
        )
    stored = store_replay(root, evidence_path, data)
    aux = compress_auxiliary_outputs(root, evidence_path.parent)
    out = dict(rva=record['rva'], **stored, frontend='C', owner=owner,
               elapsed_ms=round((time.monotonic() - started) * 1000),
               compiler_manifests={p.relative_to(root).as_posix(): sha(p) for p in (manifest, candidate)})
    if aux:
        out['compressed_aux'] = aux
    return out


def require_promotion(receipt, tree, accepted):
    if receipt['tree'] != tree or receipt['pending_behavioral_rvas']:
        raise ValueError('Tree lacks complete behavioral qualification')
    verify_behavioral_proofs(receipt, accepted)


def batch_entry(record):
    review = record['review']
    return dict(rva=record['rva'], owner=record['owner'], contract=record['contract'],
                source=review['commit'], result=review['result'],
                result_sha256=review['result_sha256'], cases_sha256=review['cases_sha256'])


def verify_behavioral_proofs(receipt, accepted, *, verify_proof_tree=True):
    policy = receipt.get('port_policy')
    if policy == 'behavior-v2':
        if verify_proof_tree:
            from port_dedup import verify_contents
            verify_contents(receipt)
        proof_root = Path(receipt['proof'])
        if sha(proof_root/receipt['inventory']) != receipt['snapshot']:
            raise ValueError('Qualified source inventory changed')
        prod_manifest_path = proof_root/receipt['production_manifest']
        if sha(prod_manifest_path) != receipt['production_manifest_sha256']:
            raise ValueError('Qualified production manifest changed')
        link = json.loads(Path(receipt['production_link']).read_bytes())
        if link['image_sha256'] != receipt['linked'] or sha(artifact(receipt, link['image'])) != receipt['linked']:
            raise ValueError('Qualified production image changed')
        members = receipt.get('review_batch', ())
        if len(set(members)) != len(members) or not set(members) <= accepted.keys():
            raise ValueError('Staged review batch differs from accepted records')
        proofs = receipt['behavioral_proofs']
        if (sorted(p['rva'] for p in proofs) != sorted(accepted)
                or receipt['behavioral_acceptances'] != len(accepted)):
            raise ValueError('Receipt does not cover the behavioral ledger')
        link_digest = sha(Path(receipt['production_link']))
        expected_tree = receipt.get('proof_tree', receipt['tree'])
        for p in proofs:
            rva = p['rva']
            rec = accepted[rva]
            rev = rec['review']
            if (p.get('frontend') != 'C' or p.get('owner') != rec['owner']
                    or p.get('contract') != rec['contract']):
                raise ValueError('Missing pure C compiler proof; rerun the staged gate')
            if (p.get('cases') != rev['cases'] or p.get('cases_sha256') != rev['cases_sha256']
                    or p.get('mutation_detections') != rev['mutation_detections']
                    or not 0 < p.get('mutation_detections', 0) <= p.get('cases', 0)
                    or p.get('native_exit_codes') != rev['native_exit_codes']):
                raise ValueError(f'Proof oracle metadata differs for {rva:#x}')
            for field in ('result_sha256', 'function_coff_sha256', 'fixtures_sha256', 'production_link_sha256'):
                if not _is_sha256(p.get(field)):
                    raise ValueError(f'Invalid {field} in proof for {rva:#x}')
            images = p.get('native_images')
            if (not isinstance(images, dict) or set(images) != {'candidate', 'negative'}
                    or not all(_is_sha256(images[k]) for k in ('candidate', 'negative'))):
                raise ValueError(f'Invalid native image digests for {rva:#x}')
            if not _is_tree_sha(p.get('verified_in_tree')):
                raise ValueError(f'Invalid verified_in_tree for {rva:#x}')
            if not p.get('reused', False):
                if p['production_link_sha256'] != link_digest:
                    raise ValueError('Qualified production link evidence changed')
                if p['verified_in_tree'] != expected_tree:
                    raise ValueError('Fresh replay tree differs from receipt')
        if verify_proof_tree and proofs:
            from matching_core import Coff
            prod_manifest = json.loads(prod_manifest_path.read_bytes())
            coffs = {}
            for p in proofs:
                rva = p['rva']
                rec = accepted[rva]
                owner = rec['owner']
                item = prod_manifest['objects'].get(owner)
                if not item or not item.get('sha256'):
                    raise ValueError(f'Missing production object for {owner}')
                if owner not in coffs:
                    obj_path = proof_root/item['object']
                    raw = obj_path.read_bytes()
                    if hashlib.sha256(raw).hexdigest() != item['sha256']:
                        raise ValueError('Compiled object differs from ' + receipt['production_manifest'])
                    coffs[owner] = Coff(raw)
                spec = CONTRACTS[rec['contract']]
                if function_coff_digest(coffs[owner], resolved_coff_symbol(spec, rec)) != p['function_coff_sha256']:
                    raise ValueError(f'Production COFF function changed for {rva:#x}')
        return

    if 'proof_layout' in receipt and 'review_batch' not in receipt:
        raise ValueError('Missing staged review batch')
    if 'review_batch' in receipt:
        batch = json.loads((Path(receipt['proof'])/'build/review-batch.json').read_bytes())
        members = receipt['review_batch']
        if (len(set(members)) != len(members) or not set(members) <= accepted.keys()
                or batch != [batch_entry(accepted[rva]) for rva in members]):
            raise ValueError('Staged review batch differs from accepted records')
    if policy == 'behavior-v1':
        if verify_proof_tree:
            from port_dedup import verify_contents
            verify_contents(receipt)
        if sha(Path(receipt['proof'])/receipt['inventory']) != receipt['snapshot']:
            raise ValueError('Qualified source inventory changed')
        link = json.loads(Path(receipt['production_link']).read_bytes())
        if link['image_sha256'] != receipt['linked'] or sha(artifact(receipt, link['image'])) != receipt['linked']:
            raise ValueError('Qualified production image changed')
    proofs = receipt['behavioral_proofs']
    if (sorted(p['rva'] for p in proofs) != sorted(accepted)
            or receipt['behavioral_acceptances'] != len(accepted)):
        raise ValueError('Receipt does not cover the behavioral ledger')
    link_digest = sha(Path(receipt['production_link']))
    proof_root = Path(receipt['proof'])
    manifest_hashes = {}
    for p in proofs:
        if p.get('frontend') != 'C' or p.get('owner') != accepted[p['rva']]['owner']:
            raise ValueError('Missing pure C compiler proof; rerun the staged gate')
        manifests = p.get('compiler_manifests', {})
        if len(manifests) != 2:
            raise ValueError('Missing or changed C compiler manifests')
        for name, digest in manifests.items():
            actual = manifest_hashes.get(name)
            if actual is None:
                actual = sha(proof_root/name)
                manifest_hashes[name] = actual
            if actual != digest:
                raise ValueError('Missing or changed C compiler manifests')
    if verify_proof_tree:
        def check_proof_tree(p):
            if verify_replay_metadata(proof_root, p)['production_link_sha256'] != link_digest:
                raise ValueError('Qualified production link evidence changed')
            verify_auxiliary_outputs(proof_root, p)

        if len(proofs) >= 8:
            with ThreadPoolExecutor(max_workers=min(12, os.cpu_count() or 4)) as pool:
                list(pool.map(check_proof_tree, proofs))
        else:
            for p in proofs:
                check_proof_tree(p)


def promotion(topic, master=None):
    def git(root, *args):
        return subprocess.check_output(['git', *args], cwd=root, text=True).strip()

    commit = git(topic, 'rev-parse', 'HEAD')
    tree = git(topic, 'rev-parse', commit + '^{tree}')
    if git(topic, 'status', '--porcelain'):
        raise ValueError('Qualification requires a clean topic checkout')
    path = find_receipt(topic, tree)
    if path is None:
        raise ValueError('No local receipt for this tree')
    receipt = read_receipt(path)
    require_promotion(receipt, tree, records(topic))
    if receipt.get('port_policy') in BEHAVIOR_POLICIES:
        from port_evidence import verify_artifacts
        verify_artifacts(receipt)
    if master is not None:
        if git(master, 'symbolic-ref', '--short', 'HEAD') != 'master' or git(master, 'status', '--porcelain'):
            raise ValueError('Promotion requires a clean master checkout')
        if git(topic, 'rev-parse', '--path-format=absolute', '--git-common-dir') != git(
                master, 'rev-parse', '--path-format=absolute', '--git-common-dir'):
            raise ValueError('Topic and master must share a repository')
        git(master, 'merge', '--ff-only', commit)
        if git(master, 'rev-parse', 'HEAD') != commit:
            raise ValueError('Master did not advance to the qualified commit')
    return commit


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--merge-master', type=Path, metavar='WORKTREE')
    print('Qualified commit:', promotion(ROOT, parser.parse_args().merge_master))
