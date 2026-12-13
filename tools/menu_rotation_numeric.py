"""Authenticate frame rotation data and unspilled dependencies, not the differing frame."""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_MEM, X86_OP_IMM
import pefile

from matching_build import ROOT, input_hashes
from matching_core import Coff, sha
from windows_tracking import inside, inventory, load_target

SOURCE = 'decomp/src/menu.c'
BODY, RVA, SIZE = '_Menu_DrawPageFrame', 0x9fb0, 6127
BODY_HASH = '0d09bece523009cde67c9e57367a23a615430b0853e7f2cba72b64715402934f'
PAIR, CENTER = '_g_menuFrameRotationFactors', '_g_menuFrameCenterRotationFactor'
DELTA, DELTA_VA = '_g_menuDeltaTime', 0x4beb40
HELPER, HELPER_RVA = '__ftol', 0x6950c
HELPER_SOURCE = 'docs/library/crt_float_to_integer.json'
HELPER_HASH = 'd0a2aca68648a0ae9d5cbfae1b276d4a64d4f797fc0c60f28b64096cdfa3148c'
VALUES = {PAIR: (0x479208, struct.pack('<2d', 27.777777777777775, 1.0588235294117647)),
          CENTER: (0x479250, struct.pack('<d', 1.894736842105263))}
READONLY, FLAGS = 0x40000040, 0xe00000e0


def decode(code, address=0):
    dis = Cs(CS_ARCH_X86, CS_MODE_32)
    dis.detail = True
    result = list(dis.disasm(code, address))
    if sum(i.size for i in result) != len(code):
        raise ValueError('Incomplete frame instruction decode')
    return result


def qword(ins):
    return any(op.type == X86_OP_MEM and op.size == 8 for op in ins.operands)


def dependency(instructions):
    # Track only the first product. Other x87 values are deliberately opaque;
    # this is a dependency proof, never whole-function execution equivalence.
    stack = ['product'] + ['other'] * 7
    for ins in instructions:
        if not ins.mnemonic.startswith('f'):
            if ins.mnemonic not in ('mov', 'push', 'add', 'sub', 'nop'):
                raise ValueError('Control transfer or unqualified instruction in rotation dependency')
            continue
        if ins.mnemonic in ('fld', 'fild'):
            if len(ins.operands) != 1 or ins.operands[0].type != X86_OP_MEM:
                raise ValueError('Unqualified register load in rotation dependency')
            stack.insert(0, 'other')
        elif ins.mnemonic == 'fxch':
            if ins.op_str != 'st(1)':
                raise ValueError('Unqualified x87 exchange in rotation dependency')
            stack[0], stack[1] = stack[1], stack[0]
        elif ins.mnemonic in ('fst', 'fstp'):
            if stack[0] == 'product':
                raise ValueError('Rotation intermediate is stored before second multiply')
            if ins.mnemonic == 'fstp':
                stack.pop(0)
                stack.append('other')
        elif ins.mnemonic in ('fmul', 'fadd', 'fsub', 'fsubr', 'fdiv', 'fdivr', 'fsin', 'fcos', 'fchs', 'fabs'):
            if stack[0] == 'product' or any(o.type != X86_OP_MEM for o in ins.operands):
                raise ValueError('Rotation intermediate is changed by intervening arithmetic')
        else:
            raise ValueError('Unqualified x87 operation inside rotation dependency: ' + ins.mnemonic)
    if stack[0] != 'product':
        raise ValueError('Second multiply does not consume the unspilled first product')


def schedule(code, refs, native=False):
    instructions = decode(code)
    slots = {i.address + i.disp_offset: (index, i) for index, i in enumerate(instructions) if i.disp_size == 4}
    calls = {i.address + i.imm_offset: i for i in instructions if i.mnemonic == 'call' and i.imm_size == 4}
    numeric = []
    deltas, conversions = set(), set()
    for offset, name, kind in refs:
        if name == HELPER:
            if kind != 20 or offset not in calls:
                raise ValueError('Rotation conversion must call the real helper')
            conversions.add(calls[offset].address)
        elif name in (PAIR, CENTER, DELTA):
            found = slots.get(offset)
            if kind != 6 or found is None or not qword(found[1]):
                raise ValueError('Rotation operand width/relocation differs')
            index, ins = found
            addend = struct.unpack_from('<I', code, offset)[0]
            if name == DELTA:
                if addend:
                    raise ValueError('Rotation delta requires its actual m64 field')
                if ins.mnemonic == 'fld':
                    deltas.add(index)
            else:
                if ins.mnemonic != 'fmul' or (name == PAIR and addend not in (0, 8)) or (name == CENTER and addend):
                    raise ValueError('Rotation requires exact m64 FMUL fields')
                numeric.append((index, name, addend))
    expected = 10 if native else 9
    if len(numeric) != expected * 2 or Counter((n, a) for _, n, a in numeric) != Counter({(PAIR, 0): expected, (PAIR, 8): expected - 2, (CENTER, 0): 2}):
        raise ValueError('Rotation field counts differ from qualified source/native schedule')
    direct = 0
    for first, second in zip(numeric[::2], numeric[1::2]):
        begin, name, addend = first
        end, name2, addend2 = second
        if (name, addend) != (PAIR, 0) or (name2, addend2) not in ((PAIR, 8), (CENTER, 0)) or begin - 1 not in deltas:
            raise ValueError('Rotation must load delta then multiply units before final factor')
        dependency(instructions[begin + 1:end])
        if not native:
            if end + 1 >= len(instructions) or instructions[end + 1].address not in conversions:
                raise ValueError('Rotation result must reach the real conversion directly')
            direct += end == begin + 1
    if not native and direct != 5:
        raise ValueError('Five documented direct assembly conversions are required')
    if not native and len(conversions) != 13:
        raise ValueError('Current frame requires its thirteen real conversion call sites')
    return dict(pairs=expected, numeric_reads=len(numeric), direct_conversions=direct)


