"""Rebuild the numeric Windows resource tree with the locked VC4.2 converter."""
from dataclasses import dataclass
import os
import struct
import subprocess

import pefile

from matching_build import toolchain
from matching_core import Coff, sha


@dataclass
class ResourceLayout:
    rva: int
    size: int
    raw: bytes
    timestamps: dict
    leaves: list


def resource_layout(image_bytes):
    image = pefile.PE(data=image_bytes)
    sections = [s for s in image.sections if s.Name == b'.rsrc\0\0\0']
    if len(sections) != 1 or sections[0].Characteristics != 0x40000040:
        raise ValueError('Expected one readonly initialized resource section')
    section = sections[0]
    start, size = section.VirtualAddress, section.Misc_VirtualSize
    directory = image.OPTIONAL_HEADER.DATA_DIRECTORY[2]
    if (directory.VirtualAddress, directory.Size) != (start, size):
        raise ValueError('Resource directory must cover the complete virtual section')
    raw = section.get_data()
    if len(raw) != section.SizeOfRawData or not 0 < size <= len(raw):
        raise ValueError('Incomplete resource section')

    timestamps = {}
    leaves = []

    def visit(node, ids):
        offset = node.struct.get_file_offset() - section.PointerToRawData
        if not 0 <= offset <= size - 16 or offset + 4 in timestamps:
            raise ValueError('Invalid or shared resource directory')
        timestamps[offset + 4] = node.struct.TimeDateStamp
        for item in node.entries:
            if item.name is not None or not isinstance(item.id, int):
                raise ValueError('Expected a numeric resource identifier')
            key = (*ids, item.id)
            if len(key) < 3:
                visit(item.directory, key)
                continue
            entry = item.data.struct
            field = entry.get_file_offset() - section.PointerToRawData
            pos = entry.OffsetToData - start
            if (not 0 <= field <= size - 16 or entry.CodePage or entry.Reserved or
                    not 0 <= pos < pos + entry.Size <= size):
                raise ValueError('Invalid resource payload extent or metadata')
            leaves.append((pos, key, field, raw[pos:pos + entry.Size]))

    visit(image.DIRECTORY_ENTRY_RESOURCE, ())
    keys = {(2, 114, 1053), (3, 1, 1053), (3, 2, 1053), (14, 105, 1053)}
    keys.update((5, 102, lang) for lang in (1031, 1033, 1036, 1040, 1053, 3082))
    if {key for _, key, _, _ in leaves} != keys or len(leaves) != len(keys):
        raise ValueError('Unexpected Windows resource identities')
    return ResourceLayout(start, size, raw, timestamps, sorted(leaves))


def res_record(kind, name, language, data):
    # Numeric type and name each use the ordinal marker and a 16-bit ID.
    flags = 0x1030 if data else 0
    header = struct.pack('<IIHHHHIHHII', len(data), 32, 0xffff, kind, 0xffff,
                         name, 0, flags, language, 0, 0)
    return header + data + bytes(-len(data) % 4)


def prepare_object(raw, layout):
    coff = Coff(raw)
    names = [raw[i:i + 8].rstrip(b'\0') for i in range(20, 20 + 40 * len(coff.sections), 40)]
    if names != [b'.debug$S', b'.rsrc$01', b'.rsrc$02']:
        raise ValueError('Unexpected converter contributions')
    debug, tree, assets = coff.sections
    if (debug['flags'] != 0x42100040 or debug['relocations'] or
            tree['flags'] != 0x40000040 or assets['flags'] != 0x40000040 or assets['relocations']):
        raise ValueError('Unexpected converter section flags or relocations')
    definitions = [s for s in coff.symbols.values() if s['name'] == '.rsrc$02']
    if len(definitions) != 1 or (definitions[0]['section'], definitions[0]['value']) != (3, 0):
        raise ValueError('Invalid resource payload section anchor')
    expected = sorted((field, '.rsrc$02', 7) for _, _, field, _ in layout.leaves)
    if sorted(tree['relocations']) != expected:
        raise ValueError('Expected one DIR32NB per resource leaf')

    # Only the converter's directory timestamps are restored in its non-code
    # contribution. Resolve data RVAs in a separate comparison buffer.
    directory = bytearray(tree['data'])
    for pos, value in layout.timestamps.items():
        struct.pack_into('<I', directory, pos, value)
    bound = bytearray(directory)
    payload_start = (len(directory) + 15) & ~15
    for pos, _, field, _ in layout.leaves:
        addend, = struct.unpack_from('<I', bound, field)
        if addend + payload_start != pos:
            raise ValueError('Converter changed resource payload placement')
        struct.pack_into('<I', bound, field, layout.rva + pos)
    bound.extend(bytes(payload_start - len(bound)))
    bound.extend(assets['data'])
    if len(bound) != layout.size or bound.ljust(len(layout.raw), b'\0') != layout.raw:
        raise ValueError('Complete resource object differs from the original section')
    result = bytearray(raw)
    tree_offset, = struct.unpack_from('<I', raw, 20 + 40 + 20)
    result[tree_offset:tree_offset + len(directory)] = directory
    return bytes(result)


def build(root, original, directory):
    layout = resource_layout(original)
    directory.mkdir()
    source = directory / 'ignition.res'
    source.write_bytes(res_record(0, 0, 0, b'') + b''.join(
        res_record(*key, data) for _, key, _, data in layout.leaves))
    obj = directory / 'ignition.obj'
    log = directory / 'cvtres.log'
    converter = toolchain(root) / 'bin/CVTRES.EXE'
    command = ([] if os.name == 'nt' else ['wine']) + [
        str(converter), '/NOLOGO', '/MACHINE:IX86', '/READONLY', '/OUT:' + obj.name, source.name]
    env = os.environ.copy()
    if os.name != 'nt':
        env.update(WINEDEBUG='-all', WINEPREFIX=os.environ.get(
            'IGNITION_MATCH_WINEPREFIX', str(root.parent / 'runtime/wine-msvc420')))
    with log.open('wb') as output:
        subprocess.run(command, cwd=directory, env=env, stdout=output,
                       stderr=subprocess.STDOUT, check=True, timeout=120)
    obj.write_bytes(prepare_object(obj.read_bytes(), layout))
    return obj, [source, obj, log]


def validate_linked(original, linked):
    source = resource_layout(original)
    actual = resource_layout(linked)
    expected = bytearray(source.raw)
    for pos, _, field, _ in source.leaves:
        struct.pack_into('<I', expected, field, actual.rva + pos)
    if actual.size != source.size or actual.raw != expected:
        raise ValueError('Complete linked resource section differs')
    return dict(resources=len(source.leaves), virtual_bytes=source.size,
                file_bytes=len(expected), original_rva=source.rva, linked_rva=actual.rva,
                rva_fields=len(source.leaves), linked_section_sha256=sha(actual.raw))
