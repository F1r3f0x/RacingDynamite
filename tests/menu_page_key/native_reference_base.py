"""Independent full page-key reference with its original internal dispatch table."""
import json,struct
from pathlib import Path
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM,CS_GRP_JUMP
import pefile
from windows_tracking import load_target
from oracle import PUBLIC,CALLS
from table_init.contract import digest

def render(root):
    root=Path(root);target,raw=load_target(root);pe=pefile.PE(data=raw)
    spec={'selection': {'rva': 38416, 'owner': 'decomp/src/menu.c', 'symbol': 'Menu_ProcessPageKey', 'bytes': 2272, 'sha256': 'd2d56667a955489bcc07b6228f61c2a86a0ef9c8aa749c205c381516c969f6a2'}, 'original_entry_pointer_words': [4724268, 4724292, 4724316, 4724340, 4724364, 4724388, 4724412, 4724436, 4724460, 4724484, 4724508, 4724532, 4724556, 4724580, 4724604, 4724628, 4724652, 4724676, 4724700, 4724724, 4724748, 4724772, 4724796, 4724820, 4724844, 4736428, 4736452, 4736476, 4736500, 4736524, 4736548, 4736572, 4736596, 4736620, 4736644, 4736668, 4736692, 4736716, 4736740, 4736764, 4736788, 4736812, 4736836, 4736860, 4736884, 4736908, 4736932, 4736956, 4736980, 4748564, 4748588, 4748612, 4748636, 4748660, 4748684, 4748708, 4748732, 4748756, 4748780, 4748804, 4748828, 4748852, 4748876, 4748900, 4748924, 4748948, 4748972, 4748996, 4749020, 4749044, 4749068, 4749092, 4749116, 4760700, 4760724, 4760748, 4760772, 4760796, 4760820, 4760844, 4760868, 4760892, 4760916, 4760940, 4760964, 4760988, 4761012, 4761036, 4761060, 4761084, 4761108, 4761132, 4761156, 4761180, 4761204, 4761228, 4761252, 4772836, 4772860, 4772884, 4772908, 4772932, 4772956, 4772980, 4773004, 4773028, 4773052, 4773076, 4773100, 4773124, 4773148, 4773172, 4773196, 4773220, 4773244, 4773268, 4773292, 4773316, 4773340, 4773364, 4773388, 4784972, 4784996, 4785020, 4785044, 4785068, 4785092, 4785116, 4785140, 4785164, 4785188, 4785212, 4785236, 4785260, 4785284, 4785308, 4785332, 4785356, 4785380, 4785404, 4785428, 4785452, 4785476, 4785500, 4785524]}
    entry=0x409610;code=pe.get_data(0x9610,2272);assert digest(code)==spec['selection']['sha256']
    cfg=json.loads((root/'decomp/matching.json').read_bytes())['global_symbols']
    sizes={'_g_SystemFonts':32,'_g_menuCarNetworkState':64,'_g_menuCdpFileBuffers':24,'_g_menuCdpStream':34,'_g_menuItemPointers':100,'_g_menuLocalizedPages':624,'_g_menuPageKeyDelayLimit':8,'_g_menuPageKeyTimers':16,'_g_menuPageRuntime':0x372,'_g_menuPersistentSettings':1431,'_g_menuStartupTables':64,'_g_menuTextResources':1200,'_g_menuTimer560':8,'_g_menuTimer598':8,'_g_menuTimer5a8':8,'_g_menuTimer850':8}
    public={n:(address,sizes.get(n,4)) for n,address in PUBLIC.items()}
    delay=0x4791a8;section=pe.get_section_by_rva(delay-0x400000)
    assert section and not section.Characteristics&0x80000000 and pe.get_data(delay-0x400000,8)==struct.pack('<d',200.)
    public['_g_menuPageKeyDelayLimit']=(delay,8)
    # Packed stream: five pointers,five 16-bit fields and one int32 is 34 bytes;
    # use the verified field layout, not an enclosing adjacent-state span.
    calls=CALLS
    md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code[:2246],entry));assert sum(i.size for i in seq)==2246
    operands=[];jumps=[]
    for i in seq:
        if i.mnemonic=='call':
            assert i.operands[0].type==CS_OP_IMM and i.imm_size==4
            name,=[n for n,a in calls.items() if a==i.operands[0].imm]
            operands.append((i.address-entry+i.imm_offset,name,0,20))
        elif i.group(CS_GRP_JUMP):
            if i.operands[0].type==CS_OP_IMM:assert entry<=i.operands[0].imm<entry+2246
            else:jumps.append(dict(va=i.address,text=i.op_str,bytes=i.bytes.hex()))
        for op in i.operands:
            if op.type==CS_OP_MEM:a=op.mem.disp&0xffffffff;off=i.disp_offset;width=i.disp_size
            elif op.type==CS_OP_IMM and not i.group(CS_GRP_JUMP) and i.mnemonic!='call':a=op.imm&0xffffffff;off=i.imm_offset;width=i.imm_size
            else:continue
            if not 0x400000<=a<0x400000+pe.OPTIONAL_HEADER.SizeOfImage:continue
            at=i.address-entry+off;assert width==4 and struct.unpack_from('<I',code,at)[0]==a
            if entry<=a<entry+2272:
                assert a==entry+2248;operands.append((at,None,a-entry,7));continue
            matches=[(n,start) for n,(start,size) in public.items() if start<=a<start+size]
            assert len(matches)==1,(hex(i.address),hex(a),matches)
            n,start=matches[0];operands.append((at,n,a-start,6))
    table=struct.unpack_from('<6I',code,2248)
    assert len(jumps)==1 and all(entry<=a<entry+2246 for a in table)
    for i,a in enumerate(table):operands.append((2248+i*4,None,a-entry,7))
    assert len(operands)==len({p[0] for p in operands})
    header='static const unsigned char original_function[] = {'+','.join(map(str,code))+'};\n'
    header+='static const ReferenceOperand operands[] = {'+','.join('{'+str(at)+','+('0' if n is None else '(const void *)&'+n[1:])+','+str(add)+','+str(kind)+'}' for at,n,add,kind in operands)+'};\n'
    record=dict(original_sha256=target['sha256'].lower(),rva=0x9610,bytes=2272,sha256=digest(code),instruction_bytes=2246,alignment=code[2246:2248].hex(),table_offset=2248,table=table,table_jump=jumps,operands=operands,original_configuration_pointer_words=spec['original_entry_pointer_words'],provisional_data=dict(symbol='_g_menuPageKeyDelayLimit',va=delay,bytes=8,value=200.,source_status='Typed readonly production cell;native checker verifies its actual linked initializer/protection. The original signed-delay FP comparison and flags are retained.'),scope='Independent full original reference. Complete original body,internal dispatch operand and six target words. Resolve same native child/global providers after review;The native fixture executes original/repeated-original/C and its mutation;this derivation alone is not acceptance.')
    return header,record
