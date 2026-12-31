#!/usr/bin/env python3
"""Generate Ninja build files for port/ when cmake is not installed on the host."""
import argparse
from pathlib import Path
import shlex
import shutil
import subprocess

PORT_ROOT = Path(__file__).resolve().parent

C_OWNERS = ['color', 'random', 'race_torque_builder', 'scalar_math', 'vector_math']

CORE_SRCS = [
    'core/src/context.cpp',
    'core/src/input/input.cpp',
    'core/src/menu/controls.cpp',
    'core/src/menu/intro.cpp',
    'core/src/gfx/menu_panel.cpp',
    'core/src/gfx/transition.cpp',
    'core/src/menu/backdrop.cpp',
    'core/src/menu/draw.cpp',
    'core/src/menu/models.cpp',
    'core/src/menu/settings.cpp',
    'core/src/race/loading.cpp',
    'core/src/race/startup.cpp',
    'core/src/race/road.cpp',
    'core/src/race/vehicles.cpp',
    'core/src/race/scene.cpp',
    'core/src/race/weather.cpp',
    'core/src/race/checkpoints.cpp',
    'core/src/race/particles.cpp',
    'core/src/race/recovery.cpp',
    'core/src/race/camera.cpp',
    'core/src/race/hud.cpp',
    'core/src/race/sound.cpp',
    'core/src/race/pause.cpp',
    'core/src/race/results.cpp',
    'core/src/race/dynamics.cpp',
    'core/src/race/ai.cpp',
    'core/src/race/driving.cpp',
    'core/src/race/network.cpp',
    'core/src/race/collisions.cpp',
    'core/src/race/timing.cpp',
    'core/src/race/ground.cpp',
    'core/src/race/replay.cpp',
    'core/src/audio/mixer.cpp',
    'core/src/audio/sample_banks.cpp',
    'core/src/engine.cpp',
    'core/src/foundation/chunk_reader.cpp',
    'core/src/foundation/log.cpp',
    'core/src/foundation/memory_pool.cpp',
    'core/src/foundation/random.cpp',
    'core/src/foundation/vfs_file.cpp',
    'core/src/math/ext80.cpp',
    'core/src/math/lightmap.cpp',
    'core/src/math/scalar_math.cpp',
    'core/src/math/vec3.cpp',
    'core/src/formats/audio_formats.cpp',
    'core/src/formats/cdp_video.cpp',
    'core/src/formats/fonts.cpp',
    'core/src/formats/images.cpp',
    'core/src/formats/menu_3d_formats.cpp',
    'core/src/formats/palette_lut.cpp',
    'core/src/formats/persistence_formats.cpp',
    'core/src/formats/track_formats.cpp',
    'core/src/gfx/color.cpp',
    'core/src/gfx/lisa/lisa_camera.cpp',
    'core/src/gfx/lisa/lisa_grid.cpp',
    'core/src/gfx/lisa/lisa_transform.cpp',
    'core/src/gfx/lisa/lisa_scene.cpp',
    'core/src/gfx/lisa/lisa_raster_prim.cpp',
    'core/src/gfx/lisa/lisa_raster_perspective.cpp',
    'core/src/gfx/lisa/lisa_raster_tex.cpp',
    'core/src/gfx/lisa/lisa_textures.cpp',
    'core/src/gfx/font_system.cpp',
    'core/src/gfx/renderer_2d.cpp',
    'core/src/gfx/sprite_atlas.cpp',
    'core/src/gfx/image_resources.cpp',
    'core/src/gfx/surface_system.cpp',
]
HEADLESS_SRCS = [
    'backends/headless/cd_audio.cpp',
    'backends/headless/headless_backend.cpp',
    'backends/headless/tcp_transport.cpp',
]
LAUNCHER_SRCS = [
    'launcher/src/launcher_config.cpp',
    'launcher/src/validator.cpp',
    'launcher/src/extractor.cpp',
]
ENHANCED_SRCS = [
    'enhanced/src/enhanced_config.cpp',
    'enhanced/src/enhanced_save.cpp',
    'enhanced/src/enhanced_clock.cpp',
    'enhanced/src/enhanced_proxies.cpp',
    'enhanced/src/settings_menu.cpp',
    'enhanced/src/enhanced_in_game_menu.cpp',
    'enhanced/src/network_dialog.cpp',
    'enhanced/src/lut_blend.cpp',
    'enhanced/src/lisa_projection.cpp',
    'enhanced/src/interpolation.cpp',
    'enhanced/src/track_seam_stitcher.cpp',
    'enhanced/src/track_overlay_vfs.cpp',
    'enhanced/src/audio_override_vfs.cpp',
    'enhanced/src/custom_session.cpp',
]
UI_CORE_SRCS = [
    'ui/src/clay_context.cpp',
    'ui/src/focus_manager.cpp',
    'ui/src/glide_materials.cpp',
    'ui/src/ignition_menu.cpp',
    'ui/src/menu_assets.cpp',
    'ui/src/widgets.cpp',
]
MOD_TOOLS_CORE_SRCS = [
    'mod_tools/src/track_diagnostics.cpp',
    'mod_tools/src/editable_track.cpp',
    'mod_tools/src/editor_commands.cpp',
    'mod_tools/src/track_serializers.cpp',
    'mod_tools/src/srf_builder.cpp',
    'mod_tools/src/track_compiler.cpp',
    'mod_tools/src/track_overlay_store.cpp',
    'mod_tools/src/spline_track_model.cpp',
    'mod_tools/src/spline_track_compiler.cpp',
    'mod_tools/src/geometry_builder.cpp',
]
APP_SRCS = [
    'apps/rd_headless/main.cpp',
]
TEST_SRCS = [
    'tests/test_core.cpp',
    'tests/test_phase4_formats.cpp',
    'tests/test_phase5_gfx.cpp',
    'tests/test_phase5b_lisa3d.cpp',
    'tests/test_phase5b_raster.cpp',
    'tests/test_phase6_audio.cpp',
    'tests/test_phase6_input.cpp',
    'tests/test_phase7_road.cpp',
    'tests/test_phase7_vehicles.cpp',
    'tests/test_phase7_scene.cpp',
    'tests/test_phase7_ground.cpp',
    'tests/test_phase7_timing.cpp',
    'tests/test_phase7_camera.cpp',
    'tests/test_phase7_dynamics.cpp',
    'tests/test_phase7_ai.cpp',
    'tests/test_ext80.cpp',
    'tests/test_launcher.cpp',
    'tests/test_enhanced.cpp',
    'tests/test_ui.cpp',
    'tests/test_mod_tools.cpp',
]

