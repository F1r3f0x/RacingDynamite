"""Execute the authenticated loader and C through the complete scene caller."""
import json
import struct

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_OP_IMM, CS_OP_MEM

from matching_core import Coff
import port_leaf_contract as leaf
from table_init.contract import digest
from vendor_runtime import game_map


def render(root):
    from oracle import Oracle, LOAD, NAME, HASH, PUBLIC, CALLS, SPRITES, LITERAL

    original = Oracle(root)
    code = original.image[LOAD-0x400000:LOAD-0x400000+397]
    assert digest(code) == HASH
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    instructions = list(decoder.disasm(code, LOAD))
    assert sum(i.size for i in instructions) == 397
    operands = []
    for instruction in instructions:
        if instruction.mnemonic == 'call':
            assert instruction.operands[0].type == CS_OP_IMM and instruction.imm_size == 4
            name, = [n for n, v in CALLS.items() if v == instruction.operands[0].imm]
            operands.append((instruction.address-LOAD+instruction.imm_offset, name, 0, 20))
        elif instruction.group(1):
            assert instruction.operands[0].type == CS_OP_IMM
            assert LOAD <= instruction.operands[0].imm < LOAD+397
        for operand in instruction.operands:
            if operand.type == CS_OP_MEM:
                address, offset, size = operand.mem.disp & 0xffffffff, instruction.disp_offset, instruction.disp_size
            elif operand.type == CS_OP_IMM and not instruction.group(1) and instruction.mnemonic != 'call':
                address, offset, size = operand.imm & 0xffffffff, instruction.imm_offset, instruction.imm_size
            else:
                continue
            if not 0x400000 <= address < 0x400000+original.size:
                continue
            # This CMP's endpoint is the sprite array's one-past address,
            # independently of the neighboring capacity word's placement.
            if instruction.mnemonic == 'cmp' and operand.type == CS_OP_IMM and address == SPRITES+64:
                name, base = '_g_menuModelSprites', SPRITES
            else:
                matches = [(n, v) for n, v in PUBLIC.items()
                           if v <= address < v+(64 if n == '_g_menuModelSprites' else 14 if n == LITERAL else 4)]
                assert len(matches) == 1, (instruction.mnemonic, address, matches)
                name, base = matches[0]
            at = instruction.address-LOAD+offset
            assert size == 4 and struct.unpack_from('<I', code, at)[0] == address
            operands.append((at, name, address-base, 6))
    assert len({at for at, *_ in operands}) == len(operands)
    header = 'static const unsigned char original_function[] = {'+','.join(str(v) for v in code)+'};\n'
    header += 'static const ReferenceOperand operands[] = {'+','.join(
        '{'+str(at)+','+('0' if name == LITERAL else '(const void *)&'+name[1:])+','+str(add)+','+str(kind)+'}'
        for at, name, add, kind in operands)+'};\n'
    metadata = dict(original=original.target['sha256'].lower(), rva=0xffe0, bytes=397,
                    sha256=digest(code), operands=operands, pool_name=dict(va=NAME, bytes=14,
                    sha256=digest(b'Script Player\0'), binding='Actual linked production literal, authenticated before execution.'),
                    original_caller=dict(rva=0xca60, bytes=760,
                    sha256=digest(original.image[0xca60:0xca60+760]), call=original.call),
                    total_cases=144, scene_cases=120, direct_df1_pool_failures=24,
                    scope='Complete current Menu_InitSceneResources; only its loader CALL operand is patched/restored. Original/repeated-original/C on identical generated files and state. Five profiles across24 masked FP states: empty root,all model tags with leading li00,pool exhaustion,sticky capacities,skipped pool slot. Real file/CRT/pool/texture/shade/mipmap/object dependencies. Another24 direct full-pool controls use DF1 and null arguments,checking original early return before input reads. Defined values,allocation order,pointer relationships,cdecl ABI,stack guards and live x87 state;no arbitrary asset,heap-failure or gameplay claim.')
    return header, metadata


def native(out, variants, report, fixture, owner, compiler, env):
    from oracle import CALLS, PUBLIC, LITERAL

    header, reference = render(leaf.ROOT)
    (out/'reference.h').write_text(header)
    (out/'reference-inputs.json').write_text(json.dumps(reference, indent=2)+'\n')
    driver = out/'native-fixture.c'
    driver.write_bytes(fixture.read_bytes())
    previous = leaf.check_linked_call

    def checked(image, map_path, function, caller_obj, caller_symbol, symbol, targets, data_targets, runtime):
        result = previous(image, map_path, function, caller_obj, caller_symbol, symbol, targets, data_targets, runtime)
        names = game_map(map_path.read_text())
        pe = pefile.PE(str(image), fast_load=True)
        base = pe.OPTIONAL_HEADER.ImageBase
        literal = names[LITERAL]['address']
        assert pe.get_data(literal-base, 14) == b'Script Player\0'
        section = pe.get_section_by_rva(literal-base)
        assert section and section.Characteristics & 0x80000000 and not section.Characteristics & 0x20000000
        coff = Coff(caller_obj)
        code, refs = coff.function(caller_symbol)
        definitions = {s['name']: s for s in coff.symbols.values() if s['section'] > 0}
        definition = definitions[caller_symbol]
        entry = names[caller_symbol]['address']
        bound = bytearray(code)
        for offset, name, kind in refs:
            addend, = struct.unpack_from('<i', code, offset)
            assert kind in (6, 20)
            if name in names:
                value = names[name]['address']+addend
            else:
                local = definitions[name]
                assert kind == 6 and local['section'] == definition['section']
                assert definition['value'] <= local['value'] < definition['value']+len(code)
                value = entry+local['value']-definition['value']+addend
            if kind == 20:
                value -= entry+offset+4
            struct.pack_into('<I', bound, offset, value & 0xffffffff)
        assert pe.get_data(entry-base, len(bound)) == bound
        operand, = [offset for offset, name, kind in refs if (name, kind) == (symbol, 20)]
        env['RACING_MODEL_CALL_OPERAND'] = str(operand)
        env['RACING_MODEL_POOL_NAME_ADDRESS'] = str(literal)
        result.update(caller_body_bytes=len(bound), caller_body_sha256=digest(bound),
                      production_pool_name_rva=literal-base, original_reference=reference,
                      scope=reference['scope'])
        return result

    leaf.check_linked_call = checked
    try:
        results = leaf.native(out, variants, report, driver, owner, owner,
                              '_Menu_InitSceneResources', '_Menu_LoadModelChunks',
                              compiler, env, CALLS, PUBLIC, {})
    finally:
        leaf.check_linked_call = previous
    for name, result in results.items():
        lines = (out/name/'run.log').read_text().splitlines()
        counts = [s for s in lines if s.startswith('model-controls ')]
        failures = [s for s in lines if s.startswith('model-failure ')]
        if name == 'candidate':
            assert result['exit_code'] == 0 and counts == ['model-controls 144 original 144'] and not failures, (result, lines)
            assert len([s for s in lines if s.startswith('model-pool-df1 ')]) == 72
        else:
            assert name == 'negative' and result['exit_code'] == 181
            assert failures == ['model-failure 1 2 45'] and not counts, (result, lines)
        result.update(counts=counts, failures=failures, reference_header_sha256=digest(header.encode()),
                      fixture_source_sha256=digest(fixture.read_bytes()))
    return results
