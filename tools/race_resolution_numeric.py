"""Qualify the rain factor pair and independent mode reads, not a function match."""
import argparse
import json
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_OP_REG
import pefile

from matching_build import ROOT, input_hashes
from matching_core import Coff, sha
from linked_code import function_symbols
from spatial_sound_storage import readonly
from windows_tracking import inside, inventory, load_target

SOURCE = 'decomp/src/race.c'
BODY = '_Race_ConfigureScreenResolution'
SPAN = '?kResolutionRainFactors@?1??Race_ConfigureScreenResolution@@9@9'
MODE = '_g_gameResolutionMode'
PALETTE = '_Gfx_SetPaletteNative'
CONFIG = '_g_pVehicleConfigs'
WIDTH, HEIGHT = '_g_gameWidth553000', '_g_gameHeight563C10'
CONFIGURE = '_Gfx_ConfigureDispatch'
BASE, MODE_VA, PALETTE_VA = 0x47a830, 0x552fc0, 0x456c40
CONFIG_VA, WIDTH_VA, HEIGHT_VA, CONFIGURE_VA = 0x5daff4, 0x553000, 0x563c10, 0x456cc0
RVA, SIZE = 0x3dea0, 1021
BODY_HASH = 'f25471b9ac8afed02e38c8a081182f3b0f3aa2b3e5f55672fa25ff17e2ebbc48'
ANCHORS = ('_g_raceLoadingProgressFactor', '_g_raceSmokeMinimumSpeed')
TEXT = '_g_graphicsModeErrorText'
TEXT_BYTES = b'Cannot use this graphics mode.\n\0'
TEXT_VA = 0x4989dc
RETIRED_TEXT = '??_C@_0CA@LCJM@Cannot?5use?5this?5graphics?5mode?4?6?$AA@'
TEXT_CONSUMERS = {
    'decomp/src/race.c': {BODY: 3, '_Race_LoadTrackAssets': 1},
    'decomp/src/platform.c': {'_Game_SetDisplayResolution': 3},
}
TEXT_SITES = (0x18541, 0x18594, 0x185e8, 0x18fb7, 0x3dee8, 0x3e01b, 0x3e150)


def error_text_storage(coff):
    first = definition(coff, TEXT, 2)
    section = coff.sections[first['section'] - 1]
    start, end = first['value'], first['value'] + len(TEXT_BYTES)
    if (section['flags'] & 0xe00010e0 != 0xc0000040
            or any(start <= offset < end for offset, _, _ in section['relocations'])
            or section['size'] != len(section['data']) or start < 0 or end > section['size']
            or section['data'][start:end] != TEXT_BYTES):
        raise ValueError('Graphics error text requires ordinary writable pointer-free backing')
    if any(s['section'] == first['section'] and start <= s['value'] < end
           and s['name'] != TEXT and not s['name'].startswith('.') for s in coff.symbols.values()):
        raise ValueError('Foreign storage inside graphics error text')
    return first, section


def error_text_consumers(coff, source):
    if any(s['section'] > 0 and s['name'] == RETIRED_TEXT for s in coff.symbols.values()):
        raise ValueError('Retired pooled graphics text duplicates canonical backing')
    actual = {}
    for symbol in function_symbols(coff):
        name = symbol['name']
        code, refs = coff.function(name)
        uses = [(offset, kind) for offset, target, kind in refs if target == TEXT]
        if not uses:
            continue
        immediates = {i.address + i.imm_offset: i for i in decode(code) if i.imm_size == 4}
        for offset, kind in uses:
            ins = immediates.get(offset)
            if (kind != 6 or ins is None or ins.mnemonic != 'push'
                    or struct.unpack_from('<I', code, offset)[0]):
                raise ValueError('Graphics error text requires unmodified push operands')
        actual[name] = len(uses)
    if actual != TEXT_CONSUMERS.get(source, {}):
        raise ValueError('Graphics error text requires all seven original consumers')
    return actual


def linked_error_text(linked, coff, symbols):
    first, section = error_text_storage(coff)
    row = symbols.get(TEXT)
    if not row or row['function'] or row['owner'] != 'race.obj':
        raise ValueError('Linked graphics error text requires its canonical race owner')
    image = pefile.PE(data=linked, fast_load=True)
    rva = row['address'] - image.OPTIONAL_HEADER.ImageBase
    owners = [s for s in image.sections if s.VirtualAddress <= rva and
              rva + len(TEXT_BYTES) <= s.VirtualAddress + s.SizeOfRawData]
    if (len(owners) != 1 or owners[0].Characteristics & 0xe00000e0 != 0xc0000040
            or image.get_data(rva, len(TEXT_BYTES)) != TEXT_BYTES):
        raise ValueError('Linked graphics error text bytes or writable placement differ')
    return dict(initialized_bytes=len(TEXT_BYTES), linked_rva=rva, consumers=7)


