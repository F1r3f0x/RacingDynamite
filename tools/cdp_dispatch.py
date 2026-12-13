"""Authenticate source-built writable CDP dispatch/state data and complete code."""
import argparse
import json
from pathlib import Path
import struct

from matching_build import ROOT, input_hashes
from matching_core import Coff, compare_function, sha
from windows_tracking import inside, inventory, load_target

SOURCE = 'decomp/src/menu.c'
HEADER = 'decomp/include/menu.h'
DATA_SOURCE = 'decomp/metadata/cdp_dispatch.c'
ENTRY = '_Cdp_DecompressRLE'
CALLER = '_Menu_CdpDecodeFrame'
TABLE = '_g_menuCdpDispatchTable'
STREAM = '_g_menuCdpDecodeStream'
ENTRY_RVA = 0x99abc
ENTRY_BYTES = 217
TABLE_VA = 0x499b95
STREAM_VA = 0x499f95
OFFSETS = (152,) * 246 + (28, 40, 49, 58, 67, 76, 92, 111, 130, 161)
LITERALS = {'$T28132': (0x479140, 0.0), '$T28173': (0x479200, 0.01)}


def render(entry_va):
    """Semantic initialized table followed by the original null stream slot."""
    return struct.pack('<257I', *(entry_va + n for n in OFFSETS), 0)


def definitions(coff, name):
    return [s for s in coff.symbols.values()
            if s['name'] == name and (s['section'] != 0 or s['value'])]


def compiled_record(coff, entry_va):
    found = {name: definitions(coff, name) for name in (TABLE, STREAM)}
    views = [s for s in coff.symbols.values() if s['name'] == ENTRY]
    if any(len(v) != 1 for v in found.values()) or len(views) != 1:
        raise ValueError('CDP data/code backing is missing or duplicated')
    table, stream = (found[n][0] for n in (TABLE, STREAM))
    entry = views[0]
    if (table['section'] <= 0 or table['storage'] != 2 or table['type'] != 0
            or stream['section'] != table['section'] or stream['storage'] != 2
            or stream['type'] != 0 or stream['value'] != table['value'] + 1024
            or entry['section'] != 0 or entry['value'] != 0 or entry['storage'] != 2 or entry['type'] != 0):
        raise ValueError('CDP table/state ownership, type or relative placement differs')
    if any(sec['flags'] & 0x20 for sec in coff.sections) or any(s['section'] > 0 and s['type'] & 0x20 for s in coff.symbols.values()):
        raise ValueError('CDP metadata producer must not define runtime instructions')
    section = coff.sections[table['section'] - 1]
    if (section['flags'] & 0xc0000040 != 0xc0000040
            or section['flags'] & 0x200000a0 or len(section['data']) != section['size']):
        raise ValueError('CDP span requires initialized writable non-code storage')
    start, end = table['value'], stream['value'] + 4
    if not (start == 0 and end == section['size'] == 1028):
        raise ValueError('CDP span must cover its complete initialized source contribution')
    def section_record(s):
        aux = s.get('aux', b'')
        return (s['name'] == '.data' and s['storage'] == 3 and s['type'] == 0
                and s['value'] == 0 and len(aux) == 18
                and struct.unpack_from('<IH', aux) == (section['size'], len(section['relocations'])))
    if any(s['section'] == table['section'] and start <= s['value'] < end
           and s['storage'] in (2, 3, 6) and s['name'] not in (TABLE, STREAM)
           and not section_record(s) for s in coff.symbols.values()):
        raise ValueError('Foreign storage/labels inside CDP dispatch span')
    refs = [(o - start, name, kind) for o, name, kind in section['relocations']
            if start - 3 <= o < end]
    if refs != [(i * 4, ENTRY, 6) for i in range(256)]:
        raise ValueError('CDP initializer requires all256 exact DIR32 function targets')
    raw = section['data'][start:end]
    if raw != struct.pack('<257I', *OFFSETS, 0):
        raise ValueError('CDP initializer lost a handler addend or null state')
    return render(entry_va), dict(section=table['section'], table_offset=start,
                                 stream_offset=stream['value'], initialized_bytes=1028,
                                 pointer_relocations=256, table_entries=256)