def compiled_storage(coff):
    found = {}
    for name, (_, expected) in VALUES.items():
        rows = [s for s in coff.symbols.values() if s['name'] == name and (s['section'] or s['value'])]
        if len(rows) != 1 or rows[0]['section'] <= 0 or rows[0]['storage'] != 2 or rows[0]['type']:
            raise ValueError('Rotation requires one ordinary public numeric definition')
        symbol = rows[0]
        section = coff.sections[symbol['section'] - 1]
        begin, end = symbol['value'], symbol['value'] + len(expected)
        if (section['flags'] & FLAGS != READONLY or section['flags'] & 0x1000 or section['relocations']
                or len(section['data']) != section['size'] or not 0 <= begin < end <= section['size']
                or section['data'][begin:end] != expected):
            raise ValueError('Rotation numeric initializer/layout/readonly backing differs')
        if any(s['section'] == symbol['section'] and begin <= s['value'] < end and s['name'] != name and not s['name'].startswith('.') for s in coff.symbols.values()):
            raise ValueError('Foreign storage inside rotation numbers')
        found[name] = symbol
    if found[PAIR]['section'] != found[CENTER]['section']:
        raise ValueError('Rotation source numbers require one pointer-free contribution')
    return found, coff.sections[found[PAIR]['section'] - 1]


def compiled_consumers(coff):
    code, refs = coff.function(BODY)
    return schedule(code, refs)


def readonly(image, rva, size):
    section = image.get_section_by_rva(rva)
    data = image.get_data(rva, size)
    if (section is None or section.Characteristics & FLAGS != READONLY or len(data) != size
            or rva + size > section.VirtualAddress + min(section.SizeOfRawData, section.Misc_VirtualSize)):
        raise ValueError('Rotation data requires file-backed readonly non-code storage')
    image.parse_data_directories(directories=[5])
    if any(e.type and rva - 3 <= e.rva < rva + size for b in getattr(image, 'DIRECTORY_ENTRY_BASERELOC', []) for e in b.entries):
        raise ValueError('Rotation numeric storage contains a pointer fixup')
    return data


def authenticate(original):
    image = pefile.PE(data=original)
    base = image.OPTIONAL_HEADER.ImageBase
    code = image.get_data(RVA, SIZE)
    if sha(code) != BODY_HASH or sha(image.get_data(HELPER_RVA, 39)) != HELPER_HASH:
        raise ValueError('Original frame/helper evidence differs')
    if sum(i.mnemonic == 'call' and i.operands[0].type == X86_OP_IMM and i.operands[0].imm == HELPER_RVA - RVA for i in decode(code)) != 15:
        raise ValueError('Original frame conversion call evidence differs')
    for va, expected in VALUES.values():
        if readonly(image, va - base, len(expected)) != expected:
            raise ValueError('Original rotation numeric evidence differs')
    refs = []
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            if entry.type != 3:
                continue
            value = struct.unpack('<I', image.get_data(entry.rva, 4))[0]
            for name, (va, data) in VALUES.items():
                if va <= value < va + len(data):
                    if not RVA <= entry.rva < RVA + SIZE:
                        raise ValueError('Foreign original reference into frame rotation cells')
                    refs.append((entry.rva - RVA, name, 6))
                    # schedule consumes actual addends, not absolute PE operands.
    normalized = bytearray(code)
    for offset, name, _ in refs:
        struct.pack_into('<I', normalized, offset, struct.unpack_from('<I', code, offset)[0] - VALUES[name][0])
    for ins in decode(code):
        if ins.mnemonic == 'fld' and qword(ins) and ins.operands[0].mem.disp == DELTA_VA:
            offset = ins.address + ins.disp_offset
            refs.append((offset, DELTA, 6))
            struct.pack_into('<I', normalized, offset, 0)
    schedule(bytes(normalized), sorted(refs), native=True)
    return image


