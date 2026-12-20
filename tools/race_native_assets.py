"""Whole native particle/ghost/HUD bodies, frames and canonical writable text."""
from collections import Counter
from dataclasses import dataclass
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile

from matching_core import compare_function, sha
from race_setup_frames import Routine
from windows_debug import FPO, bind_compiler_frame, debug_overlay

POINT, GHOST, HUD = '_Race_UpdatePointParticleType2', '_Race_UpdateGhostMotion', '_Race_LoadHudOverlays'
REGIONS = {
    POINT: Routine('decomp/src/race.c', 0x2e860, 497, 2, 2, ('ebx','esi','edi','ebp'), 7),
    GHOST: Routine('decomp/src/race_ghost_motion.c', 0x45940, 713, 12, 0, ('ebx','esi','edi','ebp'), 16),
    HUD: Routine('decomp/src/race_hud_load.c', 0x1af70, 997, 0, 0, ('esi','edi'), 2),
}
SOURCES = frozenset(r.source for r in REGIONS.values())
DATA_MASK = 0xe00000e0


@dataclass(frozen=True)
class TextSpan:
    source: str
    function: str
    symbol: str
    rva: int
    size: int
    fields: tuple

    def payload(self):
        data = bytearray(self.size)
        for offset, text, _ in self.fields:
            data[offset:offset+len(text)] = text
        return bytes(data)


TEXTS = (
    TextSpan('decomp/src/race_ghost_motion.c', GHOST,
             '_g_ghostDiagnosticText', 0x99744, 80, (
        (0, b'FEL VID LI_MOVEOBJECT HANDLE GHOST WHEEL\n\x00',
         '??_C@_0CK@BBHN@FEL?5VID?5LI_MOVEOBJECT?5HANDLE?5GHO@'),
        (44, b'FEL VID LI_MOVEOBJECT HANDLE GHOST\n\x00',
         '??_C@_0CE@NKHH@FEL?5VID?5LI_MOVEOBJECT?5HANDLE?5GHO@'),
    )),
    TextSpan('decomp/src/race_hud_load.c', HUD,
             '_g_hudOverlayText', 0x98c9c, 429, (
        (0, b'Error while trying to read POKAL.PIC\n\x00',
         '??_C@_0CG@FIDE@Error?5while?5trying?5to?5read?5POKAL@'),
        (40, b'pokal.pic\x00',
         '??_C@_09JANO@pokal?4pic?$AA@'),
        (52, b'Error while trying to read H_SIGNS.PIC\n\x00',
         '??_C@_0CI@LJM@Error?5while?5trying?5to?5read?5H_SIG@'),
        (92, b'h_signs.pic\x00',
         '??_C@_0M@PFGD@h_signs?4pic?$AA@'),
        (104, b'Error while trying to read N_SIGNS.PIC\n\x00',
         '??_C@_0CI@GHOD@Error?5while?5trying?5to?5read?5N_SIG@'),
        (144, b'n_signs.pic\x00',
         '??_C@_0M@IKED@n_signs?4pic?$AA@'),
        (156, b'Error while trying to read S_SIGNS.PIC\n\x00',
         '??_C@_0CI@MFP@Error?5while?5trying?5to?5read?5S_SIG@'),
        (196, b's_signs.pic\x00',
         '??_C@_0M@DGHB@s_signs?4pic?$AA@'),
        (208, b'Error while trying to read H_PAN2.PIC\n\x00',
         '??_C@_0CH@HKKF@Error?5while?5trying?5to?5read?5H_PAN@'),
        (248, b'h_pan2.pic\x00',
         '??_C@_0L@GPOM@h_pan2?4pic?$AA@'),
        (260, b'Error while trying to read H_PAN1.PIC\n\x00',
         '??_C@_0CH@MEEF@Error?5while?5trying?5to?5read?5H_PAN@'),
        (300, b'h_pan1.pic\x00',
         '??_C@_0L@IPID@h_pan1?4pic?$AA@'),
        (312, b'Error while trying to read N_PANGFX.PIC\n\x00',
         '??_C@_0CJ@NAI@Error?5while?5trying?5to?5read?5N_PAN@'),
        (356, b'n_pangfx.pic\x00',
         '??_C@_0N@GAJK@n_pangfx?4pic?$AA@'),
        (372, b'Error while trying to read S_PANGFX.PIC\n\x00',
         '??_C@_0CJ@IEGD@Error?5while?5trying?5to?5read?5S_PAN@'),
        (416, b's_pangfx.pic\x00',
         '??_C@_0N@LCG@s_pangfx?4pic?$AA@'),
    )),
)
RETIRED = frozenset(name for span in TEXTS for _, _, name in span.fields)
PRIVATE = (
    ('$T30194', 3248, 0x47a950, 0.016666666666666666),
    ('$T30196', 3256, 0x47a958, 100.0),
    ('$T30245', 3264, 0x47a9b8, 250.0),
    ('$T30285', 3272, 0x47a848, 0.5),
    ('$T30286', 3280, 0x47a850, 204.796875),
    ('$T30287', 3288, 0x47a858, 327.675),
    ('$T30352', 3296, 0x47a860, 120.0),
)
READONLY_SIZE = 3316
READONLY_SHA256 = 'b21d1ea24742bbb00a87c4c2f03533e35cce5577b394d865b05c91ef99a62b59'
CONFIG_NUMERIC = '_g_raceVehicleConfigNumbers'
CONFIG_FUNCTION = '_Race_InitVehicleConfigs'
CONFIG_RVA, CONFIG_SIZE = 0x1e740, 589
CONFIG_NUMERIC_RVA, CONFIG_NUMERIC_SIZE, CONFIG_NUMERIC_OFFSET = 0x79950, 64, 136
CONFIG_SITES = ((182, 16, 'fadd'), (327, 40, 'fmul'), (400, 40, 'fmul'))
CONFIG_OLD_LOCALS = frozenset({'?kVehicleHeight@?1??Race_InitVehicleConfigs@@9@9',
                              '?kVehicleOffsetScale@?1??Race_InitVehicleConfigs@@9@9'})
