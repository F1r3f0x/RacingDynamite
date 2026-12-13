"""Bind private immutable data from a controlled pinned-linker COFF companion.

This does not compare with the original executable or infer targets from code.
The companion is required to preserve all program bytes under one documented
read-only-data displacement and corresponding PE HIGHLOW relocations.
"""
from pathlib import Path
import struct
import subprocess

import pefile
from matching_core import Coff, sha
from linked_code import read_map
from link_debug_paths import PDB_NAME
from windows_debug import DEBUG_OPTIONS, debug_overlay


def pe(raw):
    try:
        image = pefile.PE(data=raw)
    except pefile.PEFormatError as exc:
        raise ValueError('Invalid private-binding PE image') from exc
    if image.FILE_HEADER.Machine != 0x14c or image.OPTIONAL_HEADER.Magic != 0x10b:
        raise ValueError('Private bindings require i386 PE32')
    return image


def file_bytes(raw, offset, size):
    if offset < 0 or size < 0 or offset + size > len(raw):
        raise ValueError('Truncated private-binding file extent')
    return raw[offset:offset + size]


def stored(raw, image, rva, size):
    sections = [s for s in image.sections if s.VirtualAddress <= rva and
                rva + size <= s.VirtualAddress + min(s.Misc_VirtualSize, s.SizeOfRawData)]
    if len(sections) != 1 or size <= 0:
        raise ValueError('Private data is not in one complete stored image extent')
    section = sections[0]
    return file_bytes(raw, section.PointerToRawData + rva - section.VirtualAddress, size)


def fixups(image, raw):
    directory = image.OPTIONAL_HEADER.DATA_DIRECTORY[5]
    if not directory.VirtualAddress or not directory.Size:
        raise ValueError('Missing companion HIGHLOW relocations')
    data = stored(raw, image, directory.VirtualAddress, directory.Size)
    result, cursor = set(), 0
    while cursor < len(data):
        page, size = struct.unpack('<II', file_bytes(data, cursor, 8))
        if page & 4095 or size < 8 or size & 1 or cursor + size > len(data):
            raise ValueError('Invalid companion base relocation block')
        for offset in range(cursor + 8, cursor + size, 2):
            entry = struct.unpack_from('<H', data, offset)[0]
            kind, rva = entry >> 12, page + (entry & 4095)
            if kind == 0:
                continue
            if kind != 3 or rva in result:
                raise ValueError('Unsupported or duplicate companion base relocation')
            result.add(rva)
        cursor += size
    if not result:
        raise ValueError('Missing companion HIGHLOW relocations')
    return result


def mapped_rva(rva, mapping):
    if mapping['debug_source_start'] <= rva < mapping['debug_source_end']:
        return rva - mapping['readonly_displacement']
    if mapping['readonly_rva'] <= rva < mapping['debug_source_start']:
        raise ValueError('Private binding points into companion debug metadata')
    return rva


