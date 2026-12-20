"""Verify the shared race text span, its consumers and the progress bar scale."""
import struct

import pefile

from import_thunks import relocated_operands


# Original VA and the relocated operands of original text consumers.
TABLES = (
    ('_g_raceLocalizedTrackNames494AE0', 'race.obj', 0x494ae0, (0x187a4,)),
    ('_g_pauseMenuStrings', 'race.obj', 0x494d58, (0x38450, 0x385d9, 0x385f8)),
    ('_g_quitConfirmStrings', 'race.obj', 0x495248, (0x3890c, 0x389b3)),
    ('_g_restartConfirmStrings', 'race.obj', 0x495300, (0x388df, 0x38988)),
    ('_g_variable4953B8', 'race.obj', 0x4953b8, (0x188be, 0x18aaf)),
    ('_g_resultsTitle', 'race_results_helpers.obj', 0x495470, (0x38b69, 0x3c42a)),
    ('_g_resultsTrackScore', 'race_results_ui.obj', 0x495528, (0x3913c,)),
    ('_g_resultsTotalScore', 'race_results_ui.obj', 0x4955e0, (0x3946f,)),
    ('_g_resultsPlayAgain', 'race_results_helpers.obj', 0x495698, (0x38d4d, 0x3c58f)),
    ('_g_resultsWaitingHost', 'race_results_helpers.obj', 0x4957a8, (0x38c80, 0x3c4a9)),
    ('_g_resultsContinue', 'race_results_helpers.obj', 0x495860, (0x38e1b,)),
    ('_g_cdPromptStrings', 'platform.obj', 0x495990, (0x1830a,)),
    ('_g_networkEventMessages', 'platform.obj', 0x495be8, (0x17e00,)),
    ('_g_resultsCompleted', 'race_results_ui.obj', 0x495f70, (0x3961e,)),
    ('_g_resultsAdvance', 'race_results_ui.obj', 0x4961c8, (0x39720,)),
    ('_g_resultsRejected', 'race_results_ui.obj', 0x496420, (0x3adb6,)),
    ('_g_resultsLeagues', 'race_results_ui.obj', 0x496678, (0x3b294,)),
    ('_g_resultsPointsFormat', 'race_results_ui.obj', 0x496948, (0x3bba6,)),
    ('_g_resultsCongratulations', 'race_results_ui.obj', 0x4969a8, (0x3b1ca,)),
    ('_g_resultsNextLeague', 'race_results_ui.obj', 0x496f68, (0x3b57e,)),
    ('_g_resultsGoldRequired', 'race_results_ui.obj', 0x497058, (0x3b4c7,)),
)
FACTOR = ('_g_raceLoadingProgressFactor', 'race.obj', 0x479818, (0x18ace,))
CD_SCALE = ('_g_cdPromptScale', 'platform.obj', 0x479800, (0x18320,))
MENU_TEXT = '_g_menuExtraTextStorage'
SIZE = TABLES[-1][2] + 6 * 2 * 35 - TABLES[0][2]


def stored(pe, address, size, name):
    rva = address - pe.OPTIONAL_HEADER.ImageBase
    section = pe.get_section_by_rva(rva)
    flags = 0xc0000040 if name == b'.data' else 0x40000040
    if (section is None or section.Name.rstrip(b'\0') != name or section.Characteristics != flags or
            rva + size > section.VirtualAddress + min(section.SizeOfRawData, section.Misc_VirtualSize)):
        raise ValueError('Race text or scale outside expected file-backed section')
    return pe.get_data(rva, size)


