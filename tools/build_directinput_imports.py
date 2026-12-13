"""Build DINPUT's named import with a metadata-only stdcall source-label binding."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import uuid

from build_directplay_imports import archive_members, descriptor_dll
from matching_build import ROOT, input_hashes, toolchain, windows_path
from matching_core import Coff
from windows_imports import validate as validate_imports
from windows_tracking import inside, load_target, pe_inventory

SYMBOL = '_DirectInputCreateA@16'
RENAMES = {'_DirectInputCreateA': SYMBOL,
           '__imp__DirectInputCreateA': '__imp_' + SYMBOL}


def resolve_binding(recipe, definitions, original, root=ROOT):
    descriptors = [d for d in recipe['descriptors'] if d['dll'].upper() == 'DINPUT.DLL']
    if len(descriptors) != 1 or len(descriptors[0]['imports']) != 1:
        raise ValueError('Expected the original single DINPUT import')
    descriptor = descriptors[0]
    imported = descriptor['imports'][0]
    if (imported['name'] != 'DirectInputCreateA' or imported['ordinal'] is not None or
            imported['hint'] != 0):
        raise ValueError('Original DINPUT named lookup differs')
    definition = definitions.get(SYMBOL)
    if definition is None or not inside(root, definition['evidence']).is_file():
        raise ValueError('Missing evidenced DirectInput source-label correspondence')
    _, sections = pe_inventory(original)

    def take(va, count):
        rva = va - recipe['image_base']
        for section in sections:
            delta = rva - section['rva']
            if 0 <= delta and delta + count <= section['raw_size'] and section['executable']:
                offset = section['raw_offset'] + delta
                return original[offset:offset + count]
        raise ValueError('Original DirectInput code is not file backed/executable')

    va = definition['va']
    thunk = take(va, 6)
    iat = recipe['image_base'] + imported['iat_rva']
    if thunk[:2] != b'\xff\x25' or struct.unpack_from('<I', thunk, 2)[0] != iat:
        raise ValueError('Original DirectInput thunk/IAT binding differs')
    for call_rva in (0x55b1a, 0x55cba):
        call_va = recipe['image_base'] + call_rva
        call = take(call_va, 5)
        if call[0] != 0xe8 or call_va + 5 + struct.unpack_from('<i', call, 1)[0] != va:
            raise ValueError('Original DirectInput caller does not target the thunk')
    return dict(symbol=SYMBOL, dll=descriptor['dll'], name=imported['name'], hint=0,
                argument_bytes=16, thunk_va=va, iat_va=iat, call_rvas=[0x55b1a, 0x55cba])


def material(coff, rename=None):
    rename = rename or {}
    return [(s['size'], s['flags'], s['data'], [(p, rename.get(n, n), k) for p, n, k in s['relocations']])
            for s in coff.sections]


def decorate_object(raw):
    """Append two symbol-table names; never change code, data or relocator indices."""
    before = Coff(raw)
    names = [s['name'] for s in before.symbols.values()]
    if any(names.count(n) != 1 for n in RENAMES) or set(names) & set(RENAMES.values()):
        raise ValueError('Missing, duplicate or colliding DirectInput source labels')
    symbol_offset, count = struct.unpack_from('<II', raw, 8)
    strings_at = symbol_offset + count * 18
    size = struct.unpack_from('<I', raw, strings_at)[0]
    if strings_at + size != len(raw):
        raise ValueError('Unexpected data after COFF string table')
    output = bytearray(raw[:strings_at])
    strings = bytearray(raw[strings_at:])
    changed_records = []
    for index, symbol in before.symbols.items():
        if symbol['name'] in RENAMES:
            if symbol['section'] <= 0 or symbol['storage'] != 2:
                raise ValueError('Expected real defined import source labels')
            offset = len(strings)
            strings.extend(RENAMES[symbol['name']].encode('ascii') + b'\0')
            position = symbol_offset + index * 18
            struct.pack_into('<II', output, position, 0, offset)
            changed_records.append(position)
    struct.pack_into('<I', strings, 0, len(strings))
    result = bytes(output + strings)
    after = Coff(result)
    if material(before, RENAMES) != material(after):
        raise ValueError('COFF source-label binding changed runtime sections/relocations')
    for index, symbol in before.symbols.items():
        expected = dict(symbol, name=RENAMES.get(symbol['name'], symbol['name']))
        if after.symbols.get(index) != expected:
            raise ValueError('Unexpected COFF symbol metadata change')
    allowed = {p + i for p in changed_records for i in range(8)}
    if any(a != b and i not in allowed for i, (a, b) in enumerate(zip(raw[:strings_at], result))):
        raise ValueError('Changed bytes outside source-label name fields')
    return result



def archive_member_names(raw):
    list(archive_members(raw))  # Validate complete header/payload bounds first.
    result, offset = [], 8
    while offset < len(raw):
        header = raw[offset:offset + 60]
        size = int(header[48:58])
        name = header[:16].rstrip()
        if name not in (b'/', b'//'):
            result.append(name)
        offset += 60 + size + (size & 1)
    return result


def bind_archive_identity(raw):
    """Keep the seed librarian's bare DLL identity; member/index payloads stay exact."""
    before = list(archive_members(raw))
    if len(before) != 4:
        raise ValueError('Expected four generated DirectInput objects')
    output, offset = bytearray(raw), 8
    while offset < len(raw):
        header = raw[offset:offset + 60]
        size = int(header[48:58])
        if header[:16].rstrip() not in (b'/', b'//'):
            output[offset:offset + 16] = b'DINPUT.dll/'.ljust(16, b' ')
        offset += 60 + size + (size & 1)
    result = bytes(output)
    if list(archive_members(result)) != before or len(result) != len(raw):
        raise ValueError('Archive identity binding changed object payloads or offsets')
    # Linker indexes and any long-name table are not member payloads; verify them too.
    offset = 8
    while offset < len(raw):
        size = int(raw[offset + 48:offset + 58])
        end = offset + 60 + size + (size & 1)
        if raw[offset:offset + 16].rstrip() in (b'/', b'//'):
            if result[offset:end] != raw[offset:end]:
                raise ValueError('Archive identity binding changed linker indexes')
        elif result[offset + 16:end] != raw[offset + 16:end]:
            raise ValueError('Archive identity binding changed non-name metadata')
        offset = end
    return result


