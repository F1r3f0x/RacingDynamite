"""User-authorized pinned CRT libraries, with unchanged game-code provenance."""
import json
import os
from pathlib import Path
import re
import struct
import sys
import subprocess

import pefile
from build_directplay_imports import archive_records
from linked_code import audit, read_map, check_imports
from linked_private import resolve
from matching_build import ROOT, input_hashes, toolchain, windows_path, write_json
from matching_core import Coff, compare_function, sha
from windows_tracking import inventory, load_target
import build_link_host
import link_debug_paths
import windows_debug

ALIASES = {'_Crt_New': '??2@YAPAXI@Z', '_Crt_Delete': '??3@YAXPAX@Z',
           '_Crt_Random': '_rand', '_Crt_SeedRandom': '_srand'}
NATIVE_ENTRIES = {'??2@YAPAXI@Z': (0x694b0, 16), '??3@YAXPAX@Z': (0x694c0, 14),
                  '_srand': (0x694d0, 10), '_rand': (0x694e0, 42),
                  '_WinMainCRTStartup': (0x69950, 404), '__ftol': (0x6950c, 39)}
DIRECTIVE = re.compile(r'(?i)(?:-|/)defaultlib:(?:"([^"]+)"|(\S+))')
MAP_ROW = re.compile(r'^\s*[0-9a-fA-F]{4}:[0-9a-fA-F]{8}\s+\S+\s+[0-9a-fA-F]{8}\s+(?:f\s+)?(.+?)\s*$')
INITIALIZERS = 'decomp/metadata/windows_game_initializers.c'


def check_game_initializers(raw):
    """One game constructor pointer, with no executable contribution."""
    coff = Coff(raw)
    names = [raw[20 + 40*i:28 + 40*i].rstrip(b'\0') for i in range(len(coff.sections))]
    if names != [b'.drectve', b'.debug$S', b'.CRT$XCU', b'.debug$T']:
        raise ValueError('Unexpected section in game initializer metadata')
    slot = coff.sections[2]
    public = [(s['name'], s['section'], s['value']) for s in coff.symbols.values() if s['storage'] == 2]
    if (slot['data'] != bytes(4) or slot['size'] != 4 or slot['flags'] != 0xc0300040 or
            slot['relocations'] != [(0, '_Menu_InitModelDataThunk', 6)] or
            sorted(public) != [('_Menu_InitModelDataThunk', 0, 0), ('_g_startupMenuInitializer', 3, 0)]):
        raise ValueError('Game initializer pointer, ownership or relocation differs')


def build_game_initializers(root):
    from matching_build import build
    manifest = build(root, [INITIALIZERS])
    item = json.loads(manifest.read_text())['objects'][INITIALIZERS]
    obj = root / item['object']
    if item['exit_code'] or sha(obj.read_bytes()) != item['sha256']:
        raise ValueError('Could not compile game initializer metadata')
    check_game_initializers(obj.read_bytes())
    return obj, [manifest, root / item['log'], obj]


def build_game_metadata(root, original):
    import file_sound_storage
    initializer, init_artifacts = build_game_initializers(root)
    storage, storage_artifacts = file_sound_storage.build(root, original)
    return [initializer, storage], [*init_artifacts, *storage_artifacts]


def verify_vendor_tables(original, linked, symbols):
    import crt_tables
    original_rva = crt_tables.check_prefix(original, crt_tables.ORIGINAL_TARGETS)
    callbacks = {'Menu_InitModelDataThunk': '_Menu_InitModelDataThunk',
                 'Crt_InitStreamTable': '___initstdio', 'Crt_TerminateStreams': '___endstdio'}
    targets = {}
    for legacy, canonical in callbacks.items():
        record = symbols.get(canonical)
        owner = 'menu.obj' if legacy == 'Menu_InitModelDataThunk' else 'LIBC:_file.obj'
        if not record or not record['function'] or record['owner'] != owner:
            raise ValueError('Vendor constructor callback ownership differs')
        targets[legacy] = record['address']
    linked_rva = crt_tables.check_prefix(linked, targets)
    image = pefile.PE(data=linked, fast_load=True)
    data_index = next(i for i, s in enumerate(image.sections, 1) if s.Name.rstrip(b'\0') == b'.data')
    slots = {0: '___xc_a', 1: '_g_startupMenuInitializer', 2: '___xc_z', 3: '___xi_a',
             5: '___xi_z', 6: '___xp_a', 8: '___xp_z', 9: '___xt_a', 10: '___xt_z'}
    for index, name in slots.items():
        owner = 'windows_game_initializers.obj' if index == 1 else 'LIBC:crt0init.obj'
        expected = dict(segment=data_index, offset=4*index, address=0x400000 + linked_rva + 4*index,
                        owner=owner, function=False)
        if symbols.get(name) != expected:
            raise ValueError('Vendor constructor slot placement differs: ' + name)
    return dict(original_rva=original_rva, linked_rva=linked_rva, slots=11, file_bytes=44,
                highlow_relocations=3, game_callback=targets['Menu_InitModelDataThunk'])


