"""Check the packed track-loading literals and each relocated consumer in both images."""
import pefile

from import_thunks import relocated_operands
from race_localized_text import stored
from windows_debug import FPO, debug_overlay


START = 0x498a0c
END = 0x498b78
READERS = {
    '_Race_LoadTrackAssets': ('race.obj', 0x18dd0, 12),
    '_Race_LoadSavedSettings': ('race.obj', 0x19260, 2),
    '_Race_ResolveTrackNames': ('race.obj', 0x198d0, 21),
    '_Race_LoadTrackPlacements': ('track_placements.obj', 0x19a90, 2),
    '_Race_LoadMeshFiles': ('track_placements.obj', 0x19bd0, 2),
    '_Race_LoadTexturePages': ('race.obj', 0x19d10, 16),
    '_Race_LoadHudFonts': ('race_hud_load.obj', 0x1ac40, 1),
    '_Race_InitSoundSystem': ('race_sound_init.obj', 0x1f9b0, 1),
}


def literal_starts(span):
    offsets = []
    offset = 0
    while offset < len(span):
        nul = span.find(b'\0', offset)
        if nul <= offset:
            raise ValueError('Empty or unterminated track-loading string')
        offsets.append(offset)
        offset = (nul + 4) & ~3
        if offset > len(span) or any(span[nul:offset]):
            raise ValueError('Incorrect zero cells after track-loading string')
    if len(offsets) != 30:
        raise ValueError('Incorrect track-loading string count')
    return offsets


def references(image, raw, first, size, offsets, starts, counts):
    base = image.OPTIONAL_HEADER.ImageBase
    frames = {rva: size for rva, size, *_ in FPO.iter_unpack(debug_overlay(raw)[2])}
    ranges = {}
    for name, rva in starts.items():
        if rva not in frames:
            raise ValueError('Missing track-loading reader frame: ' + name)
        ranges[name] = (rva, rva + frames[rva])
    sites = {name: [] for name in starts}
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            if entry.type and first - 3 <= base + entry.rva < first + size:
                raise ValueError('Relocation overlaps track-loading text')
    for operand in sorted(relocated_operands(image)):
        offset = image.get_dword_at_rva(operand) - first
        if not 0 <= offset < size:
            continue
        owners = [name for name, (lo, hi) in ranges.items()
                  if lo <= operand - 1 and operand + 4 <= hi]
        section = image.get_section_by_rva(operand - 1)
        if (offset not in offsets or len(owners) != 1 or section is None or
                section.Name.rstrip(b'\0') != b'.text' or image.get_data(operand - 1, 1) != b'\x68'):
            raise ValueError('Invalid track-loading PUSH, reader or target')
        sites[owners[0]].append(offset)
    if (any(len(sites[name]) != count for name, count in counts.items()) or
            {offset for sequence in sites.values() for offset in sequence} != set(offsets)):
        raise ValueError('Track-loading consumer references differ')
    return sites


def verify_linked(original, linked, symbols, definitions):
    before, after = pefile.PE(data=original), pefile.PE(data=linked)
    expected = stored(before, START, END - START, b'.data')
    offsets = literal_starts(expected)
    fields = {name: item['va'] - START for name, item in definitions.items()
              if name.startswith('??_C@') and START <= item['va'] < END}
    if len(fields) != len(offsets) or set(fields.values()) != set(offsets):
        raise ValueError('Missing or ambiguous track-loading string correspondences')
    placements = set()
    for name, offset in fields.items():
        symbol = symbols.get(name)
        if not symbol or symbol['function'] or symbol['owner'] != 'race.obj':
            raise ValueError('Incorrect track-loading string owner: ' + name)
        placements.add(symbol['address'] - offset)
    if len(placements) != 1:
        raise ValueError('Track-loading string order or spacing differs')
    first, = placements
    if stored(after, first, len(expected), b'.data') != expected:
        raise ValueError('Track-loading string contents or zero cells differ')
    starts = {}
    for name, (owner, _, _) in READERS.items():
        symbol = symbols.get(name)
        if not symbol or not symbol['function'] or symbol['owner'] != owner:
            raise ValueError('Incorrect track-loading function owner: ' + name)
        starts[name] = symbol['address'] - after.OPTIONAL_HEADER.ImageBase
    original_starts = {name: row[1] for name, row in READERS.items()}
    counts = {name: row[2] for name, row in READERS.items()}
    targets = references(before, original, START, len(expected), offsets, original_starts, counts)
    if references(after, linked, first, len(expected), offsets, starts, counts) != targets:
        raise ValueError('Track-loading PUSH targets differ by reader')
    return dict(original_va=START, linked_va=first, initialized_bytes=len(expected),
                strings=len(offsets), readers=len(targets), pushes=sum(map(len, targets.values())))


def verify_model_formats(original, linked, symbols):
    native_first = 0x498b78
    offsets = (0, 16, 32, 44)
    names = ('_Race_LoadTrackPlacements', '_Race_LoadMeshFiles')
    counts = {name: 2 for name in names}
    before = pefile.PE(data=original)
    after = pefile.PE(data=linked)

    def address(name, function):
        item = symbols.get(name)
        if not item or item['owner'] != 'track_placements.obj' or item['function'] != function:
            raise ValueError('Incorrect track model format owner: ' + name)
        return item['address']

    first = address('_g_racePlacementFormats', False)
    if address('_g_raceMeshFormats', False) != first + 32:
        raise ValueError('Incorrect PLC and MSH table spacing')
    native = stored(before, native_first, 60, b'.data')
    if stored(after, first, len(native), b'.data') != native:
        raise ValueError('Track model strings or zero cells differ')
    original_starts = {name: READERS[name][1] for name in names}
    starts = {name: address(name, True) - after.OPTIONAL_HEADER.ImageBase for name in names}
    expected = {names[0]: [16, 0], names[1]: [44, 32]}
    for image, raw, start, readers in ((before, original, native_first, original_starts),
                                       (after, linked, first, starts)):
        if references(image, raw, start, len(native), offsets, readers, counts) != expected:
            raise ValueError('Incorrect track and car format arguments')
    # Check the three frame records emitted by the complete placement owner.
    # The model traversal saves EBX, ESI and EDI and has no stack locals.
    frames = {'_Race_LoadTrackPlacements': (0x19a90, 315, 13, 0, 0x209),
              '_Race_LoadMeshFiles': (0x19bd0, 320, 13, 0, 0x209),
              '_Race_InitTrackModelGroups': (0x20090, 78, 0, 0, 0x303)}
    for payload, original_image in ((original, True), (linked, False)):
        records = list(FPO.iter_unpack(debug_overlay(payload)[2]))
        for name, (native_rva, *fields) in frames.items():
            rva = native_rva if original_image else address(name, True) - after.OPTIONAL_HEADER.ImageBase
            if [row[1:] for row in records if row[0] == rva] != [tuple(fields)]:
                raise ValueError('Incorrect track model frame for ' + name)
    return dict(original_va=native_first, linked_va=first, initialized_bytes=len(native),
                tables=2, strings=len(offsets), pushes=sum(counts.values()), frames=len(frames))
