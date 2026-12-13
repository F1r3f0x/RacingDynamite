"""Build two complete orphan instruction spans from a pinned semantic ASM unit."""
import argparse
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import uuid

import pefile
from matching_build import ROOT, input_hashes, write_json
from matching_core import Coff, sha
from windows_tracking import inside, load_target

SOURCE = 'decomp/metadata/renderer_fragments.asm'
OBJECT = 'renderer-fragments.obj'
EVIDENCE = 'docs/ghidra/windows_renderer_fragment_assembly.md'
REGIONS = (
    dict(symbol='_Ignition_RendererLookupFragment', rva=0x67fcc, byte_size=97,
         sha256='f1539b5db972692919207a09dd15f468fad7ca462b0f807a9e09da3cca743133',
         predecessor='_Gfx_DrawClippedTriangleSpanCore', predecessor_rva=0x67f97, predecessor_bytes=53),
    dict(symbol='_Ignition_RendererRawFragment', rva=0x68122, byte_size=78,
         sha256='03709496e8a22a2f48807d6654298f66daf60927e27177c8ed2e0370044c253a',
         predecessor='_Gfx_DrawWorkspaceAClippedTriangleSpanCore', predecessor_rva=0x680c6, predecessor_bytes=92))
AS_FLAGS = ['--32', '-march=i386', '-mx86-used-note=no',
            '--generate-missing-build-notes=no', '--fatal-warnings']
INPUTS = {SOURCE, 'decomp/toolchain.lock.json', 'tools/renderer_fragments.py', EVIDENCE}


def validate_source(text):
    """No payload, include, alignment, origin, padding or instruction-byte directives."""
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    directives = {'.intel_syntax noprefix', '.code32', '.macro FRAGMENT_SUFFIX', '.endm',
                  '.section .text$RF0,"ax",@progbits', '.section .text$RF1,"ax",@progbits',
                  *('.globl ' + r['symbol'] for r in REGIONS)}
    for line in text.splitlines():
        line = line.strip()
        if not line or line in directives or line == 'FRAGMENT_SUFFIX':
            continue
        if line in {r['symbol'] + ':' for r in REGIONS}:
            continue
        if line.startswith('{load} '):
            line = line[7:]
        if not re.fullmatch(r'(?:add|adc|mov|test|shr) [a-zA-Z0-9_ ,+\[\]]+', line):
            raise ValueError('Renderer fragment source contains an unsupported directive or instruction')
    if any(text.count('.globl ' + r['symbol']) != 1 for r in REGIONS):
        raise ValueError('Renderer fragment source must define both complete spans')


def locked_tools(root=ROOT):
    lock = json.loads((root / 'decomp/toolchain.lock.json').read_text()).get('renderer_fragments')
    if (not lock or set(lock) != {'name', 'host_platform', 'tools', 'runtime_files'} or
            lock.get('host_platform') != sys.platform or not lock.get('runtime_files') or
            set(lock.get('tools', {})) != {'as', 'objcopy'}):
        raise ValueError('Renderer fragments require the authenticated GNU assembler/converter for this host')
    for name, digest in lock['runtime_files'].items():
        path = Path(name)
        if not path.is_absolute() or not path.is_file() or sha(path.read_bytes()) != digest:
            raise ValueError('Missing or modified renderer assembler runtime component: ' + str(path))
    result = {}
    for name, item in lock['tools'].items():
        path = Path(item['path'])
        if not path.is_absolute() or not path.is_file() or sha(path.read_bytes()) != item['sha256']:
            raise ValueError('Missing or modified renderer assembler component: ' + str(path))
        result[name] = path
    return result


def section_name(coff, index):
    name = coff.take(20 + 40 * index, 8).rstrip(b'\0')
    if name.startswith(b'/'):
        at, count = struct.unpack_from('<II', coff.data, 8)
        pos = at + count * 18 + int(name[1:])
        name = coff.data[pos:coff.data.index(b'\0', pos)]
    return name