def default_libraries(objects, compiler, root=ROOT):
    """Resolve compiler directives only against hash-locked library inputs."""
    lock = json.loads((root / 'decomp/toolchain.lock.json').read_text())['files']
    available = {}
    for relative, digest in lock.items():
        p = Path(relative)
        if p.parent.as_posix().lower() == 'lib' and p.suffix.lower() == '.lib':
            key = p.name.upper()
            if key in available:
                raise ValueError('Ambiguous pinned default library: ' + key)
            available[key] = (relative, digest)
    names = set()
    for path in objects:
        c = Coff(Path(path).read_bytes())
        for i, section in enumerate(c.sections):
            if c.take(20 + 40 * i, 8) != b'.drectve':
                continue
            text = section['data'].decode('ascii')
            if re.search(r'(?i)(?:-|/)nodefaultlib\b', text):
                raise ValueError('Object disables authorized default libraries')
            for match in DIRECTIVE.finditer(text):
                name = next(x for x in match.groups() if x is not None)
                if not re.fullmatch(r'[A-Za-z0-9_][A-Za-z0-9_.-]*', name):
                    raise ValueError('Default library must be a pinned basename')
                name = name.upper()
                if not name.endswith('.LIB'):
                    name += '.LIB'
                names.add(name)
    result = []
    for name in sorted(names):
        if name not in available:
            raise ValueError('Default library is not in the compiler lock: ' + name)
        relative, expected = available[name]
        path = compiler / relative
        if not path.is_file() or sha(path.read_bytes()) != expected:
            raise ValueError('Default library differs from compiler lock: ' + name)
        result.append(dict(name=name, path=str(path), sha256=expected))
    if not result:
        raise ValueError('No compiler default-library directives found')
    return result


def rename_imports(raw, aliases=None):
    """Change four undefined COFF names; retain every section and relocation site."""
    old = Coff(raw)
    aliases = ALIASES if aliases is None else aliases
    if any(ALIASES.get(k) != v for k, v in aliases.items()):
        raise ValueError('Runtime import binding is not an authenticated canonical spelling')
    selected = {i: s for i, s in old.symbols.items() if s['name'] in aliases}
    if not selected:
        return raw, {}
    for s in selected.values():
        if s['section'] or s['value'] or s['storage'] != 2 or s['aux']:
            raise ValueError('Runtime alias must be an undefined external function')
    symoff, count = struct.unpack_from('<II', raw, 8)
    strings_at = symoff + count * 18
    size = struct.unpack_from('<I', raw, strings_at)[0]
    if strings_at + size != len(raw):
        raise ValueError('Unsupported trailing metadata in runtime alias owner')
    result = bytearray(raw)
    changes = {}
    for i, s in selected.items():
        name = aliases[s['name']]
        text = name.encode('ascii')
        position = symoff + i * 18
        if len(text) <= 8:
            result[position:position + 8] = text.ljust(8, b'\0')
        else:
            offset = len(result) - strings_at
            result.extend(text + b'\0')
            struct.pack_into('<II', result, position, 0, offset)
        changes[s['name']] = name
    struct.pack_into('<I', result, strings_at, len(result) - strings_at)
    new = Coff(bytes(result))
    if old.symbols.keys() != new.symbols.keys() or len(old.sections) != len(new.sections):
        raise ValueError('Runtime alias changed COFF structure')
    for i, s in old.symbols.items():
        expected = dict(s, name=changes.get(s['name'], s['name']))
        if new.symbols[i] != expected:
            raise ValueError('Runtime alias changed a symbol beyond its undefined name')
    for a, b in zip(old.sections, new.sections):
        refs = [(o, changes.get(n, n), k) for o, n, k in a['relocations']]
        if b != dict(a, relocations=refs):
            raise ValueError('Runtime alias changed code, data, flags or relocation sites')
    return bytes(result), changes


def game_map_text(text):
    """Vendor file-static names stay scoped, outside the game's global namespace.

    The raw map is retained. Only LIBC's static table rows are excluded from
    unqualified lookup; duplicate globals and all game-owner ambiguities fail.
    """
    static, lines = False, []
    for line in text.splitlines():
        if line.strip() == 'Static symbols':
            static = True
        row = MAP_ROW.match(line)
        owner = row.group(1) if row else ''
        if static and re.fullmatch(r'(?i)LIBC(?:\.lib)?:[^\s:]+\.obj', owner):
            continue
        lines.append(line)
    return '\n'.join(lines) + '\n'


def game_map(text):
    return read_map(game_map_text(text))


