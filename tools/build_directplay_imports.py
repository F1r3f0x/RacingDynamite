"""Build the original ordinal-only DPLAYX import library with the pinned librarian."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import uuid

from matching_build import ROOT, input_hashes, toolchain, windows_path
from matching_core import Coff
from windows_imports import validate as validate_imports
from windows_tracking import inside, load_target, pe_inventory

# These are local COFF labels, not asserted DLL export names. The original calls
# and SDK declarations establish argument cleanup; the DLL imports stay ordinal.
BINDINGS = (('_DirectPlayCreate@12', 1, 12, 0x5a851),
            ('_DirectPlayEnumerate@8', 2, 8, 0x5a696))


def resolve_bindings(recipe, definitions, original, root=ROOT):
    descriptors = [d for d in recipe['descriptors'] if d['dll'].upper() == 'DPLAYX.DLL']
    if len(descriptors) != 1:
        raise ValueError('Expected the original DPLAYX.dll descriptor')
    descriptor = descriptors[0]
    imports = descriptor['imports']
    if len(imports) != 2 or any(i['name'] is not None for i in imports):
        raise ValueError('DPLAYX imports must remain two unnamed ordinals')
    if sorted(i['ordinal'] for i in imports) != [1, 2]:
        raise ValueError('Original DPLAYX ordinal set differs')
    _, sections = pe_inventory(original)

    def take(va, count):
        rva = va - recipe['image_base']
        for section in sections:
            delta = rva - section['rva']
            if 0 <= delta and delta + count <= section['raw_size']:
                offset = section['raw_offset'] + delta
                return original[offset:offset + count], section
        raise ValueError('Original thunk/call is not file backed')

    result = []
    for symbol, ordinal, arguments, call_rva in BINDINGS:
        definition = definitions.get(symbol)
        if definition is None or not inside(root, definition['evidence']).is_file():
            raise ValueError('Missing evidenced source-label correspondence: ' + symbol)
        va = definition['va']
        thunk, section = take(va, 6)
        if not section['executable'] or thunk[:2] != b'\xff\x25':
            raise ValueError('Original import thunk is not an indirect JMP')
        imported = next(i for i in imports if i['ordinal'] == ordinal)
        iat = recipe['image_base'] + imported['iat_rva']
        if struct.unpack_from('<I', thunk, 2)[0] != iat:
            raise ValueError('Original thunk targets the wrong ordinal IAT slot')
        call_va = recipe['image_base'] + call_rva
        call, call_section = take(call_va, 5)
        if (not call_section['executable'] or call[0] != 0xe8 or
                call_va + 5 + struct.unpack_from('<i', call, 1)[0] != va):
            raise ValueError('Original caller does not call the bound thunk')
        result.append(dict(symbol=symbol, ordinal=ordinal, argument_bytes=arguments,
                           dll=descriptor['dll'], thunk_va=va, iat_va=iat, call_rva=call_rva))
    return result


def definition_text(bindings):
    if [(b['symbol'], b['ordinal'], b['argument_bytes']) for b in bindings] != [
            (s, o, n) for s, o, n, _ in BINDINGS]:
        raise ValueError('Unsupported or reordered local import bindings')
    if any(b['dll'].upper() != 'DPLAYX.DLL' for b in bindings):
        raise ValueError('Wrong DLL identity for DirectPlay imports')
    return 'LIBRARY DPLAYX.dll\nEXPORTS\n' + ''.join(
        '    ' + b['symbol'][1:] + ' @' + str(b['ordinal']) + ' NONAME\n' for b in bindings)


def archive_records(raw):
    if not raw.startswith(b'!<arch>\n'):
        raise ValueError('Expected a COFF library archive')
    offset = 8
    while offset < len(raw):
        start = offset
        header = raw[offset:offset + 60]
        if len(header) != 60 or header[58:] != b'`\n':
            raise ValueError('Truncated library member header')
        try:
            size = int(header[48:58])
        except ValueError as error:
            raise ValueError('Invalid library member size') from error
        if size < 0 or offset + 60 + size > len(raw):
            raise ValueError('Truncated library member')
        name = header[:16].rstrip()
        data = raw[offset + 60:offset + 60 + size]
        offset += 60 + size + (size & 1)
        if offset > len(raw):
            raise ValueError('Missing library member alignment')
        yield start, name, data


def archive_members(raw):
    for _, name, member in archive_records(raw):
        if name not in (b'/', b'//'):
            yield member


def descriptor_dll(data):
    # VC4.2 LIB emits one legacy descriptor COFF with a 224-byte optional header.
    # Parse that non-code dialect separately; the strict function reader stays strict.
    machine, count, _, _, _, optional, _ = struct.unpack_from('<HHIIIHH', data)
    if machine != 0x14c or count != 2 or optional != 224:
        raise ValueError('Unsupported legacy import descriptor')
    if len(data) < 20 + optional + count * 40 or struct.unpack_from('<H', data, 20)[0] != 0x10b:
        raise ValueError('Truncated legacy import descriptor')
    sections = {}
    for index in range(count):
        offset = 20 + optional + index * 40
        name = data[offset:offset + 8].rstrip(b'\0')
        size, raw_offset = struct.unpack_from('<II', data, offset + 16)
        flags = struct.unpack_from('<I', data, offset + 36)[0]
        if raw_offset + size > len(data) or flags & 0x20 or name in sections:
            raise ValueError('Invalid/non-data import descriptor section')
        sections[name] = data[raw_offset:raw_offset + size]
    if set(sections) != {b'.idata$2', b'.idata$6'} or sections[b'.idata$2'] != b'\0' * 20:
        raise ValueError('Unexpected import descriptor material')
    return sections[b'.idata$6'].rstrip(b'\0').decode('ascii')


def validate_library(raw, bindings):
    expected = {b['symbol']: b for b in bindings}
    found, dlls, auxiliary = {}, [], []
    for member in archive_members(raw):
        if len(member) < 20:
            raise ValueError('Truncated COFF library object')
        if struct.unpack_from('<H', member, 16)[0]:
            dlls.append(descriptor_dll(member))
            continue
        coff = Coff(member)
        names = {s['name'] for s in coff.symbols.values() if s['section'] > 0 and s['storage'] == 2}
        sections = {coff.take(20 + i * 40, 8).rstrip(b'\0').decode('ascii'): s
                    for i, s in enumerate(coff.sections)}
        selected = names & expected.keys()
        if not selected:
            if names == {'__NULL_IMPORT_DESCRIPTOR'}:
                if set(sections) != {'.idata$3'} or sections['.idata$3']['data'] != b'\0' * 20:
                    raise ValueError('Invalid null import descriptor')
            elif names == {'\x7fDPLAYX_NULL_THUNK_DATA'}:
                if set(sections) != {'.idata$4', '.idata$5'} or any(
                        s['data'] != b'\0' * 4 for s in sections.values()):
                    raise ValueError('Invalid null import thunk data')
            else:
                raise ValueError('Unexpected library object definitions')
            auxiliary.append(tuple(sorted(names)))
            continue
        if len(selected) != 1:
            raise ValueError('Ambiguous import library object')
        name = selected.pop()
        if name in found or names != {name, '__imp_' + name}:
            raise ValueError('Duplicate/wrong import library symbols')
        if set(sections) != {'.text', '.idata$4', '.idata$5'}:
            raise ValueError('Ordinal library object contains unexpected sections/names')
        if (sections['.text']['data'] != b'\xff\x25\0\0\0\0' or
                sections['.text']['relocations'] != [(2, '__imp_' + name, 6)]):
            raise ValueError('Unexpected pinned-librarian import JMP')
        token = struct.pack('<I', 0x80000000 | expected[name]['ordinal'])
        if any(sections[n]['data'] != token or sections[n]['relocations'] for n in ('.idata$4', '.idata$5')):
            raise ValueError('Library ordinal/name lookup differs from original')
        found[name] = expected[name]['ordinal']
    if (dlls != ['DPLAYX.dll'] or set(found) != set(expected) or len(auxiliary) != 2 or
            set(auxiliary) != {('__NULL_IMPORT_DESCRIPTOR',), ('\x7fDPLAYX_NULL_THUNK_DATA',)}):
        raise ValueError('Incomplete/wrong-DLL DirectPlay import library')
    return dict(dll=dlls[0], ordinals=found, local_source_labels_only=True,
                guessed_dll_export_names=False, original_instruction_bytes_used=False)


def build(root=ROOT, directory=None):
    validate_imports(root)
    _, original = load_target(root)
    config = json.loads((root / 'decomp/matching.json').read_text())
    recipe = json.loads((root / 'decomp/imports.json').read_text())
    bindings = resolve_bindings(recipe, config['global_symbols'], original, root)
    compiler = toolchain(root)
    directory = directory or root / 'build/directplay-imports' / uuid.uuid4().hex
    directory = directory.resolve()
    if not directory.is_relative_to(root.resolve()) or directory.exists():
        raise ValueError('Use a new output directory inside the repository')
    directory.mkdir(parents=True)
    definition = directory / 'DPLAYX.def'
    library = directory / 'DPLAYX.LIB'
    definition.write_text(definition_text(bindings), encoding='ascii', newline='\n')
    env = os.environ.copy()
    for name in ('LIB', 'LINK', '_LINK_'):
        env.pop(name, None)
    env.update(WINEDEBUG='-all', WINEPREFIX=os.environ.get(
        'IGNITION_MATCH_WINEPREFIX', str(root.parent / 'runtime/wine-msvc420')))
    prefix = [] if os.name == 'nt' else ['wine']
    command = prefix + [str(compiler / 'bin/LIB.EXE'), '/NOLOGO', '/MACHINE:I386',
                        '/DEF:' + windows_path(definition), '/OUT:' + windows_path(library)]
    process = subprocess.run(command, cwd=directory, env=env, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, timeout=60)
    (directory / 'librarian.log').write_bytes(process.stdout)
    if process.returncode:
        raise ValueError('Pinned librarian failed; inspect ' + str(directory / 'librarian.log'))
    validation = validate_library(library.read_bytes(), bindings)
    digest = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
    manifest = dict(schema_version=1, inputs=input_hashes(root), bindings=bindings,
                    command=command, librarian_sha256=digest(compiler / 'bin/LIB.EXE'),
                    definition_sha256=digest(definition), library=str(library.relative_to(root)),
                    library_sha256=digest(library), validation=validation,
                    exact_executable_equality=False)
    toolchain(root)
    path = directory / 'manifest.json'
    path.write_text(json.dumps(manifest, indent=2) + '\n')
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, help='New output directory inside the repository')
    args = parser.parse_args()
    try:
        print('Validated DPLAYX import library manifest:', build(directory=args.output))
    except (ValueError, OSError, struct.error, subprocess.SubprocessError) as error:
        print('[FAIL]', error, file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