def runtime_mapping(candidate_raw, candidate_map, companion_raw, companion_map, map_reader=read_map):
    primary, companion = pe(candidate_raw), pe(companion_raw)
    old, new = primary.OPTIONAL_HEADER, companion.OPTIONAL_HEADER
    for name in ('ImageBase', 'AddressOfEntryPoint', 'SectionAlignment', 'FileAlignment',
                 'Subsystem', 'MajorOperatingSystemVersion', 'MinorOperatingSystemVersion',
                 'MajorImageVersion', 'MinorImageVersion', 'MajorSubsystemVersion',
                 'MinorSubsystemVersion', 'SizeOfStackReserve', 'SizeOfStackCommit',
                 'SizeOfHeapReserve', 'SizeOfHeapCommit', 'DllCharacteristics'):
        if getattr(old, name) != getattr(new, name):
            raise ValueError('Companion runtime header differs: ' + name)
    metadata_flags = 0x4 | 0x8 | 0x200  # COFF line/symbol and debug stripping.
    if primary.FILE_HEADER.Characteristics & ~metadata_flags != companion.FILE_HEADER.Characteristics & ~metadata_flags:
        raise ValueError('Companion runtime file characteristics differ')
    if len(primary.sections) != len(companion.sections):
        raise ValueError('Companion section set differs')
    names = [s.Name for s in primary.sections]
    if len(names) != len(set(names)) or names != [s.Name for s in companion.sections]:
        raise ValueError('Ambiguous or reordered companion sections')
    readonly = [s for s in primary.sections if s.Name.rstrip(b'\0') == b'.rdata']
    if len(readonly) != 1:
        raise ValueError('Expected one candidate read-only section')
    readonly = readonly[0]
    debug_readonly = companion.sections[names.index(readonly.Name)]
    directory = new.DATA_DIRECTORY[6]
    displacement = debug_readonly.Misc_VirtualSize - readonly.Misc_VirtualSize
    prefix = old.DATA_DIRECTORY[6].Size
    if prefix:
        _, _, frames = debug_overlay(candidate_raw)
        entries = getattr(companion, 'DIRECTORY_ENTRY_DEBUG', [])
        if ([e.struct.Type for e in entries] != [1, 4, 3] or
                file_bytes(companion_raw, entries[2].struct.PointerToRawData, entries[2].struct.SizeOfData) != frames or
                displacement != 0 or directory.Size != prefix or directory.VirtualAddress != readonly.VirtualAddress):
            raise ValueError('CodeView and COFF companion frame metadata or layout differs')
    elif (old.DATA_DIRECTORY[6].VirtualAddress or displacement <= 0 or
            directory.VirtualAddress != readonly.VirtualAddress or directory.Size == 0 or
            directory.Size % 28 or directory.Size > displacement or displacement - directory.Size >= 32):
        raise ValueError('Unproved companion read-only metadata prefix')
    if displacement > directory.Size:
        padding = stored(companion_raw, companion, directory.VirtualAddress + directory.Size,
                         displacement - directory.Size)
        if any(padding):
            raise ValueError('Nonzero companion metadata alignment bytes')
    mapping = dict(readonly_rva=readonly.VirtualAddress,
                   readonly_displacement=displacement,
                   debug_source_start=readonly.VirtualAddress + displacement + prefix,
                   debug_source_end=readonly.VirtualAddress + displacement + readonly.Misc_VirtualSize)
    for i, (a, b) in enumerate(zip(old.DATA_DIRECTORY, new.DATA_DIRECTORY)):
        if i not in (5, 6) and (a.VirtualAddress, a.Size) != (b.VirtualAddress, b.Size):
            raise ValueError('Companion program directory differs')
    publics, debug_publics = map_reader(candidate_map), map_reader(companion_map)
    if publics.keys() != debug_publics.keys():
        raise ValueError('Companion public symbol set differs')
    moved = 0
    for name, original in publics.items():
        actual = debug_publics[name]
        rva = original['address'] - old.ImageBase
        shift = displacement if readonly.VirtualAddress <= rva < readonly.VirtualAddress + readonly.Misc_VirtualSize else 0
        expected = dict(original, address=original['address'] + shift,
                        offset=original['offset'] + shift)
        if actual != expected or shift and original['function']:
            raise ValueError('Companion public placement differs: ' + name)
        moved += readonly.VirtualAddress + prefix <= rva < readonly.VirtualAddress + readonly.Misc_VirtualSize
    if not moved:
        raise ValueError('No independent public read-only displacement anchors')
    original_fixups, debug_fixups = fixups(primary, candidate_raw), fixups(companion, companion_raw)
    translated = {mapped_rva(rva, mapping) for rva in debug_fixups}
    if len(translated) != len(debug_fixups) or translated != original_fixups:
        raise ValueError('Companion relocation locations differ')
    image = bytearray(companion.get_memory_mapped_image())
    primary_image = primary.get_memory_mapped_image()
    shifted_fields = 0
    for rva in debug_fixups:
        # Relocations must describe actual file-backed DWORDs, including in .data.
        value = struct.unpack('<I', stored(companion_raw, companion, rva, 4))[0]
        mapped = mapped_rva(value - new.ImageBase, mapping) + old.ImageBase
        if not 0 <= mapped <= 0xffffffff:
            raise ValueError('Companion relocated pointer is outside i386')
        struct.pack_into('<I', image, rva, mapped)
        shifted_fields += mapped != value
    compared = []
    for a, b in zip(primary.sections, companion.sections):
        name = a.Name.rstrip(b'\0').decode('ascii')
        if a.VirtualAddress != b.VirtualAddress or a.Characteristics != b.Characteristics:
            raise ValueError('Companion runtime section placement or attributes differ')
        if name == '.reloc':
            continue  # The complete semantic relocation set was compared above.
        shift = displacement if a.Name == readonly.Name else 0
        if b.Misc_VirtualSize != a.Misc_VirtualSize + shift:
            raise ValueError('Companion runtime section extent differs')
        if shift == 0 and a.SizeOfRawData != b.SizeOfRawData:
            raise ValueError('Companion runtime stored extent differs')
        skip = prefix if a.Name == readonly.Name else 0
        left = primary_image[a.VirtualAddress + skip:a.VirtualAddress + a.Misc_VirtualSize]
        right = image[b.VirtualAddress + shift + skip:b.VirtualAddress + shift + a.Misc_VirtualSize]
        if len(left) != a.Misc_VirtualSize - skip or left != right:
            raise ValueError('Companion program bytes differ: ' + name)
        old_padding = file_bytes(candidate_raw, a.PointerToRawData + min(a.Misc_VirtualSize, a.SizeOfRawData),
                                 max(0, a.SizeOfRawData - a.Misc_VirtualSize))
        new_padding = file_bytes(companion_raw, b.PointerToRawData + min(b.Misc_VirtualSize, b.SizeOfRawData),
                                 max(0, b.SizeOfRawData - b.Misc_VirtualSize))
        if (shift and (any(old_padding) or any(new_padding)) or
                not shift and old_padding != new_padding):
            raise ValueError('Companion section alignment bytes differ')
        compared.append(dict(section=name, complete_virtual_bytes=len(left), sha256=sha(left)))
    return dict(**mapping, public_symbols=len(publics), readonly_public_anchors=moved,
                highlow_relocations=len(original_fixups), shifted_pointer_fields=shifted_fields,
                compared_sections=compared, program_bytes=sum(s['complete_virtual_bytes'] for s in compared),
                original_comparison_changed=False, exact_executable_equality=False)