def align_keyboard_thunk_group(raw):
    """Align the second thunk group; preserve all SDK instructions and fixups."""
    output = bytearray(raw)
    changes = []
    for offset, name, member in archive_records(raw):
        if name in (b'/', b'//') or struct.unpack_from('<H', member, 16)[0]:
            continue
        coff = Coff(member)
        selected = [s for s in coff.symbols.values() if s['name'] == '_GlobalFree@4' and s['section'] > 0]
        if not selected:
            continue
        if len(selected) != 1:
            raise ValueError('Ambiguous keyboard thunk-group alignment owner')
        symbol = selected[0]
        index = symbol['section'] - 1
        section = coff.sections[index]
        body, refs = coff.function('_GlobalFree@4')
        if (symbol['storage'] != 2 or section['flags'] != 0x60201020 or
                body != b'\xff\x25' + bytes(4) or refs != [(2, '__imp__GlobalFree@4', 6)] or
                sum(bool(s['flags'] & 0x20) for s in coff.sections) != 1):
            raise ValueError('Unexpected SDK keyboard thunk-group contribution')
        field = 20 + 40*index + 36
        changed = bytearray(member)
        struct.pack_into('<I', changed, field, 0x60401020)
        checked = Coff(bytes(changed))
        expected = [dict(s, flags=0x60401020) if i == index else s for i, s in enumerate(coff.sections)]
        if checked.symbols != coff.symbols or checked.sections != expected:
            raise ValueError('Thunk alignment changed SDK payloads or references')
        struct.pack_into('<I', output, offset + 60 + field, 0x60401020)
        changes.append(dict(symbol='_GlobalFree@4', member=name.decode('ascii'),
                            file_offset=offset + 60 + field, before_flags=0x60201020,
                            after_flags=0x60401020, alignment=8))
    if len(changes) != 1:
        raise ValueError('Expected exactly one SDK keyboard thunk-group contribution')
    return bytes(output), dict(source_sha256=sha(raw), output_sha256=sha(output), changes=changes,
                              instruction_bytes_changed=False, relocation_records_changed=False)


def authenticate_entries(compiler, original):
    """Authenticate complete vendor entry shapes and evidenced original operands."""
    image = pefile.PE(data=original)
    archive = compiler / 'lib/LIBC.LIB'
    bound = {}
    results = {}
    for offset, name, member in archive_records(archive.read_bytes()):
        if name in (b'/', b'//') or not any(n.encode() + b'\0' in member for n in NATIVE_ENTRIES):
            continue
        coff = Coff(member)
        for symbol in coff.symbols.values():
            n = symbol['name']
            if n not in NATIVE_ENTRIES or symbol['section'] <= 0:
                continue
            if n in results:
                raise ValueError('Duplicate vendor runtime entry')
            rva, size = NATIVE_ENTRIES[n]
            native = image.get_data(rva, size)
            if n == '__ftol':
                section = coff.sections[symbol['section'] - 1]
                if (symbol['value'] or symbol['storage'] != 2 or section['flags'] != 0x60300020 or
                        sum(bool(s['flags'] & 0x20) for s in coff.sections) != 1 or section['relocations']):
                    raise ValueError('Vendor ftol must own one complete, relocation-free code section')
                body, refs = section['data'], section['relocations']
            else:
                body, refs = coff.function(n)
            if len(body) != size:
                raise ValueError('Complete vendor runtime entry extent differs: ' + n)
            addresses = {n: image.OPTIONAL_HEADER.ImageBase + rva}
            if n != '__ftol':
                addresses.update(coff.code_labels(n, addresses[n]))
            for site, target, kind in refs:
                if kind not in (6, 20) or site + 4 > size:
                    raise ValueError('Unsupported vendor entry relocation')
                addend = struct.unpack_from('<I', body, site)[0]
                value = struct.unpack_from('<I', native, site)[0]
                address = (value - addend + (addresses[n] + site + 4 if kind == 20 else 0)) & 0xffffffff
                if target in addresses and addresses[target] != address:
                    raise ValueError('Inconsistent original vendor correspondence')
                addresses[target] = address
                key = (offset, target)
                if key in bound and bound[key] != address:
                    raise ValueError('Vendor entry shared symbol disagrees')
                bound[key] = address
            comparison = compare_function(native, body, addresses[n], refs, addresses)
            if comparison['state'] != 'relocation_match':
                raise ValueError('Complete vendor runtime entry differs: ' + n)
            results[n] = dict(rva=rva, bytes=size, archive_member_offset=offset,
                              archive_member_sha256=sha(member), comparison=comparison,
                              original_relocation_correspondences=addresses)
    if set(results) != set(NATIVE_ENTRIES):
        raise ValueError('Missing pinned vendor runtime entries')
    return dict(library=str(archive), library_sha256=sha(archive.read_bytes()), entries=results,
                original_instruction_bytes_used_as_link_input=False)


def verify_misc_reserved(raw):
    """Verify that LINK itself emitted the three reserved MISC bytes."""
    image = pefile.PE(data=raw)
    entries = getattr(image, 'DIRECTORY_ENTRY_DEBUG', [])
    misc = [e.struct for e in entries if e.struct.Type == 4]
    if len(misc) != 1 or misc[0].SizeOfData != 272 or not image.sections:
        raise ValueError('Expected one complete LINK 4.2 MISC overlay')
    start = misc[0].PointerToRawData
    end = max(s.PointerToRawData + s.SizeOfRawData for s in image.sections)
    if start != end or start + 272 > len(raw):
        raise ValueError('MISC must start outside all runtime section payloads')
    if struct.unpack_from('<II', raw, start) != (1, 272) or raw[start + 8] != 0:
        raise ValueError('Unexpected IMAGE_DEBUG_MISC fields')
    for e in entries:
        d = e.struct
        if d.Type != 4 and d.PointerToRawData < start + 272 and start < d.PointerToRawData + d.SizeOfData:
            raise ValueError('MISC overlaps another debug payload')
    reserved = raw[start + 9:start + 12]
    if reserved != bytes(3):
        raise ValueError('LINK emitted nonzero IMAGE_DEBUG_MISC.Reserved[3]: ' + reserved.hex())
    return dict(field='IMAGE_DEBUG_MISC.Reserved[3]', file_offset=start + 9,
                value=reserved.hex(), linker_output_sha256=sha(raw))