def verify_linked(original, linked, symbols):
    orig = pefile.PE(data=original)
    candidate = pefile.PE(data=linked)
    fixups = relocated_operands(orig)
    positions = {}
    for name, owner, va, sites in (*TABLES, FACTOR, CD_SCALE):
        if any(site not in fixups or orig.get_dword_at_rva(site) != va for site in sites):
            raise ValueError('Original race data operand differs: ' + name)
        symbol = symbols.get(name)
        if not symbol or symbol['function'] or symbol['owner'] != owner:
            raise ValueError('Linked race data owner differs: ' + name)
        positions[name] = symbol['address']
    scale_name, _, scale_va, _ = CD_SCALE
    if stored(candidate, positions[scale_name], 24, b'.rdata') != stored(orig, scale_va, 24, b'.rdata'):
        raise ValueError('CD draw scales differ')
    menu = symbols.get(MENU_TEXT)
    if not menu or menu['function'] or menu['owner'] != 'menu.obj':
        raise ValueError('Linked menu storage owner differs')
    loading = menu['address'] + (0x47d814 - 0x47c680)
    if (0x18441 not in fixups or orig.get_dword_at_rva(0x18441) != 0x47d814 or
            stored(candidate, loading, 8, b'.data') != stored(orig, 0x47d814, 8, b'.data')):
        raise ValueError('CD loading label differs')
    first, _, start, _ = TABLES[0]
    linked_start = positions[first]
    if any(positions[name] - linked_start != va - start for name, _, va, _ in TABLES):
        raise ValueError('Race text table spacing differs')
    expected = stored(orig, start, SIZE, b'.data')
    if stored(candidate, linked_start, SIZE, b'.data') != expected:
        raise ValueError('Linked race text differs from authenticated content')
    scale, _, scale_va, _ = FACTOR
    for pe, base, multiplier in ((orig, start, scale_va), (candidate, linked_start, positions[scale])):
        rels = {entry.rva for block in pe.DIRECTORY_ENTRY_BASERELOC
                for entry in block.entries if entry.type}
        for addr, length in ((base, SIZE), (multiplier, 8)):
            rva = addr - pe.OPTIONAL_HEADER.ImageBase
            if any(rva <= off < rva + length for off in rels):
                raise ValueError('Unexpected relocation within race text or loading scale')
        if stored(pe, multiplier, 8, b'.rdata') != struct.pack('<d', 0.011899999999999999):
            raise ValueError('Loading scale differs from original binary64 value')
    return dict(original_rva=start-orig.OPTIONAL_HEADER.ImageBase,
                linked_rva=linked_start-candidate.OPTIONAL_HEADER.ImageBase,
                text_bytes=SIZE, tables=len(TABLES), languages=6, scale_bytes=8)


def verify_asset_directories(original, linked, symbols, functions):
    # Each pair identifies an original HIGHLOW operand and its target record.
    cars, fonts, names_offset = 64, 96, 128
    consumers = {
        '_Race_InitGraphicsScene': ((0x3e2cc, 0), (0x3e2e9, 0), (0x3e2ff, 8)),
        '_Race_LoadMeshFiles': ((0x19c77, cars),),
        '_Race_LoadTexturePages': ((0x19d97, cars), (0x1a5c3, cars)),
        '_Race_LoadHudFonts': tuple((site, fonts) for site in (
            0x1ac4a, 0x1ace2, 0x1ad29, 0x1ad70, 0x1adb7,
            0x1adfe, 0x1ae45, 0x1ae8c, 0x1aed3, 0x1af1a)),
        '_Race_InitSoundSystem': ((0x1fbb5, names_offset), (0x1fbbb, cars), (0x1fc08, names_offset), (0x1fc0e, cars)),
    }
    size = 64 + 2 * 32 + 11 * 9
    original_start = 0x4949f0
    scales = symbols['_g_viewportScreenScaleTable']
    prefix = symbols['_g_raceAssetDirectories']
    names = symbols['_g_raceCarDirectories494A70']
    start = scales['address']
    if (any(s['function'] or s['owner'] != 'race.obj' for s in (scales, prefix, names))
            or prefix['address'] != start + cars or names['address'] != start + names_offset):
        raise ValueError('Race asset directory placement differs')
    orig, candidate = pefile.PE(data=original), pefile.PE(data=linked)
    if stored(candidate, start, size, b'.data') != stored(orig, original_start, size, b'.data'):
        raise ValueError('Writable race asset directory bytes differ')

    def references(pe, address):
        incoming = {}
        for site in sorted(relocated_operands(pe)):
            if address <= pe.OPTIONAL_HEADER.ImageBase + site < address + size:
                raise ValueError('Unexpected relocation in race asset directories')
            offset = pe.get_dword_at_rva(site) - address
            if 0 <= offset < size:
                incoming[site] = offset
        return incoming

    if references(orig, original_start) != dict(pair for sites in consumers.values() for pair in sites):
        raise ValueError('Authenticated race asset directory references differ')
    incoming = references(candidate, start)
    records = {f['symbol']: f for f in functions}
    for name, sites in consumers.items():
        f = records[name]
        begin = f['linked_va'] - candidate.OPTIONAL_HEADER.ImageBase
        operands = [r for r in incoming if begin <= r <= begin + f['complete_bytes'] - 4]
        if [incoming.pop(r) for r in operands] != [offset for _, offset in sites]:
            raise ValueError('Linked race asset directory references differ: ' + name)
    if incoming:
        raise ValueError('Unexpected linked race asset directory consumer')
    return dict(initialized_bytes=size, consumers=len(consumers),
                highlow_operands=sum(map(len, consumers.values())))