def debug_symbols(raw):
    image = pe(raw)
    entries = [d.struct for d in getattr(image, 'DIRECTORY_ENTRY_DEBUG', []) if d.struct.Type == 1]
    if len(entries) != 1:
        raise ValueError('Expected one COFF debug directory')
    overlay = max(s.PointerToRawData + s.SizeOfRawData for s in image.sections)
    metadata_spans = []
    for entry in getattr(image, 'DIRECTORY_ENTRY_DEBUG', []):
        d = entry.struct
        if d.Characteristics or d.AddressOfRawData or d.Type not in (1, 3, 4):
            raise ValueError('Unsupported companion debug directory')
        if d.SizeOfData <= 0 or d.PointerToRawData < overlay:
            raise ValueError('COFF companion metadata overlaps program sections')
        file_bytes(raw, d.PointerToRawData, d.SizeOfData)
        metadata_spans.append((d.PointerToRawData, d.PointerToRawData + d.SizeOfData))
    metadata_spans.sort()
    if any(a[1] > b[0] for a, b in zip(metadata_spans, metadata_spans[1:])):
        raise ValueError('COFF companion metadata extents overlap')
    directory = entries[0]
    data = file_bytes(raw, directory.PointerToRawData, directory.SizeOfData)
    if len(data) < 32 or directory.AddressOfRawData != 0:
        raise ValueError('Unsupported mapped or truncated COFF debug payload')
    count, first, lines, first_line, *_ = struct.unpack_from('<8I', data)
    if (count == 0 or first_line != 32 or first != first_line + lines * 6 or
            image.FILE_HEADER.PointerToSymbolTable != directory.PointerToRawData + first or
            image.FILE_HEADER.NumberOfSymbols != count):
        raise ValueError('COFF debug/header table bounds disagree')
    table = file_bytes(data, first, count * 18)
    end = first + len(table)
    length = struct.unpack('<I', file_bytes(data, end, 4))[0]
    if length < 4 or end + length != len(data):
        raise ValueError('COFF debug string table extent differs')
    strings = data[end:end + length]
    result, files, owner, index = [], {}, None, 0
    while index < count:
        record = table[index * 18:(index + 1) * 18]
        zero, offset, value, section, kind, storage, aux_count = struct.unpack('<IIIhHBB', record)
        if index + 1 + aux_count > count:
            raise ValueError('Truncated COFF debug auxiliary records')
        if zero == 0:
            if not 4 <= offset < len(strings):
                raise ValueError('Invalid COFF debug long-name offset')
            stop = strings.find(b'\0', offset)
            if stop < 0:
                raise ValueError('Unterminated COFF debug long name')
            name = strings[offset:stop].decode('utf-8')
        else:
            short = record[:8]
            name = short.split(b'\0', 1)[0].decode('utf-8')
            if b'\0' in short and any(short[len(name.encode('utf-8')):]):
                raise ValueError('Invalid COFF debug short-name padding')
        auxiliary = table[(index + 1) * 18:(index + 1 + aux_count) * 18]
        if storage == 103:
            if name != '.file' or section != -2 or kind or not auxiliary:
                raise ValueError('Invalid COFF FILE scope')
            stop = auxiliary.find(b'\0')
            if stop < 1 or any(auxiliary[stop:]):
                raise ValueError('Invalid COFF FILE auxiliary filename')
            owner = auxiliary[:stop].decode('ascii')
            files[index] = value
        else:
            if section > len(image.sections) or section < -2:
                raise ValueError('COFF debug section is outside image')
            if storage in (2, 3) and section > 0:
                s = image.sections[section - 1]
                if not s.VirtualAddress <= value <= s.VirtualAddress + s.Misc_VirtualSize:
                    raise ValueError('COFF linked symbol value is outside its section')
            result.append(dict(index=index, name=name, value=value, section=section,
                               type=kind, storage=storage, owner=owner))
        index += 1 + aux_count
    for index, following in files.items():
        if following and (following <= index or following not in files):
            raise ValueError('Invalid COFF FILE scope chain')
    return result