def game_recipe(recipe, sources, functions):
    import code_order
    if any(r['source'] not in sources for r in recipe['regions']):
        raise ValueError('Vendor order contains a foreign source owner')
    result = dict(recipe)
    expected = {(f['source'], f['symbol']) for f in functions}
    if {(r['source'], r['symbol']) for r in result['regions']} != expected:
        raise ValueError('Vendor order projection omitted or added game functions')
    return code_order.shape(result)


def verify_game_layouts(root, original, image_path, symbols, game_objects, code, prepared, link_log, private=None):
    """Keep existing game/data/section assertions on the vendor-owned image."""
    from importlib import import_module
    import code_order
    import import_thunks
    import renderer_state
    import windows_resources
    import windows_stack
    from windows_imports import verify_linked_layout
    from cdp_dispatch import validate_linked
    linked = image_path.read_bytes()
    result = {}
    result['linked_constructor_tables'] = verify_vendor_tables(original, linked, symbols)
    symbols = dict(symbols)
    for old, new in ALIASES.items():
        if old in symbols and symbols[old] != symbols[new]:
            raise ValueError('Ambiguous legacy CRT alias in game layout')
        symbols[old] = symbols[new]
    projected = game_recipe(code_order.authenticate(root), set(game_objects), code['functions'])
    map_text = (image_path.parent / 'link.map').read_text()
    # Keep the original raw vendor map alongside the owner-scoped game view.
    filtered_map = image_path.parent / 'game-visible.map'
    filtered_map.write_text(game_map_text(map_text))
    result['game_visible_map'] = dict(path=str(filtered_map), sha256=sha(filtered_map.read_bytes()))
    result['linked_code_order'] = code_order.validate_map(projected, filtered_map.read_text(), link_log)
    result['linked_function_sections'] = code_order.validate_linked_sections(
        projected, original, linked, code['functions'], require_raster_placement=True)
    def coff(name):
        return Coff(game_objects['decomp/src/' + name + '.c'].read_bytes())
    simple = [
        ('runtime_common_layout', 'vendor_common_layout', 'verify_linked'),
        ('runtime_private_bss', 'vendor_private_bss', 'verify_production_linked'),
        ('menu_background_text', 'menu_background_frames', 'verify_linked'),
        ('race_hud', 'transition_wave_frames', 'verify_linked_hud'),
        ('graphics_scene', 'graphics_scene_frame', 'verify_linked_scene'),
        ('pos_animation', 'pos_animation_frames', 'verify_linked'),
        ('transition_wave_coefficients', 'transition_wave_frames', 'verify_linked_coefficients'),
        ('graphics_numeric_layout', 'graphics_numeric_layout', 'verify_linked'),
        ('menu_data_prefix', 'menu_data_prefix', 'verify_linked'),
        ('race_localized_text', 'race_localized_text', 'verify_linked'),
        ('menu_labels', 'menu_label_layout', 'verify_linked'),
        ('shared_string_format', 'menu_label_layout', 'verify_string_format'),
        ('dispatcher_frame', 'dispatcher_frame', 'verify_linked'),
        ('input_font_layout', 'input_font_layout', 'verify_linked'),
        ('track_model_formats', 'race_loader_text', 'verify_model_formats'),
        ('menu_model_catalog', 'menu_model_catalog', 'verify_linked'),
        ('menu_key_layout', 'menu_key_layout', 'verify_linked'),
        ('menu_texture_paths', 'menu_texture_paths', 'verify_linked'),
        ('menu_resource_frames', 'menu_texture_paths', 'verify_resource_frames'),
        ('menu_startup', 'menu_startup_layout', 'verify_linked'),
        ('vga_driver_data', 'vga_driver_data', 'verify_linked')]
    for key, module, method in simple:
        result['linked_' + key] = getattr(import_module(module), method)(original, linked, symbols)
    result['linked_display_mode_data'] = import_module('input_font_layout').verify_display_mode(
        original, linked, symbols, game_objects)
    numeric = [('spatial_numeric', 'spatial_sound_storage', 'race'),
               ('input_guids', 'input_guid_storage', 'input'),
               ('race_resolution_numeric', 'race_resolution_numeric', 'race'),
               ('game_state_numeric', 'game_state_numeric', 'game_state'),
               ('menu_text_storage', 'menu_text_storage', 'menu')]
    for key, module, owner in numeric:
        result['linked_' + key] = import_module(module).verify_linked(original, linked, coff(owner), symbols)
    result['linked_startup_text_storage'] = import_module('startup_text_storage').verify_linked(
        original, linked, {source: Coff(path.read_bytes()) for source, path in game_objects.items()}, symbols)
    result['linked_crt_move'] = import_module('crt_move_layout').verify_linked(
        original, linked, symbols, 334, helper_owner='LIBC:memmove.obj')
    result['linked_crt_integer_strings'] = import_module('vendor_integer_strings').verify_linked(
        root, original, linked, symbols, vendor_map=map_text)
    result['linked_crt_file_runtime'] = import_module('vendor_file_runtime').verify_linked(
        root, original, linked, symbols, vendor=True)
    result['linked_crt_system_error_map'] = import_module('vendor_dosmap').verify_linked(
        root, original, linked, symbols)
    result['linked_crt_scan_runtime'] = import_module('vendor_scan_runtime').verify_linked(
        root, original, linked, symbols, vendor_map=map_text, private=private)
    result['linked_crt_string_compare'] = import_module('vendor_string_compare').verify_linked(
        root, original, linked, symbols, vendor=True)
    result['linked_crt_float_parser'] = import_module('vendor_float_parser').verify_linked(
        root, original, linked, symbols, vendor=True)
    result['linked_crt_small_block_allocator'] = import_module('vendor_small_block').verify_linked(
        root, original, linked, symbols, vendor=True)
    result['linked_crt_formatted_output'] = import_module('vendor_output_runtime').verify_linked(
        root, original, linked, symbols, vendor_map=map_text)
    result['linked_crt_search_runtime'] = import_module('vendor_search_runtime').verify_linked(
        root, original, linked, symbols, vendor=True)
    result['linked_crt_byte_strings'] = import_module('vendor_byte_strings').verify_linked(
        root, original, linked, symbols, vendor=True)
    result['linked_menu_rotation_numeric'] = import_module('menu_rotation_numeric').verify_linked(
        original, linked, coff('menu'), symbols, helper_owner='LIBC:ftol.obj')
    for key, module, method in [
            ('particle_error_text', 'race_native_assets', 'verify_particle_error_text'),
            ('race_asset_layout', 'race_asset_layout', 'verify_linked'),
            ('race_surface_voice_rates', 'race_surface_voice_layout', 'verify_linked'),
            ('race_ai_tuning', 'race_localized_text', 'verify_ai_tuning'),
            ('race_spline_paths', 'race_localized_text', 'verify_spline_path_pointers'),
            ('race_asset_directories', 'race_localized_text', 'verify_asset_directories')]:
        result['linked_' + key] = getattr(import_module(module), method)(original, linked, symbols, code['functions'])
    definitions = json.loads((root / 'decomp/matching.json').read_text())['global_symbols']
    result['linked_file_sound_storage'] = import_module('file_sound_storage').verify_linked(
        original, linked, symbols)
    result['linked_file_mode_storage'] = import_module('file_mode_storage').verify_linked(
        original, linked, symbols)
    result['linked_cd_command_storage'] = import_module('cd_command_storage').verify_linked(
        original, linked, symbols)
    result['linked_race_loader_text'] = import_module('race_loader_text').verify_linked(
        original, linked, symbols, definitions)
    functions = {'_' + f['symbol_name']: 0x400000 + f['rva'] for f in inventory(root)}
    result['linked_menu_configuration'] = import_module('menu_configuration_image').verify_linked(
        original, linked, symbols, coff('menu'), definitions, functions)
    result['linked_menu_text'] = import_module('menu_text_layout').verify_linked(original, linked, symbols,
        {n + '.obj': coff(n) for n in ('platform', 'graphics_resources')})
    result['linked_hud_asset_tables'] = import_module('hud_asset_tables').verify_linked(original, linked, definitions, symbols)
    result['linked_lisa_cull_numeric'] = import_module('lisa_cull_numeric').verify_linked(original, linked, symbols, coff('lisa3d'))
    commands = import_module('lisa_command_tables')
    hub, _ = coff('lisa3d').function(commands.HUB)
    result['linked_lisa_command_tables'] = commands.verify_linked(linked, symbols, len(hub))
    result['linked_lisa_line_tables'] = import_module('lisa_line_tables').verify_linked(original, linked, symbols)
    result['linked_lisa_flat_line_tables'] = result['linked_lisa_line_tables']['Flat']
    result['linked_keyboard_format'] = import_module('keyboard_format').verify_linked(linked, symbols)
    result['linked_race_stage3_format'] = import_module('race_load_stage3_frame').verify_linked_format(
        original, linked, symbols)
    result['linked_shaded_triangle_rows'] = import_module('lisa_shaded_rows').verify_linked(
        original, linked, symbols)
    initializer_debug = import_module('lisa_initializer_debug')
    if initializer_debug.active(root):
        result['linked_initializer_debug'] = initializer_debug.verify_linked(
            original, linked, symbols, root)
    graphics_parameters = import_module('graphics_fpo_parameters')
    if graphics_parameters.active(root):
        result['linked_graphics_fpo_parameters'] = graphics_parameters.verify_linked(
            original, linked, symbols, root)
    result['linked_race_setup'] = import_module('race_setup_frames').verify_linked(
        original, linked, symbols)
    result['linked_native_assets'] = import_module('race_native_assets').verify_linked(
        original, linked, symbols)
    result['linked_native_particle_frames'] = import_module('race_particle_frames').verify_linked(
        original, linked, symbols)
    result['linked_lisa_scene_placement'] = import_module('lisa_scene_placement').verify_linked(
        prepared['code_order']['scene_alignment_groups'], linked, symbols)
    bundle = json.loads(Path(prepared['renderer_state_manifest']).read_text())
    for region, _ in renderer_state.regions_in(bundle):
        result['linked_' + Path(region.source).stem] = renderer_state.verify_linked(
            linked, symbols, renderer_state.authenticate(root, region), region)
    result['linked_native_raster_data_layout'] = renderer_state.verify_native_layout(symbols, root)
    result['linked_renderer_span_bridge_frames'] = renderer_state.verify_linked_span_bridge_frames(
        original, linked, symbols, root)
    result['linked_menu_raster_state'] = import_module('menu_raster_state').verify_linked(
        root, original, linked, symbols, Path(prepared['manifest']))
    import raster_padding
    payloads = [(row['region'], bytes.fromhex(row['payload_hex'])) for row in prepared['raster_padding']]
    result['linked_raster_padding'] = raster_padding.verify_linked(original, linked, symbols, payloads)
    import renderer_fragments
    result['linked_renderer_fragments'] = renderer_fragments.verify_linked(
        original, linked, symbols, Path(prepared['renderer_fragment_manifest']), root)
    result['linked_debug_identity'] = windows_debug.verify_identity(original, linked,
        image_path.with_suffix('.pdb').read_bytes(), require_original_paths=os.name != 'nt',
        require_original_timestamp=sys.platform == 'linux')
    result['linked_resources'] = windows_resources.validate_linked(original, linked)
    result['linked_stack'] = dict(original_rva=windows_stack.section_rva(original), linked_rva=windows_stack.section_rva(linked), file_bytes=windows_stack.SIZE)
    cdp = [Path(p) for p in prepared['artifact_hashes'] if p.endswith('/cdp-dispatch.json')]
    if len(cdp) != 1:
        raise ValueError('Vendor CDP proof requires the complete prepared bundle')
    result['linked_cdp_dispatch'] = validate_linked(Path(prepared['manifest']), image_path,
        filtered_map, root, data_bundle_path=cdp[0])
    imports = verify_linked_layout(linked, json.loads((root / 'decomp/imports.json').read_text()))
    slots = prepared['import_slots']
    for name, rva in slots.items():
        if name not in symbols or symbols[name]['address'] != 0x400000 + rva + imports['section_rva_delta']:
            raise ValueError('Vendor import symbol differs from authenticated slot')
    thunks = import_thunks.authenticate(original, slots, definitions)
    result['linked_import_thunks'] = import_thunks.verify_linked(linked, symbols,
        import_thunks.merged_regions(projected, thunks), thunks, imports['section_rva_delta'])
    result['linked_import_layout'] = dict(imports, verified_iat_symbols=len(slots))
    # Game FPO rows must survive exactly; vendor CRT rows have separate ownership.
    frames = list(windows_debug.FPO.iter_unpack(windows_debug.debug_overlay(linked)[2]))
    expected = []
    for source, path in game_objects.items():
        c = Coff(path.read_bytes())
        for i, section in windows_debug.active_fpo_sections(c, original, source):
            if len(section['relocations']) != 1 or section['relocations'][0][::2] != (0, 7):
                raise ValueError('Game FPO ownership changed')
            symbol = section['relocations'][0][1]
            addend, *fields = windows_debug.FPO.unpack(section['data'])
            row = (symbols[symbol]['address'] - 0x400000 + addend, *fields)
            if frames.count(row) != 1:
                raise ValueError('Vendor image changed a complete game FPO record')
            expected.append(row)
    from linked_code import function_symbols
    for source, path in game_objects.items():
        c = Coff(path.read_bytes())
        for function in function_symbols(c):
            symbol = symbols[function['name']]
            first = symbol['address'] - 0x400000
            size = len(c.function(function['name'])[0])
            if any(first <= row[0] < first + size and row not in expected for row in frames):
                raise ValueError('Unexpected FPO row inside a complete game contribution')
    result['linked_game_frames'] = dict(verified_records=len(expected), vendor_records=len(frames)-len(expected))
    import native_fpo_absence
    if native_fpo_absence.active(root):
        result['linked_native_fpo_absence'] = native_fpo_absence.verify_linked(original, linked, symbols, root)
    return result