def validate_literals(coff, config, original_pe):
    result = []
    for name, (va, number) in LITERALS.items():
        found = definitions(coff, name)
        if len(found) != 1:
            raise ValueError('CDP-context literal binding missing: ' + name)
        symbol = found[0]
        if symbol['section'] <= 0:
            raise ValueError('CDP-context literal cannot be external or absolute')
        section = coff.sections[symbol['section'] - 1]
        at = symbol['value']
        expected = struct.pack('<d', number)
        if (symbol['storage'] != 3 or symbol['type'] != 0 or at < 0
                or at + 8 > section['size'] or len(section['data']) != section['size']
                or section['flags'] & 0xe00000e0 != 0x40000040
                or section['data'][at:at + 8] != expected
                or any(at - 3 <= off < at + 8 for off, _, _ in section['relocations'])
                or original_pe.get_data(va - 0x400000, 8) != expected
                or config['global_symbols'].get(name, {}).get('va') != va):
            raise ValueError('CDP-context private numeric identity differs: ' + name)
        result.append(dict(symbol=name, original_va=hex(va), bytes=8, sha256=sha(expected)))
    # Bind the original zero FCOM and the two actual centisecond FADD operands,
    # rather than inferring an original address from a source numeric value.
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for va, mnemonic, operand in [(0x4043a5, 'fcom', 'qword ptr [0x479140]'),
                                  (0x40abbf, 'fadd', 'qword ptr [0x479200]'),
                                  (0x40ad56, 'fadd', 'qword ptr [0x479200]')]:
        instructions = list(md.disasm(original_pe.get_data(va - 0x400000, 6), va))
        if (len(instructions) != 1 or instructions[0].mnemonic != mnemonic
                or instructions[0].op_str != operand):
            raise ValueError('Original private numeric operand evidence differs')
    return result


