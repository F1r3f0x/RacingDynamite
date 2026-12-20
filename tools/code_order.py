"""Authenticated COMDAT order and relative raster placement for pinned LINK4.20."""
import argparse
import json
from pathlib import Path
import re
import struct
from collections import Counter

import pefile
from import_thunks import merged_regions

from linked_code import function_symbols, read_map
from matching_build import ROOT, input_hashes
from matching_core import Coff, sha
import lisa_cull_numeric
import lisa_adaptive_frames
import lisa_shaded_rows
import lisa_initializer_debug
import native_fpo_absence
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
from shared_code_suffix import function_parts
from windows_code_ranges import fingerprint, RANGE_HASH
from windows_tracking import inside, inventory, load_target, pe_inventory

RECIPE = 'decomp/code_order.json'
TOOL = 'tools/code_order.py'

# Keep code COMDATs distinct at compile time. LINK merges them into writable
# initialized-data destinations, including the original raster section.
SECTION_MERGES = {'.raster': 'code', '.MHEAD': '.data', '.RTEXT': '.data', '.cdp': '.data'}


def raster_section(image):
    names = [s.Name.rstrip(b'\0') for s in image.sections]
    if names.count(b'code') != 1:
        raise ValueError('Expected one raster code section')
    i = names.index(b'code')
    section = image.sections[i]
    if names[i-1:i+2] != [b'STACK', b'code', b'.rsrc'] or section.Characteristics != 0xc0000040:
        raise ValueError('Raster code section order or characteristics differ')
    return section


def linker_name(symbol):
    # Observed LINK4.20 C /ORDER dialect adds one underscore, including @N names.
    if not isinstance(symbol, str) or not re.fullmatch(r'_[A-Za-z_]\w*(?:@[0-9]+)?', symbol, flags=re.ASCII):
        raise ValueError('Unsupported C code-order symbol')
    return symbol[1:]


def shape(recipe):
    if (not isinstance(recipe, dict) or
            set(recipe) != {'schema_version', 'target_sha256', 'evidence', 'regions'} or
            type(recipe['schema_version']) is not int or recipe['schema_version'] != 1 or
            not isinstance(recipe['target_sha256'], str) or
            not re.fullmatch(r'[0-9a-f]{64}', recipe['target_sha256'])):
        raise ValueError('Unsupported code-order recipe')
    if not isinstance(recipe['evidence'], str) or not recipe['evidence']:
        raise ValueError('Missing code-order evidence')
    if not isinstance(recipe['regions'], list) or not recipe['regions']:
        raise ValueError('Missing complete code-order regions')
    seen, previous_end = set(), -1
    for row in recipe['regions']:
        if not isinstance(row, dict) or set(row) != {'source', 'symbol', 'rva', 'byte_size'}:
            raise ValueError('Incomplete code-order region')
        source = row['source']
        if (not isinstance(source, str) or not (source.startswith('decomp/src/') and Path(source).suffix in ('.c', '.cpp')) or
                '\\' in source or any(p in ('', '.', '..') for p in source.split('/'))):
            raise ValueError('Invalid complete code-order source')
        linker_name(row['symbol'])
        key = (source, row['symbol'])
        if key in seen:
            raise ValueError('Duplicate code-order region')
        seen.add(key)
        a, n = row['rva'], row['byte_size']
        if (type(a) is not int or type(n) is not int or a < 0 or n <= 0 or
                a + n > 0x100000000 or a < previous_end):
            raise ValueError('Code-order regions must be ordered and nonoverlapping')
        previous_end = a + n
    if len({r['symbol'] for r in recipe['regions']}) != len(seen):
        raise ValueError('Ambiguous cross-owner code-order symbol')
    return recipe


def collect(functions, config, raw, sections):
    """Only existing authenticated whole-region mappings establish original order."""
    result = []
    seen = set()
    for fn in functions:
        if fn['analysis_stage'] != 'reconstructed':
            continue
        digest = fingerprint(raw, sections, fn['rva'], fn['code_ranges'],
                             explicit=fn['routine_hash_format'] == RANGE_HASH,
                             allow_nonexecutable=True)
        if digest != fn['routine_sha256']:
            raise ValueError('Original code-order fingerprint differs')
        for symbol, region, shared in function_parts(fn, functions, config):
            if shared:
                continue  # Emitted once by its independently authenticated owner.
            key = (fn['source_path'], symbol)
            if key in seen:
                raise ValueError('Ambiguous original code-order mapping')
            seen.add(key)
            result.append(dict(source=fn['source_path'], symbol=symbol, **region))
    return sorted(result, key=lambda r: r['rva'])