def public_symbol_schema(records, image, publics):
    anchors = {}
    for record in records:
        name = record['name']
        if record['storage'] != 2 or record['section'] == 0 or name not in publics:
            continue
        address = record['value'] + (image.OPTIONAL_HEADER.ImageBase if record['section'] > 0 else 0)
        if address != publics[name]['address'] or name in anchors and anchors[name] != address:
            raise ValueError('COFF linked public value disagrees with map: ' + name)
        anchors[name] = address
    if not anchors:
        raise ValueError('Missing independent COFF public RVA anchors')
    return len(anchors)


def filename(value):
    return value.replace('/', '\\').lower()


def bindings(objects, source_paths, candidate_raw, companion_raw, mapping, records, requested):
    primary, companion = pe(candidate_raw), pe(companion_raw)
    result, debug_result, proofs = {}, {}, []
    for source, names in sorted(requested.items()):
        coff = Coff(Path(objects[source]).read_bytes())
        result[source], debug_result[source], anchors = {}, {}, {}
        for name in sorted(set(names)):
            definitions = [s for s in coff.symbols.values() if s['name'] == name and
                           s['section'] > 0 and s['storage'] == 3 and not s['type'] & 0x20]
            found = [s for s in records if s['name'] == name and s['storage'] == 3 and
                     s['owner'] is not None and filename(s['owner']) == filename(source_paths[source])]
            if len(definitions) != 1 or len(found) != 1:
                raise ValueError('Missing or ambiguous owner-scoped private binding: ' + name)
            definition, symbol = definitions[0], found[0]
            section = coff.sections[definition['section'] - 1]
            permissions = section['flags'] & 0x40000040 == 0x40000040 and not section['flags'] & 0xa00000a0
            if (not permissions or
                    section['relocations'] or len(section['data']) != section['size'] or
                    not 0 <= definition['value'] < section['size'] or symbol['section'] <= 0):
                raise ValueError('Private binding requires a complete immutable numeric contribution: ' + name)
            first = symbol['value'] - definition['value']
            source_section = definition['section']
            if source_section in anchors and anchors[source_section] != first:
                raise ValueError('Conflicting private contribution anchors: ' + name)
            anchors[source_section] = first
            last = first + section['size']
            container = companion.sections[symbol['section'] - 1]
            if (not container.VirtualAddress <= first < last <= container.VirtualAddress + container.Misc_VirtualSize or
                    container.Characteristics & 0x20000020 or container.Name.rstrip(b'\0') == b'.reloc'):
                raise ValueError('Private source contribution has invalid image placement: ' + name)
            mapped_first = mapped_rva(first, mapping)
            if mapped_rva(last - 1, mapping) - mapped_first != section['size'] - 1:
                raise ValueError('Private source contribution crosses layout mapping')
            expected = section['data']
            if (stored(companion_raw, companion, first, len(expected)) != expected or
                    stored(candidate_raw, primary, mapped_first, len(expected)) != expected):
                raise ValueError('Complete private numeric contribution differs: ' + name)
            rva = mapped_first + definition['value']
            result[source][name] = primary.OPTIONAL_HEADER.ImageBase + rva
            debug_result[source][name] = companion.OPTIONAL_HEADER.ImageBase + symbol['value']
            proofs.append(dict(source=source, symbol=name, compiler_source=source_paths[source],
                               debug_file_scope=symbol['owner'], debug_symbol_index=symbol['index'],
                               source_section=definition['section'], source_section_offset=definition['value'],
                               complete_contribution_bytes=len(expected), contribution_sha256=sha(expected),
                               companion_rva=symbol['value'], candidate_rva=rva,
                               inferred_from_instruction_operand=False))
    return result, debug_result, proofs