def render():
    return struct.pack('<2d', 0.02, 0.5)


def definition(coff, name, storage):
    matches = [s for s in coff.symbols.values() if s['name'] == name and (s['section'] or s['value'])]
    if (len(matches) != 1 or matches[0]['section'] <= 0
            or matches[0]['storage'] != storage or matches[0]['type'] != 0):
        raise ValueError('Missing/ambiguous resolution numeric data definition: ' + name)
    return matches[0]


def compiled_storage(coff):
    first = definition(coff, SPAN, 3)
    section = coff.sections[first['section'] - 1]
    start, end = first['value'], first['value'] + 16
    if (section['flags'] & 0xe00000e0 != 0x40000040 or section['flags'] & 0x1000
            or section['size'] != len(section['data']) or section['relocations']):
        raise ValueError('Resolution pair requires complete ordinary readonly pointer-free storage')
    if start < 0 or end > section['size'] or section['data'][start:end] != render():
        raise ValueError('Resolution numeric pair initializer/layout differs')
    if any(s['section'] == first['section'] and start <= s['value'] < end
           and s['name'] != SPAN and not s['name'].startswith('.') for s in coff.symbols.values()):
        raise ValueError('Foreign storage inside resolution numeric pair')
    return first, section


def decode(code, address=0):
    dis = Cs(CS_ARCH_X86, CS_MODE_32)
    dis.detail = True
    instructions = list(dis.disasm(code, address))
    if sum(i.size for i in instructions) != len(code):
        raise ValueError('Incomplete resolution consumer decode')
    return instructions


def ordered_paths(instructions, numeric, modes, palettes):
    if len(numeric) != 6 or len(modes) != 3 or len(palettes) != 3:
        raise ValueError('Resolution requires six numeric reads and three independent mode/palette paths')
    by_address = {i.address: i for i in instructions}
    for left, right in zip(numeric[::2], numeric[1::2]):
        between = [i for i in instructions if left.address < i.address < right.address]
        if (left.address >= right.address or any(i.mnemonic.startswith(('f', 'j', 'call', 'ret')) for i in between)):
            raise ValueError('Resolution pair cannot spill, reorder or cross a control boundary')
    # On each of the first two successful palette paths, normal return must
    # reach the next mode read without an intervening conditional or call.
    for palette, mode in zip(palettes[:2], modes[1:]):
        address, seen = palette.address + palette.size, set()
        while address != mode.address:
            if address in seen or address not in by_address:
                raise ValueError('Resolution palette path skips the next mode read')
            seen.add(address)
            ins = by_address[address]
            if ins.mnemonic == 'jmp' and ins.operands[0].type == X86_OP_IMM:
                address = ins.operands[0].imm
            elif ins.mnemonic.startswith(('j', 'call', 'ret')):
                raise ValueError('Resolution next mode read is conditional on the previous mode')
            else:
                address += ins.size


def state_paths(modes, configs, widths, heights, configure):
    if len(configs) != 9 or len(widths) != 2 or len(heights) != 2 or len(configure) != 1:
        raise ValueError('Resolution requires nine config reads and fresh dispatch dimensions')
    for index, mode in enumerate(modes):
        end = modes[index + 1].address if index < 2 else configure[0].address
        if len([i for i in configs if mode.address < i.address < end]) != 3:
            raise ValueError('Resolution requires three config reads in each mode')
    for reads in [widths, heights]:
        if not reads[0].address < configure[0].address < reads[1].address:
            raise ValueError('Resolution clear must reread dimensions after dispatch')


def dword_read(ins):
    return (ins is not None and len(ins.operands) == 2 and ins.mnemonic in ('mov', 'imul')
            and ins.operands[0].type == X86_OP_REG and ins.operands[1].type == X86_OP_MEM
            and ins.operands[1].size == 4 and not ins.operands[1].mem.base and not ins.operands[1].mem.index)