def authenticate(root=ROOT):
    if not (root / TOOL).is_file():
        raise ValueError('Missing code-order checker')
    recipe = shape(json.loads((root / RECIPE).read_text()))
    if not inside(root, recipe['evidence']).is_file():
        raise ValueError('Missing authenticated code-order evidence')
    target, raw = load_target(root)
    if sha(raw) != recipe['target_sha256']:
        raise ValueError('Code-order target differs')
    _, sections = pe_inventory(raw)
    config = json.loads((root / 'decomp/matching.json').read_text())
    expected = collect(inventory(root), config, raw, sections)
    if recipe['regions'] != expected:
        raise ValueError('Code order must cover every current authenticated source region')
    return recipe


def text(recipe):
    shape(recipe)
    return ('\n'.join(linker_name(r['symbol']) for r in recipe['regions']) + '\n').encode('ascii')


def region_section_names(recipe, sections):
    names = {}
    for row in recipe['regions']:
        start, end = row['rva'], row['rva'] + row['byte_size']
        owners = [s['name'] for s in sections if s['rva'] <= start and
                  end <= s['rva'] + min(s['virtual_size'], s['raw_size'])]
        if len(owners) != 1:
            raise ValueError('Original function lacks one file-backed section: ' + row['symbol'])
        names[row['symbol']] = owners[0]
    return names


def raster_alignment(recipe, section):
    """Derive the dense and 16-byte entry boundaries from complete original extents."""
    start = section['rva']
    end = start + section['virtual_size']
    previous_end = start
    owners = {}
    for row in recipe['regions']:
        rva = row['rva']
        if not start <= rva < end:
            continue
        if rva not in (previous_end, (previous_end + 15) & ~15):
            raise ValueError('Unsupported original raster alignment: ' + row['symbol'])
        owners.setdefault(row['source'], {})[row['symbol']] = (
            row['byte_size'], rva - start)
        previous_end = rva + row['byte_size']
    if not owners or previous_end != end or section['virtual_size'] > section['raw_size']:
        raise ValueError('Incomplete original raster section coverage')
    return owners


def align_raster_object(raw, entries):
    """Use dense COMDATs so LINK leaves all inter-entry spacing to explicit padding."""
    coff = Coff(raw)
    sections = {s['name']: s['section'] for s in function_symbols(coff)}
    result = bytearray(raw)
    changes = {}
    for name, (size, offset) in entries.items():
        body, _ = coff.function(name)
        index = sections[name] - 1
        header = 20 + 40 * index
        flags = coff.sections[index]['flags']
        current = {1: 1, 5: 16}.get((flags >> 20) & 15)
        if len(body) != size or raw[header:header + 8] != b'.raster\0' or current is None:
            raise ValueError('Unexpected raster COMDAT extent, section or alignment: ' + name)
        if current != 1:
            flags = (flags & ~0x00f00000) | 0x00100000
            struct.pack_into('<I', result, header + 36, flags)
            changes[name] = dict(original_offset=offset, compiler_alignment=current,
                                 linker_alignment=1)
    return bytes(result), changes


