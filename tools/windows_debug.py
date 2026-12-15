"""Authenticate the LINK 4.2 debug overlay and verify every generated FPO row."""
import os
from pathlib import PureWindowsPath
import shutil
import struct
import subprocess

import pefile
from matching_build import windows_path
from matching_core import Coff, compare_function

FPO = struct.Struct('<IIIHH')
DEBUG_OPTIONS = ['/DEBUG', '/DEBUGTYPE:CV', '/INCREMENTAL:NO']


def compiler_frame_offset(data, symbol, expected):
    """Locate a complete compiler FPO record after checking its contents and relocation."""
    coff = Coff(data)
    sections = [(i, s) for i, s in enumerate(coff.sections)
                if coff.take(20 + i * 40, 8) == b'.debug$F' and
                any(name == symbol for _, name, _ in s['relocations'])]
    if len(sections) != 1:
        raise ValueError('Expected one compiler FPO contribution for ' + symbol)
    index, section = sections[0]
    if (section['relocations'] != [(0, symbol, 7)] or section['flags'] != 0x42101048 or
            section['data'] != FPO.pack(*expected)):
        raise ValueError('Unexpected compiler FPO record or relocation for ' + symbol)
    location, = struct.unpack('<I', coff.take(20 + 40 * index + 20, 4))
    return location


def bind_compiler_frame(data, symbol, placeholder, frame):
    """Replace one verified compiler placeholder in a link-only COFF copy."""
    location = compiler_frame_offset(data, symbol, placeholder)
    result = bytearray(data)
    FPO.pack_into(result, location, *frame)
    return bytes(result)