DOPPLER_NUMERIC, DOPPLER_FUNCTION = '_g_raceDopplerNumbers', '_Race_UpdateDynamicSourceVolumes'
DOPPLER_RVA, DOPPLER_SIZE = 0x2aa00, 681
DOPPLER_NUMERIC_RVA, DOPPLER_NUMERIC_SIZE, DOPPLER_NUMERIC_OFFSET = 0x79f30, 56, 2016
DOPPLER_SITES = ((94, 0, 'fcomp'), (350, 8, 'fsubr'), (356, 16, 'fmul'),
                 (511, 8, 'fsubr'), (517, 16, 'fmul'), (588, 40, 'fmul'),
                 (594, 48, 'fmul'), (631, 48, 'fmul'))
DOPPLER_OLD_SYMBOLS = frozenset('_g_raceDoppler' + name for name in
                              ('FinishDelay', 'Radius', 'Scale', 'Gain', 'Fixed'))


def config_numeric_payload():
    # The zero spans are observed opaque cells, not inferred historical C types.
    return struct.pack('<dddd8sdd8s', 420.0, 450.0, 1400.0, 25.0,
                       bytes(8), -0.5, 25600.0, bytes(8))


def doppler_numeric_payload():
    return struct.pack('<dddd8sdd', 120.0, 1500.0, 1.0 / 1500.0, 1.0,
                       bytes(8), 0.75, 65536.0)


def numeric_storage(image, rva, *, payload=None, label='Configuration'):
    payload = config_numeric_payload() if payload is None else payload
    size = len(payload)
    section = image.get_section_by_rva(rva)
    if (section is None or section.Characteristics & DATA_MASK != 0x40000040 or
            rva + size > section.VirtualAddress + min(section.SizeOfRawData, section.Misc_VirtualSize) or
            image.get_data(rva, size) != payload):
        raise ValueError(label + ' numeric readonly span differs, including unused cells')
    if any(e.type and rva - 3 <= e.rva < rva + size
           for block in getattr(image, 'DIRECTORY_ENTRY_BASERELOC', []) for e in block.entries):
        raise ValueError(label + ' numeric span contains a pointer fixup')