def contributions(raw, ordered=False):
    """Require the whole assembler unit: two complete code sections, no runtime data."""
    coff = Coff(raw)
    names = [section_name(coff, i) for i in range(len(coff.sections))]
    expected = [b'.text', b'.data', b'.bss'] + ([b'.text'] * 2 if ordered else [b'.text$RF0', b'.text$RF1'])
    if names != expected or struct.unpack_from('<H', raw)[0] != 0x14c:
        raise ValueError('Renderer fragment object has foreign sections or machine')
    for i, flags in enumerate((0x60100020, 0xc0100040, 0xc0100080)):
        s = coff.sections[i]
        if s['size'] or s['data'] or s['relocations'] or s['flags'] != flags:
            raise ValueError('Renderer assembler unit contains unexpected storage')
    publics = [s for s in coff.symbols.values() if s['storage'] == 2]
    if (len(publics) != 2 or {s['name'] for s in publics} != {r['symbol'] for r in REGIONS} or
            len(coff.symbols) != (4 if ordered else 2)):
        raise ValueError('Renderer fragment public identities or metadata differ')
    result = []
    for i, row in enumerate(REGIONS, 3):
        s = coff.sections[i]
        public = next(s for s in publics if s['name'] == row['symbol'])
        if (public['section'] != i + 1 or public['value'] or public['type'] or public['aux'] or
                not s['size'] or len(s['data']) != s['size'] or s['relocations'] or
                s['flags'] != (0x60101020 if ordered else 0x60100020)):
            raise ValueError('Renderer fragment complete extent, backing or flags differ')
        if ordered:
            definitions = [e for e in coff.symbols.values() if e['storage'] == 3 and e['section'] == i + 1]
            expected_aux = struct.pack('<IHHIhB3x', s['size'], 0, 0, 0, 0, 1)
            if (len(definitions) != 1 or definitions[0] != dict(
                    name='.text', value=0, section=i + 1, type=0, storage=3, aux=expected_aux)):
                raise ValueError('Renderer fragment COMDAT metadata differs')
            section_index = next(n for n, e in coff.symbols.items() if e is definitions[0])
            public_index = next(n for n, e in coff.symbols.items() if e is public)
            if public_index != section_index + 2:
                raise ValueError('Renderer fragment COMDAT section record must precede its public key')
        result.append((dict(row), s['data']))
    return result


def orderable_object(raw):
    """Change only COFF section/symbol metadata; retain all source code and storage."""
    parts = contributions(raw)
    result = bytearray(raw)
    pointer, count = struct.unpack_from('<II', raw, 8)
    coff = Coff(raw)
    public_indices = {s['name']: index for index, s in coff.symbols.items()}
    extra = bytearray()
    for i, (row, payload) in enumerate(parts, 3):
        header = 20 + 40 * i
        result[header:header + 8] = b'.text\0\0\0'
        struct.pack_into('<I', result, header + 36, 0x60101020)
        extra.extend(b'.text\0\0\0' + struct.pack('<IhHBB', 0, i + 1, 0, 3, 1))
        extra.extend(struct.pack('<IHHIhB3x', len(payload), 0, 0, 0, 0, 1))
        at = pointer + 18 * public_indices[row['symbol']]
        extra.extend(raw[at:at + 18])
    result[pointer:pointer + 18 * count] = extra
    struct.pack_into('<I', result, 12, count + 4)
    result = bytes(result)
    if contributions(result, ordered=True) != parts:
        raise ValueError('Renderer fragment metadata adapter changed source instructions')
    return result


def authenticate(parts, original):
    from import_thunks import relocated_operands
    image = pefile.PE(data=original)
    relocations = relocated_operands(image)
    for row, data in parts:
        rva, size = row['rva'], row['byte_size']
        section = image.get_section_by_rva(rva)
        if (len(data) != size or sha(data) != row['sha256'] or image.get_data(rva, size) != data or
                section is None or section.Characteristics != 0x60000020 or
                rva + size > section.VirtualAddress + min(section.Misc_VirtualSize, section.SizeOfRawData) or
                row['predecessor_rva'] + row['predecessor_bytes'] != rva or
                image.get_data(rva - 1, 1) != b'\xc3' or
                any(rva - 3 <= site < rva + size for site in relocations)):
            raise ValueError('Complete original renderer fragment identity, boundaries or relocations differ')
    if parts[0][1][19:] != parts[1][1]:
        raise ValueError('Renderer fragment suffix relation differs')
    return dict(spans=2, instruction_bytes=175, exact_complete_spans=True,
                callable_function_matches=0, new_fpo_records=0, original_instruction_bytes_used=False,
                exact_executable_equality=False)


