"""Authenticate dispatcher numeric storage without certifying its differing code."""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_MEM
import pefile

from matching_build import ROOT, input_hashes
from matching_core import Coff, sha
from windows_tracking import inside, inventory, load_target

SOURCE = 'decomp/src/game_state.c'
BODY = '_Game_StateDispatcher'
SPAN = '_g_stateDispatcherNumeric'
BASE, RVA, SIZE = 0x4797d0, 0x172b0, 2664
BODY_HASH = 'cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2'
NATIVE = [(0, 'fcomp'), (16, 'fcomp'), (24, 'fmul'), (24, 'fmul'),
          (32, 'fmul'), (40, 'fmul')]
# The rebuilt timer-sentinel comparison still loads its operands in reverse order.
COMPILED = [(0, 'fcomp'), (16, 'fld'), (24, 'fmul'), (24, 'fmul'),
            (32, 'fmul'), (40, 'fmul')]
READONLY, FLAGS = 0x40000040, 0xe00000e0


def render():
    return struct.pack('<d8x4d', 1800.0, -1.0, 0.036, 0.45, 0.5)


def definition(coff):
    matches = [s for s in coff.symbols.values() if s['name'] == SPAN and (s['section'] or s['value'])]
    if (len(matches) != 1 or matches[0]['section'] <= 0
            or matches[0]['type'] != 0 or matches[0]['storage'] != 2):
        raise ValueError('Missing/ambiguous ordinary public dispatcher numeric definition')
    return matches[0]


def compiled_storage(coff):
    first = definition(coff)
    section = coff.sections[first['section'] - 1]
    if (section['flags'] & FLAGS != READONLY or section['flags'] & 0x1000
            or len(section['data']) != section['size'] or section['relocations']):
        raise ValueError('Dispatcher numbers require complete ordinary readonly pointer-free storage')
    start, end = first['value'], first['value'] + len(render())
    if start < 0 or end > section['size'] or section['data'][start:end] != render():
        raise ValueError('Dispatcher numeric initializer/opaque zeros/relative layout differs')
    if any(s['section'] == first['section'] and start <= s['value'] < end
           and s['name'] != SPAN and not s['name'].startswith('.') for s in coff.symbols.values()):
        raise ValueError('Foreign storage inside dispatcher numeric span')
    return first, section


def operands(code, address=0):
    dis = Cs(CS_ARCH_X86, CS_MODE_32)
    dis.detail = True
    decoded = list(dis.disasm(code, address))
    if sum(i.size for i in decoded) != len(code):
        raise ValueError('Incomplete dispatcher consumer decode')
    return {i.address + i.disp_offset: i for i in decoded if i.disp_size == 4}


def qword_read(ins):
    return ins is not None and any(op.type == X86_OP_MEM and op.size == 8 for op in ins.operands)


def compiled_consumers(coff):
    code, refs = coff.function(BODY)
    slots = operands(code)
    observed = []
    for offset, name, kind in refs:
        if name != SPAN:
            continue
        ins = slots.get(offset)
        if kind != 6 or not qword_read(ins):
            raise ValueError('Dispatcher numeric operand precision/relocation differs')
        observed.append((struct.unpack_from('<I', code, offset)[0], ins.mnemonic))
    if observed != COMPILED:
        raise ValueError('Dispatcher numeric operand identities/order differ')
    return len(observed)


def readonly(image, rva, size):
    section = image.get_section_by_rva(rva)
    data = image.get_data(rva, size)
    if (section is None or section.Characteristics & FLAGS != READONLY
            or rva + size > section.VirtualAddress + min(section.SizeOfRawData, section.Misc_VirtualSize)
            or len(data) != size):
        raise ValueError('Dispatcher numbers require file-backed readonly non-code storage')
    image.parse_data_directories(directories=[5])
    if any(e.type and rva - 3 <= e.rva < rva + size
           for b in getattr(image, 'DIRECTORY_ENTRY_BASERELOC', []) for e in b.entries):
        raise ValueError('Dispatcher numeric storage contains a base fixup')
    return data


