"""Verify the writable command targets and the adjacent raster initializer table."""
import json
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile

from import_thunks import relocated_operands
from matching_build import build
from matching_core import Coff, compare_function, sha
from verify_matching import address_correspondences
from windows_tracking import inside, inventory, load_target

SOURCE = 'decomp/metadata/lisa_command_tables.c'
BODY = 'decomp/src/lisa3d.c'
HUB = '_Lisa_ExecuteRasterCommands'
TABLE = '_g_lisaRasterCommandTables'
VIEWS = {'_g_lisaRasterCommandDispatch': 0, '_g_lisaRasterizerCallbacks': 92}
HUB_RVA = 0x4f0e9
TABLE_RVA = 0xabe10
INVALID = 'Invalid'
ROLES = (
    'ClearRasterCommand', 'DrawRasterPoint', 'DrawRasterLookupPoint', INVALID,
    INVALID, INVALID, INVALID, 'DrawRasterTransformedQuad', INVALID, INVALID,
    INVALID, 'DrawRasterFlatLine', 'DrawRasterShadedLine', 'DrawRasterLookupLine',
    INVALID, 'DrawRasterFlatTriangle', 'DrawRasterShadedTriangle',
    'DrawRasterTexturedTriangle', 'DrawRasterCompositedTriangle',
    'DrawRasterLookupTriangle', 'DrawRasterPerspectiveTriangle',
    'DrawRasterPerspectiveTriangle', 'DrawRasterWrappedUvTriangle',
)
CALLBACKS = tuple('_Lisa_InitRasterizer' + name for name in (
    'WidthStepsA', 'WidthStepsB', 'ReciprocalAddressA', 'ReciprocalAddressB',
    'WorkspacePrimary', 'Dispatch', 'WorkspaceSecondary', 'WidthStepsC', 'PerspectiveTables'))
WRAPPED = {
    'DrawRasterTransformedQuad', 'DrawRasterTexturedTriangle', 'DrawRasterWrappedUvTriangle',
    'DrawRasterCompositedTriangle', 'DrawRasterLookupTriangle', 'DrawRasterPerspectiveTriangle',
}
TABLE_BYTES = 132
DIRECT = {'ClearRasterCommand': (0x54548, 187), 'DrawRasterPoint': (0x50630, 82), 'DrawRasterLookupPoint': (0x53790, 76),
          'DrawRasterFlatLine': (0x51747, 2242), 'DrawRasterLookupLine': (0x4f1fb, 3357),
          'DrawRasterShadedLine': (0x549a3, 3235)}
FIRST_WRAPPER = 184  # immediately after the invalid-command RET
ORIGINAL_HUB_SIZE = 250
LOOP = 0x94


def read_table(image, rva):
    section = image.get_section_by_rva(rva)
    if (section is None or section.Name.rstrip(b'\0') != b'.data' or
            section.Characteristics != 0xc0000040 or
            image.get_section_by_rva(rva + TABLE_BYTES - 1) != section):
        raise ValueError('Raster command tables require writable initialized storage')
    fixups = {off - rva for off in relocated_operands(image) if rva <= off < rva + TABLE_BYTES}
    if fixups != set(range(0, 128, 4)):
        raise ValueError('Raster command table base relocations differ')
    words = struct.unpack('<33I', image.get_data(rva, TABLE_BYTES))
    if words[-1]:
        raise ValueError('Raster initializer list has no terminator')
    return words


def verify_entries(body, start, entries, addresses, original=False):
    """Trace each actual table target through its call and return to the list."""
    dis = Cs(CS_ARCH_X86, CS_MODE_32)
    covered = set(range(FIRST_WRAPPER))
    for role, address in zip(ROLES, entries, strict=True):
        if role == INVALID:
            if address != start + 0xb1:
                raise ValueError('Invalid raster command exit')
            continue
        callee = addresses['_Lisa_' + role]
        if role in DIRECT or (original and role not in WRAPPED):
            if address != callee:
                raise ValueError('Incorrect threaded raster entry: ' + role)
            continue
        at = address - start
        if not FIRST_WRAPPER <= at < len(body):
            raise ValueError('Raster command target outside its owner: ' + role)
        if role in ('DrawRasterLookupTriangle', 'DrawRasterTransformedQuad'):
            setup, cleanup = [], []
        elif role in WRAPPED:
            setup, cleanup = ['push edi', 'mov eax, esi', 'push esi'], ['pop eax', 'pop edi']
        else:
            setup, cleanup = ['push esi'], ['pop eax']
        expected = setup + [f'call {callee:#x}'] + cleanup + [f'jmp {start + LOOP:#x}']
        actual = list(dis.disasm(body[at:], address, count=len(expected)))
        if [i.mnemonic + ' ' + i.op_str for i in actual] != expected:
            raise ValueError('Raster command call or continuation differs: ' + role)
        covered.update(range(at, at + sum(i.size for i in actual)))
    if covered != set(range(len(body))):
        raise ValueError('Unaccounted raster dispatcher code')