def assemble(root, folder):
    """Assemble the source and publish its COFF symbols for the production linker."""
    if any(not inside(root, name).is_file() for name in INPUTS):
        raise ValueError('Incomplete renderer fragment source/toolchain/evidence component')
    source = inside(root, SOURCE)
    validate_source(source.read_text())
    tools = locked_tools(root)
    folder.mkdir(parents=True)
    elf, raw_obj, obj = (folder / n for n in ('renderer-fragments.elf', 'renderer-fragments-raw.obj', OBJECT))
    commands = [[str(tools['as']), *AS_FLAGS, '-o', str(elf), str(source)],
                [str(tools['objcopy']), '-O', 'pe-i386', str(elf), str(raw_obj)]]
    artifacts = []
    env = os.environ.copy()
    for key in ('LD_PRELOAD', 'LD_LIBRARY_PATH', 'LD_AUDIT'):
        env.pop(key, None)
    env.update(LC_ALL='C', TZ='UTC', SOURCE_DATE_EPOCH='0')
    for i, command in enumerate(commands):
        log = folder / ('renderer-tool-' + str(i) + '.log')
        result = subprocess.run(command, cwd=folder, env=env, timeout=60,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        log.write_bytes(result.stdout); artifacts.append(log)
        if result.returncode:
            raise ValueError('Pinned renderer assembler/converter failed: ' + str(log))
    raw = raw_obj.read_bytes()
    obj.write_bytes(orderable_object(raw))
    return obj, commands, tools, [*artifacts, elf, raw_obj, obj]


def build(root=ROOT):
    before = input_hashes(root)
    folder = root / 'build/matching' / uuid.uuid4().hex
    obj, commands, tools, artifacts = assemble(root, folder)
    elf, raw_obj, _ = artifacts[-3:]
    source = inside(root, SOURCE)
    proof = authenticate(contributions(obj.read_bytes(), ordered=True), load_target(root)[1])
    if input_hashes(root) != before:
        raise ValueError('Renderer fragment inputs changed during assembly')
    path = folder / 'renderer-fragments.json'
    write_json(path, dict(schema_version=1, inputs=before, source=SOURCE,
        source_sha256=sha(source.read_bytes()), toolchain_lock=sha((root / 'decomp/toolchain.lock.json').read_bytes()),
        commands=commands, tools={name: dict(path=str(p), sha256=sha(p.read_bytes())) for name, p in tools.items()},
        raw_object=raw_obj.relative_to(root).as_posix(), object=obj.relative_to(root).as_posix(),
        artifacts={p.relative_to(root).as_posix(): sha(p.read_bytes()) for p in artifacts}, validation=proof))
    validate_bundle(path, root)
    return path


def validate_bundle(path, root=ROOT):
    if any(not inside(root, name).is_file() for name in INPUTS):
        raise ValueError('Incomplete renderer fragment source/toolchain/evidence component')
    path = Path(path).resolve()
    if not path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('Renderer fragment bundle is outside matching builds')
    manifest = json.loads(path.read_text())
    if (manifest['schema_version'] != 1 or manifest['inputs'] != input_hashes(root) or
            manifest['source'] != SOURCE or manifest['source_sha256'] != sha((root / SOURCE).read_bytes()) or
            manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Stale renderer fragment source/toolchain inputs')
    validate_source((root / SOURCE).read_text())
    tools = locked_tools(root)
    if manifest['tools'] != {name: dict(path=str(p), sha256=sha(p.read_bytes())) for name, p in tools.items()}:
        raise ValueError('Renderer fragment tool provenance differs')
    expected = {str((path.parent / n).relative_to(root)) for n in
                ('renderer-fragments.elf', 'renderer-fragments-raw.obj', OBJECT,
                 'renderer-tool-0.log', 'renderer-tool-1.log')}
    commands = [[str(tools['as']), *AS_FLAGS, '-o', str(path.parent / 'renderer-fragments.elf'), str(root / SOURCE)],
                [str(tools['objcopy']), '-O', 'pe-i386', str(path.parent / 'renderer-fragments.elf'),
                 str(path.parent / 'renderer-fragments-raw.obj')]]
    if set(manifest['artifacts']) != expected or manifest['commands'] != commands:
        raise ValueError('Renderer fragment complete compiler invocation/artifact provenance differs')
    for name, digest in manifest['artifacts'].items():
        p = inside(root, name)
        if not p.resolve().is_relative_to(path.parent) or sha(p.read_bytes()) != digest:
            raise ValueError('Renderer fragment artifact differs from the complete assembly unit')
    raw, ordered = (inside(root, manifest[k]) for k in ('raw_object', 'object'))
    if (any(p.relative_to(root).as_posix() not in manifest['artifacts'] for p in (raw, ordered)) or
            orderable_object(raw.read_bytes()) != ordered.read_bytes()):
        raise ValueError('Renderer fragment object does not retain the complete assembler output')
    validation = authenticate(contributions(ordered.read_bytes(), ordered=True), load_target(root)[1])
    if manifest['validation'] != validation:
        raise ValueError('Renderer fragment validation differs')
    return manifest


def verify_linked(original, linked, symbols, bundle_path, root=ROOT):
    manifest = validate_bundle(bundle_path, root)
    parts = contributions(inside(root, manifest['object']).read_bytes(), ordered=True)
    authenticate(parts, original)
    image = pefile.PE(data=linked)
    from import_thunks import relocated_operands
    relocations = relocated_operands(image)
    for row, data in parts:
        current, previous = symbols.get(row['symbol']), symbols.get(row['predecessor'])
        if (not current or current['owner'].replace('\\', '/').split('/')[-1].lower() != OBJECT or
                current['function'] or not previous or not previous['function'] or
                current['address'] != previous['address'] + row['predecessor_bytes']):
            raise ValueError('Linked renderer fragment ownership/order/adjacency differs')
        rva = current['address'] - image.OPTIONAL_HEADER.ImageBase
        section = image.get_section_by_rva(rva)
        if (section is None or section.Characteristics != 0x60000020 or
                image.get_data(rva, len(data)) != data or
                rva + len(data) > section.VirtualAddress + min(section.Misc_VirtualSize, section.SizeOfRawData) or
                any(rva - 3 <= site < rva + len(data) for site in relocations)):
            raise ValueError('Linked renderer fragment complete instructions/section/relocations differ')
    return manifest['validation']


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.parse_args()
    print('Renderer fragment bundle:', build())
