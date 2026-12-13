"""Link the complete Windows port with VC4.2 and the recovered game data."""
import json
import os
from pathlib import Path
import subprocess
import uuid

import pefile
from build_directinput_imports import build as directinput
from build_directplay_imports import build as directplay
from build_link_host import verified_host
import cdp_dispatch
import code_order
import lisa_command_tables
import lisa_line_tables
from link_production import response_bytes, validate_build
from linked_code import audit
from linked_private import debug_symbols, filename, public_symbol_schema
from matching_build import build, input_hashes, toolchain, windows_path, write_json
from matching_core import Coff
from port_behavior import sha
import renderer_fragments
import renderer_state
from vendor_runtime import build_game_metadata, default_libraries, game_map, rename_imports
import windows_resources
import windows_stack
from windows_tracking import load_target
import windows_zero_fill


def verify_game_image(manifest, directory, image):
    pe = pefile.PE(str(image))
    symbols = game_map((directory/'link.map').read_text())
    if (pe.FILE_HEADER.Machine != 0x14c or pe.OPTIONAL_HEADER.Subsystem != 2 or
            symbols['_WinMainCRTStartup']['address'] != pe.OPTIONAL_HEADER.ImageBase + pe.OPTIONAL_HEADER.AddressOfEntryPoint):
        raise ValueError('Invalid Windows x86 game entry point')
    # Verify the current game objects in the linked PE. Private operands resolve
    # through this image's own file-scoped COFF records; no retail addresses enter.
    game_objects = {source: directory/Path(item['object']).name for source, item in manifest['objects'].items()}
    linked_code = audit(game_objects, image, directory/'link.map', map_reader=game_map)
    if linked_code['blocked_functions']:
        requested = {(f['source'], ref['symbol']) for f in linked_code['functions'] for ref in f['unresolved']}
        records = debug_symbols(image.read_bytes())
        public_symbol_schema(records, pe, symbols)
        private = {}
        by_source = {filename(item['command'][-1]): source for source, item in manifest['objects'].items()}
        for row in records:
            source = by_source.get(filename(row['owner'])) if row['owner'] else None
            if (source, row['name']) in requested and row['storage'] == 3 and row['section'] > 0:
                bindings = private.setdefault(source, {})
                value = pe.OPTIONAL_HEADER.ImageBase + row['value']
                if bindings.setdefault(row['name'], value) != value:
                    raise ValueError('Ambiguous file-scoped linker binding: '+row['name'])
        linked_code = audit(game_objects, image, directory/'link.map', private=private, map_reader=game_map)
    if linked_code['blocked_functions']:
        raise ValueError('Could not verify game objects in the production link')
    write_json(directory/'linked-game-code.json', linked_code)


