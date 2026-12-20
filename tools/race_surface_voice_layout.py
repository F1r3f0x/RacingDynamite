"""Check the shared skid, landing dust, surface voice and HUD data."""
import pefile

from import_thunks import relocated_operands
from race_localized_text import stored

START = 0x4973c0
END = 0x497ed4
FIELDS = {
    'race_vehicle_effects.obj': (('g_skidMaterialAudioData', START),),
    'race.obj': (
        ('g_raceSurfaceVoicePrecedingRates', 0x4974a8), ('g_raceSurfaceVoiceRates', 0x4974d0),
        ('g_raceHudAssetTableCompact', 0x4974f8), ('g_raceHudAssetTableStandard', 0x497738),
        ('g_raceHudAssetTableWide', 0x497978), ('g_sysGfxSpriteTableData', 0x497bb8),
        ('g_raceHudPositionCompact', 0x497bc8), ('g_raceHudPositionStandard', 0x497be8),
        ('g_raceHudPositionWide', 0x497c08), ('g_raceHudAssetCoordinateCompact', 0x497c28),
        ('g_raceHudAssetCoordinateStandard', 0x497c98), ('g_raceCdTrackTable497EB8', 0x497eb8),
    ),
    'race_player_hud.obj': (('g_raceHudAssetCoordinateWide', 0x497d08), ('g_hudRoadIcons', 0x497d78)),
}

# Original instruction operand RVAs that address the common 228-byte backing.
MATERIAL_READS = {
    '_Race_UpdateVehicleEffects': (0x2bc80, 9816, ((0x2bcb5, 0), (0x2caf5, 152), (0x2cb7e, 152),
                                       (0x2cb9e, 192), (0x2d042, 152), (0x2d062, 192), (0x2d0f4, 0))),
    '_Race_SpawnLandingPuffParticles': (0x338d0, 1727, ((0x33929, 120),)),
}


def verify_linked(original, rebuilt, symbols, functions):
    first = symbols['_g_skidMaterialAudioData']['address']
    for owner, fields in FIELDS.items():
        for name, va in fields:
            field = symbols['_' + name]
            if field['function'] or field['owner'] != owner or field['address'] != first + va - START:
                raise ValueError('Incorrect race table placement: ' + name)

    rows = {f['symbol']: f for f in functions}
    spans = []
    for is_original, contents, address in ((True, original, START), (False, rebuilt, first)):
        pe = pefile.PE(data=contents)
        base = pe.OPTIONAL_HEADER.ImageBase
        rva = address - base
        sites = relocated_operands(pe)
        if any(e.type and rva - 3 <= e.rva < rva + END - START
               for block in pe.DIRECTORY_ENTRY_BASERELOC for e in block.entries):
            raise ValueError('Unexpected relocation within race tables')
        spans.append(stored(pe, address, END - START, b'.data'))
        for name, (start, size, expected) in MATERIAL_READS.items():
            if not is_original:
                start, size = rows[name]['linked_va'] - base, rows[name]['complete_bytes']
            reads = sorted((site, pe.get_dword_at_rva(site) - address) for site in sites
                           if start <= site < start + size and address <= pe.get_dword_at_rva(site) < address + 228)
            if (is_original and reads != list(expected)) or [off for _, off in reads] != [off for _, off in expected]:
                raise ValueError('Incorrect references to shared surface controls: ' + name)
    if spans[0] != spans[1]:
        raise ValueError('Race surface or HUD data differs')
    return dict(initialized_bytes=76, original_rate_va=0x4974d0,
                linked_rate_va=symbols['_g_raceSurfaceVoiceRates']['address'],
                consecutive_initialized_bytes=END - START, shared_dust_bytes=40)