def validate_library(raw, binding):
    if archive_member_names(raw) != [b'DINPUT.dll/'] * 4:
        raise ValueError('Bare DLL archive member identity is required by the pinned linker')
    dlls, found, auxiliaries = [], [], []
    for member in archive_members(raw):
        if len(member) < 20:
            raise ValueError('Truncated import object')
        if struct.unpack_from('<H', member, 16)[0]:
            dlls.append(descriptor_dll(member))
            continue
        coff = Coff(member)
        names = {s['name'] for s in coff.symbols.values() if s['section'] > 0 and s['storage'] == 2}
        sections = {coff.take(20 + i * 40, 8).rstrip(b'\0').decode('ascii'): s
                    for i, s in enumerate(coff.sections)}
        if names == {'__NULL_IMPORT_DESCRIPTOR'}:
            if set(sections) != {'.idata$3'} or sections['.idata$3']['data'] != b'\0' * 20:
                raise ValueError('Invalid null descriptor')
            auxiliaries.append('__NULL_IMPORT_DESCRIPTOR')
        elif names == {'\x7fDINPUT_NULL_THUNK_DATA'}:
            if set(sections) != {'.idata$4', '.idata$5'} or any(s['data'] != b'\0' * 4 for s in sections.values()):
                raise ValueError('Invalid null thunk data')
            auxiliaries.append('DINPUT_NULL_THUNK_DATA')
        elif names == {SYMBOL, '__imp_' + SYMBOL}:
            if set(sections) != {'.text', '.idata$4', '.idata$5', '.idata$6'}:
                raise ValueError('Unexpected named import sections')
            text = sections['.text']
            if text['data'] != b'\xff\x25\0\0\0\0' or text['relocations'] != [(2, '__imp_' + SYMBOL, 6)]:
                raise ValueError('Unexpected pinned-librarian import JMP')
            expected = struct.pack('<H', binding['hint']) + binding['name'].encode('ascii') + b'\0'
            named = sections['.idata$6']
            if named['data'] not in (expected, expected + b'\0') or named['relocations']:
                raise ValueError('DLL named lookup differs from original')
            for name in ('.idata$4', '.idata$5'):
                if sections[name]['data'] != b'\0' * 4 or sections[name]['relocations'] != [(0, '.idata$6', 7)]:
                    raise ValueError('Named lookup/IAT relocation differs')
            found.append(SYMBOL)
        else:
            raise ValueError('Unexpected import library definitions')
    if (dlls != ['DINPUT.dll'] or found != [SYMBOL] or
            sorted(auxiliaries) != ['DINPUT_NULL_THUNK_DATA', '__NULL_IMPORT_DESCRIPTOR']):
        raise ValueError('Incomplete/wrong-DLL DirectInput library')
    return dict(dll=dlls[0], name=binding['name'], symbol=SYMBOL, argument_bytes=16,
                runtime_code_patched=False, original_instruction_bytes_used=False)


