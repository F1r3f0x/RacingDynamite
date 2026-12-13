"""Original writable file and sound state at 004BA788..004BA850."""
import json
import pefile

from import_thunks import relocated_operands
from matching_core import Coff
from matching_core import sha
from race_localized_text import stored
from renderer_fragments import section_name


SOURCE = 'decomp/metadata/file_sound_storage.c'
OWNER = 'file_sound_storage.obj'
START = 0x4ba788
SIZE = 200
INPUTS = {SOURCE, 'tools/file_sound_storage.py', 'tools/file_mode_storage.py',
          'tools/cd_command_storage.py', 'decomp/src/file.c', 'decomp/src/audio.c'}
# The native status fields begin at offset 20. VC4.2 emits 18 stored bytes
# in the middle contribution. LINK aligns the following commands to 8.
PARTS = {
    b'.data$FILE_SOUND_A': (0, 20, 0xc0400040),
    b'.data$FILE_SOUND_B': (20, 18, 0xc0300040),
    b'.data$FILE_SOUND_C': (40, 160, 0xc0400040),
}
FIELDS = {
    '_g_fileVersion': 0, '_g_fileTextReadMode': 12, '_g_fileUpdateMode': 16,
    '_g_soundVersionBeforeState': 20, '_g_soundInitialized': 28,
    '_g_soundVersionAfterState': 32, '_g_cdPlayEndFrame': 40,
    '_g_cdLastLengthRaw': 44, '_g_cdTrackPosCommandA': 48,
    '_g_cdSeekCommand': 88, '_g_cdTrackPosCommandB': 120, '_g_cdPlayCommand': 160,
}
READERS = {
    '_Audio_InitSoundSystem': (0x577a0, (2, 0x5e)),
    '_Audio_MixCallback': (0x57890, (2,)),
    '_Audio_ShutdownSoundSystem': (0x578d0, (2, 0x26)),
    '_Audio_SuspendSound': (0x57920, (0xb, 0x19)),
    '_Audio_ResumeSound': (0x57950, (0xb, 0x19)),
    '_Audio_PlaySoundRequest': (0x579b0, (2,)),
    '_Audio_ResolveVoiceHandle': (0x57aa0, (0x13,)),
}


def check_object(raw, original):
    coff = Coff(raw)
    names = [section_name(coff, i) for i in range(len(coff.sections))]
    if sorted(names) != sorted([b'.drectve', b'.debug$S', b'.debug$T', *PARTS]):
        raise ValueError('Unexpected sections in file and sound storage object')
    expected = stored(pefile.PE(data=original), START, SIZE, b'.data')
    for name, (start, size, flags) in PARTS.items():
        section = coff.sections[names.index(name)]
        if (section['size'] != size or section['data'] != expected[start:start + size] or
                section['flags'] != flags or section['relocations']):
            raise ValueError('Incorrect file and sound contribution ' + name.decode())
    publics = {}
    for symbol in coff.symbols.values():
        if symbol['storage'] != 2:
            continue
        idx = symbol['section'] - 1
        if idx < 0 or names[idx] not in PARTS or symbol['name'] in publics:
            raise ValueError('Unexpected external in file and sound storage object')
        publics[symbol['name']] = PARTS[names[idx]][0] + symbol['value']
    if publics != FIELDS:
        raise ValueError('Incorrect file and sound field bindings')


def build(root, original):
    """Compile the complete code-free producer with the pinned game toolchain."""
    from matching_build import build as compile_sources
    if not (root / SOURCE).is_file():
        raise ValueError('Missing file and sound storage producer')
    manifest = compile_sources(root, [SOURCE])
    item = json.loads(manifest.read_text())['objects'][SOURCE]
    obj = root / item['object']
    if item['exit_code'] or sha(obj.read_bytes()) != item['sha256']:
        raise ValueError('Could not compile file and sound storage')
    check_object(obj.read_bytes(), original)
    return obj, [manifest, root / item['log'], obj]


def state_sites(image, start, addresses):
    expected = {}
    for name, (_, offsets) in READERS.items():
        for offset in offsets:
            site = addresses[name] + offset
            section = image.get_section_by_rva(site)
            if (section is None or section.Name.rstrip(b'\0') != b'.text' or
                    image.get_dword_at_rva(site) != start + FIELDS['_g_soundInitialized']):
                raise ValueError('Invalid initialized-sound operand in ' + name)
            expected[site] = (name, offset)
    observed = {site for site in relocated_operands(image)
                if start + 20 <= image.get_dword_at_rva(site) < start + 40}
    if observed != set(expected):
        raise ValueError('Initialized-sound reference inventory differs')
    return {key: image.get_data(site - 2, 2) for site, key in expected.items()}


def verify_linked(original, linked, symbols):
    before, after = pefile.PE(data=original), pefile.PE(data=linked)
    first = symbols['_g_fileVersion']['address']
    for name, offset in FIELDS.items():
        field = symbols.get(name)
        if (not field or field['owner'] != OWNER or field['function'] or
                field['address'] != first + offset):
            raise ValueError('Incorrect file and sound allocation for ' + name)
    if stored(before, START, SIZE, b'.data') != stored(after, first, SIZE, b'.data'):
        raise ValueError('File and sound version, state or command bytes differ')
    for image, address in ((before, START), (after, first)):
        for block in image.DIRECTORY_ENTRY_BASERELOC:
            for entry in block.entries:
                if entry.type and address - 3 <= image.OPTIONAL_HEADER.ImageBase + entry.rva < address + SIZE:
                    raise ValueError('Relocation overlaps initialized file and sound storage')
    native = {n: rva for n, (rva, _) in READERS.items()}
    rebuilt = {}
    for name in READERS:
        item = symbols.get(name)
        if not item or item['owner'] != 'audio.obj' or not item['function']:
            raise ValueError('Incorrect initialized-sound code owner for ' + name)
        rebuilt[name] = item['address'] - after.OPTIONAL_HEADER.ImageBase
    sites = state_sites(before, START, native)
    if state_sites(after, first, rebuilt) != sites:
        raise ValueError('Initialized-sound instruction differs')
    return dict(original_va=START, linked_va=first, initialized_bytes=SIZE,
                status_references=len(sites), status_readers=len(READERS))