def compiled(recipe, manifest, root=ROOT):
    shape(recipe)
    if manifest['inputs'] != input_hashes(root):
        raise ValueError('Stale code-order compiler inputs')
    if manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes()):
        raise ValueError('Code-order compiler lock differs')
    expected = {(r['source'], r['symbol']) for r in recipe['regions']}
    setup_active = race_setup_frames.require_scope(manifest['objects'], expected)
    if set(manifest['objects']) != {s for s, _ in expected}:
        raise ValueError('Code order requires every complete source owner')
    target, original = load_target(root)
    _, sections = pe_inventory(original)
    section_names = region_section_names(recipe, sections)
    raster = next((s for s in sections if s['name'] == 'code'), None)
    raster_owners = raster_alignment(recipe, raster) if raster else {}
    raster_changes = {}
    scene_groups = (lisa_scene_placement.original_groups(recipe, original)
                    if lisa_adaptive_frames.SOURCE in manifest['objects'] else [])
    scene_changes = {}
    perspective_frame = None
    perspective_sort_frame = None
    adaptive_frames = None
    shaded_rows = None
    scene_packet_frames = None
    scene_transform_frames = None
    host_frame = None
    road_frame = None
    initializer_debug = None
    race_frames = None
    stage3_frame = None
    stage3_format = None
    mesh_reset_frame = None
    menu_frames = None
    graphics_frame = None
    graphics_parameters = None
    joystick_frame = None
    pos_frames = None
    asset_frames = {}
    asset_text = {}
    asset_private = None
    assets_active = race_native_assets.require_scope(manifest['objects'], expected)
    particle_frames = None
    particles_active = race_particle_frames.require_scope(manifest['objects'], expected)
    setup_frames = {}
    weather_text = None
    addresses = None
    actual, size = set(), 0
    paths = set()
    for source, item in manifest['objects'].items():
        if item['exit_code'] or item['sha256'] is None:
            raise ValueError('Code-order source unit does not compile: ' + source)
        path = inside(root, item['object'])
        if (not path.resolve().is_relative_to((root / 'build/matching').resolve()) or
                path in paths or path.suffix != '.obj'):
            raise ValueError('Foreign or duplicate code-order object')
        paths.add(path)
        raw = path.read_bytes()
        if sha(raw) != item['sha256']:
            raise ValueError('Altered code-order source object')
        if item.get('producer_kind') == 'vendor_archive':
            raise ValueError('Archive code cannot be a reconstructed source owner')
        if source in raster_owners:
            _, changes = align_raster_object(raw, raster_owners[source])
            raster_changes.update(changes)
        coff = Coff(raw)
        if (source, '_Lisa_CollectOrthographicVisibleObjects') in expected:
            lisa_cull_numeric.verify_object(coff)
        if addresses is None and source in (*lisa_scene_placement.SOURCES, network_host_frame.SOURCE,
                                            menu_background_frames.SOURCE, race_road_sequence_frame.SOURCE,
                                            graphics_scene_frame.SOURCE, transition_wave_frames.RACE_SOURCE,
                                            pos_animation_frames.SOURCE, joystick_init_frame.SOURCE,
                                            race_load_stage3_frame.FORMAT_SOURCE, race_mesh_reset_frame.SOURCE,
                                            *race_setup_frames.SOURCES, *race_native_assets.SOURCES):
            from verify_matching import address_correspondences
            config = json.loads((root / 'decomp/matching.json').read_text())
            addresses = address_correspondences(root, target, inventory(root), config['global_symbols'])
        if scene_groups and source in lisa_scene_placement.SOURCES:
            _, changes = lisa_scene_placement.align_object(raw, source, scene_groups, original, addresses)
            scene_changes.update(changes)
        if source == lisa_adaptive_frames.SOURCE:
            frame_symbols = {lisa_perspective_frame.SYMBOL, lisa_perspective_sort_frame.SYMBOL, lisa_shaded_rows.SYMBOL, *lisa_adaptive_frames.EMITTERS,
                             *lisa_scene_packet_frames.REGIONS, *lisa_scene_transform_frames.REGIONS}
            if lisa_initializer_debug.active(root):
                frame_symbols.update(lisa_initializer_debug.REGIONS)
            if any((source, symbol) not in expected for symbol in frame_symbols):
                raise ValueError('Code order lacks a LISA frame owner')
            perspective_frame = lisa_perspective_frame.verify_object(coff, original, addresses)
            perspective_sort_frame = lisa_perspective_sort_frame.verify_object(coff, original, addresses)
            adaptive_frames = lisa_adaptive_frames.verify_object(coff, original, addresses)
            shaded_rows = lisa_shaded_rows.verify_object(coff, original, addresses)
            if lisa_initializer_debug.active(root):
                initializer_debug = lisa_initializer_debug.verify_object(coff, original, addresses, root)
            scene_packet_frames = lisa_scene_packet_frames.verify_object(coff, original, addresses)
            scene_transform_frames = lisa_scene_transform_frames.verify_object(coff, original, addresses)
        if source == race_road_sequence_frame.SOURCE:
            if (source, race_road_sequence_frame.SYMBOL) not in expected:
                raise ValueError('Code order lacks the road-sequence frame owner')
            road_frame = race_road_sequence_frame.verify_object(coff, original, addresses)
        if source == transition_wave_frames.RACE_SOURCE:
            if any((source, symbol) not in expected for symbol in transition_wave_frames.RACE_REGIONS):
                raise ValueError('Code order lacks a manual race frame owner')
            race_frames = transition_wave_frames.verify_race_object(coff, original, addresses)
            if (source, race_load_stage3_frame.SYMBOL) not in expected:
                raise ValueError('Code order lacks the Stage 3 resource-loader frame')
            stage3_frame = race_load_stage3_frame.verify_object(coff, original, addresses)
        if (race_load_stage3_frame.SOURCE, race_load_stage3_frame.SYMBOL) in expected:
            if any(s['name'] == race_load_stage3_frame.POOLED_FORMAT and s['section'] > 0
                   for s in coff.symbols.values()):
                raise ValueError('Retired pooled Stage 3 format duplicates writable backing')
            if source == race_load_stage3_frame.FORMAT_SOURCE:
                stage3_format = race_load_stage3_frame.verify_format_owner(coff, original, addresses)
            elif any(s['name'] == race_load_stage3_frame.FORMAT_SYMBOL and s['section'] > 0
                     for s in coff.symbols.values()):
                raise ValueError('Foreign Stage 3 format source owner')
        if source == race_mesh_reset_frame.SOURCE:
            if (source, race_mesh_reset_frame.SYMBOL) not in expected:
                raise ValueError("Code order lacks the mesh replacement frame owner")
            mesh_reset_frame = race_mesh_reset_frame.verify_object(coff, original, addresses)
        if source == network_host_frame.SOURCE:
            if (source, network_host_frame.SYMBOL) not in expected:
                raise ValueError('Code order lacks the platform host-event frame owner')
            host_frame = network_host_frame.verify_object(coff, original, addresses)
        if source == menu_background_frames.SOURCE:
            if any((source, symbol) not in expected for symbol in menu_background_frames.REGIONS):
                raise ValueError('Code order lacks a menu frame owner')
            menu_frames = menu_background_frames.verify_object(coff, original, addresses)
        if source == graphics_scene_frame.SOURCE:
            if any((source, symbol) not in expected for symbol in graphics_scene_frame.REGIONS):
                raise ValueError('Code order lacks a graphics resource frame owner')
            graphics_frame = graphics_scene_frame.verify_object(coff, original, addresses)
            if graphics_fpo_parameters.active(root):
                if any((source, symbol) not in expected for symbol in graphics_fpo_parameters.REGIONS):
                    raise ValueError('Code order lacks a graphics FPO parameter owner')
                graphics_parameters = graphics_fpo_parameters.verify_object(coff, original, addresses, root)
        if source == pos_animation_frames.SOURCE:
            if any((source, symbol) not in expected for symbol in pos_animation_frames.REGIONS):
                raise ValueError('Code order lacks a POS animation frame owner')
            pos_frames = pos_animation_frames.verify_object(coff, original, addresses)
        if source == joystick_init_frame.SOURCE:
            if (source, joystick_init_frame.SYMBOL) not in expected:
                raise ValueError('Code order lacks the joystick initializer owner')
            joystick_frame = joystick_init_frame.verify_object(coff, original, addresses)
        if setup_active:
            race_setup_frames.check_text_duplicates(coff, source)
            if source in race_setup_frames.SOURCES:
                setup_frames.update(race_setup_frames.verify_source(coff, source, original, addresses))
            if source == race_setup_frames.TEXT_SOURCE:
                weather_text = race_setup_frames.verify_text_owner(coff, original, addresses)
        if assets_active:
            race_native_assets.check_text_duplicates(coff, source)
            if source in race_native_assets.SOURCES:
                asset_frames.update(race_native_assets.verify_source(coff, source, original, addresses))
                asset_text.update(race_native_assets.verify_text_owner(coff, source, original, addresses))
            if source == race_native_assets.REGIONS[race_native_assets.POINT].source:
                asset_private = race_native_assets.verify_private_aliases(coff, original, addresses)
        if particles_active and source == race_particle_frames.SOURCE:
            particle_frames = race_particle_frames.verify_source(coff, original, addresses)
        for symbol in function_symbols(coff):
            key = (source, symbol['name'])
            if key in actual:
                raise ValueError('Ambiguous compiled code-order owner')
            actual.add(key)
            header = 20 + 40 * (symbol['section'] - 1)
            section_name = raw[header:header+8].rstrip(b'\0').decode('ascii')
            destination = SECTION_MERGES.get(section_name, section_name)
            if key in expected and destination != section_names[symbol['name']]:
                raise ValueError('Compiled function is in the wrong section: ' + symbol['name'])
            body, refs = coff.function(symbol['name'])
            lisa_shaded_rows.verify_call_owner(source, symbol['name'], refs)
            size += len(body)  # Entire actual extents, including differing functions.
    if actual != expected:
        raise ValueError('Code order must cover every complete compiled function')
    if setup_active and (set(setup_frames) != set(race_setup_frames.REGIONS) or weather_text is None):
        raise ValueError('Missing native setup frames or writable weather text')
    if assets_active and (set(asset_frames) != set(race_native_assets.REGIONS) or
                          set(asset_text) != {t.symbol for t in race_native_assets.TEXTS} or asset_private is None):
        raise ValueError('Missing complete native asset frames, text or private numeric evidence')
    if particles_active and particle_frames is None:
        raise ValueError('Missing complete native particle frames')
    result = dict(strategy='authenticated_original_region_rva', functions=len(actual),
                complete_source_owners=len(paths), section_functions=dict(Counter(section_names.values())),
                original_region_bytes=sum(r['byte_size'] for r in recipe['regions']),
                complete_compiled_bytes=size, no_body_or_extent_changes=True,
                raster_alignment_rewrites=raster_changes,
                original_absolute_placement_recovered=False, exact_executable_equality=False)
    if perspective_frame is not None:
        result['perspective_gradient_frame'] = perspective_frame
        result['perspective_sort_frame'] = perspective_sort_frame
        result['adaptive_polygon_frames'] = adaptive_frames
        result['shaded_triangle_rows'] = shaded_rows
        result['scene_packet_frames'] = scene_packet_frames
        result['scene_transform_frames'] = scene_transform_frames
        result['scene_alignment_groups'] = scene_groups
        result['scene_alignment_rewrites'] = scene_changes
    if initializer_debug is not None:
        result['initializer_debug'] = initializer_debug
    if graphics_parameters is not None:
        result['graphics_fpo_parameters'] = graphics_parameters
    if road_frame is not None:
        result['road_sequence_frame'] = road_frame
    if race_frames is not None:
        if stage3_frame is None or stage3_format is None:
            raise ValueError('Stage 3 frame requires its complete writable format owner')
        result['race_frames'] = race_frames
        result['race_load_stage3_frame'] = stage3_frame
        result['race_stage3_format'] = stage3_format
    if mesh_reset_frame is not None:
        result['race_mesh_reset_frame'] = mesh_reset_frame
    if host_frame is not None:
        result['network_host_frame'] = host_frame
    if menu_frames is not None:
        result['menu_background_frames'] = menu_frames
    if graphics_frame is not None:
        result['graphics_scene_frame'] = graphics_frame
    if joystick_frame is not None:
        result['joystick_init_frame'] = joystick_frame
    if pos_frames is not None:
        result['pos_animation_frames'] = pos_frames
    if setup_active:
        result['race_setup_frames'] = setup_frames
        result['weather_error_text'] = weather_text
    if assets_active:
        result['native_asset_frames'] = asset_frames
        result['native_asset_text'] = asset_text
        result['race_private_numeric_aliases'] = asset_private
    if particles_active:
        result['native_particle_frames'] = particle_frames
    if native_fpo_absence.active(root):
        result['native_fpo_absence'] = native_fpo_absence.verify_objects(manifest, original, root)
    return result