def validate(root=ROOT, manifest_path=None, data_manifest_path=None, data_object_path=None):
    import pefile
    target, original = load_target(root)
    original_pe = pefile.PE(data=original)
    base = int(target['image_base'], 16)
    body = original_pe.get_data(ENTRY_RVA, ENTRY_BYTES)
    if sha(body) != '289cb4298058ba41dbf0b927496ffb4832d4652985bc0fffed7f6908547402e7':
        raise ValueError('Original CDP body identity differs')
    expected = render(base + ENTRY_RVA)
    if (original_pe.get_data(TABLE_VA - base, len(expected)) != expected
            or base + ENTRY_RVA + ENTRY_BYTES != TABLE_VA
            or TABLE_VA + 1024 != STREAM_VA):
        raise ValueError('Original CDP table/state fields or code adjacency differ')
    region = original_pe.get_section_by_rva(TABLE_VA - base)
    if (region is None or STREAM_VA - base + 4 > region.VirtualAddress + region.SizeOfRawData
            or region.Characteristics & 0xe00000e0 != 0xc0000040):
        raise ValueError('Original CDP control span must be file-backed writable data')
    config = json.loads((root / 'decomp/matching.json').read_text())
    for name, va in [(TABLE, TABLE_VA), (STREAM, STREAM_VA),
                     *((n, v[0]) for n, v in LITERALS.items())]:
        binding = config['global_symbols'].get(name)
        if not binding or binding['va'] != va or not inside(root, binding['evidence']).is_file():
            raise ValueError('CDP correspondence/evidence differs: ' + name)
    result = dict(initialized_bytes=1028, table_entries=256, table_va=hex(TABLE_VA),
                  stream_va=hex(STREAM_VA), original_entry_rva=hex(ENTRY_RVA),
                  original_entry_bytes=ENTRY_BYTES, original_body_sha256=sha(body),
                  sha256=sha(expected), compiled=False, exact_executable_equality=False)
    if manifest_path is None:
        return result
    path = Path(manifest_path).resolve()
    if not path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('CDP control data requires a production matching manifest')
    manifest = json.loads(path.read_text())
    required = {f['source_path'] for f in inventory(root) if f['analysis_stage'] == 'reconstructed'}
    if (manifest['inputs'] != input_hashes(root) or set(manifest['objects']) != required
            or manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('CDP control data requires fresh complete production owners and compiler lock')
    objects = {}
    for source, item in manifest['objects'].items():
        if item['exit_code'] or not item['sha256']:
            raise ValueError('CDP control data requires every complete owner to compile')
        data = inside(root, item['object']).read_bytes()
        if sha(data) != item['sha256']:
            raise ValueError('CDP consumer object differs from manifest')
        objects[source] = Coff(data)
    coff = objects[SOURCE]
    if data_manifest_path is None:
        raise ValueError('CDP control span requires a complete source-built data manifest')
    data_path = Path(data_manifest_path).resolve()
    if not data_path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('CDP data producer manifest must remain inside matching builds')
    data_manifest = json.loads(data_path.read_text())
    if (data_manifest['inputs'] != input_hashes(root) or set(data_manifest['objects']) != {DATA_SOURCE}
            or data_manifest['toolchain_lock'] != manifest['toolchain_lock']):
        raise ValueError('Stale or partial CDP data translation unit')
    item = data_manifest['objects'][DATA_SOURCE]
    if item['exit_code'] or not item['sha256']:
        raise ValueError('Complete CDP data producer failed compilation')
    data_raw = (Path(data_object_path) if data_object_path is not None else inside(root, item['object'])).read_bytes()
    if sha(data_raw) != item['sha256']:
        raise ValueError('CDP data producer object differs from manifest')
    data_coff = Coff(data_raw)
    row, placement = compiled_record(data_coff, base + ENTRY_RVA)
    if row != expected:
        raise ValueError('Complete compiled CDP control span differs')
    from verify_matching import address_correspondences
    mapped = address_correspondences(root, target, inventory(root), config['global_symbols'])
    for name, rva, size in [(ENTRY, ENTRY_RVA, ENTRY_BYTES), (CALLER, 0x12610, 48),
                            ('_Menu_DrawNotifications', 0x4380, 99)]:
        code, refs = coff.function(name)
        if compare_function(original_pe.get_data(rva, size), code, base + rva, refs, mapped)['state'] != 'relocation_match':
            raise ValueError('Complete CDP/literal consumer differs: ' + name)
    if coff.function(ENTRY)[1] != [(2, STREAM, 6), (18, TABLE, 6), (163, STREAM, 6)]:
        raise ValueError('CDP body does not use the live table/saved-stream operands')
    literals = validate_literals(coff, config, original_pe)
    for source, consumer in objects.items():
        if any(definitions(consumer, name) for name in (TABLE, STREAM)):
            raise ValueError('Duplicate CDP backing in complete code owner: ' + source)
        if source == SOURCE:
            continue
        if any(definitions(consumer, name) for name in LITERALS):
            raise ValueError('Foreign CDP backing/private name in complete owner: ' + source)
    result.update(compiled=True, source=SOURCE, manifest_sha256=sha(path.read_bytes()),
                  source_object_sha256=manifest['objects'][SOURCE]['sha256'],
                  data_source=DATA_SOURCE, data_manifest_sha256=sha(data_path.read_bytes()),
                  data_object_sha256=sha(data_raw),
                  complete_code_units=len(objects), code_objects_unmodified=True,
                  literal_bindings=literals, **placement)
    return result


def validate_linked(manifest_path, image_path, map_path, root=ROOT, data_bundle_path=None):
    """Bind writable linked cells from public source/map anchors, never operands."""
    import pefile
    from linked_code import read_map, section_bases, verify_function
    if data_bundle_path is None:
        raise ValueError('Linked CDP proof requires its fresh data bundle')
    bundle = validate_bundle(data_bundle_path, manifest_path, root)
    proof = bundle['validation']
    manifest = json.loads(Path(manifest_path).read_text())
    coff = Coff(inside(root, manifest['objects'][SOURCE]['object']).read_bytes())
    raw = Path(image_path).read_bytes()
    image = pefile.PE(data=raw)
    symbols = read_map(Path(map_path).read_text(encoding='ascii'))
    if any(name not in symbols for name in (ENTRY, CALLER, TABLE, STREAM)):
        raise ValueError('Linked CDP source anchors are missing')
    if any(not symbols[name]['owner'].replace('\\','/').lower().endswith('/menu.obj')
           and symbols[name]['owner'].lower() != 'menu.obj' for name in (ENTRY, CALLER)):
        raise ValueError('Linked CDP anchors have foreign ownership')
    if any(not symbols[name]['owner'].replace('\\','/').lower().endswith('cdp_dispatch.obj') for name in (TABLE, STREAM)):
        raise ValueError('Linked CDP data anchors have foreign ownership')
    entry, stream, table = symbols[ENTRY]['address'], symbols[STREAM]['address'], symbols[TABLE]['address']
    if stream != table + 1024:
        raise ValueError('Linked CDP table/state adjacency differs')
    rva = table - image.OPTIONAL_HEADER.ImageBase
    containers = [s for s in image.sections if s.VirtualAddress <= rva and
                  rva + 1028 <= s.VirtualAddress + min(s.Misc_VirtualSize, s.SizeOfRawData)]
    if (len(containers) != 1 or containers[0].Characteristics & 0xe00000e0 != 0xc0000040
            or image.get_data(rva, 1028) != render(entry)):
        raise ValueError('Complete linked writable CDP table/state differs')
    fixups = [item.rva for block in getattr(image, 'DIRECTORY_ENTRY_BASERELOC', [])
              for item in block.entries if item.type == 3 and rva <= item.rva < rva + 1028]
    if sorted(fixups) != [rva + i * 4 for i in range(256)]:
        raise ValueError('Linked CDP pointer base relocations differ')
    for name in (ENTRY, CALLER):
        body, _ = coff.function(name)
        at = symbols[name]['address']
        linked = image.get_data(at - image.OPTIONAL_HEADER.ImageBase, len(body))
        if verify_function(coff, name, linked, at, symbols, section_bases(coff, symbols), {})['state'] != 'verified':
            raise ValueError('Complete linked CDP consumer is unresolved or different')
    return dict(initialized_bytes=1028, table_entries=256, highlow_relocations=256,
                table_va=hex(table), stream_va=hex(stream), entry_va=hex(entry),
                linked_span_sha256=sha(render(entry)), source_manifest_sha256=proof['manifest_sha256'],
                image_sha256=sha(raw), map_sha256=sha(Path(map_path).read_bytes()),
                inferred_from_instruction_operands=False,
                original_code_table_adjacency_recovered=table == entry + 217,
                original_absolute_layout_recovered=False, exact_executable_equality=False)


def validate_bundle(path, production_manifest, root=ROOT):
    from matching_build import toolchain
    toolchain(root)
    d = json.loads(Path(path).read_text())
    if (d['inputs'] != input_hashes(root) or
            d['production_manifest_sha256'] != sha(Path(production_manifest).read_bytes())):
        raise ValueError('Stale CDP data support bundle')
    for key in ('object', 'source_manifest', 'source_object', 'source_log'):
        if sha(inside(root, d[key]).read_bytes()) != d[key + '_sha256']:
            raise ValueError('CDP support artifact differs: ' + key)
    source = json.loads(inside(root, d['source_manifest']).read_text())
    item = source['objects'].get(DATA_SOURCE)
    if (not item or item['exit_code'] or item['sha256'] != d['object_sha256']
            or d['source_object_sha256'] != d['object_sha256']):
        raise ValueError('CDP support is not the literal complete data producer output')
    result = validate(root, manifest_path=production_manifest,
                      data_manifest_path=inside(root, d['source_manifest']),
                      data_object_path=inside(root, d['object']))
    if d['validation'] != result:
        raise ValueError('CDP source/consumer validation differs')
    return d


def build(production_manifest, root=ROOT):
    import shutil
    import uuid
    from matching_build import build as compile_units, write_json
    compiled = compile_units(root, [DATA_SOURCE])
    source = json.loads(compiled.read_text())
    item = source['objects'][DATA_SOURCE]
    if item['exit_code'] or not item['sha256']:
        raise ValueError('CDP data producer did not compile')
    directory = root / 'build/matching' / uuid.uuid4().hex
    directory.mkdir()
    for original, dest in [(compiled, 'source-build.json'),
                           (inside(root, item['object']), 'cdp_dispatch.obj'),
                           (inside(root, item['log']), 'source.log')]:
        shutil.copy2(original, directory / dest)
    result = validate(root, manifest_path=production_manifest,
                      data_manifest_path=directory / 'source-build.json',
                      data_object_path=directory / 'cdp_dispatch.obj')
    d = dict(schema_version=1, inputs=input_hashes(root),
             production_manifest_sha256=sha(Path(production_manifest).read_bytes()),
             validation=result, original_instruction_bytes_used=False,
             runtime_code_bytes=0, exact_executable_equality=False)
    for key, name in [('object', 'cdp_dispatch.obj'), ('source_manifest', 'source-build.json'),
                      ('source_object', 'cdp_dispatch.obj'), ('source_log', 'source.log')]:
        d[key] = (directory / name).relative_to(root).as_posix()
        d[key + '_sha256'] = sha((directory / name).read_bytes())
    path = directory / 'cdp-dispatch.json'
    write_json(path, d)
    validate_bundle(path, production_manifest, root)
    print('Validated source-built CDP control data:', path)
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path)
    parser.add_argument('--data-manifest', type=Path)
    parser.add_argument('--build', action='store_true')
    args = parser.parse_args()
    if args.build:
        if args.manifest is None:
            parser.error('--build requires a complete production --manifest')
        build(args.manifest)
    else:
        print(json.dumps(validate(manifest_path=args.manifest, data_manifest_path=args.data_manifest), indent=2))


if __name__ == '__main__':
    main()
