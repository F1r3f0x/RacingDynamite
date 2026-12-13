"""Link complete game owners directly with the pinned default runtime libraries."""
import argparse
import json
import os
from pathlib import Path
import uuid

from build_directinput_imports import resolve_binding as resolve_dinput, validate_library as validate_dinput
from build_directplay_imports import resolve_bindings as resolve_dplay, validate_library as validate_dplay
from matching_build import ROOT, input_hashes, toolchain, windows_path, write_json
from matching_core import Coff, sha
from windows_imports import validate as validate_imports
import import_library_order
import import_thunks
import windows_debug
import link_debug_paths
import keyboard_format
import lisa_command_tables
import lisa_line_tables
from windows_tracking import inside, inventory, load_target, pe_inventory
from windows_zero_fill import validate_bundle as validate_zero_fill
import renderer_state as renderer_storage
import code_order
import lisa_adaptive_frames
import native_fpo_absence
import lisa_shaded_rows
import lisa_initializer_debug
import lisa_perspective_frame
import lisa_perspective_sort_frame
import lisa_scene_packet_frames
import lisa_scene_transform_frames
import lisa_scene_placement
import network_host_frame
import race_road_sequence_frame
import race_load_stage3_frame
import race_mesh_reset_frame
import race_setup_frames
import race_native_assets
import race_particle_frames
import transition_wave_frames
import pos_animation_frames
import menu_background_frames
import graphics_scene_frame
import graphics_fpo_parameters
import joystick_init_frame
import raster_padding
import renderer_fragments
import windows_resources
import windows_stack
from vendor_private_bss import selection_arguments


def validate_build(manifest_path, root=ROOT):
    manifest_path = Path(manifest_path).resolve()
    if not manifest_path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('Expected a matching build manifest')
    manifest = json.loads(manifest_path.read_text())
    if manifest['inputs'] != input_hashes(root):
        raise ValueError('Stale production build inputs')
    if manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes()):
        raise ValueError('Production compiler lock differs')
    expected = {f['source_path'] for f in inventory(root) if f['analysis_stage'] == 'reconstructed'}
    if not expected or None in expected or set(manifest['objects']) != expected:
        raise ValueError('Production link requires every complete reconstructed translation unit')
    from vendor_objects import ABI_CHECK, validate_abi_check
    if (root / ABI_CHECK).is_file():
        validate_abi_check(root, manifest.get('runtime_abi'))
    objects = []
    for source, item in sorted(manifest['objects'].items(), key=lambda pair: (Path(pair[0]).stem.lower(), pair[0])):
        if item['exit_code'] or item['sha256'] is None:
            raise ValueError('Production unit failed compilation: ' + source)
        path = inside(root, item['object'])
        if (not path.resolve().is_relative_to((root / 'build/matching').resolve()) or
                path.suffix != '.obj' or sha(path.read_bytes()) != item['sha256']):
            raise ValueError('Missing, foreign or altered production object: ' + source)
        coff = Coff(path.read_bytes())
        if item.get('producer_kind') == 'vendor_archive':
            raise ValueError('Archive checkpoint objects are not production inputs')
        if not any(s['section'] > 0 and s['type'] & 0x20 for s in coff.symbols.values()):
            raise ValueError('Metadata cannot replace a complete code unit: ' + source)
        objects.append(path)
    if len(set(objects)) != len(objects):
        raise ValueError('Duplicate production object paths')
    return manifest, objects


def support(path, root=ROOT):
    path = Path(path).resolve()
    data = json.loads(path.read_text())
    if data['inputs'] != input_hashes(root):
        raise ValueError('Stale generated support manifest: ' + str(path))
    return path, data


def response_bytes(arguments):
    if (not isinstance(arguments, list) or not arguments or
            any(not isinstance(arg, str) or not arg or any(ch in arg for ch in '\r\n\0"')
                for arg in arguments)):
        raise ValueError('Expected an unambiguous linker argument list')
    return ''.join('"' + arg + '"\n' for arg in arguments).encode(
        'mbcs' if os.name == 'nt' else 'cp1252')