def numeric_operands(image, function_rva, data_rva, *, sites=CONFIG_SITES,
                     function_size=CONFIG_SIZE, data_size=CONFIG_NUMERIC_SIZE, label='Configuration'):
    base = image.OPTIONAL_HEADER.ImageBase
    expected = {(base + function_rva + at, base + data_rva + field)
                for at, field, _ in sites}
    observed = {(base + e.rva, struct.unpack('<I', image.get_data(e.rva, 4))[0])
                for block in getattr(image, 'DIRECTORY_ENTRY_BASERELOC', []) for e in block.entries
                if e.type == 3 and base + data_rva <= struct.unpack('<I', image.get_data(e.rva, 4))[0] < base + data_rva + data_size}
    if observed != expected:
        raise ValueError(label + ' numeric original/linked operand identities differ')
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    instructions = {i.address + i.disp_offset - base - function_rva: i
                    for i in decoder.disasm(image.get_data(function_rva, function_size), base + function_rva)
                    if i.disp_size == 4}
    for at, _, mnemonic in sites:
        ins = instructions.get(at)
        if ins is None or ins.mnemonic != mnemonic or not any(o.size == 8 for o in ins.operands):
            raise ValueError(label + ' numeric qword operand differs')


def verify_config_numeric(coff, original, addresses):
    image = pefile.PE(data=original)
    numeric_storage(image, CONFIG_NUMERIC_RVA)
    numeric_operands(image, CONFIG_RVA, CONFIG_NUMERIC_RVA)
    if addresses.get(CONFIG_NUMERIC) != image.OPTIONAL_HEADER.ImageBase + CONFIG_NUMERIC_RVA:
        raise ValueError('Configuration numeric original correspondence differs')
    definitions = [s for s in coff.symbols.values() if s['name'] == CONFIG_NUMERIC and s['section'] > 0]
    if len(definitions) != 1 or definitions[0]['storage'] != 2 or definitions[0]['value'] != CONFIG_NUMERIC_OFFSET:
        raise ValueError('Configuration numeric canonical source definition differs')
    definition = definitions[0]
    section = coff.sections[definition['section'] - 1]
    if (section['flags'] & DATA_MASK != 0x40000040 or section['flags'] & 0x1000 or section['relocations'] or
            section['size'] != READONLY_SIZE or section['data'][CONFIG_NUMERIC_OFFSET:CONFIG_NUMERIC_OFFSET + CONFIG_NUMERIC_SIZE] != config_numeric_payload()):
        raise ValueError('Configuration numeric complete source storage differs, including unused cells')
    if any(s['name'] in CONFIG_OLD_LOCALS and s['section'] > 0 for s in coff.symbols.values()):
        raise ValueError('Configuration numeric backing duplicates the canonical view')
    code, refs = coff.function(CONFIG_FUNCTION)
    expected = [(at, 6, field) for at, field, _ in CONFIG_SITES]
    sites = [(at, kind, struct.unpack_from('<I', code, at)[0])
             for at, name, kind in refs if name == CONFIG_NUMERIC and 0 <= at <= len(code) - 4]
    if len(code) != CONFIG_SIZE or sites != expected or len(sites) != sum(name == CONFIG_NUMERIC for _, name, _ in refs):
        raise ValueError('Configuration numeric source operand identities/addends differ')
    return dict(source=REGIONS[POINT].source, original_rva=CONFIG_NUMERIC_RVA,
                initialized_bytes=CONFIG_NUMERIC_SIZE, native_references=3,
                sha256=sha(config_numeric_payload()))


