"""Verify the writable race asset records and the two embedded filename pointers."""
import pefile

from import_thunks import relocated_operands
from race_localized_text import stored

START = 0x4949f0
END = 0x498448
TEXTURES = ('Light', 'Smoke', 'DarkSmoke', 'Boom', 'Exhaust', 'DivSprite')
FIELDS = (
    ('g_viewportScreenScaleTable', 'race.obj', START),
    ('g_testSplineFilenamePtr', 'race.obj', 0x494ad4),
    ('g_raceSettingsFilename494AD8', 'race.obj', 0x494ad8),
    ('g_raceAiModelCodes', 'race_ai_setup.obj', 0x497200),
    *(('g_race' + name + 'TextureName', 'race.obj', 0x497230 + 16 * i)
      for i, name in enumerate(TEXTURES)),
    ('g_raceGeneralAssetDirectory', 'race.obj', 0x497290),
    ('g_raceFallbackOrder', 'race.obj', 0x4972b0),
    ('g_physicsGroundGrip', 'race_physics_tick.obj', 0x4972d0),
    ('g_skidMaterialAudioData', 'race_vehicle_effects.obj', 0x4973c0),
    ('g_viewportTrackBackground', 'race_viewport.obj', 0x497ed8),
    ('g_raceCheckpointTextureRects', 'race.obj', 0x497ef8),
    ('g_raceSmokeFrames', 'race.obj', 0x497ff8),
    ('g_raceEffectFrames498118', 'race.obj', 0x498118),
    ('g_raceMovingFrames', 'race.obj', 0x4981a8),
    ('g_raceRandomParticleFrames', 'race.obj', 0x4982a8),
    ('g_raceTransitionFramesA', 'race.obj', 0x4983a8),
    ('g_raceTransitionFramesB', 'race.obj', 0x4983e8),
    ('g_raceTransitionBaseFrame', 'race.obj', 0x498438),
)
POINTERS = (
    (0x494ad4, 0x493cdc, 'g_menuSplineDumpText', 76, b'CARS\\TEST.AIS\0'),
    (0x494ad8, 0x47e940, 'g_menuSettingsText', 0, b'ign_win.btz\0'),
)
CONSUMERS = (
    ('_Race_LoadTexturePages', 0x19d10, 3875, tuple(v for _ in range(2) for i in range(6)
                                           for v in (0x497290, 0x497230 + 16 * i))),
    ('_Race_InitSoundSystem', 0x1f9b0, 1193, (0x497290,) * 5),
)


def verify_linked(original, rebuilt, symbols, functions):
    first = symbols['_g_viewportScreenScaleTable']['address']
    delta = first - START
    for name, owner, va in FIELDS:
        field = symbols['_' + name]
        if field['function'] or field['owner'] != owner or field['address'] != va + delta:
            raise ValueError('Incorrect race asset layout: ' + name)

    rows = {row['symbol']: row for row in functions}
    spans = []
    for candidate, contents, shift in ((False, original, 0), (True, rebuilt, delta)):
        pe = pefile.PE(data=contents)
        base = pe.OPTIONAL_HEADER.ImageBase
        start = START + shift
        span = stored(pe, start, END - START, b'.data')
        fixups = sorted((entry.rva + base - shift, entry.type) for block in pe.DIRECTORY_ENTRY_BASERELOC
                        for entry in block.entries if entry.type and
                        start - 3 <= entry.rva + base < END + shift)
        if fixups != [(slot, 3) for slot, *_ in POINTERS]:
            raise ValueError('Incorrect race asset pointer relocations')
        for slot, target, name, offset, value in POINTERS:
            if candidate:
                field = symbols['_' + name]
                if field['owner'] != 'menu.obj' or field['function']:
                    raise ValueError('Incorrect menu filename owner: ' + name)
                target = field['address'] + offset
            if pe.get_dword_at_rva(slot + shift - base) != target or stored(pe, target, len(value), b'.data') != value:
                raise ValueError('Incorrect race filename pointer: ' + name)
        # Both adjacent HIGHLOW slots have been verified individually above.
        spans.append((span[:0x494ad4 - START], span[0x494adc - START:]))
        sites = sorted(relocated_operands(pe))
        for name, rva, size, expected in CONSUMERS:
            if candidate:
                rva, size = rows[name]['linked_va'] - base, rows[name]['complete_bytes']
            targets = [pe.get_dword_at_rva(site) - shift for site in sites if rva <= site < rva + size]
            if tuple(va for va in targets if 0x497230 <= va < 0x4972b0) != expected:
                raise ValueError('Incorrect texture record operands: ' + name)
        # The original assigns the interior pointer at each of twelve spawns.
        # VC4.2 keeps the one relocated address live across those assignments.
        for name, rva, size, offset, count in (
            ('_Race_UpdateCheckpointCollisions', 0x29a40, 3718, 0, 1),
            ('_Race_UpdateWreckParticleType7', 0x307b0, 5446, 80, 1 if candidate else 12),
        ):
            if candidate:
                rva, size = rows[name]['linked_va'] - base, rows[name]['complete_bytes']
            views = [pe.get_dword_at_rva(site) - shift for site in sites if rva <= site < rva + size]
            if [va for va in views if 0x497ef8 <= va < 0x497ff8] != [0x497ef8 + offset] * count:
                raise ValueError('Incorrect checkpoint rectangle view: ' + name)
    if spans[0] != spans[1]:
        raise ValueError('Race asset initialized data differs')
    return dict(initialized_bytes=END - START, filename_pointers=len(POINTERS),
                texture_and_directory_operands=sum(len(row[3]) for row in CONSUMERS))