def prepared_arguments(directory, artifact_hashes):
    """Bind the argv actually consumed by the linker to its prepared response."""
    directory = Path(directory).resolve()
    arguments, response = directory / 'arguments.json', directory / 'link.rsp'
    for path in (arguments, response):
        if (not path.is_file() or artifact_hashes.get(str(path)) != sha(path.read_bytes())):
            raise ValueError('Missing or changed prepared linker argument binding: ' + str(path))
    values = json.loads(arguments.read_bytes())
    if response.read_bytes() != response_bytes(values):
        raise ValueError('Prepared linker arguments and response disagree')
    return values


def prepare(manifest_path, directplay, directinput, root=ROOT, zero_fill=None, renderer_state=None, cdp_dispatch=None):
    compiler = toolchain(root)
    manifest_path = Path(manifest_path).resolve()
    manifest, objects = validate_build(manifest_path, root)
    cdp_validation = None
    cdp_path = cdp_bundle = cdp_object = None
    cdp_proofs = []
    if (root / 'tools/cdp_dispatch.py').exists():
        if cdp_dispatch is None:
            raise ValueError('Production linking requires fresh CDP dispatch/state support')
        from cdp_dispatch import validate_bundle as validate_cdp_bundle
        cdp_path, cdp_bundle = support(cdp_dispatch, root)
        validate_cdp_bundle(cdp_path, manifest_path, root)
        cdp_validation = cdp_bundle['validation']
        cdp_object = inside(root, cdp_bundle['object'])
        cdp_proofs = [inside(root, cdp_bundle[key]) for key in ('source_manifest','source_object','source_log')]
    dp_path, dp = support(directplay, root)
    di_path, di = support(directinput, root)
    validate_imports(root)
    recipe = json.loads((root / 'decomp/imports.json').read_text())
    definitions = json.loads((root / 'decomp/matching.json').read_text())['global_symbols']
    target, original = load_target(root)
    if (dp['bindings'] != resolve_dplay(recipe, definitions, original, root) or
            di['binding'] != resolve_dinput(recipe, definitions, original, root)):
        raise ValueError('Generated import bindings differ from authenticated original callers')
    dp_lib, di_lib = inside(root, dp['library']), inside(root, di['library'])
    for path, data in [(dp_lib, dp), (di_lib, di)]:
        if sha(path.read_bytes()) != data['library_sha256']:
            raise ValueError('Generated import library differs')
    validate_dplay(dp_lib.read_bytes(), dp['bindings'])
    validate_dinput(di_lib.read_bytes(), di['binding'])
    if zero_fill is None:
        raise ValueError('Production linking requires fresh shared zero-region support')
    zero_path, zero = support(zero_fill, root)
    validate_zero_fill(zero_path, manifest_path, root)
    zero_object = inside(root, zero['object'])
    zero_proofs = [inside(root, zero[key]) for key in
                   ('source_manifest', 'source_object', 'source_log')]
    if renderer_state is None:
        raise ValueError('Production linking requires fresh initialized renderer-state support')
    renderer_path, renderer = support(renderer_state, root)
    renderer_storage.validate_bundle(renderer_path, manifest_path, root)
    raster_parts = list(renderer_storage.regions_in(renderer))
    raster_objects = [inside(root, proof['object']) for region, proof in raster_parts]
    renderer_proofs = [inside(root, proof[key]) for region, proof in raster_parts
                       for key in ('source_manifest', 'source_object', 'source_log')]
    sdk = {p.name.upper(): p for p in (compiler / 'lib').iterdir() if p.is_file()}
    generated = {'DPLAYX.LIB': dp_lib, 'DINPUT.LIB': di_lib}
    libraries = []
    for descriptor in recipe['descriptors']:
        name = Path(descriptor['dll']).stem.upper() + '.LIB'
        if name in generated:
            libraries.append(generated[name])
        elif name in {'KERNEL32.LIB', 'USER32.LIB', 'GDI32.LIB', 'WINMM.LIB', 'DDRAW.LIB', 'DSOUND.LIB'} and name in sdk:
            libraries.append(sdk[name])
        else:
            raise ValueError('Missing original DLL import library: ' + name)
    directory = root / 'build/production-link' / uuid.uuid4().hex
    directory.mkdir(parents=True)
    exe = directory / 'Ign_win.exe'
    pdb = exe.with_suffix('.pdb')
    image_name = exe.name if os.name == 'nt' else link_debug_paths.IMAGE_NAME
    pdb_name = pdb.name if os.name == 'nt' else link_debug_paths.PDB_NAME
    args = [*selection_arguments(root), '/NOLOGO', '/SUBSYSTEM:WINDOWS', '/ENTRY:WinMainCRTStartup', '/MACHINE:I386',
            '/OPT:NOREF', '/OUT:' + image_name, '/MAP:link.map']
    args += windows_debug.DEBUG_OPTIONS + ['/PDB:' + pdb_name]
    args.append('/MERGE:.CRT=.data')
    args.extend('/MERGE:' + source + '=' + destination
                for source, destination in code_order.SECTION_MERGES.items())
    args += zero['validation']['required_linker_arguments']
    resource_obj, resource_artifacts = windows_resources.build(root, original, directory / 'resources')
    stack_obj, stack_artifacts = windows_stack.build(root, original)
    hub_object = inside(root, manifest['objects'][lisa_command_tables.BODY]['object'])
    raster_commands, command_artifacts = lisa_command_tables.compile_tables(root, original, hub_object)
    line_artifacts = lisa_line_tables.build(root)
    metadata_objects = [line_artifacts[-1], raster_commands, zero_object, *raster_objects, resource_obj, stack_obj]
    if cdp_object is not None:
        metadata_objects.append(cdp_object)
    order_recipe = code_order.authenticate(root)
    raster_object, raster_payloads, raster_proofs = raster_padding.build(root, original, order_recipe, directory)
    metadata_objects.append(raster_object)
    fragment_bundle = renderer_fragments.build(root)
    fragments = renderer_fragments.validate_bundle(fragment_bundle, root)
    metadata_objects.append(inside(root, fragments['object']))
    fragment_regions = [dict(r) for r in renderer_fragments.REGIONS]
    fragment_proofs = [fragment_bundle, *(inside(root, p) for p in fragments['artifacts'])]
    env = os.environ.copy()
    for key in ('LINK', '_LINK_', '_LIB_', 'LIBPATH'):
        env.pop(key, None)
    env.update(WINEDEBUG='-all', WINEPREFIX=os.environ.get('IGNITION_MATCH_WINEPREFIX', str(root.parent / 'runtime/wine-msvc420')),
               LIB=windows_path(compiler / 'lib'))
    ordered_library, import_args, import_slots, import_proofs = import_library_order.build(
        compiler, libraries, recipe, dp['bindings'], directory, env)
    thunks = import_thunks.authenticate(original, import_slots, definitions)
    keyboard_region = keyboard_format.order_region(original, definitions)
    input_obj = inside(root, manifest['objects']['decomp/src/input.c']['object'])
    ordered_input = directory / 'input.obj'
    keyboard_format.orderable_object(input_obj, ordered_input)
    threaded_lisa = directory / 'lisa3d.obj'
    threaded_lisa.write_bytes(lisa_command_tables.bind_packet_loop(hub_object.read_bytes()))
    link_objects = {hub_object: threaded_lisa, input_obj: ordered_input}
    order_path, order_validation = None, None
    if code_order.active(root):
        order_path, order_validation = code_order.emit(
            root, manifest_path, directory, thunks,
            [keyboard_region, *(row for row, _ in raster_payloads), *fragment_regions])
        args += ['/ORDER:@' + windows_path(order_path)]
        framed_lisa = lisa_perspective_frame.bind_frame(
            threaded_lisa.read_bytes(), order_validation['perspective_gradient_frame'])
        framed_lisa = lisa_perspective_sort_frame.bind_frame(
            framed_lisa, order_validation['perspective_sort_frame'])
        framed_lisa = lisa_adaptive_frames.bind_frames(
            framed_lisa, order_validation['adaptive_polygon_frames'])
        framed_lisa = lisa_scene_packet_frames.bind_frames(
            framed_lisa, order_validation['scene_packet_frames'])
        framed_lisa = lisa_scene_transform_frames.bind_frames(
            framed_lisa, order_validation['scene_transform_frames'])
        framed_lisa = lisa_shaded_rows.discard_compiler_fpo(framed_lisa, original)
        if lisa_initializer_debug.active(root):
            framed_lisa = lisa_initializer_debug.bind_fpo_records(framed_lisa, original, root)
        threaded_lisa.write_bytes(framed_lisa)
        road_obj = inside(root, manifest['objects'][race_road_sequence_frame.SOURCE]['object'])
        framed_road = directory / road_obj.name
        framed_road.write_bytes(race_road_sequence_frame.bind_frame(
            road_obj.read_bytes(), order_validation['road_sequence_frame']))
        link_objects[road_obj] = framed_road
        race_obj = inside(root, manifest['objects'][transition_wave_frames.RACE_SOURCE]['object'])
        framed_race = directory / race_obj.name
        framed_race.write_bytes(transition_wave_frames.bind_race_frames(
            race_load_stage3_frame.bind_frame(race_obj.read_bytes(), order_validation['race_load_stage3_frame']),
            order_validation['race_frames']))
        link_objects[race_obj] = framed_race
        mesh_obj = inside(root, manifest['objects'][race_mesh_reset_frame.SOURCE]['object'])
        framed_mesh = directory / mesh_obj.name
        framed_mesh.write_bytes(race_mesh_reset_frame.bind_frame(
            mesh_obj.read_bytes(), order_validation['race_mesh_reset_frame']))
        link_objects[mesh_obj] = framed_mesh
        platform_obj = inside(root, manifest['objects'][network_host_frame.SOURCE]['object'])
        framed_platform = directory / platform_obj.name
        framed_platform.write_bytes(network_host_frame.bind_frame(
            platform_obj.read_bytes(), order_validation['network_host_frame']))
        link_objects[platform_obj] = framed_platform
        menu_obj = inside(root, manifest['objects'][menu_background_frames.SOURCE]['object'])
        framed_menu = directory / menu_obj.name
        framed_menu.write_bytes(menu_background_frames.bind_frames(
            menu_obj.read_bytes(), order_validation['menu_background_frames']))
        link_objects[menu_obj] = framed_menu
        graphics_obj = inside(root, manifest['objects'][graphics_scene_frame.SOURCE]['object'])
        framed_graphics = directory / graphics_obj.name
        framed_graphics.write_bytes(graphics_scene_frame.bind_frames(
            graphics_obj.read_bytes(), order_validation['graphics_scene_frame']))
        if graphics_fpo_parameters.active(root):
            framed_graphics.write_bytes(graphics_fpo_parameters.bind_parameter_records(
                framed_graphics.read_bytes(), original, root))
        link_objects[graphics_obj] = framed_graphics
        pos_obj = inside(root, manifest['objects'][pos_animation_frames.SOURCE]['object'])
        framed_pos = directory / pos_obj.name
        framed_pos.write_bytes(pos_animation_frames.bind_frames(
            pos_obj.read_bytes(), order_validation['pos_animation_frames']))
        link_objects[pos_obj] = framed_pos
        joystick_obj = inside(root, manifest['objects'][joystick_init_frame.SOURCE]['object'])
        framed_joystick = directory / joystick_obj.name
        framed_joystick.write_bytes(joystick_init_frame.bind_frame(
            joystick_obj.read_bytes(), order_validation['joystick_init_frame']))
        link_objects[joystick_obj] = framed_joystick
        for setup_source in sorted(race_setup_frames.SOURCES):
            setup_obj = inside(root, manifest['objects'][setup_source]['object'])
            framed_setup = directory / setup_obj.name
            setup_frames = {name: order_validation['race_setup_frames'][name]
                            for name, routine in race_setup_frames.REGIONS.items()
                            if routine.source == setup_source}
            framed_setup.write_bytes(race_setup_frames.bind_frames(
                setup_obj.read_bytes(), setup_source, setup_frames))
            link_objects[setup_obj] = framed_setup
        for asset_source in sorted(race_native_assets.SOURCES):
            asset_obj = inside(root, manifest['objects'][asset_source]['object'])
            framed_asset = directory / asset_obj.name
            fields = {name: order_validation['native_asset_frames'][name]
                      for name, routine in race_native_assets.REGIONS.items() if routine.source == asset_source}
            framed_asset.write_bytes(race_native_assets.bind_frames(
                link_objects.get(asset_obj, asset_obj).read_bytes(), asset_source, fields))
            link_objects[asset_obj] = framed_asset
        framed_race.write_bytes(race_particle_frames.bind_frames(
            link_objects.get(race_obj, race_obj).read_bytes(), order_validation['native_particle_frames']))
        link_objects[race_obj] = framed_race
        _, sections = pe_inventory(original)
        layout = code_order.raster_alignment(order_recipe,
                                             next(s for s in sections if s['name'] == 'code'))
        alignment_changes = {}
        for source, entries in layout.items():
            obj = inside(root, manifest['objects'][source]['object'])
            aligned, changes = code_order.align_raster_object(link_objects.get(obj, obj).read_bytes(), entries)
            if changes:
                local = directory / obj.name
                local.write_bytes(aligned)
                link_objects[obj] = local
                alignment_changes.update(changes)
        from verify_matching import address_correspondences
        scene_addresses = address_correspondences(root, target, inventory(root), definitions)
        scene_alignment_changes = {}
        for source in sorted(lisa_scene_placement.SOURCES):
            obj = inside(root, manifest['objects'][source]['object'])
            raw = link_objects.get(obj, obj).read_bytes()
            aligned, changes = lisa_scene_placement.align_object(
                raw, source, order_validation['scene_alignment_groups'], original, scene_addresses)
            if changes:
                local = directory / obj.name
                local.write_bytes(aligned)
                link_objects[obj] = local
                scene_alignment_changes.update(changes)
        if scene_alignment_changes != order_validation['scene_alignment_rewrites']:
            raise ValueError('Linked LISA text alignment edits differ from the complete object check')
        if alignment_changes != order_validation['raster_alignment_rewrites']:
            raise ValueError('Linked raster alignment edits differ from the complete object check')
    if native_fpo_absence.active(root):
        projected_directory = directory / 'native-fpo-absence'
        projected_directory.mkdir()
        for source in sorted({r['source'] for r in native_fpo_absence.recipe(root)['entries']}):
            obj = inside(root, manifest['objects'][source]['object'])
            raw = link_objects.get(obj, obj).read_bytes()
            projected, _ = native_fpo_absence.project(raw, original, source, root)
            local = projected_directory / obj.name
            local.write_bytes(projected)
            link_objects[obj] = local
    args.extend(import_args)
    link_inputs = [link_objects.get(obj, obj) for obj in objects] + metadata_objects + [ordered_library]
    args += [windows_path(p) for p in link_inputs]
    from vendor_runtime import default_libraries
    runtime_libraries = default_libraries([p for p in link_inputs if p.suffix.lower() == '.obj'], compiler, root)
    # Keep primary argument spellings local; the semantic reserved-field
    # producer below also handles LINK's uninitialized MISC bytes.
    if len({obj.name.lower() for obj in metadata_objects}) != len(metadata_objects):
        raise ValueError('Duplicate production metadata object basename')
    local_metadata = {}
    for obj in metadata_objects:
        local = directory / obj.name
        if obj != local:
            if local.exists():
                raise ValueError('Production metadata name already in use: ' + obj.name)
            local.write_bytes(obj.read_bytes())
        if sha(local.read_bytes()) != sha(obj.read_bytes()):
            raise ValueError('Local production metadata object differs')
        local_metadata[windows_path(obj)] = local
    response_args = [local_metadata[arg].name if arg in local_metadata else arg for arg in args]
    # The archival members are identical. LINK's MISC record depends on the argument spelling.
    response_args[response_args.index(windows_path(ordered_library))] = ordered_library.name
    if order_path is not None:
        absolute_order = '/ORDER:@' + windows_path(order_path)
        # LINK's MISC reserved bytes depend on the primary argument spelling.
        # The companion runs elsewhere and keeps the absolute argument in args.
        response_args[response_args.index(absolute_order)] = '/ORDER:@' + order_path.name
    arguments = directory / 'arguments.json'
    write_json(arguments, response_args)
    inputs = {str(p): sha(p.read_bytes()) for p in link_inputs + list(link_objects) + libraries + import_proofs + resource_artifacts + stack_artifacts + command_artifacts + line_artifacts + list(raster_proofs) + fragment_proofs +
              [manifest_path, dp_path, di_path, zero_path, renderer_path] + ([cdp_path] if cdp_path is not None else []) + zero_proofs + renderer_proofs + cdp_proofs}
    inputs.update({row['path']: row['sha256'] for row in runtime_libraries})
    if order_path is not None:
        inputs[str(order_path)] = sha(order_path.read_bytes())
        inputs[str(root / code_order.RECIPE)] = sha((root / code_order.RECIPE).read_bytes())
    response = directory / 'link.rsp'
    response.write_bytes(response_bytes(response_args))
    inputs[str(arguments)] = sha(arguments.read_bytes())
    inputs[str(response)] = sha(response.read_bytes())
    inputs.update({str(obj): sha(obj.read_bytes()) for obj in local_metadata.values()})
    report = dict(schema_version=1, state='prepared_vendor_link',
                  manifest=str(manifest_path), inputs=manifest['inputs'], artifact_hashes=inputs,
                  renderer_state_manifest=str(renderer_path), import_slots=import_slots,
                  renderer_fragment_manifest=str(fragment_bundle),
                  code_order=order_validation,
                  raster_padding=[dict(region=row, payload_hex=data.hex()) for row, data in raster_payloads],
                  original_instruction_bytes_used=False, image_equality_certified=False)
    if manifest['inputs'] != input_hashes(root):
        raise ValueError('Production inputs changed during preparation')
    write_json(directory / 'inputs.json', report)
    return directory / 'inputs.json'


def link(manifest_path, directplay, directinput, root=ROOT, zero_fill=None,
         renderer_state=None, cdp_dispatch=None):
    prepared = prepare(manifest_path, directplay, directinput, root,
        zero_fill, renderer_state, cdp_dispatch)
    from vendor_runtime import link_vendor
    result = link_vendor(prepared, root)
    print('Production link report:', result)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', required=True, type=Path)
    parser.add_argument('--directplay', required=True, type=Path)
    parser.add_argument('--directinput', required=True, type=Path)
    parser.add_argument('--zero-fill', required=True, type=Path)
    parser.add_argument('--renderer-state', required=True, type=Path)
    parser.add_argument('--cdp-dispatch', type=Path)
    args = parser.parse_args()
    result = link(args.manifest, args.directplay, args.directinput, zero_fill=args.zero_fill,
                  renderer_state=args.renderer_state, cdp_dispatch=args.cdp_dispatch)
    return 0 if json.loads(result.read_text())['state'] in ('linked_vendor_unverified',) else 1


if __name__ == '__main__':
    raise SystemExit(main())
