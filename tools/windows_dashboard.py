"""Offline dashboard and conservative basic-block views of authenticated x86 ranges.

Linear disassembly is an inspection aid, not a claim of recovered semantic CFG.
Indirect transfers, undecodable bytes and targets outside recorded ranges stay explicit.
"""
import json
from pathlib import Path
from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_GRP_JUMP, CS_GRP_RET, CS_GRP_IRET
from capstone.x86 import X86_OP_IMM


def control_flow(raw, sections, function, image_base):
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    instructions, starts, notes = {}, set(), []
    for extent in function['code_ranges']:
        start, size = extent['rva'], extent['byte_size']
        section = next((s for s in sections if s['rva'] <= start and start + size <= s['rva'] +
                        min(s['raw_size'], s['virtual_size'])), None)
        if section is None:
            notes.append(f'Range {start:#x}+{size} is not file-backed code.')
            continue
        if not section['executable']:
            notes.append(f'Range {start:#x} is recorded code in a non-executable PE section; decoding is an inspection aid.')
        offset = section['raw_offset'] + start - section['rva']
        decoded = list(decoder.disasm(raw[offset:offset + size], image_base + start))
        if sum(i.size for i in decoded) != size:
            notes.append(f'Linear decoding stopped before the end of range {start:#x}.')
        if decoded:
            starts.add(start)
        for ins in decoded:
            rva = ins.address - image_base
            jump = ins.group(CS_GRP_JUMP)
            stop = ins.group(CS_GRP_RET) or ins.group(CS_GRP_IRET) or ins.mnemonic in ('int3', 'hlt', 'ud2')
            target = (ins.operands[0].imm - image_base if jump and ins.operands and
                      ins.operands[0].type == X86_OP_IMM else None)
            instructions[rva] = dict(rva=rva, size=ins.size,
                text=(ins.mnemonic + ' ' + ins.op_str).strip(), jump=jump,
                conditional=jump and ins.mnemonic not in ('jmp', 'ljmp'),
                stop=stop, target=target)
            if jump or stop:
                starts.add(rva + ins.size)
            if target is not None:
                starts.add(target)
    if function['rva'] in instructions:
        starts.add(function['rva'])
    blocks, current = [], None
    for rva, ins in sorted(instructions.items()):
        if current is None or rva in starts or rva != current['end']:
            current = dict(rva=rva, end=rva, instructions=[], edges=[])
            blocks.append(current)
        current['instructions'].append(dict(rva=rva, text=ins['text']))
        current['end'] = rva + ins['size']
    block_starts = {b['rva'] for b in blocks}
    for block in blocks:
        last = instructions[block['instructions'][-1]['rva']]
        if last['jump']:
            target = last['target']
            block['edges'].append(dict(target=target,
                label='taken' if last['conditional'] else 'jump',
                external=target not in block_starts))
        if not last['stop'] and (not last['jump'] or last['conditional']):
            end = block['end']
            block['edges'].append(dict(target=end,
                label='not taken' if last['conditional'] else 'next', external=end not in block_starts))
    if not function['code_ranges']:
        notes.append('No authenticated code extent is recorded for this function.')
    return dict(blocks=blocks, notes=notes)


def render_dashboard(data, raw, sections):
    base = int(data['target']['image_base'], 16)
    functions = [dict(rva=f['rva'], name=f['symbol_name'],
        source=f.get('source_path') or 'Unassigned', stage=f['analysis_stage'],
        classification=f.get('classification') or 'unknown', size=f['byte_size'],
        implementation=f.get('implementation', dict(form='unknown', label='Unknown source form')),
        matching=f['matching'], graph=control_flow(raw, sections, f, base))
        for f in data['functions']]
    payload = dict(snapshot=data['snapshot_id'], summary=data['summary'],
                   scope=data['scope'], functions=functions)
    # Script data cannot terminate its element, including with hostile symbol names.
    serialized = json.dumps(payload, ensure_ascii=True, separators=(',', ':')).replace('<', '\\u003c').replace('>', '\\u003e').replace('&', '\\u0026')
    return Path(__file__).with_name('dashboard_template.html').read_text(encoding='utf-8').replace('/*DASHBOARD_DATA*/', serialized)