def link_vendor(prepared_path, root=ROOT):
    """Link complete game owners with locked default libraries; no archive checkpoint."""
    compiler = toolchain(root)
    prepared_path = Path(prepared_path).resolve()
    prepared = json.loads(prepared_path.read_text())
    if prepared['state'] != 'prepared_vendor_link' or prepared['inputs'] != input_hashes(root):
        raise ValueError('Vendor link requires fresh authenticated production inputs')
    from link_production import prepared_arguments
    source_arguments = prepared_arguments(prepared_path.parent, prepared['artifact_hashes'])
    for p, digest in prepared['artifact_hashes'].items():
        if sha(Path(p).read_bytes()) != digest:
            raise ValueError('Changed production input artifact: ' + p)
    manifest_path = Path(prepared['manifest'])
    manifest = json.loads(manifest_path.read_text())
    if manifest['inputs'] != prepared['inputs']:
        raise ValueError('Production source manifest differs')
    classification = {}
    for fn in inventory(root):
        if fn['source_path']:
            classification.setdefault(fn['source_path'], set()).add(fn['classification'])
    game = manifest['objects']
    if not game or any('crt' in classification.get(s, set()) or Path(s).name.startswith('crt_') for s in game):
        raise ValueError('Production runtime must come only from pinned default libraries')
    stems = {Path(s).stem.lower() + '.obj': s for s in game}
    if len(stems) != len(game):
        raise ValueError('Ambiguous game object basename')
    _, original = load_target(root)
    native_entries = authenticate_entries(compiler, original)
    directory = prepared_path.parent / 'vendor-runtime'
    directory.mkdir()
    defaults = default_libraries([root / item['object'] for item in manifest['objects'].values()], compiler, root)
    hashes = dict(prepared['artifact_hashes'])
    hashes.update({str(prepared_path): sha(prepared_path.read_bytes()),
              str(manifest_path): sha(manifest_path.read_bytes())})
    hashes.update({x['path']: x['sha256'] for x in defaults})
    args, copies, game_objects = [], [], {}
    local_arguments = {}
    thunk_alignment = None
    from vendor_common_layout import order_suffix
    source_directory = prepared_path.parent
    for arg in source_arguments:
        if arg.upper().startswith(('/NODEFAULTLIB', '/ENTRY:', '/OUT:', '/MAP:', '/PDB:')):
            continue
        if arg.upper().startswith('/ORDER:@'):
            p = source_directory / arg.split('@', 1)[1]
            order = directory / 'order.txt'
            order.write_bytes(p.read_bytes() + order_suffix())
            args.append('/ORDER:@' + windows_path(order))
            hashes[str(p)] = sha(p.read_bytes())
            local_arguments[args[-1]] = '/ORDER:@' + order.name
            hashes[str(order)] = sha(order.read_bytes())
            continue
        if arg.lower().endswith(('.obj', '.lib')):
            p = Path(arg[2:].replace('\\', '/')) if arg.startswith('Z:') else Path(arg)
            if not p.is_absolute():
                p = source_directory / p
            name = p.name
            local = directory / name
            if local.exists():
                raise ValueError('Duplicate vendor link input basename')
            raw = p.read_bytes()
            output, aliases = rename_imports(raw) if p.suffix.lower() == '.obj' else (raw, {})
            if name.lower() == 'ordered.lib':
                import import_thunks
                import keyboard_format
                definitions = json.loads((root / 'decomp/matching.json').read_text())['global_symbols']
                keyboard_format.order_region(original, definitions)
                start, count = import_thunks.GROUPS[1]
                if (start % 8 or definitions['_GlobalFree@4']['va'] != 0x400000 + start or
                        definitions[keyboard_format.BEFORE]['va'] != 0x400000 + start + (count-1)*6):
                    raise ValueError('Original keyboard thunk-group alignment evidence differs')
                output, thunk_alignment = align_keyboard_thunk_group(raw)
                thunk_alignment.update(original_group_rva=start, original_group_thunks=count)
            local.write_bytes(output)
            hashes[str(p)] = sha(raw)
            hashes[str(local)] = sha(output)
            copies.append(dict(original=str(p), copy=str(local), aliases=aliases,
                               section_payloads_unchanged=True))
            if name.lower() in stems:
                game_objects[stems[name.lower()]] = local
            args.append(windows_path(local))
            local_arguments[args[-1]] = local.name
            continue
        args.append(arg)
    if set(game_objects) != set(game):
        raise ValueError('Vendor link lost a complete game translation unit')
    metadata, artifacts = build_game_metadata(root, original)
    hashes.update({str(p): sha(p.read_bytes()) for p in artifacts})
    for obj in metadata:
        if default_libraries([obj], compiler, root) != defaults:
            raise ValueError('Game metadata changed compiler default libraries')
        local = directory / obj.name
        local.write_bytes(obj.read_bytes())
        hashes[str(local)] = sha(local.read_bytes())
        args.append(windows_path(local))
        local_arguments[args[-1]] = local.name
    image_name = 'Ign_win.exe' if os.name == 'nt' else link_debug_paths.IMAGE_NAME
    pdb_name = 'Ign_win.pdb' if os.name == 'nt' else link_debug_paths.PDB_NAME
    args += ['/ENTRY:WinMainCRTStartup', '/OUT:' + image_name,
             '/MAP:link.map', '/PDB:' + pdb_name, '/VERBOSE']
    env = os.environ.copy()
    for key in ('LINK', '_LINK_', '_LIB_', 'LIBPATH'):
        env.pop(key, None)
    env.update(LIB=windows_path(compiler / 'lib'), WINEDEBUG='-all',
               WINEPREFIX=os.environ.get('IGNITION_MATCH_WINEPREFIX', str(root.parent / 'runtime/wine-msvc420')))
    image, map_path = directory / 'Ign_win.exe', directory / 'link.map'
    seeds = windows_debug.prepare_pdb(root, original, compiler, image.with_suffix('.pdb'), env)
    hashes.update({str(p): sha(p.read_bytes()) for p in seeds})
    command_prefix = [str(compiler / 'bin/LINK.EXE')] if os.name == 'nt' else ['wine', str(compiler / 'bin/LINK.EXE')]
    primary_command = command_prefix
    primary_args = args
    primary_host = dict(platform=sys.platform)
    if sys.platform == 'linux':
        runner, recipe = build_link_host.verified_host(root, compiler)
        primary_command = [str(runner), str(compiler / 'bin/LINK.EXE')]
        primary_args = [local_arguments.get(arg, arg) for arg in args]
        primary_host.update(recipe, executable=str(runner))
        hashes[str(runner)] = recipe['executable_sha256']
    response = directory / 'link.rsp'
    response.write_text(''.join('"' + a + '"\n' for a in primary_args), encoding='cp1252')
    write_json(directory / 'arguments.json', primary_args)
    with link_debug_paths.output_environment(directory, env, pefile.PE(data=original).FILE_HEADER.TimeDateStamp) as link_env, (directory / 'link.log').open('wb') as log:
        result = subprocess.run([*primary_command, '@link.rsp'], cwd=directory, env=link_env,
                                stdout=log, stderr=subprocess.STDOUT, timeout=180)
    log = (directory / 'link.log').read_text(errors='replace')
    report = dict(schema_version=1, state='linked_vendor_unverified' if not result.returncode else 'link_failed',
                  runtime_mode='pinned_vendor_defaults', primary_link_host=primary_host, inputs=prepared['inputs'],
                  production_inputs=str(prepared_path), game_translation_units=len(game),
                  excluded_manual_crt_owners=0,
                  excluded_reconstructed_crt_units=0,
                  archive_checkpoint_objects=0,
                  excluded_inputs=[],
                  default_libraries_disabled=False, default_libraries=defaults, symbol_aliases=ALIASES,
                  import_thunk_alignment=thunk_alignment,
                  metadata_copies=copies, vendor_entry_authentication=native_entries,
                  original_instruction_bytes_used=False, game_instruction_bytes_changed=False,
                  image_equality_certified=False, layout_recipe_recovered=False, executed=False,
                  exit_code=result.returncode,
                  unresolved=sorted(set(re.findall(r'unresolved external symbol ([^\r\n]+)', log))),
                  duplicate_definitions=sorted(set(re.findall(r'error LNK2005: ([^\r\n]+)', log))),
                  artifact_hashes=hashes)
    if not result.returncode:
        try:
            report['debug_misc_reserved'] = verify_misc_reserved(image.read_bytes())
            code = audit(game_objects, image, map_path, map_reader=game_map)
            if code['blocked_functions']:
                code, private = resolve(game_objects, {s: game[s]['command'][-1] for s in game},
                    image, map_path, directory, args, command_prefix, env, code, {}, map_reader=game_map)
                hashes.update(private['artifact_hashes'])
                report['private_binding_proof'] = private
            if code['blocked_functions']:
                raise ValueError('Vendor link leaves unresolved game operands')
            recipe = json.loads((root / 'decomp/imports.json').read_text())
            report['linked_imports'] = check_imports(image, recipe)
            symbols = game_map(map_path.read_text())
            report.update(verify_game_layouts(root, original, image, symbols, game_objects, code, prepared, log, private=report.get('private_binding_proof')))
            vendor_publics = {n: v for n, v in symbols.items() if re.match(r'(?i)^LIBC(?:\.lib)?:', v['owner'])}
            if not vendor_publics or symbols['_WinMainCRTStartup']['address'] != pefile.PE(str(image)).OPTIONAL_HEADER.ImageBase + pefile.PE(str(image)).OPTIONAL_HEADER.AddressOfEntryPoint:
                raise ValueError('Vendor runtime entry or actual library contribution missing')
            write_json(directory / 'linked-game-code.json', code)
            image_hash = sha(image.read_bytes())
            if image_hash != report['debug_misc_reserved']['linker_output_sha256']:
                raise ValueError('Primary linker output changed during verification')
            report.update(image=str(image), image_sha256=image_hash, map=str(map_path),
                          linked_game_code={k: code[k] for k in ('retained_functions', 'verified_functions', 'blocked_functions')},
                          linked_game_code_report=str(directory / 'linked-game-code.json'),
                          vendor_public_symbols=len(vendor_publics),
                          vendor_archive_members=sorted({v['owner'] for v in vendor_publics.values()}),
                          vendor_original_code_coverage_certified=False, compiler_library_instruction_bytes_used=True)
        except ValueError as error:
            report.update(state='vendor_validation_failed', validation_error=str(error))
    hashes.update({str(p): sha(p.read_bytes()) for p in directory.iterdir() if p.is_file()})
    if input_hashes(root) != prepared['inputs'] or any(sha(Path(p).read_bytes()) != h for p, h in hashes.items()):
        raise ValueError('Vendor link inputs/artifacts changed')
    toolchain(root)
    write_json(directory / 'result.json', report)
    print('Vendor runtime link:', report['state'], '; game owners:', len(game), '; source CRT owners:', 0)
    return directory / 'result.json'