def link_port(root, manifest_path):
    manifest, objects = validate_build(manifest_path, root)
    compiler = toolchain(root)
    _, original = load_target(root)
    directory = root/'build/production-link'/uuid.uuid4().hex
    directory.mkdir(parents=True)
    hashes = {}

    def install(path, data=None):
        local = directory/path.name
        if local.exists():
            raise ValueError('Duplicate link input: ' + local.name)
        local.write_bytes(path.read_bytes() if data is None else data)
        hashes[str(path)] = sha(path)
        hashes[str(local)] = sha(local)
        return local.name

    inputs = []
    for obj in objects:
        raw = obj.read_bytes()
        if obj == root/manifest['objects'][lisa_command_tables.BODY]['object']:
            raw = lisa_command_tables.bind_packet_loop(raw)
        inputs.append(install(obj, rename_imports(raw)[0]))

    zero = json.loads(windows_zero_fill.build(manifest_path, root).read_bytes())
    renderer = json.loads(renderer_state.build(manifest_path, root).read_bytes())
    metadata, _ = build_game_metadata(root, original)
    resources, _ = windows_resources.build(root, original, directory/'resources')
    stack, _ = windows_stack.build(root, original)
    metadata += [resources, stack, root/zero['object'], lisa_line_tables.build(root)[-1]]
    metadata.extend(root/r['object'] for _, r in renderer_state.regions_in(renderer))
    sources = [cdp_dispatch.DATA_SOURCE, lisa_command_tables.SOURCE]
    data = json.loads(build(root, sources).read_bytes())
    for source in sources:
        item = data['objects'][source]
        obj = root/item['object']
        if item['exit_code'] or sha(obj) != item['sha256']:
            raise ValueError('Incomplete game data producer: ' + source)
        if source == lisa_command_tables.SOURCE:
            inputs.append(install(obj, lisa_command_tables.add_public_views(obj.read_bytes())))
        else:
            cdp_dispatch.compiled_record(Coff(obj.read_bytes()), cdp_dispatch.TABLE_VA - cdp_dispatch.ENTRY_BYTES)
            metadata.append(obj)
    fragment_obj, _, _, _ = renderer_fragments.assemble(root, directory/'renderer')
    metadata.append(fragment_obj)
    inputs.extend(install(obj) for obj in metadata)

    # Preserve the recovered code order for remaining assembly continuations.
    # Use linker symbols. Function extents and addresses may change with C codegen.
    order = json.loads((root/code_order.RECIPE).read_bytes())['regions']
    order = sorted([*order, *renderer_fragments.REGIONS], key=lambda row: row['rva'])
    order_file = directory/'order.txt'
    order_file.write_text(''.join(code_order.linker_name(r['symbol'])+'\n' for r in order), encoding='ascii')
    hashes[str(order_file)] = sha(order_file)
    libs = {p.name.upper(): p for p in (compiler/'lib').iterdir() if p.suffix.lower() == '.lib'}
    for builder in (directplay, directinput):
        proof = json.loads(builder(root).read_bytes())
        lib = root/proof['library']
        if sha(lib) != proof['library_sha256']:
            raise ValueError('Generated DirectX library differs from its manifest')
        libs[lib.name.upper()] = lib
    recipe = json.loads((root/'decomp/imports.json').read_bytes())
    names = [Path(d['dll']).stem.upper()+'.LIB' for d in recipe['descriptors']]
    inputs.extend(install(libs[name]) for name in names)
    defaults = default_libraries([directory/i for i in inputs if i.endswith('.obj')], compiler, root)
    image = directory/'Ign_win.exe'
    args = ['/NOLOGO', '/ENTRY:WinMainCRTStartup', '/SUBSYSTEM:WINDOWS', '/MACHINE:I386',
            '/DEBUG', '/DEBUGTYPE:COFF', '/PDB:NONE', '/INCREMENTAL:NO', '/OPT:NOREF', '/MAP:link.map', '/OUT:'+image.name,
            '/ORDER:@order.txt', '/MERGE:.CRT=.data', *zero['validation']['required_linker_arguments'],
            *('/MERGE:'+src+'='+dst for src,dst in code_order.SECTION_MERGES.items()), *inputs]
    (directory/'link.rsp').write_bytes(response_bytes(args))
    write_json(directory/'arguments.json', args)
    env = {k: v for k, v in os.environ.items() if k.upper() not in ('LINK','_LINK_','LIBPATH','_LIB_')}
    env['LIB'] = windows_path(compiler/'lib')
    command = [str(compiler/'bin/LINK.EXE'), '@link.rsp']
    if os.name != 'nt':
        host, _ = verified_host(root, compiler)
        command.insert(0, str(host))
    with (directory/'link.log').open('wb') as log:
        result = subprocess.run(command, cwd=directory, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=180)
    if result.returncode:
        raise ValueError('VC4.2 production link failed: '+str(directory/'link.log'))
    verify_game_image(manifest, directory, image)
    if manifest['inputs'] != input_hashes(root):
        raise ValueError('Production inputs changed during linking')
    for name in ('arguments.json','link.rsp','link.map','link.log','linked-game-code.json',image.name):
        hashes[str(directory/name)] = sha(directory/name)
    report = directory/'result.json'
    write_json(report, dict(state='linked_vendor_unverified', image=str(image), image_sha256=sha(image),
                            manifest=str(manifest_path), game_translation_units=len(objects), default_libraries=defaults,
                            artifact_hashes=hashes, command=command, image_equality_certified=False))
    return report