def build(root=ROOT, directory=None):
    validate_imports(root)
    _, original = load_target(root)
    recipe = json.loads((root / 'decomp/imports.json').read_text())
    definitions = json.loads((root / 'decomp/matching.json').read_text())['global_symbols']
    binding = resolve_binding(recipe, definitions, original, root)
    compiler = toolchain(root)
    directory = (directory or root / 'build/directinput-imports' / uuid.uuid4().hex).resolve()
    if not directory.is_relative_to(root.resolve()) or directory.exists():
        raise ValueError('Use a new output directory inside the repository')
    directory.mkdir(parents=True)
    definition = directory / 'DINPUT.def'
    definition.write_text('LIBRARY DINPUT.dll\nEXPORTS\n    DirectInputCreateA\n', encoding='ascii')
    env = os.environ.copy()
    for name in ('LIB', 'LINK', '_LINK_'):
        env.pop(name, None)
    env.update(WINEDEBUG='-all', WINEPREFIX=os.environ.get(
        'IGNITION_MATCH_WINEPREFIX', str(root.parent / 'runtime/wine-msvc420')))
    prefix = [] if os.name == 'nt' else ['wine']
    seed = directory / 'named.LIB'
    commands = [prefix + [str(compiler / 'bin/LIB.EXE'), '/NOLOGO', '/MACHINE:I386',
                          '/DEF:' + windows_path(definition), '/OUT:' + windows_path(seed)]]

    def invoke(command, log):
        p = subprocess.run(command, cwd=directory, env=env, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, timeout=60)
        (directory / log).write_bytes(p.stdout)
        if p.returncode:
            raise ValueError('Pinned librarian failed; inspect ' + str(directory / log))

    invoke(commands[0], 'named.log')
    members, proofs = [], []
    rebound_material = None
    if archive_member_names(seed.read_bytes()) != [b'DINPUT.dll/'] * 4:
        raise ValueError('Unexpected pinned-librarian seed member identity')
    for index, raw in enumerate(archive_members(seed.read_bytes())):
        rebound = raw
        if struct.unpack_from('<H', raw, 16)[0] == 0:
            coff = Coff(raw)
            if any(s['name'] in RENAMES for s in coff.symbols.values()):
                rebound = decorate_object(raw)
                rebound_material = material(Coff(rebound))
                proofs.append(dict(original_sha256=hashlib.sha256(raw).hexdigest(),
                                   rebound_sha256=hashlib.sha256(rebound).hexdigest(),
                                   renames=RENAMES, runtime_sections_identical=True,
                                   relocation_indices_unchanged=True))
        path = directory / ('member' + str(index) + '.obj')
        path.write_bytes(rebound)
        members.append(path)
    if len(proofs) != 1:
        raise ValueError('Expected one generated named import object')
    library = directory / 'DINPUT.LIB'
    commands.append(prefix + [str(compiler / 'bin/LIB.EXE'), '/NOLOGO', '/MACHINE:I386',
                               '/OUT:' + windows_path(library)] + [windows_path(p) for p in members])
    invoke(commands[1], 'repack.log')
    repacked = library.read_bytes()
    final = bind_archive_identity(repacked)
    library.write_bytes(final)
    post_material = []
    for member in archive_members(final):
        if struct.unpack_from('<H', member, 16)[0] == 0:
            coff = Coff(member)
            if any(s['name'] == SYMBOL for s in coff.symbols.values()):
                post_material.append(material(coff))
    if post_material != [rebound_material]:
        raise ValueError('Librarian repack changed generated runtime sections')
    proofs[0]['repacked_runtime_sections_identical'] = True
    proofs[0]['archive_member_and_index_payloads_identical'] = True
    validation = validate_library(library.read_bytes(), binding)
    digest = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
    toolchain(root)
    manifest = dict(schema_version=1, inputs=input_hashes(root), binding=binding,
                    commands=commands, librarian_sha256=digest(compiler / 'bin/LIB.EXE'),
                    definition_sha256=digest(definition), library=str(library.relative_to(root)),
                    library_sha256=digest(library), metadata_proofs=proofs,
                    validation=validation, exact_executable_equality=False)
    output = directory / 'manifest.json'
    output.write_text(json.dumps(manifest, indent=2) + '\n')
    return output


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    try:
        print('Validated DINPUT import library manifest:', build(directory=args.output))
    except (ValueError, OSError, struct.error, subprocess.SubprocessError) as error:
        print('[FAIL]', error, file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
