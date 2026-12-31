cmake_minimum_required(VERSION 3.22)
project(racing_dynamite_port LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CROSSCOMPILING)
    set(RD_ENABLE_SANITIZERS_DEFAULT OFF)
else()
    set(RD_ENABLE_SANITIZERS_DEFAULT ON)
endif()
option(RD_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" ${RD_ENABLE_SANITIZERS_DEFAULT})

set(RD_COMMON_FLAGS
    -Wall
    -Wextra
    -Wpedantic
    -Werror=return-type
    -fsigned-char
    -fwrapv
    -ffp-contract=off
    -fno-fast-math
    -fno-strict-aliasing
)

if(RD_ENABLE_SANITIZERS)
    list(APPEND RD_COMMON_FLAGS -fsanitize=address,undefined -fno-omit-frame-pointer -g -O1)
    set(RD_LINK_FLAGS -fsanitize=address,undefined)
else()
    list(APPEND RD_COMMON_FLAGS -O2 -g)
    set(RD_LINK_FLAGS "")
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
foreach(unit spline_c obstacle_math particle_c weather_c pause_c shade_c viewport_c chase_camera race_joystick race_display ghost_capture skid_audio game_time keyboard)
    set(owner race)
    set(extra_owner "")
    set(extra_input "")
    if(unit STREQUAL "ghost_capture")
        set(extra_input "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_ghost_save.c")
    elseif(unit STREQUAL "weather_c")
        set(extra_input "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_weather_bounds.c")
    elseif(unit STREQUAL "spline_c")
        set(owner track_spline_load)
        set(extra_owner ../decomp/src/menu.c ../decomp/src/race_ai_setup.c ../decomp/src/race_ai_control.c ../decomp/include/race_ai_control.h)
    elseif(unit STREQUAL "obstacle_math")
        set(extra_owner ../decomp/src/menu.c)
    elseif(unit STREQUAL "game_time")
        set(owner platform)
        set(extra_owner ../decomp/src/graphics_dispatch.c ../decomp/src/game_state.c ../decomp/src/race_collision_coordinator.c ../decomp/src/race_midpoint.c ../decomp/src/race_countdown.c ../decomp/src/race.c)
    elseif(unit STREQUAL "skid_audio")
        set(owner race_vehicle_effects)
    elseif(unit STREQUAL "chase_camera")
        set(owner race_chase_camera)
    elseif(unit STREQUAL "viewport_c")
        set(owner race_viewport)
        set(extra_owner ../decomp/src/race.c)
    elseif(unit STREQUAL "race_joystick" OR unit STREQUAL "race_display" OR unit STREQUAL "keyboard")
        set(owner input)
    endif()
    add_custom_command(OUTPUT ${unit}.c
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/${unit}.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/${owner}.c" ${extra_input} "${CMAKE_CURRENT_BINARY_DIR}/${unit}.c"
        DEPENDS ${unit}.py ../decomp/src/${owner}.c ${extra_owner} ${extra_input} VERBATIM)
    set_source_files_properties(${unit}.c PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/core/src/race")
endforeach()
foreach(unit menu_preview menu_reset menu_panels menu_audio menu_session menu_script texture_groups)
    add_custom_command(OUTPUT ${unit}.c
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/${unit}.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/menu.c" "${CMAKE_CURRENT_BINARY_DIR}/${unit}.c"
        DEPENDS ${unit}.py ../decomp/src/menu.c VERBATIM)
endforeach()
add_custom_command(OUTPUT vehicle_pose.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/vehicle_pose.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_vehicle_setup.c"
        "${CMAKE_CURRENT_BINARY_DIR}/vehicle_pose.c"
    DEPENDS vehicle_pose.py ../decomp/src/race.c ../decomp/src/race_vehicle_setup.c
            ../decomp/src/race_scene_init.c ../decomp/src/race_easing.c VERBATIM)
add_custom_command(OUTPUT object_matrix.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/object_matrix.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/lisa3d.c" "${CMAKE_CURRENT_BINARY_DIR}/object_matrix.c"
    DEPENDS object_matrix.py ../decomp/src/lisa3d.c VERBATIM)
add_custom_command(OUTPUT lisa_scene.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/lisa_scene.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/lisa3d.c" "${CMAKE_CURRENT_BINARY_DIR}/lisa_scene.c"
    DEPENDS lisa_scene.py ../decomp/src/lisa3d.c VERBATIM)
add_custom_command(OUTPUT lisa_raster.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/lisa_raster.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/lisa3d.c" "${CMAKE_CURRENT_BINARY_DIR}/lisa_raster.c"
    DEPENDS lisa_raster.py ../decomp/src/lisa3d.c ../decomp/src/race.c ../decomp/include/lisa3d.h VERBATIM)
set(suspension_sources
    "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_physics_tick.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_vehicle_contacts.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_ai_setup.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_ghost_save.c")
add_custom_command(OUTPUT suspension.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/suspension.py"
        ${suspension_sources} "${CMAKE_CURRENT_BINARY_DIR}/suspension.c"
    DEPENDS suspension.py ${suspension_sources} VERBATIM)
add_custom_command(OUTPUT menu_cdp.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/menu_cdp.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/menu.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/metadata/cdp_dispatch.c"
        "${CMAKE_CURRENT_BINARY_DIR}/menu_cdp.c"
    DEPENDS menu_cdp.py ../decomp/src/menu.c ../decomp/metadata/cdp_dispatch.c VERBATIM)
add_custom_command(OUTPUT sound_requests.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/sound_requests.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/audio.c"
        "${CMAKE_CURRENT_BINARY_DIR}/sound_requests.c"
    DEPENDS sound_requests.py ../decomp/src/audio.c VERBATIM)
add_custom_command(OUTPUT mixer_ops.cpp
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/mixer_ops.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/audio.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/audio_voice_mixer.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/include/audio.h"
        "${CMAKE_CURRENT_BINARY_DIR}/mixer_ops.cpp"
    DEPENDS mixer_ops.py ../decomp/src/audio.c ../decomp/src/audio_voice_mixer.c ../decomp/include/audio.h VERBATIM)
add_custom_command(OUTPUT voice_pool.cpp
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/voice_pool.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/audio.c"
        "${CMAKE_CURRENT_BINARY_DIR}/voice_pool.cpp"
    DEPENDS voice_pool.py ../decomp/src/audio.c VERBATIM)
add_custom_command(OUTPUT voices.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/voices.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c"
        "${CMAKE_CURRENT_BINARY_DIR}/voices.c"
    DEPENDS voices.py ../decomp/src/race.c VERBATIM)
add_custom_command(OUTPUT turbo.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/turbo.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c"
        "${CMAKE_CURRENT_BINARY_DIR}/turbo.c"
    DEPENDS turbo.py ../decomp/src/race.c VERBATIM)
add_custom_command(OUTPUT transmission.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/transmission.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c"
        "${CMAKE_CURRENT_BINARY_DIR}/transmission.c"
    DEPENDS transmission.py powertrain.py ../decomp/src/race.c VERBATIM)
add_custom_command(OUTPUT remote_motion.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/remote_motion.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/include/race_dynamics_leaves.h"
        "${CMAKE_CURRENT_BINARY_DIR}/remote_motion.c"
    DEPENDS remote_motion.py ../decomp/src/race.c ../decomp/include/race_dynamics_leaves.h VERBATIM)
add_custom_command(OUTPUT network_roster.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/network_roster.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/network.c"
        "${CMAKE_CURRENT_BINARY_DIR}/network_roster.c"
    DEPENDS network_roster.py ../decomp/src/network.c VERBATIM)
add_custom_command(OUTPUT race_packets.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/race_packets.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/include/menu.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/menu.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/platform.c"
        "${CMAKE_CURRENT_BINARY_DIR}/race_packets.c"
    DEPENDS race_packets.py ../decomp/include/menu.h ../decomp/src/menu.c ../decomp/src/platform.c VERBATIM)
add_custom_command(OUTPUT menu_ready.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/menu_ready.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/menu.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/game_state.c"
        "${CMAKE_CURRENT_BINARY_DIR}/menu_ready.c"
    DEPENDS menu_ready.py ../decomp/src/menu.c ../decomp/src/game_state.c VERBATIM)
add_custom_command(OUTPUT lightmap_c.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/lightmap_c.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/math3d.c" "${CMAKE_CURRENT_BINARY_DIR}/lightmap_c.c"
    DEPENDS lightmap_c.py ../decomp/src/math3d.c VERBATIM)
add_custom_command(OUTPUT results_c.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/results_c.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c" "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_results_ui.c"
        "${CMAKE_CURRENT_BINARY_DIR}/results_c.c"
    DEPENDS results_c.py ../decomp/src/race.c ../decomp/src/race_results_ui.c ../decomp/src/race_results_helpers.c VERBATIM)
set_source_files_properties(results_c.c PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/core/src/race")
add_custom_command(OUTPUT finish_hud.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/finish_hud.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_player_hud.c" "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_viewport.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c" "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_state_reset.c"
        "${CMAKE_CURRENT_BINARY_DIR}/finish_hud.c"
    DEPENDS finish_hud.py ../decomp/src/race_player_hud.c ../decomp/src/race_viewport.c
        ../decomp/src/race.c ../decomp/src/race_state_reset.c VERBATIM)
add_custom_command(OUTPUT pos_frames.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/pos_frames.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/pos_animation.c" "${CMAKE_CURRENT_BINARY_DIR}/pos_frames.c"
    DEPENDS pos_frames.py ../decomp/src/pos_animation.c VERBATIM)
add_custom_command(OUTPUT lisa_mips.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/lisa_mips.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/lisa3d.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/lisa_palette_filters.c"
        "${CMAKE_CURRENT_BINARY_DIR}/lisa_mips.c"
    DEPENDS lisa_mips.py ../decomp/src/lisa3d.c ../decomp/src/lisa_palette_filters.c VERBATIM)
add_custom_command(OUTPUT texture_pages.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/texture_pages.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c" "${CMAKE_CURRENT_BINARY_DIR}/texture_pages.c"
    DEPENDS texture_pages.py ../decomp/src/race.c VERBATIM)
add_custom_command(OUTPUT bitmap_hud.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/bitmap_hud.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/menu.c" "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c"
        "${CMAKE_CURRENT_BINARY_DIR}/bitmap_hud.c"
    DEPENDS bitmap_hud.py ../decomp/src/menu.c ../decomp/src/race.c VERBATIM)
add_custom_command(OUTPUT hud_load.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/hud_load.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_hud_load.c" "${CMAKE_CURRENT_BINARY_DIR}/hud_load.c"
    DEPENDS hud_load.py ../decomp/src/race_hud_load.c VERBATIM)
add_custom_command(OUTPUT spatial_query.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/spatial_query.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/menu.c" "${CMAKE_CURRENT_BINARY_DIR}/spatial_query.c"
    DEPENDS spatial_query.py ../decomp/src/menu.c VERBATIM)
add_custom_command(OUTPUT race_settings.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/race_settings.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_teardown.c" "${CMAKE_CURRENT_BINARY_DIR}/race_settings.c"
    DEPENDS race_settings.py ../decomp/src/race_teardown.c VERBATIM)
add_custom_command(OUTPUT standings.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/standings.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c" "${CMAKE_CURRENT_BINARY_DIR}/standings.c"
    DEPENDS standings.py ../decomp/src/race.c VERBATIM)
add_custom_command(OUTPUT race_notices.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/race_notices.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c" "${CMAKE_CURRENT_BINARY_DIR}/race_notices.c"
    DEPENDS race_notices.py ../decomp/src/race.c VERBATIM)
add_custom_command(OUTPUT hud_layout.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/hud_layout.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_scene_init.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_player_hud.c"
        "${CMAKE_CURRENT_BINARY_DIR}/hud_layout.c"
    DEPENDS hud_layout.py ../decomp/src/race.c ../decomp/src/race_scene_init.c ../decomp/src/race_player_hud.c VERBATIM)
add_custom_command(OUTPUT hud_motion.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/hud_motion.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_player_hud.c" "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_results_helpers.c"
        "${CMAKE_CURRENT_BINARY_DIR}/hud_motion.c"
    DEPENDS hud_motion.py ../decomp/src/race_player_hud.c ../decomp/src/race_results_helpers.c VERBATIM)
add_custom_command(OUTPUT pursue_hud.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/pursue_hud.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_player_hud.c" "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c"
        "${CMAKE_CURRENT_BINARY_DIR}/pursue_hud.c"
    DEPENDS pursue_hud.py ../decomp/src/race_player_hud.c ../decomp/src/race.c VERBATIM)
add_custom_command(OUTPUT menu_transition.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/menu_transition.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/menu.c" "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/renderer.c"
        "${CMAKE_CURRENT_BINARY_DIR}/menu_transition.c"
    DEPENDS menu_transition.py ../decomp/src/menu.c ../decomp/src/renderer.c VERBATIM)
add_custom_command(OUTPUT championship.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/championship.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c" "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race_ghost_save.c"
        "${CMAKE_CURRENT_BINARY_DIR}/championship.c"
    DEPENDS championship.py ../decomp/src/race.c ../decomp/src/race_ghost_save.c VERBATIM)
add_custom_command(OUTPUT font_scan.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/font_scan.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/font.c" "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/menu.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/resources.c" "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/platform.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c" "${CMAKE_CURRENT_BINARY_DIR}/font_scan.c"
    DEPENDS font_scan.py ../decomp/src/font.c ../decomp/src/menu.c ../decomp/src/resources.c
        ../decomp/src/platform.c ../decomp/src/race.c VERBATIM)
add_custom_command(OUTPUT menu_records.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/menu_records.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/menu.c" "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c"
        "${CMAKE_CURRENT_BINARY_DIR}/menu_records.c"
    DEPENDS menu_records.py ../decomp/src/menu.c ../decomp/src/race.c VERBATIM)
add_custom_command(OUTPUT wave_c.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/wave_c.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/platform.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/menu.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/race.c"
        "${CMAKE_CURRENT_BINARY_DIR}/wave_c.c"
    DEPENDS wave_c.py ../decomp/src/platform.c ../decomp/src/menu.c ../decomp/src/race.c VERBATIM)
add_custom_command(OUTPUT menu_widgets.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/menu_widgets.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/menu.c" "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/mem.c"
        "${CMAKE_CURRENT_BINARY_DIR}/menu_widgets.c"
    DEPENDS menu_widgets.py ../decomp/src/menu.c ../decomp/src/mem.c VERBATIM)
add_custom_command(OUTPUT surface_ops.cpp
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/surface_ops.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/surface.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/graphics_dispatch.c" "${CMAKE_CURRENT_BINARY_DIR}/surface_ops.cpp"
    DEPENDS surface_ops.py ../decomp/src/surface.c ../decomp/src/graphics_dispatch.c VERBATIM)
add_custom_command(OUTPUT resource_draw.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/resource_draw.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/renderer.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/graphics_dispatch.c" "${CMAKE_CURRENT_BINARY_DIR}/resource_draw.c"
    DEPENDS resource_draw.py ../decomp/src/graphics_sprite.c ../decomp/src/renderer.c ../decomp/src/graphics_dispatch.c VERBATIM)
add_custom_command(OUTPUT resource_projection.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/resource_projection.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/graphics_resources.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/graphics_sine.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/math3d.c" "${CMAKE_CURRENT_BINARY_DIR}/resource_projection.c"
    DEPENDS resource_projection.py resource_queue.py ../decomp/src/graphics_resources.c ../decomp/src/graphics_sine.c ../decomp/src/math3d.c VERBATIM)
add_custom_command(OUTPUT resource_c.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/resource_c.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/graphics_resources.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/graphics_id_list.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/graphics_table_walk.c" "${CMAKE_CURRENT_BINARY_DIR}/resource_c.c"
    DEPENDS resource_c.py ../decomp/src/graphics_resources.c ../decomp/src/graphics_id_list.c ../decomp/src/graphics_table_walk.c VERBATIM)
add_custom_command(OUTPUT cd_transport.c
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/cd_transport.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/audio.c" "${CMAKE_CURRENT_BINARY_DIR}/cd_transport.c"
    DEPENDS cd_transport.py ../decomp/src/audio.c VERBATIM)
add_custom_command(OUTPUT sample_banks.inc
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/sample_banks.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/../decomp/src/audio.c" "${CMAKE_CURRENT_BINARY_DIR}/sample_banks.inc"
    DEPENDS sample_banks.py ../decomp/src/audio.c VERBATIM)
set_source_files_properties(core/src/audio/sample_banks.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}")
add_library(rd_core STATIC
    sample_banks.inc
    cd_transport.c
    mixer_ops.cpp
    voice_pool.cpp
    surface_ops.cpp
    resource_draw.c
    resource_projection.c
    resource_c.c
    menu_widgets.c
    menu_records.c
    core/src/audio/sample_banks.cpp
    menu_transition.c
    hud_motion.c
    pos_frames.c
    lisa_mips.c
    texture_pages.c
    hud_load.c
    bitmap_hud.c
    spatial_query.c
    race_settings.c
    standings.c
    race_notices.c
    hud_layout.c
    finish_hud.c
    pursue_hud.c
    results_c.c
    championship.c
    font_scan.c
    menu_preview.c
    menu_reset.c
    menu_panels.c
    menu_cdp.c
    menu_audio.c
    menu_session.c
    menu_ready.c
    race_packets.c
    network_roster.c
    sound_requests.c
    voices.c
    turbo.c
    transmission.c
    remote_motion.c
    suspension.c
    object_matrix.c
    lisa_scene.c
    lisa_raster.c
    vehicle_pose.c
    menu_script.c
    texture_groups.c
    keyboard.c
    spline_c.c
    obstacle_math.c
    particle_c.c
    weather_c.c
    pause_c.c
    shade_c.c
    viewport_c.c
    chase_camera.c
    race_joystick.c
    race_display.c
    ghost_capture.c
    skid_audio.c
    game_time.c
    ../decomp/src/color.c
    ../decomp/src/random.c
    ../decomp/src/race_torque_builder.c
    ../decomp/src/scalar_math.c
    ../decomp/src/vector_math.c
    core/src/context.cpp
    core/src/input/input.cpp
    core/src/menu/controls.cpp
    core/src/menu/intro.cpp
    core/src/gfx/menu_panel.cpp
    core/src/gfx/transition.cpp
    wave_c.c
    core/src/menu/backdrop.cpp
    core/src/menu/draw.cpp
    core/src/menu/models.cpp
    core/src/menu/settings.cpp
    core/src/race/loading.cpp
    core/src/race/startup.cpp
    core/src/race/road.cpp
    core/src/race/vehicles.cpp
    core/src/race/scene.cpp
    core/src/race/weather.cpp
    core/src/race/checkpoints.cpp
    core/src/race/particles.cpp
    core/src/race/recovery.cpp
    core/src/race/camera.cpp
    core/src/race/hud.cpp
    core/src/race/sound.cpp
    core/src/race/pause.cpp
    core/src/race/results.cpp
    core/src/race/dynamics.cpp
    core/src/race/ai.cpp
    core/src/race/driving.cpp
    core/src/race/network.cpp
    core/src/race/collisions.cpp
    core/src/race/timing.cpp
    core/src/race/ground.cpp
    core/src/race/replay.cpp
    core/src/audio/mixer.cpp
    core/src/engine.cpp
    core/src/foundation/chunk_reader.cpp
    core/src/foundation/log.cpp
    core/src/foundation/memory_pool.cpp
    core/src/foundation/random.cpp
    core/src/foundation/vfs_file.cpp
    core/src/math/lightmap.cpp
    lightmap_c.c
    core/src/math/ext80.cpp
    core/src/math/scalar_math.cpp
    core/src/math/vec3.cpp
    core/src/formats/audio_formats.cpp
    core/src/formats/cdp_video.cpp
    core/src/formats/fonts.cpp
    core/src/formats/images.cpp
    core/src/formats/menu_3d_formats.cpp
    core/src/formats/palette_lut.cpp
    core/src/formats/persistence_formats.cpp
    core/src/formats/track_formats.cpp
    core/src/gfx/color.cpp
    core/src/gfx/lisa/lisa_grid.cpp
    core/src/gfx/lisa/lisa_transform.cpp
    core/src/gfx/lisa/lisa_scene.cpp
    core/src/gfx/lisa/lisa_raster_prim.cpp
    core/src/gfx/lisa/lisa_raster_perspective.cpp
    core/src/gfx/lisa/lisa_raster_tex.cpp
    core/src/gfx/lisa/lisa_textures.cpp
    core/src/gfx/lisa/lisa_camera.cpp
    core/src/gfx/font_system.cpp
    core/src/gfx/renderer_2d.cpp
    core/src/gfx/sprite_atlas.cpp
    core/src/gfx/image_resources.cpp
    core/src/gfx/surface_system.cpp
)
# Keep the VC4.2 compatibility headers out of the C++ standard library and after
# toolchain system headers (so newlib <stdint.h> is not shadowed by decomp/include/stdint.h).
target_include_directories(rd_core PUBLIC core/include)
target_compile_options(rd_core PRIVATE
    "$<$<COMPILE_LANGUAGE:C>:-idirafter;${CMAKE_CURRENT_SOURCE_DIR}/../decomp/include>")
set_source_files_properties(../decomp/src/random.c PROPERTIES COMPILE_DEFINITIONS "Log_Printf=rd_random_range_warning")
set_target_properties(rd_core PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_compile_options(rd_core PUBLIC ${RD_COMMON_FLAGS})

# Match x87_trig.h even when a compiler flag selects a cross target.
include(CheckCXXSourceCompiles)
check_cxx_source_compiles("
    #if !defined(__x86_64__) && !defined(__i386__)
    #error Not an x86 target
    #endif
    int main() { return 0; }
" RD_TARGET_X86)
if(RD_TARGET_X86)
    set(RD_SOFT_EXT80_DEFAULT OFF)
else()
    set(RD_SOFT_EXT80_DEFAULT ON)
endif()
option(RD_SOFT_EXT80 "Use portable software IEEE-754 binary80 extended precision" ${RD_SOFT_EXT80_DEFAULT})
option(RD_ALLOW_NON_X86_NATIVE_DOUBLE "Allow native double on non-x86 targets when RD_SOFT_EXT80=OFF" OFF)
if(NOT RD_TARGET_X86 AND NOT RD_SOFT_EXT80 AND NOT RD_ALLOW_NON_X86_NATIVE_DOUBLE)
    message(FATAL_ERROR "Non-x86 targets require RD_SOFT_EXT80=ON (or -DRD_ALLOW_NON_X86_NATIVE_DOUBLE=ON)")
endif()
option(RD_FORCE_PORTABLE_U128 "Force portable 64-bit U128 math in SoftExt80 even on 64-bit hosts" OFF)
if(RD_FORCE_PORTABLE_U128)
    target_compile_definitions(rd_core PRIVATE RD_FORCE_PORTABLE_U128=1)
endif()
if(RD_SOFT_EXT80)
    target_compile_definitions(rd_core PUBLIC RD_USE_SOFT_EXT80=1)
    if(RD_TARGET_X86)
        # GCC can inline even double-precision fmod as an x87 fprem loop.
        target_compile_options(rd_core PRIVATE -fno-builtin-fmod)
        set(RD_X87_AUDIT "${CMAKE_CURRENT_SOURCE_DIR}/check_no_x87.py")
        set_property(TARGET rd_core APPEND PROPERTY LINK_DEPENDS "${RD_X87_AUDIT}")
        add_custom_command(TARGET rd_core POST_BUILD
            COMMAND Python3::Interpreter "${RD_X87_AUDIT}" "$<TARGET_FILE:rd_core>"
            VERBATIM)
    endif()
    set(RD_EXT80_UNITS
        obstacle_math.c ghost_capture.c hud_motion.c menu_widgets.c object_matrix.c
        lisa_raster.c spline_c.c transmission.c suspension.c chase_camera.c
        hud_layout.c vehicle_pose.c remote_motion.c wave_c.c menu_records.c
        font_scan.c game_time.c menu_preview.c skid_audio.c
    )
    set_source_files_properties(${RD_EXT80_UNITS} PROPERTIES
        LANGUAGE CXX
        COMPILE_OPTIONS "-Wno-write-strings;-Wno-deprecated;-Wno-missing-field-initializers;$<$<CXX_COMPILER_ID:Clang>:-Wno-c++11-narrowing>;$<$<CXX_COMPILER_ID:Clang>:-Wno-c99-extensions>;$<$<CXX_COMPILER_ID:Clang>:-Wno-c11-extensions>;$<$<CXX_COMPILER_ID:GNU>:-Wno-narrowing>;$<$<CXX_COMPILER_ID:GNU>:-D_Static_assert=static_assert>;$<$<CXX_COMPILER_ID:GNU>:-D_Alignas=alignas>;$<$<CXX_COMPILER_ID:GNU>:-D_Thread_local=thread_local>;-idirafter;${CMAKE_CURRENT_SOURCE_DIR}/../decomp/include"
    )
endif()

option(RD_BUILD_CORE_ONLY "Build only the OS-free rd_core static library" ${CMAKE_CROSSCOMPILING})
if(RD_BUILD_CORE_ONLY)
    return()
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(CD_DEPS REQUIRED IMPORTED_TARGET sndfile nlohmann_json)
pkg_check_modules(ASSET_DEPS REQUIRED IMPORTED_TARGET libpng>=1.6 nlohmann_json)
add_library(rd_assets_core STATIC
    assets/src/asset_registry.cpp
    assets/src/asset_exporter.cpp
    assets/src/custom_content.cpp
    assets/src/intro_clip_source.cpp
    assets/src/tfx_patch.cpp
)
target_include_directories(rd_assets_core PUBLIC assets/include)
target_link_libraries(rd_assets_core PUBLIC rd_core PRIVATE PkgConfig::ASSET_DEPS PkgConfig::CD_DEPS)
target_compile_options(rd_assets_core PRIVATE ${RD_COMMON_FLAGS})

add_library(rd_launcher STATIC
    launcher/src/launcher_config.cpp
    launcher/src/validator.cpp
    launcher/src/extractor.cpp
)
target_include_directories(rd_launcher PUBLIC launcher/include)
target_link_libraries(rd_launcher PUBLIC rd_core rd_assets_core PRIVATE PkgConfig::CD_DEPS)
target_compile_options(rd_launcher PRIVATE ${RD_COMMON_FLAGS})

add_library(rd_enhanced STATIC
    enhanced/src/enhanced_config.cpp
    enhanced/src/enhanced_save.cpp
    enhanced/src/enhanced_clock.cpp
    enhanced/src/enhanced_proxies.cpp
    enhanced/src/settings_menu.cpp
    enhanced/src/enhanced_in_game_menu.cpp
    enhanced/src/network_dialog.cpp
    enhanced/src/lut_blend.cpp
    enhanced/src/lisa_projection.cpp
    enhanced/src/interpolation.cpp
    enhanced/src/track_seam_stitcher.cpp
    enhanced/src/track_overlay_vfs.cpp
    enhanced/src/audio_override_vfs.cpp
    enhanced/src/custom_session.cpp
)
target_include_directories(rd_enhanced PUBLIC enhanced/include)
target_link_libraries(rd_enhanced PUBLIC rd_core rd_ui_core PRIVATE PkgConfig::CD_DEPS)
target_compile_options(rd_enhanced PRIVATE ${RD_COMMON_FLAGS})

add_library(rd_ui_core STATIC
    ui/src/clay_context.cpp
    ui/src/focus_manager.cpp
    ui/src/glide_materials.cpp
    ui/src/ignition_menu.cpp
    ui/src/menu_assets.cpp
    ui/src/widgets.cpp
)
target_include_directories(rd_ui_core PUBLIC ui/include)
target_include_directories(rd_ui_core SYSTEM PUBLIC third_party/clay)
target_link_libraries(rd_ui_core PUBLIC rd_core)
target_compile_options(rd_ui_core PRIVATE ${RD_COMMON_FLAGS})

add_library(rd_mod_tools_core STATIC
    mod_tools/src/track_diagnostics.cpp
    mod_tools/src/editable_track.cpp
    mod_tools/src/editor_commands.cpp
    mod_tools/src/track_serializers.cpp
    mod_tools/src/srf_builder.cpp
    mod_tools/src/track_compiler.cpp
    mod_tools/src/track_overlay_store.cpp
    mod_tools/src/spline_track_model.cpp
    mod_tools/src/spline_track_compiler.cpp
    mod_tools/src/geometry_builder.cpp
)
target_include_directories(rd_mod_tools_core PUBLIC mod_tools/include)
target_link_libraries(rd_mod_tools_core PUBLIC rd_core PRIVATE PkgConfig::CD_DEPS)
target_compile_options(rd_mod_tools_core PRIVATE ${RD_COMMON_FLAGS})

add_library(rd_backend_headless STATIC
    backends/headless/cd_audio.cpp
    backends/headless/headless_backend.cpp
    backends/headless/tcp_transport.cpp
)
target_include_directories(rd_backend_headless PUBLIC backends/headless)
target_link_libraries(rd_backend_headless PUBLIC rd_core PRIVATE PkgConfig::CD_DEPS)
target_compile_options(rd_backend_headless PRIVATE ${RD_COMMON_FLAGS})

add_executable(rd_headless
    apps/rd_headless/main.cpp
)
target_link_libraries(rd_headless PRIVATE rd_backend_headless PkgConfig::CD_DEPS)
target_link_options(rd_headless PRIVATE ${RD_LINK_FLAGS})

option(RD_BUILD_SDL3 "Build the native Linux game" OFF)
option(RD_REQUIRE_GL_TESTS "Fail if the GL test context or retail assets are unavailable" OFF)
if(RD_REQUIRE_GL_TESTS AND NOT RD_BUILD_SDL3)
    message(FATAL_ERROR "RD_REQUIRE_GL_TESTS needs RD_BUILD_SDL3=ON")
endif()
if(RD_BUILD_SDL3)
    pkg_check_modules(SDL3 REQUIRED IMPORTED_TARGET sdl3>=3.2)
    pkg_check_modules(FREETYPE2 REQUIRED IMPORTED_TARGET freetype2)
    add_library(rd_backend_sdl3 STATIC backends/sdl3/sdl_backend.cpp)
    target_include_directories(rd_backend_sdl3 PUBLIC backends/sdl3)
    target_link_libraries(rd_backend_sdl3 PUBLIC rd_core PkgConfig::SDL3)
    target_compile_options(rd_backend_sdl3 PRIVATE ${RD_COMMON_FLAGS})
    add_library(rd_ui_gl STATIC
        ui/src/gl_api.cpp
        ui/src/gl_frame_blitter.cpp
        ui/src/gl_horizontal_wipe.cpp
        ui/src/gl_indexed_pipeline.cpp
        ui/src/hd_menu_backdrop.cpp
        ui/src/ignition_menu_renderer.cpp
        ui/src/menu_band_compositor.cpp
        ui/src/procedural_chrome.cpp
        ui/src/menu_sfx_player.cpp
        ui/src/ui_font_atlas.cpp
        ui/src/beveled_font.cpp
        ui/src/clay_gl_renderer.cpp
        ui/src/ui_host.cpp
    )
    target_include_directories(rd_ui_gl PUBLIC ui/include)
    target_link_libraries(rd_ui_gl PUBLIC rd_ui_core rd_assets_core rd_core PkgConfig::SDL3 PRIVATE PkgConfig::FREETYPE2)
    target_compile_options(rd_ui_gl PRIVATE ${RD_COMMON_FLAGS})
    add_library(rd_imgui STATIC
        third_party/imgui/imgui.cpp
        third_party/imgui/imgui_draw.cpp
        third_party/imgui/imgui_tables.cpp
        third_party/imgui/imgui_widgets.cpp
        third_party/imgui/backends/imgui_impl_sdl3.cpp
        third_party/imgui/backends/imgui_impl_opengl3.cpp
    )
    target_include_directories(rd_imgui SYSTEM PUBLIC
        third_party/imgui
        third_party/imgui/backends
    )
    target_link_libraries(rd_imgui PUBLIC PkgConfig::SDL3)
    if(RD_ENABLE_SANITIZERS)
        target_compile_options(rd_imgui PRIVATE -w -fsanitize=address,undefined -fno-omit-frame-pointer -g -O1)
    else()
        target_compile_options(rd_imgui PRIVATE -w -O2 -g)
    endif()
    add_library(rd_launcher_ui STATIC launcher/src/launcher_ui.cpp)
    target_include_directories(rd_launcher_ui PUBLIC launcher/include)
    target_link_libraries(rd_launcher_ui PUBLIC rd_launcher rd_ui_gl rd_backend_headless PkgConfig::SDL3)
    target_compile_options(rd_launcher_ui PRIVATE ${RD_COMMON_FLAGS})
    add_library(rd_enhanced_sdl STATIC
        enhanced/src/gl_artwork_store.cpp
    enhanced/src/gl_texture_page_store.cpp
        enhanced/src/pack_reloader.cpp
        enhanced/src/gl_ui_renderer.cpp
        enhanced/src/gl_race_renderer.cpp
        enhanced/src/hd_in_game_menu_renderer.cpp
        enhanced/src/enhanced_runner.cpp
    )
    target_include_directories(rd_enhanced_sdl PUBLIC enhanced/include PRIVATE apps/racing_dynamite)
    target_link_libraries(rd_enhanced_sdl PUBLIC rd_enhanced rd_assets_core rd_ui_gl rd_backend_headless PkgConfig::SDL3)
    target_compile_options(rd_enhanced_sdl PRIVATE ${RD_COMMON_FLAGS})
    add_executable(racing_dynamite
        apps/racing_dynamite/main.cpp
        apps/racing_dynamite/main_menu.cpp
    )
    target_link_libraries(racing_dynamite PRIVATE rd_backend_headless rd_backend_sdl3 rd_launcher_ui rd_enhanced_sdl rd_enhanced rd_mod_tools)
    target_compile_options(racing_dynamite PRIVATE ${RD_COMMON_FLAGS})
    target_link_options(racing_dynamite PRIVATE ${RD_LINK_FLAGS})

    add_library(rd_mod_tools STATIC
        mod_tools/src/imgui_host.cpp
        mod_tools/src/offscreen_viewport.cpp
        mod_tools/src/mod_tool.cpp
        mod_tools/src/track_inspector_tool.cpp
        mod_tools/src/asset_pack_inspector_tool.cpp
        mod_tools/src/editor_camera.cpp
        mod_tools/src/viewport_picking.cpp
        mod_tools/src/editor_overlay_renderer.cpp
        mod_tools/src/texture_palette_cache.cpp
        mod_tools/src/prop_preview_cache.cpp
        mod_tools/src/editor_help.cpp
        mod_tools/src/spline_editor_ui.cpp
        mod_tools/src/track_editor_session.cpp
    )
    target_include_directories(rd_mod_tools PUBLIC mod_tools/include)
    target_link_libraries(rd_mod_tools PUBLIC rd_mod_tools_core rd_imgui rd_enhanced_sdl rd_ui_gl rd_backend_headless PkgConfig::SDL3)
    target_compile_options(rd_mod_tools PRIVATE ${RD_COMMON_FLAGS})

    add_executable(racing_dynamite_tools
        apps/racing_dynamite_tools/main.cpp
    )
    target_link_libraries(racing_dynamite_tools PRIVATE rd_mod_tools rd_assets_core rd_enhanced_sdl rd_enhanced rd_ui_gl rd_ui_core rd_backend_headless PkgConfig::SDL3 PkgConfig::CD_DEPS PkgConfig::ASSET_DEPS)
    target_compile_options(racing_dynamite_tools PRIVATE ${RD_COMMON_FLAGS})
    target_link_options(racing_dynamite_tools PRIVATE ${RD_LINK_FLAGS})
endif()

enable_testing()
# Test assertions include calls that initialize fixtures. Keep them active
# in optimized builds too. Only test executables are defined below.
add_compile_options(-UNDEBUG)
if(RD_BUILD_SDL3)
    add_executable(rd_sdl_tests tests/test_sdl.cpp)
    target_link_libraries(rd_sdl_tests PRIVATE rd_backend_sdl3 rd_backend_headless)
    target_link_options(rd_sdl_tests PRIVATE ${RD_LINK_FLAGS})
    add_test(NAME rd_sdl_tests COMMAND rd_sdl_tests)
    add_test(NAME rd_sdl_no_device COMMAND rd_sdl_tests --no-device)
    set_tests_properties(rd_sdl_no_device PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_AUDIO_DRIVER=rd_unavailable")
    set_tests_properties(rd_sdl_tests PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_AUDIO_DRIVER=dummy")
    add_executable(rd_enhanced_gl_tests tests/test_enhanced_gl.cpp)
    target_link_libraries(rd_enhanced_gl_tests PRIVATE rd_enhanced_sdl rd_enhanced rd_backend_headless PkgConfig::SDL3 PkgConfig::CD_DEPS)
    target_compile_options(rd_enhanced_gl_tests PRIVATE ${RD_COMMON_FLAGS})
    target_link_options(rd_enhanced_gl_tests PRIVATE ${RD_LINK_FLAGS})
    add_test(NAME rd_enhanced_gl_tests COMMAND rd_enhanced_gl_tests)
    add_executable(rd_ui_gl_tests tests/test_ui_gl.cpp)
    target_link_libraries(rd_ui_gl_tests PRIVATE rd_ui_gl rd_ui_core rd_backend_headless PkgConfig::SDL3 PkgConfig::CD_DEPS)
    target_compile_options(rd_ui_gl_tests PRIVATE ${RD_COMMON_FLAGS})
    target_link_options(rd_ui_gl_tests PRIVATE ${RD_LINK_FLAGS})
    add_test(NAME rd_ui_gl_tests COMMAND rd_ui_gl_tests)
    add_executable(rd_mod_tools_gl_tests tests/test_mod_tools_gl.cpp)
    target_link_libraries(rd_mod_tools_gl_tests PRIVATE rd_mod_tools rd_enhanced_sdl rd_enhanced rd_ui_gl rd_ui_core rd_backend_headless PkgConfig::SDL3 PkgConfig::CD_DEPS)
    target_compile_options(rd_mod_tools_gl_tests PRIVATE ${RD_COMMON_FLAGS})
    target_link_options(rd_mod_tools_gl_tests PRIVATE ${RD_LINK_FLAGS})
    add_test(NAME rd_mod_tools_gl_tests COMMAND rd_mod_tools_gl_tests)

    set(rd_gl_tests rd_enhanced_gl_tests rd_ui_gl_tests rd_mod_tools_gl_tests)
    set_tests_properties(${rd_gl_tests} PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/.."
        LABELS "opengl"
        ENVIRONMENT "SDL_AUDIO_DRIVER=dummy")
    if(NOT RD_REQUIRE_GL_TESTS)
        set_tests_properties(${rd_gl_tests} PROPERTIES SKIP_RETURN_CODE 77)
    endif()
endif()

add_executable(rd_assets_tests tests/test_assets.cpp)
target_link_libraries(rd_assets_tests PRIVATE rd_assets_core rd_backend_headless PkgConfig::ASSET_DEPS PkgConfig::CD_DEPS)
target_compile_options(rd_assets_tests PRIVATE ${RD_COMMON_FLAGS})
target_link_options(rd_assets_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_assets_tests COMMAND rd_assets_tests)
set_tests_properties(rd_assets_tests PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/..")

add_executable(rd_core_tests
    tests/test_core.cpp
)
target_link_libraries(rd_core_tests PRIVATE rd_backend_headless)
target_link_options(rd_core_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_core_tests COMMAND rd_core_tests)

add_executable(rd_ext80_tests
    tests/test_ext80.cpp
)
target_link_libraries(rd_ext80_tests PRIVATE rd_core)
target_link_options(rd_ext80_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_ext80_tests COMMAND rd_ext80_tests)

add_executable(rd_phase4_tests
    tests/test_phase4_formats.cpp
)
target_link_libraries(rd_phase4_tests PRIVATE rd_backend_headless)
target_link_options(rd_phase4_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_phase4_tests COMMAND rd_phase4_tests)

add_executable(rd_phase5_tests
    tests/test_phase5_gfx.cpp
)
target_link_libraries(rd_phase5_tests PRIVATE rd_backend_headless)
target_link_options(rd_phase5_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_phase5_tests COMMAND rd_phase5_tests)

add_executable(rd_phase5b_tests tests/test_phase5b_lisa3d.cpp)
target_link_libraries(rd_phase5b_tests PRIVATE rd_backend_headless)
target_link_options(rd_phase5b_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_phase5b_tests COMMAND rd_phase5b_tests)

add_executable(rd_raster_tests tests/test_phase5b_raster.cpp)
target_link_libraries(rd_raster_tests PRIVATE rd_backend_headless)
target_link_options(rd_raster_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_raster_tests COMMAND rd_raster_tests)

add_executable(rd_audio_tests tests/test_phase6_audio.cpp)
target_link_libraries(rd_audio_tests PRIVATE rd_backend_headless)
target_link_options(rd_audio_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_audio_tests COMMAND rd_audio_tests)

add_executable(rd_input_tests tests/test_phase6_input.cpp)
target_link_libraries(rd_input_tests PRIVATE rd_backend_headless)
target_link_options(rd_input_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_input_tests COMMAND rd_input_tests)

add_executable(rd_road_tests tests/test_phase7_road.cpp)
target_link_libraries(rd_road_tests PRIVATE rd_backend_headless)
target_link_options(rd_road_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_road_tests COMMAND rd_road_tests)

add_executable(rd_vehicle_tests tests/test_phase7_vehicles.cpp)
target_link_libraries(rd_vehicle_tests PRIVATE rd_backend_headless)
target_link_options(rd_vehicle_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_vehicle_tests COMMAND rd_vehicle_tests)

add_executable(rd_scene_tests tests/test_phase7_scene.cpp)
target_link_libraries(rd_scene_tests PRIVATE rd_backend_headless)
target_link_options(rd_scene_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_scene_tests COMMAND rd_scene_tests)

add_executable(rd_ground_tests tests/test_phase7_ground.cpp)
target_link_libraries(rd_ground_tests PRIVATE rd_backend_headless)
target_link_options(rd_ground_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_ground_tests COMMAND rd_ground_tests)

add_executable(rd_timing_tests tests/test_phase7_timing.cpp)
target_link_libraries(rd_timing_tests PRIVATE rd_backend_headless)
target_link_options(rd_timing_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_timing_tests COMMAND rd_timing_tests)

add_executable(rd_camera_tests tests/test_phase7_camera.cpp)
target_link_libraries(rd_camera_tests PRIVATE rd_backend_headless)
target_link_options(rd_camera_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_camera_tests COMMAND rd_camera_tests)

add_executable(rd_dynamics_tests tests/test_phase7_dynamics.cpp)
add_executable(rd_ai_tests tests/test_phase7_ai.cpp)
add_executable(rd_launcher_tests tests/test_launcher.cpp)
add_executable(rd_enhanced_tests tests/test_enhanced.cpp)
add_executable(rd_ui_tests tests/test_ui.cpp)
add_executable(rd_mod_tools_tests tests/test_mod_tools.cpp)
target_link_libraries(rd_dynamics_tests PRIVATE rd_backend_headless)
target_link_libraries(rd_ai_tests PRIVATE rd_backend_headless)
target_link_libraries(rd_launcher_tests PRIVATE rd_launcher rd_enhanced rd_backend_headless PkgConfig::CD_DEPS)
target_link_libraries(rd_enhanced_tests PRIVATE rd_enhanced rd_backend_headless PkgConfig::CD_DEPS)
target_link_libraries(rd_ui_tests PRIVATE rd_ui_core rd_backend_headless)
target_link_libraries(rd_mod_tools_tests PRIVATE rd_mod_tools_core rd_backend_headless PkgConfig::CD_DEPS)
target_compile_options(rd_launcher_tests PRIVATE ${RD_COMMON_FLAGS})
target_compile_options(rd_enhanced_tests PRIVATE ${RD_COMMON_FLAGS})
target_compile_options(rd_ui_tests PRIVATE ${RD_COMMON_FLAGS})
target_compile_options(rd_mod_tools_tests PRIVATE ${RD_COMMON_FLAGS})
target_link_options(rd_dynamics_tests PRIVATE ${RD_LINK_FLAGS})
target_link_options(rd_ai_tests PRIVATE ${RD_LINK_FLAGS})
target_link_options(rd_launcher_tests PRIVATE ${RD_LINK_FLAGS})
target_link_options(rd_enhanced_tests PRIVATE ${RD_LINK_FLAGS})
target_link_options(rd_ui_tests PRIVATE ${RD_LINK_FLAGS})
target_link_options(rd_mod_tools_tests PRIVATE ${RD_LINK_FLAGS})
add_test(NAME rd_dynamics_tests COMMAND rd_dynamics_tests)
add_test(NAME rd_ai_tests COMMAND rd_ai_tests)
add_test(NAME rd_launcher_tests COMMAND rd_launcher_tests)
add_test(NAME rd_enhanced_tests COMMAND rd_enhanced_tests)
add_test(NAME rd_ui_tests COMMAND rd_ui_tests)
add_test(NAME rd_mod_tools_tests COMMAND rd_mod_tools_tests)

set_tests_properties(rd_core_tests rd_phase4_tests rd_phase5_tests rd_phase5b_tests rd_audio_tests rd_input_tests rd_road_tests rd_vehicle_tests rd_scene_tests rd_ground_tests rd_timing_tests rd_camera_tests rd_dynamics_tests rd_ai_tests rd_launcher_tests rd_enhanced_tests rd_ui_tests rd_mod_tools_tests
    PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/..")
