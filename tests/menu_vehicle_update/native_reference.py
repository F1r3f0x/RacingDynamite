"""Derive an independently relocated complete original preview body; """
import itertools,json,struct
from pathlib import Path
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM,CS_GRP_JUMP
import pefile
from windows_tracking import load_target
from table_init.contract import digest

def render(root):
    target,raw=load_target(root);pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image()
    root=Path(root);spec={'selection': {'rva': 68048, 'owner': 'decomp/src/menu.c', 'symbol': 'Menu_UpdateVehiclePreview', 'bytes': 287, 'sha256': '25e0002c6867cbfe9a11e027cb2d6a8dc0c1117587078042304b8e66ef7467b2'}, 'callers': [{'rva': 11264, 'symbol': 'Menu_Tick', 'bytes': 3307, 'sha256': 'c29db725ca57cfbf02a44801ac7313c6af0b9dec036b8b966a583f0520f9115e', 'calls': [4208475, 4208554]}]}
    entry=0x4109d0;code=pe.get_data(entry-0x400000,287)
    assert digest(code)==spec['selection']['sha256']
    cfg=json.loads((root/'decomp/matching.json').read_bytes())['global_symbols']
    public={n:(cfg[n]['va'],size) for n,size in (('_g_menuPageRuntime',0x372),('_g_menuVehiclePreviewStepFraction',8),('_g_viewDistance',4),('_g_menuVehiclePreviewFirstFrame',4))}
    calls={'_Menu_GetVehiclePreviewDeltaTime':0x4115b0,'__ftol':0x46950c,'_Menu_ProcessControls':0x410d80,'_Menu_PollAudio':0x411630,'_Menu_SaveVehiclePreviewState':0x411520}
    md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code,entry));assert sum(i.size for i in seq)==287
    operands=[];indirect=[]
    for i in seq:
        if i.mnemonic=='call':
            if i.operands[0].type==CS_OP_IMM:
                name,=[n for n,a in calls.items() if a==i.operands[0].imm]
                assert i.imm_size==4;operands.append((i.address-entry+i.imm_offset,name,0,20))
            else:indirect.append(dict(va=i.address,bytes=i.bytes.hex(),text=i.op_str))
        elif i.group(CS_GRP_JUMP):assert i.operands[0].type==CS_OP_IMM and entry<=i.operands[0].imm<entry+len(code)
        for op in i.operands:
            if op.type!=CS_OP_MEM:continue
            address=op.mem.disp&0xffffffff
            if not 0x400000<=address<0x400000+pe.OPTIONAL_HEADER.SizeOfImage:continue
            name,start=next((n,a) for n,(a,size) in public.items() if a<=address<a+size)
            at=i.address-entry+i.disp_offset;assert i.disp_size==4 and struct.unpack_from('<I',code,at)[0]==address
            operands.append((at,name,address-start,6))
    assert len(operands)==len({p[0] for p in operands}) and len(indirect)==1 and indirect[0]['text']=='esi'
    caller=spec['callers'][0];assert caller['symbol']=='Menu_Tick' and caller['bytes']==3307
    assert digest(pe.get_data(caller['rva'],caller['bytes']))==caller['sha256']
    for at in caller['calls']:
        op,disp=struct.unpack('<Bi',pe.get_data(at-0x400000,5));assert op==0xe8 and at+5+disp==entry
    first_call=caller['calls'][0];continuation=list(md.disasm(pe.get_data(first_call-0x400000,64),first_call))
    assert continuation[0].mnemonic=='call' and continuation[1].mnemonic=='cmp' and continuation[1].op_str=='eax, -1'
    assert continuation[2].mnemonic=='jne' and continuation[2].operands[0].type==CS_OP_IMM
    assert [(i.mnemonic,i.op_str) for i in continuation[3:5]]==[('push','6'),('push','0')]
    assert continuation[5].mnemonic=='call' and continuation[5].operands[0].imm==0x4045b0
    assert continuation[6].mnemonic=='add' and continuation[6].op_str=='esp, 8'
    consumer=dict(first_call_va=first_call,comparison=continuation[1].bytes.hex(),normal_cut_va=continuation[2].operands[0].imm,exit_helper_va=0x4045b0,exit_cut_va=continuation[7].address,scope='Actual CMP/JNE consumes -1,then Menu_SetViewDistanceA(0,6) publishes view distance800/transition0.01. Cut before Tick epilogue/normal page routing;secondCALL immediate boundary separate.')
    inputs=[dict(dt=dt,distance=d,first=f,callback=c,exit=x,span=s) for dt,d,f,c,x,s in itertools.product((-.5,.75,2.5),(0,25,50),(0,1),(0,2),(0,1),(0,1))]
    inputs += [dict(dt=dt,distance=50,first=1,callback=1,exit=0,span=s) for dt,s in itertools.product((0.,1.,12.),(0,1))]
    header='static const unsigned char original_function[] = {'+','.join(map(str,code))+'};\n'
    header+='static const ReferenceOperand operands[] = {'+','.join('{'+str(at)+',(const void *)&'+n[1:]+','+str(add)+','+str(kind)+'}' for at,n,add,kind in operands)+'};\n'
    header+='typedef struct PreviewInput {double dt;int32_t distance;uint32_t first,callback,exit,span;} PreviewInput;\nstatic const PreviewInput inputs[]={\n'
    header+=''.join('{'+str(c['dt'])+','+str(c['distance'])+','+','.join(str(c[k]) for k in ('first','callback','exit','span'))+'},\n' for c in inputs)+'};\n'
    header+='#define PREVIEW_BASE_CASES '+str(len(inputs))+'\n#define PREVIEW_TOTAL_CASES (PREVIEW_BASE_CASES*24)\n'
    record=dict(original_sha256=target['sha256'].lower(),rva=0x109d0,bytes=287,sha256=digest(code),operands=operands,indirect_calls=indirect,caller=caller,return_consumer=consumer,base_cases=len(inputs),total_cases=len(inputs)*24,inputs_sha256=digest(json.dumps(inputs,sort_keys=True,separators=(',',':')).encode()),scope='Both actual Tick CALLs,first actual -1 comparison/branch and real transition setter;earlier routing,Tickepilogue andnormalpagecontinuation excluded. Real clock delta/save/audio poll/control helpers,empty control flags,synthetic frame callback. Original/repeated-original/C and scoped mutation are exercised by the reviewed native fixture. No native malformed/NaN/unbounded inputs,wholegame or fidelity claim.')
    return header,record