EXT80_UNITS = {
    'obstacle_math', 'ghost_capture', 'hud_motion', 'menu_widgets', 'object_matrix',
    'lisa_raster', 'spline_c', 'transmission', 'suspension', 'chase_camera',
    'hud_layout', 'vehicle_pose', 'remote_motion', 'wave_c', 'menu_records',
    'font_scan', 'game_time', 'menu_preview', 'skid_audio',
}

COMMON_FLAGS = [
    '-Wall',
    '-Wextra',
    '-Wpedantic',
    '-Werror=return-type',
    '-fsigned-char',
    '-fwrapv',
    '-ffp-contract=off',
    '-fno-fast-math',
    '-fno-strict-aliasing',
]


def _pick_cxx(requested):
    if requested:
        return requested
    for cand in ('clang++', 'g++'):
        if shutil.which(cand):
            return cand
    raise RuntimeError('No C++20 compiler found (checked clang++, g++)')


def write_ninja(build_dir, *, cxx, cc=None, sanitizers=True, out_arch_flags=None, soft_ext80=False):
    build_dir = Path(build_dir).resolve()
    build_dir.mkdir(parents=True, exist_ok=True)
    # Match the target macros used by x87_trig.h, including Clang --target.
    macros = subprocess.check_output(
        [*shlex.split(cxx), *(out_arch_flags or []), '-dM', '-E', '-x', 'c++', '-'], input='', text=True).split()
    x86 = '__i386__' in macros or '__x86_64__' in macros
    soft_ext80 = soft_ext80 or not x86
    flags = list(COMMON_FLAGS)
    if soft_ext80:
        flags.append('-DRD_USE_SOFT_EXT80=1')
        if x86:
            flags.append('-fno-builtin-fmod')
    deps = ['sndfile', 'nlohmann_json']
    flags += subprocess.check_output(['pkg-config', '--cflags', *deps], text=True).split()
    ldflags = subprocess.check_output(['pkg-config', '--libs', *deps], text=True).split()
    if sanitizers:
        flags += ['-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-g', '-O1']
        ldflags += ['-fsanitize=address,undefined']
    else:
        flags += ['-O2', '-g']
    if out_arch_flags:
        flags += out_arch_flags
        ldflags += out_arch_flags

    if not cc:
        cc = cxx.replace('clang++', 'clang').replace('g++', 'gcc')
        if cc == cxx:
            cc = 'cc'
    includes = f'-I{PORT_ROOT}/core/include -I{PORT_ROOT}/backends/headless -I{PORT_ROOT}/assets/include -I{PORT_ROOT}/launcher/include -I{PORT_ROOT}/enhanced/include -I{PORT_ROOT}/ui/include -I{PORT_ROOT}/mod_tools/include -isystem {PORT_ROOT}/third_party/clay'
    lines = [
        '# Generated by port/configure_ninja.py',
        f'cxx = {cxx}',
        f'cc = {cc}',
        f'cflags = -std=c11 {" ".join(flags)} -idirafter {PORT_ROOT.parent}/decomp/include',
        f'cxxflags = -std=c++20 {" ".join(flags)} {includes}',
        f'ldflags = {" ".join(ldflags)}',
        '',
        'rule cc',
        '  command = $cc -MMD -MF $out.d $cflags -c $in -o $out',
        '  depfile = $out.d',
        '  deps = gcc',
        '  description = CC $in',
        '',
        'rule cxx',
        '  command = $cxx -MMD -MF $out.d $cxxflags -c $in -o $out',
        '  depfile = $out.d',
        '  deps = gcc',
        '  description = CXX $in',
        '',
        'rule link',
        '  command = $cxx $in $ldflags -o $out',
        '  description = LINK $out',
        '',
        'rule ar',
        '  command = rm -f $out && ar rcs $out $in $audit',
        '  description = AR $out',
        '',
    ]

    def obj_name(src):
        return 'obj/' + src.replace('/', '__').replace('.cpp', '.o')

    png_flags = subprocess.check_output(['pkg-config', '--cflags', 'libpng >= 1.6'], text=True).strip()
    png_libs = subprocess.check_output(['pkg-config', '--libs', 'libpng >= 1.6'], text=True).strip()
    asset_include = f'-I{PORT_ROOT}/assets/include'
    asset_srcs = ['assets/src/asset_registry.cpp', 'assets/src/asset_exporter.cpp', 'assets/src/custom_content.cpp', 'assets/src/intro_clip_source.cpp', 'assets/src/tfx_patch.cpp']
    for src in asset_srcs + ['tests/test_assets.cpp']:
        lines.append(f'build {obj_name(src)}: cxx {PORT_ROOT}/{src}')
        lines.append(f'  cxxflags = $cxxflags {asset_include} {png_flags}')
    asset_objs = ' '.join(obj_name(src) for src in asset_srcs)
    lines.append(f'build librd_assets_core.a: ar {asset_objs}')
    lines.append(f'build rd_assets_tests: link {obj_name("tests/test_assets.cpp")} librd_assets_core.a librd_backend_headless.a librd_core.a')
    lines.append(f'  ldflags = $ldflags {png_libs}')

    for src in CORE_SRCS + HEADLESS_SRCS + LAUNCHER_SRCS + ENHANCED_SRCS + UI_CORE_SRCS + MOD_TOOLS_CORE_SRCS + APP_SRCS + TEST_SRCS:
        if src == 'core/src/audio/sample_banks.cpp':
            lines.append(f'build {obj_name(src)}: cxx {PORT_ROOT}/{src} | sample_banks.inc')
            lines.append('  cxxflags = $cxxflags -I.')
        else:
            lines.append(f'build {obj_name(src)}: cxx {PORT_ROOT}/{src}')

    if not out_arch_flags and subprocess.call(['pkg-config', '--exists', 'sdl3 >= 3.2']) == 0:
        ui_gl_srcs = [
            'ui/src/gl_api.cpp',
            'ui/src/gl_frame_blitter.cpp',
            'ui/src/gl_horizontal_wipe.cpp',
            'ui/src/gl_indexed_pipeline.cpp',
            'ui/src/hd_menu_backdrop.cpp',
            'ui/src/menu_band_compositor.cpp',
            'ui/src/procedural_chrome.cpp',
            'ui/src/ui_font_atlas.cpp',
            'ui/src/beveled_font.cpp',
            'ui/src/clay_gl_renderer.cpp',
            'ui/src/ignition_menu_renderer.cpp',
            'ui/src/menu_sfx_player.cpp',
            'ui/src/ui_host.cpp',
        ]
        imgui_srcs = [
            'third_party/imgui/imgui.cpp',
            'third_party/imgui/imgui_draw.cpp',
            'third_party/imgui/imgui_tables.cpp',
            'third_party/imgui/imgui_widgets.cpp',
            'third_party/imgui/backends/imgui_impl_sdl3.cpp',
            'third_party/imgui/backends/imgui_impl_opengl3.cpp',
        ]
        sdl = ['backends/sdl3/sdl_backend.cpp', 'launcher/src/launcher_ui.cpp',
               'enhanced/src/gl_ui_renderer.cpp',
               'enhanced/src/gl_race_renderer.cpp',
               'enhanced/src/hd_in_game_menu_renderer.cpp',
               'enhanced/src/enhanced_runner.cpp',
               'apps/racing_dynamite/main.cpp', 'apps/racing_dynamite/main_menu.cpp',
               'enhanced/src/gl_artwork_store.cpp',
    'enhanced/src/gl_texture_page_store.cpp', 'enhanced/src/pack_reloader.cpp']
        cflags = subprocess.check_output(['pkg-config', '--cflags', 'sdl3'], text=True).strip()
        libs = subprocess.check_output(['pkg-config', '--libs', 'sdl3'], text=True).strip()
        ft_cflags = subprocess.check_output(['pkg-config', '--cflags', 'freetype2'], text=True).strip()
        ft_libs = subprocess.check_output(['pkg-config', '--libs', 'freetype2'], text=True).strip()
        for src in ui_gl_srcs:
            lines.append(f'build {obj_name(src)}: cxx {PORT_ROOT}/{src}')
            lines.append(f'  cxxflags = $cxxflags {cflags} {ft_cflags}')
        imgui_opt = '-fsanitize=address,undefined -fno-omit-frame-pointer -g -O1' if sanitizers else '-O2 -g'
        imgui_flags = f'-std=c++20 -w {imgui_opt} -isystem {PORT_ROOT}/third_party/imgui -isystem {PORT_ROOT}/third_party/imgui/backends {cflags}'
        for src in imgui_srcs:
            lines.append(f'build {obj_name(src)}: cxx {PORT_ROOT}/{src}')
            lines.append(f'  cxxflags = {imgui_flags}')
        for src in sdl + ['tests/test_sdl.cpp', 'tests/test_enhanced_gl.cpp', 'tests/test_ui_gl.cpp']:
            lines.append(f'build {obj_name(src)}: cxx {PORT_ROOT}/{src}')
            extra_inc = f' -I{PORT_ROOT}/apps/racing_dynamite' if src.startswith('enhanced/') else ''
            if src.startswith('enhanced/') or src == 'tests/test_enhanced_gl.cpp':
                extra_inc += f' {asset_include}'
            if src == 'apps/racing_dynamite/main.cpp':
                extra_inc += f' -I{PORT_ROOT}/mod_tools/include'
            lines.append(f'  cxxflags = $cxxflags -I{PORT_ROOT}/backends/sdl3{extra_inc} {cflags}')
        tests = obj_name('tests/test_sdl.cpp')
        gl_tests = obj_name('tests/test_enhanced_gl.cpp')
        ui_gl_tests = obj_name('tests/test_ui_gl.cpp')
        ui_gl_objs = ' '.join(obj_name(s) for s in ui_gl_srcs)
        imgui_objs = ' '.join(obj_name(s) for s in imgui_srcs)
        lines.append(f'build librd_ui_gl.a: ar {ui_gl_objs}')
        lines.append(f'build librd_imgui.a: ar {imgui_objs}')
        lines.append(f'build rd_sdl_tests: link {tests} {obj_name(sdl[0])} librd_backend_headless.a librd_core.a')
        lines.append(f'  ldflags = $ldflags {libs}')
        lines.append(f'build librd_launcher_ui.a: ar {obj_name(sdl[1])}')
        lines.append(f'build librd_enhanced_sdl.a: ar {obj_name(sdl[2])} {obj_name(sdl[3])} {obj_name(sdl[4])} {obj_name(sdl[5])} {obj_name(sdl[8])} {obj_name(sdl[9])} {obj_name(sdl[10])}')
        lines.append(f'build rd_enhanced_gl_tests: link {gl_tests} librd_enhanced_sdl.a librd_assets_core.a librd_enhanced.a librd_ui_gl.a librd_ui_core.a librd_backend_headless.a librd_core.a')
        lines.append(f'  ldflags = $ldflags {libs} {ft_libs} {png_libs}')
        lines.append(f'build rd_ui_gl_tests: link {ui_gl_tests} librd_ui_gl.a librd_assets_core.a librd_ui_core.a librd_backend_headless.a librd_core.a')
        lines.append(f'  ldflags = $ldflags {libs} {ft_libs} {png_libs}')
        app_objs = f'{obj_name(sdl[0])} {obj_name(sdl[6])} {obj_name(sdl[7])}'
        lines.append(f'build racing_dynamite: link {app_objs} librd_mod_tools.a librd_mod_tools_core.a librd_imgui.a librd_launcher_ui.a librd_enhanced_sdl.a librd_assets_core.a librd_launcher.a librd_enhanced.a librd_ui_gl.a librd_ui_core.a librd_backend_headless.a librd_core.a')
        lines.append(f'  ldflags = $ldflags {libs} {ft_libs} {png_libs}')

        mod_tools_srcs = [
            'mod_tools/src/imgui_host.cpp',
            'mod_tools/src/offscreen_viewport.cpp',
            'mod_tools/src/mod_tool.cpp',
            'mod_tools/src/track_inspector_tool.cpp',
            'mod_tools/src/asset_pack_inspector_tool.cpp',
            'mod_tools/src/editor_camera.cpp',
            'mod_tools/src/viewport_picking.cpp',
            'mod_tools/src/editor_overlay_renderer.cpp',
            'mod_tools/src/texture_palette_cache.cpp',
            'mod_tools/src/prop_preview_cache.cpp',
            'mod_tools/src/editor_help.cpp',
            'mod_tools/src/spline_editor_ui.cpp',
            'mod_tools/src/track_editor_session.cpp',
        ]
        imgui_inc = f'-isystem {PORT_ROOT}/third_party/imgui -isystem {PORT_ROOT}/third_party/imgui/backends'
        for src in mod_tools_srcs + ['apps/racing_dynamite_tools/main.cpp', 'tests/test_mod_tools_gl.cpp']:
            lines.append(f'build {obj_name(src)}: cxx {PORT_ROOT}/{src}')
            extra_inc = f'{asset_include} {png_flags}' if src == 'apps/racing_dynamite_tools/main.cpp' else asset_include
            lines.append(f'  cxxflags = $cxxflags {imgui_inc} {cflags} {extra_inc}')
        mod_tools_objs = ' '.join(obj_name(s) for s in mod_tools_srcs)
        lines.append(f'build librd_mod_tools.a: ar {mod_tools_objs}')
        lines.append(f'build racing_dynamite_tools: link {obj_name("apps/racing_dynamite_tools/main.cpp")} librd_mod_tools.a librd_mod_tools_core.a librd_imgui.a librd_enhanced_sdl.a librd_assets_core.a librd_enhanced.a librd_ui_gl.a librd_ui_core.a librd_backend_headless.a librd_core.a')
        lines.append(f'  ldflags = $ldflags {libs} {ft_libs} {png_libs}')
        lines.append(f'build rd_mod_tools_gl_tests: link {obj_name("tests/test_mod_tools_gl.cpp")} librd_mod_tools.a librd_mod_tools_core.a librd_imgui.a librd_enhanced_sdl.a librd_assets_core.a librd_enhanced.a librd_ui_gl.a librd_ui_core.a librd_backend_headless.a librd_core.a')
        lines.append(f'  ldflags = $ldflags {libs} {ft_libs} {png_libs}')

    lines += ['rule race_c', '  command = python3 $in $out']
    lines.append(f'build sample_banks.inc: race_c {PORT_ROOT}/sample_banks.py {PORT_ROOT.parent}/decomp/src/audio.c')
    for unit in ('spline_c', 'obstacle_math', 'particle_c', 'weather_c', 'pause_c', 'shade_c', 'viewport_c', 'chase_camera', 'race_joystick', 'race_display', 'ghost_capture', 'skid_audio', 'game_time', 'keyboard'):
        source = {'spline_c': 'track_spline_load', 'keyboard': 'input', 'game_time': 'platform', 'skid_audio': 'race_vehicle_effects', 'viewport_c': 'race_viewport', 'chase_camera': 'race_chase_camera', 'race_joystick': 'input', 'race_display': 'input'}.get(unit, 'race')
        lines += [
            f'build {unit}.c: race_c {PORT_ROOT}/{unit}.py {PORT_ROOT.parent}/decomp/src/{source}.c'
            + (f' | {PORT_ROOT.parent}/decomp/src/race.c' if unit == 'viewport_c' else '')
            + (f' {PORT_ROOT.parent}/decomp/src/race_ghost_save.c' if unit == 'ghost_capture' else '')
            + (f' {PORT_ROOT.parent}/decomp/src/race_weather_bounds.c' if unit == 'weather_c' else '')
            + (f' | {PORT_ROOT.parent}/decomp/src/menu.c' if unit in ('obstacle_math', 'spline_c') else '')
            + (f' {PORT_ROOT.parent}/decomp/src/race_ai_setup.c {PORT_ROOT.parent}/decomp/src/race_ai_control.c {PORT_ROOT.parent}/decomp/include/race_ai_control.h'
               if unit == 'spline_c' else '')
            + (f' | {PORT_ROOT.parent}/decomp/src/graphics_dispatch.c {PORT_ROOT.parent}/decomp/src/game_state.c {PORT_ROOT.parent}/decomp/src/race_collision_coordinator.c {PORT_ROOT.parent}/decomp/src/race_midpoint.c {PORT_ROOT.parent}/decomp/src/race_countdown.c {PORT_ROOT.parent}/decomp/src/race.c' if unit == 'game_time' else ''),
            f'build obj/c__{unit}.o: cc {unit}.c',
            f'  cflags = $cflags -I{PORT_ROOT}/core/src/race -I{PORT_ROOT}/core/include',
        ]
    lines += [
        f'build results_c.c: race_c {PORT_ROOT}/results_c.py {PORT_ROOT.parent}/decomp/src/race.c {PORT_ROOT.parent}/decomp/src/race_results_ui.c | {PORT_ROOT.parent}/decomp/src/race_results_helpers.c',
        'build obj/c__results_c.o: cc results_c.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/src/race -I{PORT_ROOT}/core/include',
        f'build finish_hud.c: race_c {PORT_ROOT}/finish_hud.py {PORT_ROOT.parent}/decomp/src/race_player_hud.c '
        f'{PORT_ROOT.parent}/decomp/src/race_viewport.c {PORT_ROOT.parent}/decomp/src/race.c {PORT_ROOT.parent}/decomp/src/race_state_reset.c',
        'build obj/c__finish_hud.o: cc finish_hud.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build pos_frames.c: race_c {PORT_ROOT}/pos_frames.py {PORT_ROOT.parent}/decomp/src/pos_animation.c',
        'build obj/c__pos_frames.o: cc pos_frames.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build lisa_mips.c: race_c {PORT_ROOT}/lisa_mips.py {PORT_ROOT.parent}/decomp/src/lisa3d.c {PORT_ROOT.parent}/decomp/src/lisa_palette_filters.c',
        'build obj/c__lisa_mips.o: cc lisa_mips.c',
        f'build texture_pages.c: race_c {PORT_ROOT}/texture_pages.py {PORT_ROOT.parent}/decomp/src/race.c',
        'build obj/c__texture_pages.o: cc texture_pages.c',
        f'build bitmap_hud.c: race_c {PORT_ROOT}/bitmap_hud.py {PORT_ROOT.parent}/decomp/src/menu.c {PORT_ROOT.parent}/decomp/src/race.c',
        'build obj/c__bitmap_hud.o: cc bitmap_hud.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build hud_load.c: race_c {PORT_ROOT}/hud_load.py {PORT_ROOT.parent}/decomp/src/race_hud_load.c',
        'build obj/c__hud_load.o: cc hud_load.c',
        f'build spatial_query.c: race_c {PORT_ROOT}/spatial_query.py {PORT_ROOT.parent}/decomp/src/menu.c',
        'build obj/c__spatial_query.o: cc spatial_query.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build race_settings.c: race_c {PORT_ROOT}/race_settings.py {PORT_ROOT.parent}/decomp/src/race_teardown.c',
        'build obj/c__race_settings.o: cc race_settings.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build standings.c: race_c {PORT_ROOT}/standings.py {PORT_ROOT.parent}/decomp/src/race.c',
        'build obj/c__standings.o: cc standings.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build race_notices.c: race_c {PORT_ROOT}/race_notices.py {PORT_ROOT.parent}/decomp/src/race.c',
        'build obj/c__race_notices.o: cc race_notices.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build hud_layout.c: race_c {PORT_ROOT}/hud_layout.py {PORT_ROOT.parent}/decomp/src/race.c {PORT_ROOT.parent}/decomp/src/race_scene_init.c {PORT_ROOT.parent}/decomp/src/race_player_hud.c',
        'build obj/c__hud_layout.o: cc hud_layout.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build hud_motion.c: race_c {PORT_ROOT}/hud_motion.py {PORT_ROOT.parent}/decomp/src/race_player_hud.c {PORT_ROOT.parent}/decomp/src/race_results_helpers.c',
        f'build pursue_hud.c: race_c {PORT_ROOT}/pursue_hud.py {PORT_ROOT.parent}/decomp/src/race_player_hud.c {PORT_ROOT.parent}/decomp/src/race.c',
        'build obj/c__hud_motion.o: cc hud_motion.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        'build obj/c__pursue_hud.o: cc pursue_hud.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build menu_transition.c: race_c {PORT_ROOT}/menu_transition.py {PORT_ROOT.parent}/decomp/src/menu.c {PORT_ROOT.parent}/decomp/src/renderer.c',
        'build obj/c__menu_transition.o: cc menu_transition.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build championship.c: race_c {PORT_ROOT}/championship.py {PORT_ROOT.parent}/decomp/src/race.c {PORT_ROOT.parent}/decomp/src/race_ghost_save.c',
        'build obj/c__championship.o: cc championship.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build menu_records.c: race_c {PORT_ROOT}/menu_records.py {PORT_ROOT.parent}/decomp/src/menu.c {PORT_ROOT.parent}/decomp/src/race.c',
        'build obj/c__menu_records.o: cc menu_records.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build wave_c.c: race_c {PORT_ROOT}/wave_c.py {PORT_ROOT.parent}/decomp/src/platform.c '
        f'{PORT_ROOT.parent}/decomp/src/menu.c {PORT_ROOT.parent}/decomp/src/race.c',
        'build obj/c__wave_c.o: cc wave_c.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build menu_widgets.c: race_c {PORT_ROOT}/menu_widgets.py {PORT_ROOT.parent}/decomp/src/menu.c {PORT_ROOT.parent}/decomp/src/mem.c',
        'build obj/c__menu_widgets.o: cc menu_widgets.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build surface_ops.cpp: race_c {PORT_ROOT}/surface_ops.py {PORT_ROOT.parent}/decomp/src/surface.c {PORT_ROOT.parent}/decomp/src/graphics_dispatch.c',
        'build obj/surface_ops.o: cxx surface_ops.cpp',
        f'build resource_draw.c: race_c {PORT_ROOT}/resource_draw.py {PORT_ROOT.parent}/decomp/src/renderer.c {PORT_ROOT.parent}/decomp/src/graphics_dispatch.c | {PORT_ROOT.parent}/decomp/src/graphics_sprite.c',
        'build obj/c__resource_draw.o: cc resource_draw.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build resource_projection.c: race_c {PORT_ROOT}/resource_projection.py {PORT_ROOT.parent}/decomp/src/graphics_resources.c {PORT_ROOT.parent}/decomp/src/graphics_sine.c {PORT_ROOT.parent}/decomp/src/math3d.c | {PORT_ROOT}/resource_queue.py',
        'build obj/c__resource_projection.o: cc resource_projection.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build resource_c.c: race_c {PORT_ROOT}/resource_c.py {PORT_ROOT.parent}/decomp/src/graphics_resources.c {PORT_ROOT.parent}/decomp/src/graphics_id_list.c {PORT_ROOT.parent}/decomp/src/graphics_table_walk.c',
        'build obj/c__resource_c.o: cc resource_c.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build vehicle_pose.c: race_c {PORT_ROOT}/vehicle_pose.py {PORT_ROOT.parent}/decomp/src/race.c {PORT_ROOT.parent}/decomp/src/race_vehicle_setup.c | {PORT_ROOT.parent}/decomp/src/race_scene_init.c {PORT_ROOT.parent}/decomp/src/race_easing.c',
        'build obj/c__vehicle_pose.o: cc vehicle_pose.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build object_matrix.c: race_c {PORT_ROOT}/object_matrix.py {PORT_ROOT.parent}/decomp/src/lisa3d.c',
        'build obj/c__object_matrix.o: cc object_matrix.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build lisa_scene.c: race_c {PORT_ROOT}/lisa_scene.py {PORT_ROOT.parent}/decomp/src/lisa3d.c',
        'build obj/c__lisa_scene.o: cc lisa_scene.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build lisa_raster.c: race_c {PORT_ROOT}/lisa_raster.py {PORT_ROOT.parent}/decomp/src/lisa3d.c | {PORT_ROOT.parent}/decomp/src/race.c {PORT_ROOT.parent}/decomp/include/lisa3d.h',
        'build obj/c__lisa_raster.o: cc lisa_raster.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build suspension.c: race_c {PORT_ROOT}/suspension.py {PORT_ROOT.parent}/decomp/src/race_physics_tick.c '
        f'{PORT_ROOT.parent}/decomp/src/race_vehicle_contacts.c {PORT_ROOT.parent}/decomp/src/race_ai_setup.c '
        f'{PORT_ROOT.parent}/decomp/src/race_ghost_save.c',
        'build obj/c__suspension.o: cc suspension.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build menu_cdp.c: race_c {PORT_ROOT}/menu_cdp.py {PORT_ROOT.parent}/decomp/src/menu.c {PORT_ROOT.parent}/decomp/metadata/cdp_dispatch.c',
        'build obj/c__menu_cdp.o: cc menu_cdp.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build sound_requests.c: race_c {PORT_ROOT}/sound_requests.py {PORT_ROOT.parent}/decomp/src/audio.c',
        'build obj/c__sound_requests.o: cc sound_requests.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build mixer_ops.cpp: race_c {PORT_ROOT}/mixer_ops.py {PORT_ROOT.parent}/decomp/src/audio.c {PORT_ROOT.parent}/decomp/src/audio_voice_mixer.c {PORT_ROOT.parent}/decomp/include/audio.h',
        'build obj/mixer_ops.o: cxx mixer_ops.cpp',
        f'build voice_pool.cpp: race_c {PORT_ROOT}/voice_pool.py {PORT_ROOT.parent}/decomp/src/audio.c',
        'build obj/voice_pool.o: cxx voice_pool.cpp',
        f'build voices.c: race_c {PORT_ROOT}/voices.py {PORT_ROOT.parent}/decomp/src/race.c',
        'build obj/c__voices.o: cc voices.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build turbo.c: race_c {PORT_ROOT}/turbo.py {PORT_ROOT.parent}/decomp/src/race.c',
        'build obj/c__turbo.o: cc turbo.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build transmission.c: race_c {PORT_ROOT}/transmission.py {PORT_ROOT.parent}/decomp/src/race.c | {PORT_ROOT}/powertrain.py',
        'build obj/c__transmission.o: cc transmission.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build remote_motion.c: race_c {PORT_ROOT}/remote_motion.py {PORT_ROOT.parent}/decomp/src/race.c {PORT_ROOT.parent}/decomp/include/race_dynamics_leaves.h',
        'build obj/c__remote_motion.o: cc remote_motion.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build network_roster.c: race_c {PORT_ROOT}/network_roster.py {PORT_ROOT.parent}/decomp/src/network.c',
        'build obj/c__network_roster.o: cc network_roster.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build cd_transport.c: race_c {PORT_ROOT}/cd_transport.py {PORT_ROOT.parent}/decomp/src/audio.c',
        'build obj/c__cd_transport.o: cc cd_transport.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build race_packets.c: race_c {PORT_ROOT}/race_packets.py {PORT_ROOT.parent}/decomp/include/menu.h {PORT_ROOT.parent}/decomp/src/menu.c {PORT_ROOT.parent}/decomp/src/platform.c',
        'build obj/c__race_packets.o: cc race_packets.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build menu_ready.c: race_c {PORT_ROOT}/menu_ready.py {PORT_ROOT.parent}/decomp/src/menu.c {PORT_ROOT.parent}/decomp/src/game_state.c',
        'build obj/c__menu_ready.o: cc menu_ready.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        f'build lightmap_c.c: race_c {PORT_ROOT}/lightmap_c.py {PORT_ROOT.parent}/decomp/src/math3d.c',
        'build obj/c__lightmap_c.o: cc lightmap_c.c',
        f'build font_scan.c: race_c {PORT_ROOT}/font_scan.py {PORT_ROOT.parent}/decomp/src/font.c {PORT_ROOT.parent}/decomp/src/menu.c {PORT_ROOT.parent}/decomp/src/resources.c {PORT_ROOT.parent}/decomp/src/platform.c {PORT_ROOT.parent}/decomp/src/race.c',
        'build obj/c__font_scan.o: cc font_scan.c',
        f'  cflags = $cflags -I{PORT_ROOT}/core/include',
    ]
    for unit in ('menu_preview', 'menu_reset', 'menu_panels', 'menu_audio', 'menu_session', 'menu_script', 'texture_groups'):
        lines += [
            f'build {unit}.c: race_c {PORT_ROOT}/{unit}.py {PORT_ROOT.parent}/decomp/src/menu.c',
            f'build obj/c__{unit}.o: cc {unit}.c',
            f'  cflags = $cflags -I{PORT_ROOT}/core/include',
        ]
    for owner in C_OWNERS:
        lines.append(f'build obj/c__{owner}.o: cc {PORT_ROOT.parent}/decomp/src/{owner}.c')
        if owner == 'random':
            lines.append('  cflags = $cflags -DLog_Printf=rd_random_range_warning')
    core_objs = ' '.join(obj_name(s) for s in CORE_SRCS)
    core_objs += ' obj/c__spline_c.o obj/c__obstacle_math.o obj/c__particle_c.o obj/c__weather_c.o obj/c__pause_c.o obj/c__shade_c.o obj/c__viewport_c.o obj/c__chase_camera.o obj/c__race_joystick.o obj/c__race_display.o obj/c__ghost_capture.o obj/c__skid_audio.o obj/c__game_time.o obj/c__keyboard.o obj/c__menu_preview.o obj/c__menu_reset.o obj/c__menu_panels.o obj/c__menu_cdp.o obj/c__menu_audio.o obj/c__menu_session.o obj/c__menu_ready.o obj/c__race_packets.o obj/c__menu_script.o obj/c__texture_groups.o obj/c__menu_transition.o obj/c__pursue_hud.o obj/c__pos_frames.o obj/c__lisa_mips.o obj/c__texture_pages.o obj/c__hud_load.o obj/c__bitmap_hud.o obj/c__spatial_query.o obj/c__race_settings.o obj/c__standings.o obj/c__race_notices.o obj/c__hud_layout.o obj/c__hud_motion.o obj/c__finish_hud.o obj/c__results_c.o obj/c__championship.o obj/c__font_scan.o obj/c__lightmap_c.o obj/c__cd_transport.o obj/c__network_roster.o obj/c__sound_requests.o obj/c__voices.o obj/c__turbo.o obj/c__transmission.o obj/c__remote_motion.o obj/c__suspension.o obj/c__object_matrix.o obj/c__lisa_scene.o obj/c__lisa_raster.o obj/c__vehicle_pose.o obj/mixer_ops.o obj/voice_pool.o obj/surface_ops.o obj/c__resource_draw.o obj/c__resource_projection.o obj/c__resource_c.o obj/c__wave_c.o obj/c__menu_widgets.o obj/c__menu_records.o'
    core_objs += ''.join(f' obj/c__{owner}.o' for owner in C_OWNERS)
    headless_objs = ' '.join(obj_name(s) for s in HEADLESS_SRCS)
    launcher_objs = ' '.join(obj_name(s) for s in LAUNCHER_SRCS)
    enhanced_objs = ' '.join(obj_name(s) for s in ENHANCED_SRCS)
    ui_core_objs = ' '.join(obj_name(s) for s in UI_CORE_SRCS)
    mod_tools_core_objs = ' '.join(obj_name(s) for s in MOD_TOOLS_CORE_SRCS)
    if soft_ext80 and x86:
        lines.append(f'build librd_core.a: ar {core_objs} | {PORT_ROOT}/check_no_x87.py')
        lines.append(f'  audit = && python3 {PORT_ROOT}/check_no_x87.py librd_core.a')
    else:
        lines.append(f'build librd_core.a: ar {core_objs}')
    lines.append(f'build librd_backend_headless.a: ar {headless_objs}')
    lines.append(f'build librd_launcher.a: ar {launcher_objs}')
    lines.append(f'build librd_enhanced.a: ar {enhanced_objs}')
    lines.append(f'build librd_ui_core.a: ar {ui_core_objs}')
    lines.append(f'build librd_mod_tools_core.a: ar {mod_tools_core_objs}')
    lines.append(f'build rd_headless: link {obj_name(APP_SRCS[0])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_core_tests: link {obj_name(TEST_SRCS[0])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_phase4_tests: link {obj_name(TEST_SRCS[1])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_phase5_tests: link {obj_name(TEST_SRCS[2])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_phase5b_tests: link {obj_name(TEST_SRCS[3])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_raster_tests: link {obj_name(TEST_SRCS[4])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_input_tests: link {obj_name(TEST_SRCS[6])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_road_tests: link {obj_name(TEST_SRCS[7])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_vehicle_tests: link {obj_name(TEST_SRCS[8])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_scene_tests: link {obj_name(TEST_SRCS[9])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_ground_tests: link {obj_name(TEST_SRCS[10])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_timing_tests: link {obj_name(TEST_SRCS[11])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_camera_tests: link {obj_name(TEST_SRCS[12])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_dynamics_tests: link {obj_name(TEST_SRCS[13])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_ai_tests: link {obj_name(TEST_SRCS[14])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_audio_tests: link {obj_name(TEST_SRCS[5])} librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_ext80_tests: link {obj_name(TEST_SRCS[15])} librd_core.a')
    lines.append(f'build rd_launcher_tests: link {obj_name(TEST_SRCS[16])} librd_launcher.a librd_assets_core.a librd_enhanced.a librd_ui_core.a librd_backend_headless.a librd_core.a')
    lines.append(f'  ldflags = $ldflags {png_libs}')
    lines.append(f'build rd_enhanced_tests: link {obj_name(TEST_SRCS[17])} librd_enhanced.a librd_ui_core.a librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_ui_tests: link {obj_name(TEST_SRCS[18])} librd_ui_core.a librd_backend_headless.a librd_core.a')
    lines.append(f'build rd_mod_tools_tests: link {obj_name(TEST_SRCS[19])} librd_mod_tools_core.a librd_backend_headless.a librd_core.a')
    lines.append('default rd_headless rd_assets_tests rd_core_tests rd_ext80_tests rd_phase4_tests rd_phase5_tests rd_phase5b_tests rd_raster_tests rd_audio_tests rd_input_tests rd_road_tests rd_vehicle_tests rd_scene_tests rd_ground_tests rd_timing_tests rd_camera_tests rd_dynamics_tests rd_ai_tests rd_launcher_tests rd_enhanced_tests rd_ui_tests rd_mod_tools_tests')
    lines.append('')

    if soft_ext80:
        rewritten = []
        prev_ext80 = False
        for entry in lines:
            matched = False
            for unit in EXT80_UNITS:
                if entry.startswith(f'build obj/c__{unit}.o: cc {unit}.c'):
                    rewritten.append(f'build obj/c__{unit}.o: cxx {unit}.c')
                    warn_flags = '-Wno-write-strings -Wno-deprecated -Wno-missing-field-initializers'
                    warn_flags += ' -Wno-c++11-narrowing -Wno-c99-extensions -Wno-c11-extensions' if '__clang__' in macros else ' -Wno-narrowing -D_Static_assert=static_assert -D_Alignas=alignas -D_Thread_local=thread_local'
                    rewritten.append(f'  cxxflags = $cxxflags -x c++ -I{PORT_ROOT}/core/src/race -idirafter {PORT_ROOT.parent}/decomp/include {warn_flags}')
                    prev_ext80 = True
                    matched = True
                    break
            if matched:
                continue
            if prev_ext80 and entry.strip().startswith('cflags = '):
                if '$cflags' in entry:
                    extra = entry.split('$cflags', 1)[1].strip()
                    if extra:
                        rewritten[-1] += ' ' + extra
                prev_ext80 = False
                continue
            prev_ext80 = False
            rewritten.append(entry)
        lines = rewritten

    ninja_file = build_dir / 'build.ninja'
    ninja_file.write_text('\n'.join(lines), encoding='utf-8')
    print(f'Wrote {ninja_file} (cxx={cxx}, sanitizers={sanitizers}, soft_ext80={soft_ext80})')


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--build-dir', type=Path, default=PORT_ROOT / 'build-san')
    cli.add_argument('--cc', help='C compiler matching --cxx')
    cli.add_argument('--cxx', type=str, default=None)
    cli.add_argument('--no-sanitizers', action='store_true')
    cli.add_argument('--soft-ext80', action='store_true', help='Use software binary80 on x86 (automatic on other targets)')
    args = cli.parse_args()
    write_ninja(args.build_dir, cxx=_pick_cxx(args.cxx), cc=args.cc, sanitizers=not args.no_sanitizers, soft_ext80=args.soft_ext80)


if __name__ == '__main__':
    main()