def add_public_views(raw):
    """Publish both typed array names without changing any compiler section or relocation."""
    offset, count = struct.unpack_from('<II', raw, 8)
    end = offset + 18 * count
    strings = bytearray(raw[end:])
    if len(strings) < 4 or struct.unpack_from('<I', strings)[0] != len(strings):
        raise ValueError('Invalid command table COFF string table')
    symbols = bytearray()
    for name, member_offset in VIEWS.items():
        symbols += struct.pack('<IIIhHBB', 0, len(strings), member_offset, 3, 0, 2, 0)
        strings.extend(name.encode('ascii') + b'\0')
    struct.pack_into('<I', strings, 0, len(strings))
    result = bytearray(raw[:end])
    struct.pack_into('<I', result, 12, count + len(VIEWS))
    return bytes(result + symbols + strings)


def compile_tables(root, original, body_obj):
    target, _ = load_target(root)
    addresses = address_correspondences(root, target, inventory(root),
        json.loads((root / 'decomp/matching.json').read_text())['global_symbols'])
    image = pefile.PE(data=original)
    start = image.OPTIONAL_HEADER.ImageBase + HUB_RVA
    words = read_table(image, TABLE_RVA)
    if list(words[23:32]) != [addresses[name] for name in CALLBACKS]:
        raise ValueError('Original raster initializer order differs')
    verify_entries(image.get_data(HUB_RVA, ORIGINAL_HUB_SIZE), start, words[:23], addresses, original=True)
    manifest = build(root, [SOURCE])
    item = json.loads(manifest.read_text())['objects'][SOURCE]
    obj = inside(root, item['object'])
    raw = obj.read_bytes()
    if item['exit_code'] or sha(raw) != item['sha256']:
        raise ValueError('Invalid raster command table object')
    coff = Coff(raw)
    sections = [raw[20 + 40*i:28 + 40*i].rstrip(b'\0') for i in range(len(coff.sections))]
    if sections != [b'.drectve', b'.debug$S', b'.data', b'.debug$T']:
        raise ValueError('Unexpected raster command table contribution')
    data = coff.sections[2]
    backing = [(s['name'], s['section'], s['value']) for s in coff.symbols.values()
               if s['storage'] == 2 and s['section'] > 0]
    commands = ['_Lisa_' + role if role in DIRECT else HUB for role in ROLES]
    refs = [(4*i, name, 6) for i, name in enumerate(commands + list(CALLBACKS))]
    if (data['size'] != TABLE_BYTES or data['flags'] != 0xc0400040 or
            data['relocations'] != refs or backing != [(TABLE, 3, 0)] or any(data['data'][92:])):
        raise ValueError('Invalid raster table symbols, addends or relocations')
    owner = Coff(body_obj.read_bytes())
    for role, (rva, length) in DIRECT.items():
        code, relocs = owner.function('_Lisa_' + role)
        result = compare_function(image.get_data(rva, length), code, start - HUB_RVA + rva,
                                  relocs, addresses)
        if result['state'] != 'relocation_match':
            raise ValueError('Incomplete threaded raster command body: ' + role)
    body, refs = owner.function(HUB)
    prefix_refs = [(off, name, kind) for off, name, kind in refs if off < ORIGINAL_HUB_SIZE]
    result = compare_function(image.get_data(HUB_RVA, ORIGINAL_HUB_SIZE), body[:ORIGINAL_HUB_SIZE],
                              start, prefix_refs, addresses)
    expected_sites = {p - HUB_RVA for p in relocated_operands(image) if HUB_RVA <= p < HUB_RVA + ORIGINAL_HUB_SIZE}
    if (result['state'] != 'relocation_match' or
            {off for off, _, kind in prefix_refs if kind == 6} != expected_sites):
        raise ValueError('Raster context or threaded packet fetch differs')
    resolved = bytearray(body)
    for off, name, kind in refs:
        if off < FIRST_WRAPPER:
            continue
        if kind != 20 or any(body[off:off+4]):
            raise ValueError('Unexpected raster adapter reference')
        struct.pack_into('<I', resolved, off, (addresses[name] - (start + off + 4)) & 0xffffffff)
    offsets = struct.unpack_from('<23I', data['data'])
    entries = [addresses[name] + off for name, off in zip(commands, offsets, strict=True)]
    verify_entries(bytes(resolved), start, entries, addresses)
    # The compiler's two standalone arrays align the second at 96. Export
    # section-relative names for the actual fields of the checked C aggregate.
    output = obj.parent / 'tables' / obj.name
    output.parent.mkdir()
    output.write_bytes(add_public_views(raw))
    aliased = Coff(output.read_bytes())
    views = [(s['name'], s['section'], s['value']) for s in aliased.symbols.values()
             if s['storage'] == 2 and s['section'] > 0]
    if aliased.sections != coff.sections or views != backing + [
            (name, 3, at) for name, at in VIEWS.items()]:
        raise ValueError('Raster table field publication changed its data or references')
    return output, [manifest, obj, output, inside(root, item['log'])]