def resolve(objects, source_paths, candidate, candidate_map, directory, arguments,
            command_prefix, env, initial_audit, absolute, map_reader=read_map):
    """Run one source-identical COFF companion and strictly recheck both images."""
    from linked_code import audit
    from matching_build import windows_path, write_json
    directory = Path(directory) / 'private-coff'
    directory.mkdir()
    output, link_map = directory / 'candidate.exe', directory / 'link.map'
    policy = [a for a in arguments if a.upper().startswith(('/DEBUG', '/PDB:', '/INCREMENTAL:'))]
    if policy:
        expected = DEBUG_OPTIONS + ['/PDB:' + Path(candidate).with_suffix('.pdb').name]
        if policy not in (expected, DEBUG_OPTIONS + ['/PDB:' + PDB_NAME]):
            raise ValueError('Unexpected primary debug policy')
        arguments = [a for a in arguments if a not in policy]
    if any(sum(a.upper().startswith(prefix) for a in arguments) != 1 for prefix in ('/OUT:', '/MAP:')):
        raise ValueError('Expected one candidate output and map argument')
    args = [('/OUT:' + windows_path(output) if a.upper().startswith('/OUT:') else
             '/MAP:' + windows_path(link_map) if a.upper().startswith('/MAP:') else a)
            for a in arguments]
    args += ['/DEBUG', '/DEBUGTYPE:COFF', '/INCREMENTAL:NO', '/PDB:NONE']
    write_json(directory / 'arguments.json', args)
    command = [*command_prefix, *args]
    with (directory / 'link.log').open('wb') as log:
        result = subprocess.run(command, cwd=directory, env=env, stdout=log,
                                stderr=subprocess.STDOUT, timeout=60)
    if result.returncode:
        raise ValueError('Private COFF companion link failed: ' + str(directory / 'link.log'))
    primary_raw, debug_raw = Path(candidate).read_bytes(), output.read_bytes()
    mapping = runtime_mapping(primary_raw, Path(candidate_map).read_text(encoding='ascii'),
                              debug_raw, link_map.read_text(encoding='ascii'), map_reader=map_reader)
    records = debug_symbols(debug_raw)
    schema_anchors = public_symbol_schema(records, pe(debug_raw), map_reader(link_map.read_text(encoding='ascii')))
    requested = {}
    for function in initial_audit['functions']:
        for ref in function['unresolved']:
            requested.setdefault(function['source'], set()).add(ref['symbol'])
    if not requested:
        raise ValueError('No unresolved private operands requested')
    candidate_bindings, debug_bindings, proofs = bindings(
        objects, source_paths, primary_raw, debug_raw, mapping, records, requested)
    debug_audit = audit(objects, output, link_map, absolute, debug_bindings, map_reader=map_reader)
    candidate_audit = audit(objects, candidate, candidate_map, absolute, candidate_bindings, map_reader=map_reader)
    if debug_audit['blocked_functions'] or candidate_audit['blocked_functions']:
        raise ValueError('Private COFF proof leaves unresolved complete code')
    write_json(directory / 'linked-code.json', debug_audit)
    report = dict(state='proven', command=command, private_bindings=candidate_bindings,
                  coff_records=len(records), coff_public_rva_anchors=schema_anchors,
                  private_binding_count=len(proofs), proofs=proofs, runtime_mapping=mapping,
                  candidate=str(candidate), candidate_sha256=sha(primary_raw),
                  candidate_map=str(candidate_map), candidate_map_sha256=sha(Path(candidate_map).read_bytes()),
                  companion=str(output), companion_sha256=sha(debug_raw),
                  companion_map=str(link_map), companion_map_sha256=sha(link_map.read_bytes()),
                  companion_code={k: debug_audit[k] for k in
                                  ('retained_functions', 'verified_functions', 'blocked_functions')},
                  companion_code_report=str(directory / 'linked-code.json'),
                  companion_code_report_sha256=sha((directory / 'linked-code.json').read_bytes()),
                  instruction_operands_used_to_infer_private_addresses=False,
                  original_comparison_changed=False, exact_executable_equality=False)
    write_json(directory / 'private-bindings.json', report)
    artifacts = {str(path): sha(path.read_bytes()) for path in
                 (output, link_map, directory / 'arguments.json', directory / 'link.log',
                  directory / 'linked-code.json', directory / 'private-bindings.json')}
    return candidate_audit, dict(report=str(directory / 'private-bindings.json'),
                                 report_sha256=sha((directory / 'private-bindings.json').read_bytes()),
                                 private_binding_count=len(proofs),
                                 method='owner_scoped_coff_and_complete_program_layout_congruence',
                                 artifact_hashes=artifacts)