def verify_doppler_numeric(coff, original, addresses):
    image = pefile.PE(data=original)
    numeric_storage(image, DOPPLER_NUMERIC_RVA, payload=doppler_numeric_payload(), label='Doppler')
    numeric_operands(image, DOPPLER_RVA, DOPPLER_NUMERIC_RVA, sites=DOPPLER_SITES,
                     function_size=DOPPLER_SIZE, data_size=DOPPLER_NUMERIC_SIZE, label='Doppler')
    if addresses.get(DOPPLER_NUMERIC) != image.OPTIONAL_HEADER.ImageBase + DOPPLER_NUMERIC_RVA:
        raise ValueError('Doppler numeric original correspondence differs')
    definitions = [s for s in coff.symbols.values() if s['name'] == DOPPLER_NUMERIC and s['section'] > 0]
    if len(definitions) != 1 or definitions[0]['storage'] != 2 or definitions[0]['value'] != DOPPLER_NUMERIC_OFFSET:
        raise ValueError('Doppler numeric canonical source definition differs')
    section = coff.sections[definitions[0]['section'] - 1]
    if (section['flags'] & DATA_MASK != 0x40000040 or section['flags'] & 0x1000 or section['relocations'] or
            section['size'] != READONLY_SIZE or section['data'][DOPPLER_NUMERIC_OFFSET:DOPPLER_NUMERIC_OFFSET + DOPPLER_NUMERIC_SIZE] != doppler_numeric_payload()):
        raise ValueError('Doppler numeric complete source storage differs, including unused cells')
    if any(s['name'] in DOPPLER_OLD_SYMBOLS and s['section'] > 0 for s in coff.symbols.values()):
        raise ValueError('Doppler numeric backing duplicates the canonical view')
    code, refs = coff.function(DOPPLER_FUNCTION)
    sites = [(at, kind, struct.unpack_from('<I', code, at)[0])
             for at, name, kind in refs if name == DOPPLER_NUMERIC and 0 <= at <= len(code) - 4]
    if (len(code) != DOPPLER_SIZE or sites != [(at, 6, field) for at, field, _ in DOPPLER_SITES] or
            len(sites) != sum(name == DOPPLER_NUMERIC for _, name, _ in refs)):
        raise ValueError('Doppler numeric source operand identities/addends differ')
    return dict(source=REGIONS[POINT].source, original_rva=DOPPLER_NUMERIC_RVA,
                initialized_bytes=DOPPLER_NUMERIC_SIZE, native_references=8,
                sha256=sha(doppler_numeric_payload()))


def require_scope(objects, expected):
    active = bool(SOURCES.intersection(objects))
    if active and (not SOURCES.issubset(objects) or
                   any((r.source, name) not in expected for name, r in REGIONS.items())):
        raise ValueError('Native assets require all three complete source owners')
    return active


def frame_fields(name):
    r = REGIONS[name]
    flags = r.prologue | len(r.saved) << 8 | int('ebp' in r.saved) << 12
    return (0, r.size, r.locals, r.arguments, flags)


def original_frame(name, code, va, addresses):
    r = REGIONS[name]
    ins = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, va))
    ops = [(i.mnemonic, i.op_str) for i in ins]
    restore = [('pop', reg) for reg in reversed(r.saved)]
    if name == POINT:
        prologue = [('sub','esp, 8'), *(('push',reg) for reg in r.saved)]
        epilogue = [('pop','ebp'), ('mov','dword ptr [edi + 0x24], esi'),
                    ('pop','edi'), ('pop','esi'), ('pop','ebx'), ('add','esp, 8'), ('ret','')]
    elif name == GHOST:
        prologue = [('sub','esp, 0x30'),
                    ('mov',f"eax, dword ptr [{addresses['_g_raceTrialLimitFlag563C60']:#x}]"),
                    ('cmp','eax, 1'), ('nop',''), *(('push',reg) for reg in r.saved)]
        epilogue = [*restore, ('add','esp, 0x30'), ('ret','')]
    else:
        prologue = [('push',reg) for reg in r.saved]
        epilogue = [('push','edi'), ('call',f"{addresses['__close']:#x}"),
                    ('add','esp, 4'), *restore, ('ret','')]
    exits = [i+1 for i, op in enumerate(ops) if op == ('ret','')]
    if (len(code) != r.size or sum(i.size for i in ins) != r.size or
            ops[:len(prologue)] != prologue or exits != [len(ins)] or
            ops[-len(epilogue):] != epilogue or
            ins[len(prologue)-1].address + ins[len(prologue)-1].size - va != r.prologue):
        raise ValueError('Native asset entry/every-exit frame instructions differ: ' + name)
    return frame_fields(name)


def bind_frames(raw, source, frames):
    expected = {name for name, r in REGIONS.items() if r.source == source}
    if not expected or set(frames) != expected:
        raise ValueError('Native asset binding requires every complete owner')
    for name in expected:
        r = REGIONS[name]
        if tuple(frames[name]) != frame_fields(name):
            raise ValueError('Native asset frame differs from its qualified layout')
        raw = bind_compiler_frame(raw, name, (0,r.size,0,r.arguments,0), frames[name])
    return raw