def compiled_consumers(coff):
    code, refs = coff.function(BODY)
    instructions = decode(code)
    slots = {i.address + i.disp_offset: i for i in instructions if i.disp_size == 4}
    immediates = {i.address + i.imm_offset: i for i in instructions if i.imm_size == 4}
    numeric, modes, palettes, addends = [], [], [], []
    configs, widths, heights, configure = [], [], [], []
    for offset, name, kind in refs:
        if name in (SPAN, MODE, CONFIG, WIDTH, HEIGHT):
            ins = slots.get(offset)
            if ins is None or kind != 6:
                raise ValueError('Resolution data operand/relocation differs')
            if name == SPAN:
                if ins.mnemonic != 'fmul' or not any(o.type == X86_OP_MEM and o.size == 8 for o in ins.operands):
                    raise ValueError('Resolution requires ordered m64 FMUL operands')
                numeric.append(ins); addends.append(struct.unpack_from('<I', code, offset)[0])
            elif name == MODE:
                if (struct.unpack_from('<I', code, offset)[0] or ins.mnemonic != 'mov'
                        or len(ins.operands) != 2 or ins.operands[0].type != X86_OP_REG
                        or ins.operands[1].type != X86_OP_MEM or ins.operands[1].size != 4):
                    raise ValueError('Resolution mode requires fresh DWORD reads')
                modes.append(ins)
            elif dword_read(ins):
                if struct.unpack_from('<I', code, offset)[0]:
                    raise ValueError('Resolution state read addend differs')
                {CONFIG: configs, WIDTH: widths, HEIGHT: heights}[name].append(ins)
            elif name == CONFIG:
                raise ValueError('Resolution config requires fresh pointer reads')
            # Dimension stores in the three mode headers are separate from
            # the two pre/post-dispatch reads qualified here.
        elif name in (PALETTE, CONFIGURE):
            ins = immediates.get(offset)
            if kind != 20 or ins is None or ins.mnemonic != 'call':
                raise ValueError('Resolution palette call differs')
            (palettes if name == PALETTE else configure).append(ins)
    if addends != [0, 8] * 3:
        raise ValueError('Resolution numeric read order/identities differ')
    ordered_paths(instructions, numeric, modes, palettes)
    state_paths(modes, configs, widths, heights, configure)
    return dict(numeric_reads=6, mode_reads=3, palette_paths=3, config_pointer_reads=9, dimension_reads=4)


def authenticate(original):
    image = pefile.PE(data=original)
    image_base = image.OPTIONAL_HEADER.ImageBase
    code = image.get_data(RVA, SIZE)
    if readonly(image, BASE - image_base, 16) != render() or sha(code) != BODY_HASH:
        raise ValueError('Original resolution numeric/code evidence differs')
    if image.get_data(TEXT_VA - image_base, len(TEXT_BYTES)) != TEXT_BYTES:
        raise ValueError('Original graphics error text differs')
    text_sites = []
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            if entry.type != 3:
                continue
            value = struct.unpack('<I', image.get_data(entry.rva, 4))[0]
            if TEXT_VA <= value < TEXT_VA + len(TEXT_BYTES):
                if value != TEXT_VA or image.get_data(entry.rva - 1, 1) != b'\x68':
                    raise ValueError('Original graphics text has foreign field/operand references')
                text_sites.append(entry.rva)
    if tuple(text_sites) != TEXT_SITES:
        raise ValueError('Original graphics text requires all seven authenticated references')
    instructions = decode(code, image_base + RVA)
    slots = {i.address + i.disp_offset: i for i in instructions if i.disp_size == 4}
    numeric, addends = [], []
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            if entry.type != 3:
                continue
            value = struct.unpack('<I', image.get_data(entry.rva, 4))[0]
            if not BASE <= value < BASE + 16:
                continue
            ins = slots.get(image_base + entry.rva)
            if (ins is None or ins.mnemonic != 'fmul'
                    or not any(o.type == X86_OP_MEM and o.size == 8 for o in ins.operands)):
                raise ValueError('Foreign original reference into resolution pair')
            numeric.append(ins); addends.append(value - BASE)
    if addends != [0, 8] * 3:
        raise ValueError('Original resolution numeric read order differs')
    modes = [i for i in instructions if i.mnemonic == 'mov' and len(i.operands) == 2
             and i.operands[0].type == X86_OP_REG and i.operands[1].type == X86_OP_MEM
             and i.operands[1].mem.disp == MODE_VA and i.operands[1].size == 4]
    palettes = [i for i in instructions if i.mnemonic == 'call' and i.operands[0].type == X86_OP_IMM
                and i.operands[0].imm == PALETTE_VA]
    ordered_paths(instructions, numeric, modes, palettes)
    reads = {va: [i for i in instructions if dword_read(i) and i.operands[1].mem.disp == va]
             for va in (CONFIG_VA, WIDTH_VA, HEIGHT_VA)}
    configure = [i for i in instructions if i.mnemonic == 'call' and i.operands[0].type == X86_OP_IMM
                 and i.operands[0].imm == CONFIGURE_VA]
    state_paths(modes, reads[CONFIG_VA], reads[WIDTH_VA], reads[HEIGHT_VA], configure)