def verify_linked(linked, symbols, size):
    image = pefile.PE(data=linked)
    base = image.OPTIONAL_HEADER.ImageBase
    if (symbols[TABLE]['owner'] != 'lisa_command_tables.obj' or symbols[TABLE]['function'] or
            symbols[HUB]['owner'] != 'lisa3d.obj' or not symbols[HUB]['function']):
        raise ValueError('Unexpected raster dispatch owner')
    addresses = {name: symbol['address'] for name, symbol in symbols.items()}
    for name, offset in VIEWS.items():
        if (addresses[name] != addresses[TABLE] + offset or symbols[name]['function'] or
                symbols[name]['owner'] != symbols[TABLE]['owner']):
            raise ValueError('Linked raster table field disagrees with its aggregate')
    start = addresses[HUB]
    words = read_table(image, addresses[TABLE] - base)
    if list(words[23:32]) != [addresses[name] for name in CALLBACKS]:
        raise ValueError('Linked raster initializer order differs')
    verify_entries(image.get_data(start - base, size), start, words[:23], addresses)
    for role, (_, length) in DIRECT.items():
        site = addresses['_Lisa_' + role] + length - 5
        jump = image.get_data(site - base, 5)
        if (len(jump) != 5 or jump[0] != 0xe9 or
                site + 5 + struct.unpack_from('<i', jump, 1)[0] != start + LOOP):
            raise ValueError('Linked threaded raster command fails to resume the packet list')
    return dict(command_entries=23, initializer_entries=9, highlow_relocations=32,
                table_bytes=TABLE_BYTES, original_prefix_bytes=ORIGINAL_HUB_SIZE,
                direct_point_commands=sum(role.endswith('Point') for role in DIRECT),
                direct_threaded_commands=len(DIRECT))


def bind_packet_loop(raw):
    """Name the compiler's existing next_command label for cross-COMDAT Jcc."""
    coff = Coff(raw)
    records = [(i, s) for i, s in coff.symbols.items()]
    hub, = [s for _, s in records if s['name'] == HUB and s['section'] > 0]
    labels = [s for _, s in records if s['name'].startswith('$next_command$')
              and s['section'] == hub['section'] and s['storage'] == 6]
    indices = [i for i, s in records if s['name'] == '_Lisa_RasterPacketLoop'
               and s['section'] == 0 and s['value'] == 0 and s['storage'] == 2 and not s['aux']]
    if not labels and not indices:
        return bytes(raw)
    label, = labels
    index, = indices
    if label['value'] != hub['value'] + LOOP:
        raise ValueError('Packet-loop label disagrees with the verified dispatcher')
    # LINK 4.2 requires the dispatcher key to be the first public in its COMDAT.
    # Append a definition after the key, retaining the original external reference.
    table, count = struct.unpack_from('<II', raw, 8)
    end = table + count * 18
    alias = bytearray(raw[table + index * 18:table + (index + 1) * 18])
    struct.pack_into('<IhH', alias, 8, label['value'], label['section'], 0)
    result = bytearray(raw[:end] + alias + raw[end:])
    struct.pack_into('<I', result, 12, count + 1)
    if Coff(result).sections != coff.sections:
        raise ValueError('Publishing packet-loop symbol changed compiler sections')
    return bytes(result)
