"""Verify all writable menu labels and every address that points into them."""
import pefile

from import_thunks import relocated_operands
from race_localized_text import stored
from windows_debug import FPO, debug_overlay

START = 0x491020
END = 0x4920e8
PARTS = (
    ('_g_menuResourceTextPool', 'menu.obj', START),
    ('_g_menuAudioChoiceLabels', 'mem.obj', 0x491f68),
    ('_g_menuKeyOptionLabels', 'menu.obj', 0x491f88),
)
# Original operand RVAs in the rank label setup and default pool creation.
CODE = {
    '_Menu_DrawTrackRecords': ('menu.obj', 0xc1e0, (0xc1e7, 0xc1ef, 0xc1f7, 0xc205, 0xc215)),
    '_Mem_InitPools': ('mem.obj', 0x5ad50, (0x5ad60,)),
}


def named_address(symbols, name, owner, function=False):
    sym = symbols[name]
    if sym['owner'] != owner or sym['function'] != function:
        raise ValueError('Wrong menu label owner or function flag: ' + name)
    return sym['address']


def references(pe, first):
    return {site: target - first for site in relocated_operands(pe)
            if first <= (target := pe.get_dword_at_rva(site)) < first + END - START}


def verify_linked(original, linked, symbols):
    old, new = pefile.PE(data=original), pefile.PE(data=linked)
    first = named_address(symbols, *PARTS[0][:2])
    for name, owner, address in PARTS:
        if named_address(symbols, name, owner) != first + address - START:
            raise ValueError('Menu label record spacing differs')
    for pe, address in ((old, START), (new, first)):
        rva = address - pe.OPTIONAL_HEADER.ImageBase
        section = pe.get_section_by_rva(rva)
        if section is None or rva - section.VirtualAddress != 0x15020:
            raise ValueError('Menu labels moved within .data')
        if any(rva <= e.rva < rva + END - START for b in pe.DIRECTORY_ENTRY_BASERELOC
               for e in b.entries if e.type):
            raise ValueError('Unexpected relocation inside menu labels')
    if stored(old, START, END - START, b'.data') != stored(new, first, END - START, b'.data'):
        raise ValueError('Menu label bytes differ')
    base = new.OPTIONAL_HEADER.ImageBase
    mapped = {}
    for name, (owner, rva, sites) in CODE.items():
        start = named_address(symbols, name, owner, True) - base
        mapped.update((site, start + site - rva) for site in sites)
    keys = named_address(symbols, '_g_menuKeyNames', 'menu.obj') - base
    mapped.update((0x93328 + 4*i, keys + 4*(i+2)) for i in range(10))
    config = named_address(symbols, '_g_menuConfigurationData', 'menu.obj') - base
    old_refs = references(old, START)
    for site in old_refs:
        if 0x7eae0 <= site < 0x90788:
            mapped[site] = config + site - 0x7eae0
    if (len(old_refs) != 1788 or set(old_refs) != set(mapped) or len(set(mapped.values())) != len(mapped)
            or {mapped[k]: v for k, v in old_refs.items()} != references(new, first)):
        raise ValueError('Linked menu label consumers or targets differ')
    return dict(original_va=START, linked_va=first, verified_bytes=END-START, verified_pointers=len(mapped))

# These FPO starts are independent of the current linked addresses.
STRING_FORMAT_VA = 0x4920e8
STRING_FORMAT_USERS = {
    '_Menu_DrawPageFrame': ('menu.obj', 0x9fb0, 1),
    '_Menu_NetworkLobbyTick': ('menu.obj', 0xcec0, 3),
    '_Menu_SyncMultiplayerTransition': ('menu.obj', 0xd200, 1),
    '_Race_DrawLoadingScreen': ('race.obj', 0x18650, 2),
    '_Race_LoadSavedSettings': ('race.obj', 0x19260, 1),
    '_Race_SetupAiOpponents': ('race_ai_setup.obj', 0x196a0, 1),
    '_Race_LoadGhostData': ('race_ghost_motion.obj', 0x20240, 1),
    '_Race_SaveGhostAndStandings': ('race_ghost_save.obj', 0x222b0, 1),
    '_Race_DrawPauseMenu': ('race.obj', 0x383b0, 2),
    '_Race_UpdateResultsUi': ('race_results_ui.obj', 0x38a60, 27),
    '_Race_AddNotification': ('race.obj', 0x41170, 1),
    '_Log_Printf': ('log.obj', 0x5b5c0, 2),
}


def string_format_uses(data, starts):
    image = pefile.PE(data=data)
    base = image.OPTIONAL_HEADER.ImageBase
    if stored(image, STRING_FORMAT_VA, 4, b'.data') != b'%s\0\0':
        raise ValueError('Shared format or its following zero differs')
    frames = {rva: size for rva, size, *_ in FPO.iter_unpack(debug_overlay(data)[2])}
    expected = {name: row[2] for name, row in STRING_FORMAT_USERS.items()}
    uses = {name: [] for name in starts}
    intervals = {}
    for name, start in starts.items():
        if start not in frames:
            raise ValueError('Missing FPO extent for shared format reader: ' + name)
        intervals[name] = (start, start + frames[start])
    for operand in sorted(relocated_operands(image)):
        address = image.get_dword_at_rva(operand)
        if STRING_FORMAT_VA <= base + operand < STRING_FORMAT_VA + 4:
            raise ValueError('Unexpected relocation in shared format data')
        if not STRING_FORMAT_VA <= address < STRING_FORMAT_VA + 4:
            continue
        owners = [name for name, (first, end) in intervals.items()
                  if first <= operand - 1 and operand + 4 <= end]
        section = image.get_section_by_rva(operand)
        if (address != STRING_FORMAT_VA or len(owners) != 1 or section is None or
                section.Name.rstrip(b'\0') != b'.text' or image.get_data(operand - 1, 1) != b'\x68'):
            raise ValueError('Unexpected shared format address, instruction or reader')
        uses[owners[0]].append(operand)
    if {name: len(sites) for name, sites in uses.items()} != expected:
        raise ValueError('Shared format references differ by reader')
    return uses


def verify_string_format(original, linked, symbols):
    if named_address(symbols, '_g_logStringFormat', 'log.obj') != STRING_FORMAT_VA:
        raise ValueError('Shared format moved away from the original writable address')
    if '??_C@_02DILL@?$CFs?$AA@' in symbols:
        raise ValueError('A separate pooled format remains in the link')
    original_starts = {name: row[1] for name, row in STRING_FORMAT_USERS.items()}
    base = pefile.PE(data=linked, fast_load=True).OPTIONAL_HEADER.ImageBase
    linked_starts = {name: named_address(symbols, name, row[0], True) - base
                     for name, row in STRING_FORMAT_USERS.items()}
    original_uses = string_format_uses(original, original_starts)
    linked_uses = string_format_uses(linked, linked_starts)
    return dict(original_va=STRING_FORMAT_VA, string_bytes=3, following_zero_bytes=1,
                original_operand_rvas=original_uses, linked_operand_rvas=linked_uses,
                pushes=sum(map(len, linked_uses.values())))