def validate(root=ROOT, manifest_path=None):
    _, original = load_target(root)
    authenticate(original)
    config = json.loads((root / 'decomp/matching.json').read_text())['global_symbols']
    for name, va in [(SPAN, BASE), (MODE, MODE_VA), (CONFIG, CONFIG_VA), (WIDTH, WIDTH_VA), (HEIGHT, HEIGHT_VA), (TEXT, TEXT_VA)]:
        binding = config.get(name)
        if not binding or binding['va'] != va or not inside(root, binding['evidence']).is_file():
            raise ValueError('Resolution data correspondence/evidence differs: ' + name)
    result = dict(initialized_bytes=16, numeric_reads=6, mode_reads=3, palette_paths=3,
                  config_pointer_reads=9, dimension_reads=4,
                  compiled=False, function_match_certified=False, exact_executable_equality=False)
    if manifest_path is None:
        return result
    path = Path(manifest_path).resolve()
    if not path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('Resolution numeric check requires a production manifest')
    raw = path.read_bytes(); manifest = json.loads(raw); functions = inventory(root)
    required = {f['source_path'] for f in functions if f['analysis_stage'] == 'reconstructed'}
    owner = [f for f in functions if f['rva'] == RVA]
    if (len(owner) != 1 or owner[0]['source_path'] != SOURCE
            or owner[0]['code_ranges'] != [dict(rva=RVA, byte_size=SIZE)]):
        raise ValueError('Resolution requires its complete authenticated owner/region')
    if (set(manifest['objects']) != required or manifest['inputs'] != input_hashes(root)
            or manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Resolution numeric check requires all fresh complete owners and pinned inputs')
    for source, item in manifest['objects'].items():
        if item['exit_code'] or not item['sha256']:
            raise ValueError('Resolution numeric check requires compiling complete owners')
        data = inside(root, item['object']).read_bytes()
        if sha(data) != item['sha256']:
            raise ValueError('Resolution numeric object differs from manifest')
        coff = Coff(data)
        error_text_consumers(coff, source)
        if source == SOURCE:
            compiled_storage(coff); compiled_consumers(coff)
            error_text_storage(coff)
            result.update(compiled=True, source_object_sha256=sha(data), manifest_sha256=sha(raw))
        elif (any(s['name'] == SPAN and (s['section'] or s['value']) for s in coff.symbols.values())
              or any(n == SPAN for s in coff.sections for _, n, _ in s['relocations'])):
            raise ValueError('Foreign resolution numeric storage/reference owner')
        if source != SOURCE and any(s['name'] == TEXT and (s['section'] or s['value'])
                                    for s in coff.symbols.values()):
            raise ValueError('Foreign graphics error text storage owner')
    if not result['compiled']:
        raise ValueError('Missing complete resolution owner')
    result['error_text'] = dict(initialized_bytes=len(TEXT_BYTES), consumers=7, canonical_owners=1)
    return result


def verify_linked(original, linked, coff, symbols):
    authenticate(original)
    first, section = compiled_storage(coff)
    compiled_consumers(coff)
    bases = set()
    for name in ANCHORS:
        anchor = definition(coff, name, 2)
        if (anchor['section'] != first['section'] or symbols[name]['function']
                or symbols[name]['owner'] != 'race.obj'):
            raise ValueError('Resolution readonly anchor ownership differs')
        bases.add(symbols[name]['address'] - anchor['value'])
    if len(bases) != 1:
        raise ValueError('Resolution readonly contribution placement differs')
    [base] = bases
    image = pefile.PE(data=linked, fast_load=True)
    image_base = image.OPTIONAL_HEADER.ImageBase
    if readonly(image, base - image_base, section['size']) != section['data']:
        raise ValueError('Complete linked resolution readonly contribution differs')
    if not symbols[BODY]['function'] or symbols[BODY]['owner'] != 'race.obj':
        raise ValueError('Resolution linked code ownership differs')
    code, refs = coff.function(BODY)
    placed = image.get_data(symbols[BODY]['address'] - image_base, len(code))
    if len(placed) != len(code):
        raise ValueError('Incomplete linked resolution body')
    for offset, name, kind in refs:
        if name == SPAN:
            expected = base + first['value'] + struct.unpack_from('<I', code, offset)[0]
            if kind != 6 or struct.unpack_from('<I', placed, offset)[0] != expected:
                raise ValueError('Linked resolution numeric operand differs')
        elif name in (CONFIG, WIDTH, HEIGHT):
            expected = symbols[name]['address'] + struct.unpack_from('<I', code, offset)[0]
            if symbols[name]['function'] or kind != 6 or struct.unpack_from('<I', placed, offset)[0] != expected:
                raise ValueError('Linked resolution state operand differs')
    return dict(initialized_bytes=16, numeric_reads=6, mode_reads=3, palette_paths=3,
                config_pointer_reads=9, dimension_reads=4,
                readonly_contribution_bytes=section['size'], linked_rva=base + first['value'] - image_base,
                anchors=list(ANCHORS), error_text=linked_error_text(linked, coff, symbols),
                function_match_certified=False, exact_executable_equality=False)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path)
    print(json.dumps(validate(manifest_path=parser.parse_args().manifest), indent=2))