def debug_overlay(raw):
    image = pefile.PE(data=raw)
    directory = image.OPTIONAL_HEADER.DATA_DIRECTORY[6]
    start = directory.VirtualAddress
    section = image.get_section_by_rva(start)
    entries = getattr(image, 'DIRECTORY_ENTRY_DEBUG', [])
    if (section is None or section.Name.rstrip(b'\0') != b'.rdata' or start != section.VirtualAddress or
            directory.Size != 84 or [e.struct.Type for e in entries] != [4, 3, 2]):
        raise ValueError('Expected MISC, FPO and CodeView at the start of .rdata')
    cursor = max(s.PointerToRawData + s.SizeOfRawData for s in image.sections)
    payloads = []
    for entry in entries:
        d = entry.struct
        if (d.Characteristics or d.MajorVersion or d.MinorVersion or d.AddressOfRawData or
                d.TimeDateStamp != image.FILE_HEADER.TimeDateStamp or d.PointerToRawData != cursor or
                not 0 < d.SizeOfData <= len(raw) - cursor):
            raise ValueError('Invalid linker debug directory or overlay extent')
        payloads.append(raw[cursor:cursor+d.SizeOfData])
        cursor += d.SizeOfData
    file_align = image.OPTIONAL_HEADER.FileAlignment
    if len(raw) != ((cursor + file_align - 1) // file_align) * file_align or any(raw[cursor:]):
        raise ValueError('Unexpected bytes after linker debug overlay')
    misc, frames, cv = payloads
    if (len(misc) != 272 or struct.unpack_from('<III', misc) != (1, 272, 0) or
            b'\0' not in misc[12:] or any(misc[12:].partition(b'\0')[2]) or
            len(cv) < 18 or cv[:8] != b'NB10\0\0\0\0' or cv[-1:] != b'\0' or b'\0' in cv[16:-1] or
            len(frames) % FPO.size):
        raise ValueError('Malformed MISC, NB10 or FPO payload')
    return misc[12:].partition(b'\0')[0].decode('ascii'), cv, frames


def require_fpo_absence(raw, rva, size):
    """Check the entire FPO table, including frames starting before the range."""
    if rva < 0 or size <= 0 or rva + size > 0x100000000:
        raise ValueError('Invalid FPO absence range')
    rows = FPO.iter_unpack(debug_overlay(raw)[2])
    if any(start < rva + size and start + length > rva
           for start, length, _, _, _ in rows):
        raise ValueError('Expected FPO absence over the complete function')


def verify_compiler_fpo_absence(coff, original, symbol, rva, size):
    """Require natural omission, including no removed or alias-bound placeholder."""
    require_fpo_absence(original, rva, size)
    body, _ = coff.function(symbol)
    if len(body) != size:
        raise ValueError('FPO absence requires the complete function extent')
    section = next(s['section'] for s in coff.symbols.values()
                   if s['name'] == symbol and s['section'] > 0 and s['type'] & 0x20)
    for index, item in enumerate(coff.sections):
        if coff.take(20 + index * 40, 8) != b'.debug$F':
            continue
        for _, name, _ in item['relocations']:
            if any(s['name'] == name and s['section'] == section
                   for s in coff.symbols.values()):
                raise ValueError('Compiler FPO placeholder violates native absence: ' + symbol)
    return {'original_rva': rva, 'bytes': size, 'source_FPO_records': 0}


def verify_linked_fpo_absence(original, linked, symbols, symbol, rva, size, owner):
    """Check original absence and actual linked ownership/extent before FPO absence."""
    require_fpo_absence(original, rva, size)
    entry = symbols.get(symbol)
    if entry is None or not entry['function'] or entry['owner'] != owner:
        raise ValueError('Linked FPO absence owner differs: ' + symbol)
    image = pefile.PE(data=linked, fast_load=True)
    linked_rva = entry['address'] - image.OPTIONAL_HEADER.ImageBase
    section = image.get_section_by_rva(linked_rva)
    if (section is None or not section.Characteristics & 0x20000000 or
            linked_rva + size > section.VirtualAddress + section.SizeOfRawData or
            len(image.get_data(linked_rva, size)) != size):
        raise ValueError('Linked FPO absence requires a complete executable extent')
    require_fpo_absence(linked, linked_rva, size)
    return {'original_rva': rva, 'linked_rva': linked_rva, 'bytes': size,
            'owner': owner, 'linked_FPO_records': 0}


def _require_fpo_frame(raw, rva, frame, label):
    if (len(frame) != 5 or any(type(v) is not int for v in frame) or
            frame[0] != 0 or frame[1] <= 0):
        raise ValueError('Expected a complete zero-based compiler frame')
    size = frame[1]
    rows = FPO.iter_unpack(debug_overlay(raw)[2])
    overlap = [row for row in rows if row[0] < rva + size and row[0] + row[1] > rva]
    expected = (rva, *frame[1:])
    if overlap != [expected]:
        raise ValueError(label + ' compiler FPO presence or fields differ')
    return expected


def verify_compiler_fpo_frame(coff, original, symbol, rva, frame, addresses):
    """Require a whole source match and an already natural, exact native FPO row."""
    _require_fpo_frame(original, rva, frame, 'Original')
    image = pefile.PE(data=original, fast_load=True)
    body, refs = coff.function(symbol)
    expected = image.get_data(rva, frame[1])
    if compare_function(expected, body, image.OPTIONAL_HEADER.ImageBase + rva,
                        refs, addresses)['state'] != 'relocation_match':
        raise ValueError('Compiler FPO requires a complete matching body: ' + symbol)
    compiler_frame_offset(coff.data, symbol, frame)
    return {'symbol': symbol, 'original_rva': rva, 'bytes': frame[1],
            'compiler_frame': list(frame)}


def verify_linked_fpo_frame(original, linked, symbols, symbol, rva, frame, owner):
    """Check native/linked FPO equality and actual function ownership and extent."""
    _require_fpo_frame(original, rva, frame, 'Original')
    entry = symbols.get(symbol)
    if entry is None or not entry['function'] or entry['owner'] != owner:
        raise ValueError('Linked compiler frame owner differs: ' + symbol)
    image = pefile.PE(data=linked, fast_load=True)
    linked_rva = entry['address'] - image.OPTIONAL_HEADER.ImageBase
    section = image.get_section_by_rva(linked_rva)
    if (section is None or not section.Characteristics & 0x20000000 or
            linked_rva + frame[1] > section.VirtualAddress + section.SizeOfRawData or
            len(image.get_data(linked_rva, frame[1])) != frame[1]):
        raise ValueError('Linked compiler frame requires a complete executable extent')
    expected = _require_fpo_frame(linked, linked_rva, frame, 'Linked')
    return {'symbol': symbol, 'original_rva': rva, 'linked_rva': linked_rva,
            'bytes': frame[1], 'owner': owner, 'linked_fpo': list(expected)}


def verify_linked_c_successor(original, linked, symbols, symbol, following, owner,
                              original_rva, original_frame, original_next_rva):
    """Check both complete extents and alignment using the C body's measured FPO size."""
    _require_fpo_frame(original, original_rva, original_frame, 'Original')
    entry, successor = symbols[symbol], symbols[following]
    if any(not item['function'] or item['owner'] != owner for item in (entry, successor)):
        raise ValueError('Linked C frame or successor owner differs: ' + symbol)
    linked_pe = pefile.PE(data=linked, fast_load=True)
    linked_base = linked_pe.OPTIONAL_HEADER.ImageBase
    rva = entry['address'] - linked_base
    next_rva = successor['address'] - linked_base
    [frame] = [row for row in FPO.iter_unpack(debug_overlay(linked)[2]) if row[0] == rva]
    _require_fpo_frame(linked, rva, (0, *frame[1:]), 'Linked')
    if frame[3] != original_frame[3]:
        raise ValueError('Linked C frame argument count differs: ' + symbol)
    original_pe = pefile.PE(data=original, fast_load=True)
    for image, start, size, end in ((original_pe, original_rva, original_frame[1], original_next_rva),
                                    (linked_pe, rva, frame[1], next_rva)):
        section = image.get_section_by_rva(start)
        padding = end - start - size
        if (section is None or section is not image.get_section_by_rva(end) or
                not section.Characteristics & 0x20000000 or end & 15 or
                not 0 <= padding < 16 or
                image.get_data(start + size, padding) != b'\xcc' * padding):
            raise ValueError('Unexpected executable extent or successor alignment: ' + symbol)
    return dict(original_rva=original_rva, linked_rva=rva, next_linked_rva=next_rva,
                padding_bytes=padding, linked_fpo=list(frame))


def pdb_identity(pdb):
    """Read the PDB info stream (stream 1) from the pinned linker's MSF 2 file."""
    if len(pdb) < 60 or pdb[:44] != b'Microsoft C/C++ program database 2.00\r\n\x1aJG\0\0':
        raise ValueError('Expected an MSF 2 program database')
    page_size, _, pages, size = struct.unpack_from('<IHHI', pdb, 44)
    if page_size not in (1024, 2048, 4096) or len(pdb) != page_size * pages:
        raise ValueError('Invalid PDB page geometry')
    def page(number):
        if not 0 < number < pages:
            raise ValueError('PDB page outside file')
        return pdb[number*page_size:(number+1)*page_size]
    count = (size + page_size - 1) // page_size
    if 60 + 2 * count > page_size:
        raise ValueError('Invalid PDB directory page list')
    directory = b''.join(page(i) for i in struct.unpack_from('<'+'H'*count, pdb, 60))[:size]
    if len(directory) < 20:
        raise ValueError('Missing PDB info stream')
    streams, first_size = struct.unpack_from('<II', directory)
    info_size = struct.unpack_from('<I', directory, 12)[0]
    skip = 0 if first_size == 0xffffffff else (first_size + page_size - 1) // page_size
    pos = 4 + streams * 8 + skip * 2
    if streams < 2 or not 12 <= info_size < 0xffffffff or pos + 2 > len(directory):
        raise ValueError('Invalid PDB info stream directory')
    first = page(struct.unpack_from('<H', directory, pos)[0])
    return first[4:12]  # signature and age follow the PDB implementation version


def prepare_pdb(root, original, compiler, pdb, environment):
    _, cv, _ = debug_overlay(original)
    signature, age = struct.unpack_from('<II', cv, 8)
    if age == 0:
        return []
    directory = pdb.parent / 'pdb-seed'
    directory.mkdir()
    source = root / 'tools/pdb_seed.c'
    executable = directory / 'pdb_seed.exe'
    seed = directory / 'seed.pdb'
    log = directory / 'build.log'
    env = dict(environment, INCLUDE=windows_path(compiler / 'include'))
    for key in ('CL', '_CL_'):
        env.pop(key, None)
    prefix = [] if os.name == 'nt' else ['wine']
    if os.name == 'nt':
        env['PATH'] = str(compiler / 'bin') + os.pathsep + env.get('PATH', '')
    else:
        env['WINEPATH'] = windows_path(compiler / 'bin')
    with log.open('wb') as output:
        subprocess.run(prefix + [str(compiler / 'bin/CL.EXE'), '/nologo', '/TC', '/O2',
                                 f'/DPDB_SIGNATURE={signature}UL', f'/DPDB_LINK_AGE={age}UL',
                                 '/Fepdb_seed.exe', windows_path(source)],
                       cwd=directory, env=env, stdout=output, stderr=subprocess.STDOUT, check=True)
        subprocess.run(prefix + [str(executable), windows_path(compiler / 'bin/MSPDB41.DLL')],
                       cwd=directory, env=env, stdout=output, stderr=subprocess.STDOUT, check=True)
    if pdb_identity(seed.read_bytes()) != struct.pack('<II', signature, age - 1):
        raise ValueError('Prepared PDB has the wrong signature or pre-link age')
    shutil.copyfile(seed, pdb)
    return [source, executable, seed, log]


def verify_identity(original, linked, pdb, *, require_original_paths=False,
                    require_original_timestamp=False):
    original_name, original_cv, original_frames = debug_overlay(original)
    name, cv, frames = debug_overlay(linked)
    original_paths = name == original_name and cv[16:] == original_cv[16:]
    if require_original_paths and not original_paths:
        raise ValueError('Linked MISC image path or CodeView PDB path differs from original')
    if (PureWindowsPath(name).name != PureWindowsPath(original_name).name or
            PureWindowsPath(cv[16:-1].decode('ascii')).name != PureWindowsPath(original_cv[16:-1].decode('ascii')).name or
            pdb_identity(pdb) != cv[8:16]):
        raise ValueError('Debug image name, PDB name or PDB identity differs')
    if cv[8:16] != original_cv[8:16]:
        raise ValueError('Linked CodeView signature or age differs from original')
    image = pefile.PE(data=linked, fast_load=True)
    original_timestamp = pefile.PE(data=original, fast_load=True).FILE_HEADER.TimeDateStamp
    timestamp_equal = image.FILE_HEADER.TimeDateStamp == original_timestamp
    if require_original_timestamp and not timestamp_equal:
        raise ValueError('Linked COFF timestamp differs from original')
    return dict(verified_pdb_signature_and_age=True, original_codeview_equal=cv == original_cv,
                original_paths_equal=original_paths, original_timestamp_equal=timestamp_equal,
                coff_timestamp=image.FILE_HEADER.TimeDateStamp)


def active_fpo_sections(coff, original, source):
    """Honor only explicitly authenticated native debug omissions."""
    import native_fpo_absence
    native_absences = (native_fpo_absence.verified_discarded_sections(coff, original, source)
                       if native_fpo_absence.active() else set())
    for index, section in enumerate(coff.sections):
        if coff.take(20 + index * 40, 8) != b'.debug$F':
            continue
        if section['flags'] & 0x800:
            if index in native_absences:
                continue
            import lisa_initializer_debug
            if lisa_initializer_debug.owns_discarded_section(coff, index):
                lisa_initializer_debug.verify_discarded_fpo(coff, index, original, source)
            else:
                from lisa_shaded_rows import verify_discarded_fpo
                verify_discarded_fpo(coff, index, original, source)
            continue
        yield index, section


def verify(original, linked, pdb, objects, symbols, regions, *, require_original_paths=False,
           require_original_timestamp=False):
    identity = verify_identity(original, linked, pdb, require_original_paths=require_original_paths,
                               require_original_timestamp=require_original_timestamp)
    _, _, original_frames = debug_overlay(original)
    _, _, frames = debug_overlay(linked)
    image = pefile.PE(data=linked, fast_load=True)
    original_rows = {r[0]: r[1:] for r in FPO.iter_unpack(original_frames)}
    owners = {r['symbol']: r for r in regions}
    expected = {}
    same = paired = 0
    for source, path in objects.items():
        coff = Coff(path.read_bytes())
        for i, section in active_fpo_sections(coff, original, source):
            refs = section['relocations']
            if len(refs) != 1 or refs[0][::2] != (0, 7) or section['size'] != FPO.size:
                raise ValueError('Unexpected compiler FPO extent or DIR32NB relocation')
            symbol = refs[0][1]
            region = owners.get(symbol)
            if region is None or region['source'] != source or not symbols[symbol]['function']:
                raise ValueError('FPO record lacks its complete function owner')
            addend, *fields = FPO.unpack(section['data'])
            rva = symbols[symbol]['address'] - image.OPTIONAL_HEADER.ImageBase
            original_rva = region['rva']
            if addend or fields[0] != len(coff.function(symbol)[0]):
                raise ValueError('Compiler FPO range differs from function extent')
            if rva in expected:
                raise ValueError('Duplicate linked FPO record')
            expected[rva] = tuple(fields)
            if original_rva in original_rows:
                paired += 1
                same += original_rows[original_rva] == tuple(fields)
    if not expected or frames != b''.join(FPO.pack(k, *expected[k]) for k in sorted(expected)):
        raise ValueError('Linked FPO differs from source records')
    return dict(verified_source_records=len(expected), original_records=len(original_rows),
                paired_records=paired, equal_records_after_rva_adjustment=same,
                directory_rva=image.OPTIONAL_HEADER.DATA_DIRECTORY[6].VirtualAddress,
                **identity)