def validate(root=ROOT, manifest_path=None):
    _, original = load_target(root)
    authenticate(original)
    config = json.loads((root / 'decomp/matching.json').read_text())['global_symbols']
    for name, va in [(n, v[0]) for n, v in VALUES.items()] + [(DELTA, DELTA_VA)]:
        if config.get(name, {}).get('va') != va or not inside(root, config[name]['evidence']).is_file():
            raise ValueError('Rotation correspondence/evidence differs')
    result = dict(initialized_bytes=24, native_pairs=10, native_numeric_reads=20, compiled=False,
                  function_match_certified=False, exact_executable_equality=False)
    if manifest_path is None:
        return result
    path = Path(manifest_path).resolve()
    if not path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('Rotation check requires a production manifest')
    raw = path.read_bytes()
    manifest = json.loads(raw)
    functions = inventory(root)
    required = {f['source_path'] for f in functions if f['analysis_stage'] == 'reconstructed'}
    owners = [f for f in functions if f['rva'] == RVA]
    if len(owners) != 1 or owners[0]['source_path'] != SOURCE or owners[0]['code_ranges'] != [dict(rva=RVA, byte_size=SIZE)]:
        raise ValueError('Rotation requires its complete authenticated owner/region')
    if (set(manifest['objects']) != required or manifest['inputs'] != input_hashes(root)
            or manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Rotation check requires all fresh complete owners and pinned inputs')
    for source, item in manifest['objects'].items():
        if item['exit_code'] or not item['sha256']:
            raise ValueError('Rotation check requires compiling complete owners')
        data = inside(root, item['object']).read_bytes()
        if sha(data) != item['sha256']:
            raise ValueError('Rotation object differs from manifest')
        coff = Coff(data)
        if source == SOURCE:
            compiled_storage(coff)
            result.update(compiled=True, source_object_sha256=sha(data), manifest_sha256=sha(raw), **compiled_consumers(coff))
        elif any(s['name'] in VALUES and (s['section'] or s['value']) for s in coff.symbols.values()) or any(n in VALUES for s in coff.sections for _, n, _ in s['relocations']):
            raise ValueError('Foreign rotation numeric storage/reference owner')
    if not result['compiled']:
        raise ValueError('Missing complete frame owner')
    from vendor_objects import read_recipe
    _, raw_helper, provenance, _ = read_recipe(root, HELPER_SOURCE)
    code, refs = Coff(raw_helper).function(HELPER)
    if refs or len(code) != 39 or sha(code) != HELPER_HASH:
        raise ValueError('Rotation requires the complete matching real conversion helper')
    result['conversion_library_evidence'] = provenance
    return result


def verify_linked(original, linked, coff, symbols, *, helper_owner='crt_float_to_integer.obj'):
    authenticate(original)
    found, section = compiled_storage(coff)
    schedule_result = compiled_consumers(coff)
    bases = set()
    for name in (*VALUES, '_g_menuWaveCoefficients', '_g_menuTickCoefficients'):
        symbol = next(s for s in coff.symbols.values() if s['name'] == name and s['section'] > 0)
        placed = symbols[name]
        if placed['owner'] != 'menu.obj' or placed['function'] or symbol['section'] != found[PAIR]['section']:
            raise ValueError('Rotation linked data ownership differs')
        bases.add(placed['address'] - symbol['value'])
    if len(bases) != 1:
        raise ValueError('Rotation independent source data anchors disagree')
    image = pefile.PE(data=linked, fast_load=True)
    image_base = image.OPTIONAL_HEADER.ImageBase
    if readonly(image, bases.pop() - image_base, section['size']) != section['data']:
        raise ValueError('Complete linked frame readonly contribution differs')
    body, helper = symbols[BODY], symbols[HELPER]
    if (body['owner'] != 'menu.obj' or not body['function']
            or helper['owner'] != helper_owner or not helper['function']
            or sha(image.get_data(helper['address'] - image_base, 39)) != HELPER_HASH):
        raise ValueError('Rotation linked frame/conversion ownership or helper differs')
    code, refs = coff.function(BODY)
    actual = image.get_data(body['address'] - image_base, len(code))
    if len(actual) != len(code):
        raise ValueError('Incomplete linked rotation consumer')
    checked = 0
    for offset, name, kind in refs:
        if name in VALUES or name in (DELTA, HELPER):
            expected = symbols[name]['address'] + struct.unpack_from('<I', code, offset)[0]
            if kind == 20:
                expected -= body['address'] + offset + 4
            if struct.unpack_from('<I', actual, offset)[0] != expected & 0xffffffff:
                raise ValueError('Linked rotation operand differs')
            checked += 1
    return dict(initialized_bytes=24, readonly_contribution_bytes=section['size'], actual_operands=checked,
                conversion_owner=helper['owner'],
                **schedule_result, native_pairs=10, function_match_certified=False, exact_executable_equality=False)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path)
    args = parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest), indent=2))