def validate(root=ROOT, manifest_path=None):
    recipe = authenticate(root)
    if manifest_path is None:
        raise ValueError('Code-order validation requires a complete current manifest')
    path = Path(manifest_path).resolve()
    if not path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('Foreign code-order compiler manifest')
    result = compiled(recipe, json.loads(path.read_text()), root)
    return dict(result, recipe=RECIPE, recipe_sha256=sha((root / RECIPE).read_bytes()),
                order_sha256=sha(text(recipe)), source_manifest=str(path),
                source_manifest_sha256=sha(path.read_bytes()))


def emit(root, manifest_path, directory, thunks=(), data_regions=()):
    result = validate(root, manifest_path)
    recipe = authenticate(root)
    path = Path(directory) / 'order.txt'
    rows = merged_regions(recipe, list(thunks) + list(data_regions))
    contents = ('\n'.join(linker_name(r['symbol']) for r in rows) + '\n').encode('ascii')
    result.update(order_sha256=sha(contents), import_thunks=len(thunks))
    path.write_bytes(contents)
    return path, result


def validate_map(recipe, map_text, link_log=''):
    shape(recipe)
    if 'LNK4037' in link_log or 'LNK4065' in link_log:
        raise ValueError('Pinned linker ignored a required source-code order name')
    records = read_map(map_text)
    requested = [r['symbol'] for r in recipe['regions']]
    actual = []
    for row in recipe['regions']:
        name = row['symbol']
        item = records.get(name)
        owner = Path(row['source']).with_suffix('.obj').name.lower()
        if (not item or not item['function'] or
                item['owner'].replace('\\', '/').rsplit('/', 1)[-1].lower() != owner):
            raise ValueError('Ordered linked function lacks its complete owner: ' + name)
        actual.append((item['address'], name))
    if len({a for a, _ in actual}) != len(actual) or [n for _, n in sorted(actual)] != requested:
        raise ValueError('Linked complete source functions violate original region order')
    return dict(functions=len(actual), correctly_ordered_functions=len(actual),
                original_ordered_adjacent_pairs=len(actual)-1, unresolved_order_names=0,
                original_absolute_placement_recovered=False, exact_executable_equality=False)