def verify_source(coff, source, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    rows = list(FPO.iter_unpack(debug_overlay(original)[2]))
    result = {}
    for name, r in REGIONS.items():
        if r.source != source:
            continue
        va = image.OPTIONAL_HEADER.ImageBase + r.rva
        code = image.get_data(r.rva,r.size)
        body, refs = coff.function(name)
        if compare_function(code,body,va,refs,addresses)['state'] != 'relocation_match':
            raise ValueError('Native asset frame requires the complete matching body: ' + name)
        frame = original_frame(name,code,va,addresses)
        if [x for x in rows if x[0] < r.rva+r.size and r.rva < x[0]+x[1]] != [(r.rva,*frame[1:])]:
            raise ValueError('Original native asset FPO fields differ')
        result[name] = frame
    bind_frames(coff.data,source,result)
    return result


def check_text_duplicates(coff, source):
    for name, old_names, label in ((CONFIG_NUMERIC, CONFIG_OLD_LOCALS, 'Configuration'),
                                    (DOPPLER_NUMERIC, DOPPLER_OLD_SYMBOLS, 'Doppler')):
        numeric = [s for s in coff.symbols.values() if s['name'] == name and s['section'] > 0]
        if len(numeric) != (1 if source == REGIONS[POINT].source else 0):
            raise ValueError(label + ' numeric span requires its sole complete source owner')
        if any(s['name'] in old_names and s['section'] > 0 for s in coff.symbols.values()):
            raise ValueError(label + ' numeric backing duplicates the canonical view')
    if any(s['section'] > 0 and s['name'] in RETIRED for s in coff.symbols.values()):
        raise ValueError('Retired pooled asset text duplicates canonical backing')
    for span in TEXTS:
        owners = [s for s in coff.symbols.values() if s['name'] == span.symbol and s['section'] > 0]
        if len(owners) != (1 if source == span.source else 0):
            raise ValueError('Native asset text requires its sole complete source owner')
        for index, section in enumerate(coff.sections,1):
            for offset, text, _ in span.fields:
                starts = [i for i in range(len(section['data'])) if section['data'].startswith(text,i)]
                expected = ([owners[0]['value']+offset] if owners and owners[0]['section'] == index else [])
                if starts != expected:
                    raise ValueError('Duplicate or misplaced native asset text payload')


def verify_text_owner(coff, source, original, addresses):
    check_text_duplicates(coff,source)
    image = pefile.PE(data=original)
    result = {}
    for span in TEXTS:
        if span.source != source:
            continue
        section = image.get_section_by_rva(span.rva)
        payload = span.payload()
        if (addresses.get(span.symbol) != image.OPTIONAL_HEADER.ImageBase + span.rva or
                section is None or section.Characteristics & DATA_MASK != 0xc0000040 or
                span.rva+span.size > section.VirtualAddress+min(section.SizeOfRawData,section.Misc_VirtualSize) or
                image.get_data(span.rva,span.size) != payload):
            raise ValueError('Original canonical asset text address, extent or writable data differs')
        if any(e.type and span.rva-3 <= e.rva < span.rva+span.size
               for b in getattr(image,'DIRECTORY_ENTRY_BASERELOC',[]) for e in b.entries):
            raise ValueError('Original asset text contains a pointer relocation')
        definition = next(s for s in coff.symbols.values() if s['name'] == span.symbol and s['section'] > 0)
        data = coff.sections[definition['section']-1]
        if (definition['value'] or data['flags'] & DATA_MASK != 0xc0000040 or
                data['size'] != span.size or data['data'] != payload or data['relocations']):
            raise ValueError('Complete writable native asset text contribution differs')
        body, refs = coff.function(span.function)
        sites = [(offset,kind,struct.unpack_from('<I',body,offset)[0])
                 for offset,name,kind in refs if name == span.symbol and 0 <= offset <= len(body)-4]
        if (len(sites) != sum(name == span.symbol for _,name,_ in refs) or
                Counter((kind,addend) for _,kind,addend in sites) != Counter((6,off)for off,_,_ in span.fields)):
            raise ValueError('Native asset text requires every original DIR32 field operand')
        result[span.symbol] = dict(source=source,original_rva=span.rva,initialized_bytes=span.size,
                                   native_references=len(sites),sha256=sha(payload))
    return result


def verify_private_aliases(coff, original, addresses):
    definitions = {}
    for name, offset, va, value in PRIVATE:
        rows = [s for s in coff.symbols.values() if s['name'] == name and s['section'] > 0]
        if (len(rows) != 1 or rows[0]['storage'] != 3 or rows[0]['value'] != offset or
                addresses.get(name) != va):
            raise ValueError('Race private numeric correspondence or definition differs: ' + name)
        definitions[name] = rows[0]
    sections = {s['section'] for s in definitions.values()}
    if len(sections) != 1:
        raise ValueError('Race private numbers require their single complete readonly contribution')
    section = coff.sections[next(iter(sections))-1]
    if (section['size'] != READONLY_SIZE or section['flags'] & DATA_MASK != 0x40000040 or
            section['flags'] & 0x1000 or section['relocations'] or sha(section['data']) != READONLY_SHA256):
        raise ValueError('Race complete private readonly contribution changed')
    image = pefile.PE(data=original,fast_load=True)
    for name, offset, va, value in PRIVATE:
        payload = struct.pack('<d',value)
        if section['data'][offset:offset+8] != payload or image.get_data(va-image.OPTIONAL_HEADER.ImageBase,8) != payload:
            raise ValueError('Race private semantic numeric value differs: ' + name)
    numeric = verify_config_numeric(coff, original, addresses)
    doppler = verify_doppler_numeric(coff, original, addresses)
    return dict(readonly_bytes=READONLY_SIZE,sha256=READONLY_SHA256,
                verified_private_identities=len(PRIVATE),config_numeric=numeric,doppler_numeric=doppler)


DECIMAL_FORMAT = '_g_hudPositionFormat'
DECIMAL_RVA = 0x93c78
DECIMAL_PUSH_RVAS = (0x14b6c, 0x38728, 0x3a23f, 0x3a351, 0x3f49d, 0x61ed3)


def decimal_format_pushes(image, rva):
    section = image.get_section_by_rva(rva)
    if (section is None or section.Characteristics & DATA_MASK != 0xc0000040 or
            rva + 3 > section.VirtualAddress + min(section.Misc_VirtualSize, section.SizeOfRawData) or
            image.get_data(rva, 3) != b'%d\0'):
        raise ValueError('Shared decimal format requires the writable three-byte cell')
    code = next(s for s in image.sections if s.Name.rstrip(b'\0') == b'.text')
    data = code.get_data()
    operand = struct.pack('<I', image.OPTIONAL_HEADER.ImageBase + rva)
    pushes = []
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            offset = entry.rva - code.VirtualAddress
            if (entry.type == 3 and 0 < offset <= len(data) - 4 and
                    data[offset:offset + 4] == operand):
                if data[offset - 1] != 0x68:
                    raise ValueError('Shared decimal format reference is not PUSH imm32')
                pushes.append(entry.rva - 1)
    return sorted(pushes)


def verify_linked(original, linked, symbols):
    image = pefile.PE(data=linked)
    native = pefile.PE(data=original)
    frames = list(FPO.iter_unpack(debug_overlay(linked)[2]))
    row = symbols.get(DECIMAL_FORMAT)
    if not row or row['owner'] != 'race_player_hud.obj' or row['function']:
        raise ValueError('Missing linked shared decimal format owner')
    decimal_rva = row['address'] - image.OPTIONAL_HEADER.ImageBase
    if (decimal_format_pushes(native, DECIMAL_RVA) != list(DECIMAL_PUSH_RVAS) or
            len(decimal_format_pushes(image, decimal_rva)) != len(DECIMAL_PUSH_RVAS)):
        raise ValueError('Shared decimal format requires six relocated format arguments')
    result = {DECIMAL_FORMAT: dict(original_rva=DECIMAL_RVA, linked_rva=decimal_rva,
                                  bytes=3, native_references=len(DECIMAL_PUSH_RVAS))}
    for name, r in REGIONS.items():
        row = symbols.get(name)
        if not row or not row['function'] or row['owner'] != Path(r.source).stem+'.obj':
            raise ValueError('Missing linked native asset source owner')
        rva = row['address']-image.OPTIONAL_HEADER.ImageBase
        if [x for x in frames if x[0] < rva+r.size and rva < x[0]+x[1]] != [(rva,*frame_fields(name)[1:])]:
            raise ValueError('Linked native asset frame differs')
        result[name] = dict(original_rva=r.rva,linked_rva=rva,bytes=r.size)
    for span in TEXTS:
        row = symbols.get(span.symbol)
        if not row or row['function'] or row['owner'] != Path(span.source).stem+'.obj':
            raise ValueError('Missing linked canonical native asset text owner')
        rva = row['address']-image.OPTIONAL_HEADER.ImageBase
        for pe, at in [(native,span.rva),(image,rva)]:
            section = pe.get_section_by_rva(at)
            if (section is None or section.Characteristics & DATA_MASK != 0xc0000040 or
                    at+span.size > section.VirtualAddress+min(section.SizeOfRawData,section.Misc_VirtualSize) or
                    pe.get_data(at,span.size) != span.payload()):
                raise ValueError('Linked/original writable native asset text differs')
            if any(e.type and at-3 <= e.rva < at+span.size
                   for b in getattr(pe,'DIRECTORY_ENTRY_BASERELOC',[]) for e in b.entries):
                raise ValueError('Native asset text contains a pointer relocation')
        result[span.symbol] = dict(original_rva=span.rva,linked_rva=rva,bytes=span.size)
    if any(name in symbols for name in RETIRED):
        raise ValueError('Linked retired pooled native asset text remains')
    row, consumer = symbols.get(CONFIG_NUMERIC), symbols.get(CONFIG_FUNCTION)
    if (not row or row['function'] or row['owner'] != 'race.obj' or
            not consumer or not consumer['function'] or consumer['owner'] != 'race.obj'):
        raise ValueError('Missing linked configuration numeric source owner')
    rva, function_rva = row['address'] - image.OPTIONAL_HEADER.ImageBase, consumer['address'] - image.OPTIONAL_HEADER.ImageBase
    numeric_storage(native, CONFIG_NUMERIC_RVA)
    numeric_operands(native, CONFIG_RVA, CONFIG_NUMERIC_RVA)
    numeric_storage(image, rva)
    numeric_operands(image, function_rva, rva)
    result[CONFIG_NUMERIC] = dict(original_rva=CONFIG_NUMERIC_RVA, linked_rva=rva,
                                 bytes=CONFIG_NUMERIC_SIZE, native_references=3)
    row, consumer = symbols.get(DOPPLER_NUMERIC), symbols.get(DOPPLER_FUNCTION)
    if (not row or row['function'] or row['owner'] != 'race.obj' or
            not consumer or not consumer['function'] or consumer['owner'] != 'race.obj'):
        raise ValueError('Missing linked Doppler numeric source owner')
    rva, function_rva = row['address'] - image.OPTIONAL_HEADER.ImageBase, consumer['address'] - image.OPTIONAL_HEADER.ImageBase
    for pe, start, function in ((native, DOPPLER_NUMERIC_RVA, DOPPLER_RVA), (image, rva, function_rva)):
        numeric_storage(pe, start, payload=doppler_numeric_payload(), label='Doppler')
        numeric_operands(pe, function, start, sites=DOPPLER_SITES,
                         function_size=DOPPLER_SIZE, data_size=DOPPLER_NUMERIC_SIZE, label='Doppler')
    result[DOPPLER_NUMERIC] = dict(original_rva=DOPPLER_NUMERIC_RVA, linked_rva=rva,
                                  bytes=DOPPLER_NUMERIC_SIZE, native_references=8)
    return result

PARTICLE_ERRORS_VA = 0x4993b4
PARTICLE_ERROR_BYTES = 248
# Reader RVA, original relocated PUSH operand RVA, byte offset in diagnostic storage.
PARTICLE_ERROR_READERS = {
    '_Race_UpdateSpriteParticleType1': (0x2e2e0, 0x2e4fa, 0),
    '_Race_UpdateSpriteParticleType4': (0x2e5a0, 0x2e7ae, 0),
    '_Race_UpdatePointParticleType2': (0x2e860, 0x2e9b2, 36),
    '_Race_UpdateMeshParticleType8': (0x2ea60, 0x2ec9e, 72),
    '_Race_UpdateFlyingPartParticleType5': (0x2fc80, 0x30218, 108),
    '_Race_UpdatePaletteParticleType6': (0x30300, 0x305eb, 144),
    '_Race_UpdateSnapshotQuadParticleType9': (0x31d00, 0x31f46, 180),
    '_Race_UpdateAttachedSpriteParticleType11': (0x32bb0, 0x32eb1, 0),
    '_Race_UpdateWeatherGeometry': (0x34840, 0x3507d, 216),
}


def verify_particle_error_text(original, rebuilt, symbols, functions):
    from race_localized_text import stored

    def address(name, owner, function):
        item = symbols.get(name)
        if not item or item['owner'] != owner or item['function'] != function:
            raise ValueError('Incorrect particle diagnostic owner: ' + name)
        return item['address']

    before = pefile.PE(data=original)
    after = pefile.PE(data=rebuilt)
    first = address('_g_raceParticleErrors', 'race.obj', False)
    native = stored(before, PARTICLE_ERRORS_VA, PARTICLE_ERROR_BYTES, b'.data')
    if stored(after, first, len(native), b'.data') != native:
        raise ValueError('Particle diagnostic text or zero cells differ')
    records = {row['symbol']: row for row in functions}
    for pe, raw, start, is_original in ((before, original, PARTICLE_ERRORS_VA, True),
                                        (after, rebuilt, first, False)):
        base = pe.OPTIONAL_HEADER.ImageBase
        logger = 0x45b5c0 if is_original else address('_Log_Printf', 'log.obj', True)
        frame_sizes = {rva: size for rva, size, *_ in FPO.iter_unpack(debug_overlay(raw)[2])}
        ranges = {}
        for name, (native_rva, _, _) in PARTICLE_ERROR_READERS.items():
            rva = native_rva if is_original else address(name, 'race.obj', True) - base
            if is_original:
                if rva not in frame_sizes:
                    raise ValueError('Missing original particle diagnostic FPO: ' + name)
                size = frame_sizes[rva]
            else:
                record = records.get(name)
                if (record is None or record['source'] != 'decomp/src/race.c' or
                        record['linked_va'] != base + rva):
                    raise ValueError('Incorrect linked particle diagnostic extent: ' + name)
                size = record['complete_bytes']
                if size <= 0 or rva in frame_sizes and frame_sizes[rva] != size:
                    raise ValueError('Incorrect linked particle diagnostic size: ' + name)
            ranges[name] = (rva, rva + size)
        seen = set()
        for block in pe.DIRECTORY_ENTRY_BASERELOC:
            for fix in block.entries:
                if fix.type and start - 3 <= base + fix.rva < start + len(native):
                    raise ValueError('Unexpected relocation in particle diagnostic storage')
                if fix.type != 3:
                    continue
                site = fix.rva
                offset = pe.get_dword_at_rva(site) - start
                if not 0 <= offset < len(native):
                    continue
                owners = [n for n, (lo, hi) in ranges.items() if lo <= site - 1 and site + 9 <= hi]
                if len(owners) != 1:
                    raise ValueError('Unexpected particle diagnostic reader')
                name, = owners
                _, native_site, expected = PARTICLE_ERROR_READERS[name]
                ops = pe.get_data(site - 1, 10)
                section = pe.get_section_by_rva(site)
                if (name in seen or offset != expected or is_original and site != native_site or
                        section is None or section.Name.rstrip(b'\0') != b'.text' or len(ops) != 10 or
                        ops[0] != 0x68 or ops[5] != 0xe8 or
                        base + site + 9 + struct.unpack_from('<i', ops, 6)[0] != logger):
                    raise ValueError('Incorrect particle diagnostic PUSH or Log_Printf call: ' + name)
                seen.add(name)
        if seen != set(PARTICLE_ERROR_READERS):
            raise ValueError('Missing particle diagnostic consumer')
    return dict(original_va=PARTICLE_ERRORS_VA, linked_va=first, initialized_bytes=len(native),
                strings=len({r[2] for r in PARTICLE_ERROR_READERS.values()}), calls=len(seen))
