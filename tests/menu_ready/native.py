"""Bind the authenticated Windows target to the same transport as the linked caller."""
from collections import Counter
import json
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_GRP_JUMP, CS_OP_IMM
import pefile

from matching_core import Coff
from oracle import ACTIVE, BASE, CALLS, DISPATCHER, DISPATCHER_SHA, LOAD, STATE
from port_leaf_contract import bind_body
from port_records import ROOT
from table_init.contract import digest, words
from vendor_runtime import game_map
from windows_tracking import load_target


def reference(b, caller, symbol):
    target, raw = load_target(ROOT)
    pe = pefile.PE(data=raw)
    rva = b.entry - BASE
    code = pe.get_data(rva, b.extent)
    assert digest(code) == b.sha
    assert digest(pe.get_data(DISPATCHER - BASE, 2664)) == DISPATCHER_SHA
    # Both original calls push the mode address, pop one argument, then read
    # phase into EAX. The private continuation returns this observed value.
    def span(state, displacement):
        return (b'\x68' + words(state) + b'\xe8' + words(displacement) + b'\x83\xc4\x04\xa1' +
                words(state + 8) + bytes([0x83, 0xf8, b.phase]))

    original = span(STATE, b.entry - (b.call + 5))
    assert pe.get_data(b.call - 5 - BASE, len(original)) == original
    body, refs = Coff(caller).function('_Game_StateDispatcher')
    operand, = [at for at, name, kind in refs if (name, kind) == (symbol, 20)]
    offset = operand - 6
    assert body[offset:offset + len(original)] == span(0, 0)
    assert [(at - offset, name, kind) for at, name, kind in sorted(refs)
            if offset <= at < offset + len(original)] == [
                (1, '_g_raceNetworkState', 6), (6, symbol, 20), (14, '_g_raceNetworkState', 6)]

    # Use the PE's relocation directory, never the candidate's offsets, for
    # original data operands. Only the active-array field has a nonzero addend.
    highlow = sorted(item.rva - rva for block in pe.DIRECTORY_ENTRY_BASERELOC
                     for item in block.entries if item.type == 3 and rva <= item.rva < rva + len(code))
    assert len(highlow) == (27 if b == LOAD else 26)
    data = {value: (name, 0) for name, value in b.data.items()}
    del data[ACTIVE - 0x68]
    data[ACTIVE] = ('_g_networkLocalState', 0x68)
    operands = []
    for at in highlow:
        address, = struct.unpack_from('<I', code, at)
        name, add = data[address]
        operands.append((at, name, add, address, 0))
    assert {item[1] for item in operands} == set(b.data)

    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    instructions = list(md.disasm(code, b.entry))
    starts = {i.address for i in instructions}
    assert sum(i.size for i in instructions) == len(code)
    calls = Counter()
    for ins in instructions:
        if ins.group(CS_GRP_JUMP):
            assert ins.operands[0].type == CS_OP_IMM and ins.operands[0].imm in starts
        if ins.mnemonic == 'call':
            assert ins.bytes[0] == 0xe8 and ins.imm_size == 4
            name, = [key for key, addr in CALLS.items() if ins.operands[0].imm == addr]
            at = ins.address + ins.imm_offset - b.entry
            initial, = struct.unpack_from('<I', code, at)
            operands.append((at, name, 0, initial, 1))
            calls[name] += 1
    assert calls == {'_Network_Receive': 3, '_Network_Send': 2}
    assert len({item[0] for item in operands}) == len(operands)
    header = [
        f'#define BARRIER {symbol[1:]}',
        f'#define PACKET g_menu{b.name}ReadyPacket',
        f'#define PHASE {b.phase}',
        f'#define REQUEST {b.request}',
        f'#define REPLY {b.reply}',
        f'#define THRESHOLD {b.threshold}',
        f'#define SPAN_OFFSET {offset}',
        'static const unsigned char reference_body[] = {',
        ','.join(f'0x{x:02x}' for x in code), '};',
        'static const Fixup fixups[] = {',
    ]
    header.extend(f'    {{{at}, (const void *)&{name[1:]}, {add}, 0x{old:08x}u, {relative}}},'
                  for at, name, add, old, relative in operands)
    header.append('};')
    proof = dict(original=target['sha256'].lower(), rva=rva, bytes=b.extent, sha256=b.sha,
                 caller=DISPATCHER, caller_sha256=DISPATCHER_SHA, call=b.call,
                 original_span=original.hex(), caller_offset=offset, fixups=operands)
    return '\n'.join(header) + '\n', proof


def check_providers(directory):
    """Check entire game-state and transport functions against the native PE."""
    names = game_map((directory / 'smoke.map').read_text())
    image = pefile.PE(str(directory / 'smoke.exe'), fast_load=True)
    base = image.OPTIONAL_HEADER.ImageBase
    providers = {}
    for symbol in ('_Game_StateDispatcher', '_Network_Receive', '_Network_Send',
                   '_Network_ResolveSenderSlot', '_Network_HandleSystemMessage'):
        entry = names[symbol]['address']
        obj = Coff((directory / names[symbol]['owner']).read_bytes())
        fn = obj.function(symbol)
        refs = fn[1]
        calls = {n: names[n]['address'] for _, n, k in refs if k == 20}
        data = {}
        for _, name, kind in refs:
            if kind != 6:
                continue
            if name in names:
                data[name] = names[name]['address']
                continue
            # Resolve private dispatcher literals by public section anchors.
            sym, = [s for s in obj.symbols.values() if s['name'] == name and s['section'] > 0]
            start, = {names[s['name']]['address'] - s['value'] for s in obj.symbols.values()
                      if s['section'] == sym['section'] and s['storage'] == 2 and s['name'] in names}
            data[name] = start + sym['value']
        linked = bind_body(fn, entry, calls, data)
        assert image.get_data(entry - base, len(linked)) == linked
        providers[symbol] = dict(rva=entry - base, bytes=len(linked), sha256=digest(linked), refs=refs)
    return providers


def dispatcher_control(b, native):
    def compare(out, variants, report, fixture, owner, caller_owner, caller_symbol, symbol,
                compiler, env, targets, data_targets, runtime):
        obj = Path(report['image']).parent / 'game_state.obj'
        caller = obj.read_bytes()
        assert digest(caller) == report['artifact_hashes'][str(obj)]
        header, proof = reference(b, caller, symbol)
        (out / 'reference.h').write_text(header)
        (out / 'reference-inputs.json').write_text(json.dumps(proof, indent=2) + '\n')
        driver = out / 'caller.c'
        driver.write_bytes(fixture.read_bytes())
        results = native(out, variants, report, driver, owner, caller_owner, caller_symbol, symbol,
                         compiler, env, targets, data_targets, runtime)
        for name, result in results.items():
            lines = (out / name / 'run.log').read_text().splitlines()
            if name == 'candidate':
                assert result['exit_code'] == 0 and lines == ['ready controls 52 original 52'], lines
            else:
                assert name == 'negative' and result['exit_code'] == 181
                assert lines == ['ready mismatch 1 0'], lines
            result.update(reference=proof, reference_header_sha256=digest(header.encode()),
                          driver_sha256=digest(driver.read_bytes()), log=lines,
                          providers=check_providers(out / name))
        return results
    return compare