def validate_linked_sections(recipe, original, linked, functions, *, require_raster_placement=False):
    """Check the linked section name, extent and characteristics for each complete body."""
    _, sections = pe_inventory(original)
    expected = region_section_names(recipe, sections)
    original_pe = pefile.PE(data=original, fast_load=True)
    linked_pe = pefile.PE(data=linked, fast_load=True)
    characteristics = {s.Name.rstrip(b'\0').decode('ascii'): s.Characteristics
                       for s in original_pe.sections}
    original_raster = raster_section(original_pe)
    raster = raster_section(linked_pe)
    original_regions = {row['symbol']: row for row in recipe['regions']}
    linked_names = [s.Name.rstrip(b'\0').decode('ascii') for s in linked_pe.sections]
    if any(linked_names.count(name) != 1 for name in set(expected.values())):
        raise ValueError('Expected one linked section for each original function section')
    verified = set()
    for fn in functions:
        name = fn['symbol']
        rva = fn['linked_va'] - linked_pe.OPTIONAL_HEADER.ImageBase
        sec = linked_pe.get_section_by_rva(rva)
        if (name not in expected or name in verified or sec is None or
                sec.Name.rstrip(b'\0').decode('ascii') != expected[name] or
                rva + fn['complete_bytes'] > sec.VirtualAddress + min(sec.Misc_VirtualSize, sec.SizeOfRawData)):
            raise ValueError('Linked function is outside its original named section: ' + name)
        if sec.Characteristics != characteristics[expected[name]]:
            raise ValueError('Linked function section characteristics differ: ' + name)
        if require_raster_placement and expected[name] == 'code':
            row = original_regions[name]
            if (rva - raster.VirtualAddress != row['rva'] - original_raster.VirtualAddress or
                    fn['complete_bytes'] != row['byte_size']):
                raise ValueError('Linked raster body differs in relative placement or extent: ' + name)
        verified.add(name)
    if verified != set(expected):
        raise ValueError('Linked section check omitted complete functions')
    result = dict(section_functions=dict(Counter(expected.values())), verified_functions=len(verified),
                  raster_section_rva=raster.VirtualAddress, raster_section_bytes=raster.Misc_VirtualSize)
    if require_raster_placement:
        if (raster.Misc_VirtualSize != original_raster.Misc_VirtualSize or
                raster.SizeOfRawData != original_raster.SizeOfRawData):
            raise ValueError('Linked raster section size differs')
        result['raster_section_relative_placements_verified'] = sum(s == 'code' for s in expected.values())
    return result


def active(root=ROOT):
    return any((root / p).exists() for p in (RECIPE, TOOL))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path, required=True)
    args = parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest), indent=2))


if __name__ == '__main__':
    main()