def authenticate(original):
    image = pefile.PE(data=original)
    base = image.OPTIONAL_HEADER.ImageBase
    code = image.get_data(RVA, SIZE)
    if readonly(image, BASE - base, len(render())) != render() or sha(code) != BODY_HASH:
        raise ValueError('Original dispatcher numeric/code evidence differs')
    slots = operands(code, base + RVA)
    observed = []
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            if entry.type != 3:
                continue
            value = struct.unpack('<I', image.get_data(entry.rva, 4))[0]
            if not BASE <= value < BASE + len(render()):
                continue
            ins = slots.get(base + entry.rva)
            if not qword_read(ins):
                raise ValueError('Foreign original reference into dispatcher numeric span')
            observed.append((value - BASE, ins.mnemonic))
    if Counter(observed) != Counter(NATIVE):
        raise ValueError('Original dispatcher numeric reference evidence differs')
    return image


def validate(root=ROOT, manifest_path=None):
    _, original = load_target(root)
    authenticate(original)
    config = json.loads((root / 'decomp/matching.json').read_text())['global_symbols']
    binding = config.get(SPAN)
    if not binding or binding['va'] != BASE or not inside(root, binding['evidence']).is_file():
        raise ValueError('Dispatcher numeric correspondence/evidence differs')
    result = dict(initialized_bytes=48, opaque_zero_bytes=8, native_references=6, source=SOURCE,
                  compiled=False, function_match_certified=False, exact_executable_equality=False)
    if manifest_path is None:
        return result
    path = Path(manifest_path).resolve()
    if not path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('Dispatcher numeric check requires a production manifest')
    raw = path.read_bytes()
    manifest = json.loads(raw)
    functions = inventory(root)
    required = {f['source_path'] for f in functions if f['analysis_stage'] == 'reconstructed'}
    owners = [f for f in functions if f['rva'] == RVA]
    if (len(owners) != 1 or owners[0]['source_path'] != SOURCE
            or owners[0]['code_ranges'] != [dict(rva=RVA, byte_size=SIZE)]):
        raise ValueError('Dispatcher requires its complete authenticated owner/region')
    if (set(manifest['objects']) != required or manifest['inputs'] != input_hashes(root)
            or manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Dispatcher numeric check requires all fresh complete owners and pinned inputs')
    for source, item in manifest['objects'].items():
        if item['exit_code'] or not item['sha256']:
            raise ValueError('Dispatcher numeric check requires compiling complete owners')
        data = inside(root, item['object']).read_bytes()
        if sha(data) != item['sha256']:
            raise ValueError('Dispatcher numeric object differs from manifest')
        coff = Coff(data)
        if source == SOURCE:
            compiled_storage(coff)
            compiled_consumers(coff)
            result.update(compiled=True, source_object_sha256=sha(data), manifest_sha256=sha(raw))
        elif (any(s['name'] == SPAN and (s['section'] or s['value']) for s in coff.symbols.values())
              or any(name == SPAN for s in coff.sections for _, name, _ in s['relocations'])):
            raise ValueError('Foreign dispatcher numeric storage/reference owner')
    if not result['compiled']:
        raise ValueError('Missing complete dispatcher numeric owner')
    return result


def verify_linked(original, linked, coff, symbols):
    authenticate(original)
    first, section = compiled_storage(coff)
    compiled_consumers(coff)
    for name, function in [(SPAN, False), (BODY, True)]:
        placed = symbols[name]
        if placed['owner'] != 'game_state.obj' or placed['function'] != function:
            raise ValueError('Dispatcher numeric linked ownership differs')
    image = pefile.PE(data=linked, fast_load=True)
    image_base = image.OPTIONAL_HEADER.ImageBase
    base = symbols[SPAN]['address'] - first['value']
    if readonly(image, base - image_base, section['size']) != section['data']:
        raise ValueError('Complete linked dispatcher readonly contribution differs')
    code, refs = coff.function(BODY)
    linked_code = image.get_data(symbols[BODY]['address'] - image_base, len(code))
    # The general linked-code audit verifies the whole function. Independently
    # check these actual operands against the source-owned public data label.
    for offset, name, kind in refs:
        if name == SPAN:
            expected = symbols[SPAN]['address'] + struct.unpack_from('<I', code, offset)[0]
            if kind != 6 or len(linked_code) != len(code) or struct.unpack_from('<I', linked_code, offset)[0] != expected:
                raise ValueError('Linked dispatcher numeric operand differs')
    return dict(initialized_bytes=48, opaque_zero_bytes=8, native_references=6,
                source_references=6, readonly_contribution_bytes=section['size'],
                linked_rva=symbols[SPAN]['address'] - image_base, original_va=hex(BASE),
                function_match_certified=False, exact_executable_equality=False)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path)
    args = parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest), indent=2))