def verify_spline_path_pointers(original, linked, symbols, functions):
    orig = pefile.PE(data=original)
    candidate = pefile.PE(data=linked)
    declarations = (
        ('_g_viewportScreenScaleTable', 'race.obj', 0x4949f0),
        ('_g_testSplineFilenamePtr', 'race.obj', 0x494ad4),
        ('_g_raceSettingsFilename494AD8', 'race.obj', 0x494ad8),
        ('_g_raceLocalizedTrackNames494AE0', 'race.obj', 0x494ae0),
        ('_g_menuSplineDumpText', 'menu.obj', 0x493c90),
        ('_g_menuSettingsText', 'menu.obj', 0x47e940),
    )
    positions = []
    for name, owner, _ in declarations:
        symbol = symbols.get(name)
        if not symbol or symbol['owner'] != owner or symbol['function']:
            raise ValueError('Incorrect writable filename owner: ' + name)
        positions.append(symbol['address'])
    consumer, = (f for f in functions if f['symbol'] == '_Race_LoadSavedSettings')
    for pe, addresses in ((orig, [va for _, _, va in declarations]), (candidate, positions)):
        scales, test, settings, tracks, dump, filename = addresses
        if (test - scales, settings - test, tracks - settings) != (228, 4, 8):
            raise ValueError('Incorrect race filename pointer spacing')
        if (stored(pe, dump, 90, b'.data') != stored(orig, 0x493c90, 90, b'.data') or
                stored(pe, filename, 12, b'.data') != stored(orig, 0x47e940, 12, b'.data') or
                stored(pe, test - 1, 13, b'.data') != b'\0' + struct.pack('<II', dump + 76, filename) + bytes(4)):
            raise ValueError('Race filename bytes or pointers differ')
        base = pe.OPTIONAL_HEADER.ImageBase
        fixups = relocated_operands(pe)
        if {r for r in fixups if test - 1 <= base + r < tracks} != {test - base, settings - base}:
            raise ValueError('Race filename pointer relocations differ')
        users = {r for r in fixups if pe.get_dword_at_rva(r) == settings}
        if pe is orig:
            if users != {0x19264, 0x19281, 0x1929e, 0x192b7}:
                raise ValueError('Original settings filename references differ')
        elif (len(users) != 4 or any(not consumer['linked_va'] <= base + r <=
                consumer['linked_va'] + consumer['complete_bytes'] - 4 for r in users)):
            raise ValueError('Linked settings filename consumers differ')
    return dict(pointer_cells=2, settings_code_references=4, bytes_before_track_names=240)


def verify_ai_tuning(original, linked, symbols, functions):
    orig = pefile.PE(data=original)
    candidate = pefile.PE(data=linked)
    start = symbols['_g_aiLookaheadOffsets']['address']
    size = 1200
    for name, owner, offset in (
            ('_g_aiLookaheadOffsets', 'race_ai_control.obj', 0),
            ('_g_aiDecisionPoints', 'race_ai_control.obj', 16),
            ('_g_aiSpeedLimits', 'race_ai_control.obj', 184),
            ('_g_trackSplineModelTuning', 'track_spline_load.obj', 408)):
        entry = symbols[name]
        if entry['owner'] != owner or entry['function'] or entry['address'] != start + offset:
            raise ValueError('Race AI table placement differs: ' + name)
    original_start = 0x4937c8
    if stored(candidate, start, size, b'.data') != stored(orig, original_start, size, b'.data'):
        raise ValueError('Race AI tuning bytes differ')

    def operands(pe, table):
        fixups = relocated_operands(pe)
        if any(table <= pe.OPTIONAL_HEADER.ImageBase + r < table + size for r in fixups):
            raise ValueError('Unexpected relocation inside race AI tables')
        return {r: value - table for r in sorted(fixups)
                if table <= (value := pe.get_dword_at_rva(r)) < table + size}

    expected = operands(orig, original_start)
    actual = operands(candidate, start)
    records = {f['symbol']: f for f in functions}
    for name, rva, extent, count in (
            ('_Race_UpdateAiController', 0x134e0, 5749, 22),
            ('_Race_LoadTrackSplines', 0x14e40, 4164, 19),
            ('_Race_SetupAiOpponents', 0x196a0, 547, 1)):
        entry = records[name]
        rebuilt = entry['linked_va'] - candidate.OPTIONAL_HEADER.ImageBase
        sites = [r for r in expected if rva <= r <= rva + extent - 4]
        linked_sites = [r for r in actual if rebuilt <= r <= rebuilt + entry['complete_bytes'] - 4]
        if len(sites) != count or [expected.pop(r) for r in sites] != [actual.pop(r) for r in linked_sites]:
            raise ValueError('Race AI table references differ: ' + name)
    if expected or actual:
        raise ValueError('Unexpected race AI table consumer')
    return dict(initialized_bytes=size, tables=4, highlow_operands=42)
