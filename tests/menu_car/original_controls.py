"""Authenticated original reference and native inputs, with measured caller spans."""
import json,struct
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM
from matching_core import Coff
from table_init.contract import digest
BASE,RVA,SIZE=0x400000,0xc5a0,370
SHA='b01a86f592280414a196c8b82ae98eb8a7cf6fd48a402f9dab906de38867861e'
PARENT_RVA,PARENT_SIZE,PARENT_SHA=0x9fb0,6127,'0d09bece523009cde67c9e57367a23a615430b0853e7f2cba72b64715402934f'
ORIGINAL_CALLS=[0x40abd3,0x40ac22,0x40ac86,0x40ad6a,0x40add2,0x40ae1a,0x40aec7,0x40af00,0x40af39]
CALLS={'__ftol':0x46950c,'_Lisa_UpdateObjectSpatialGrid':0x446f30,'_Lisa_RenderScene':0x4466d0,'_Menu_ExecuteRasterCommands':0x40c720}
def boundary(raw):
    code,refs=Coff(raw).function('_Menu_DrawPageFrame')
    offsets=sorted(o for o,n,k in refs if (n,k)==('_Menu_DrawCarModel',20));assert offsets
    assert all(code[o-1]==0xe8 for o in offsets)
    eligible=[o for o in offsets if code[o+4:o+7]==bytes.fromhex('83c418')];assert eligible
    off=eligible[0]
    return dict(entry=off-1,operand=off,continuation=off+7,caller_bytes=len(code),call_operands=offsets,executed_bytes=code[off-1:off+7].hex(),scope='Actual game caller CALL and24-byte cleanup. Guarded argument/return frame supplies six raw words; earlier argument construction/routing and later continuation excluded. Caller remains hybrid/open.')
def render(root):
    from oracle import Oracle
    o=Oracle(root);code=o.image[RVA:RVA+SIZE];assert digest(code)==SHA
    md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code,BASE+RVA));assert sum(i.size for i in seq)==SIZE
    parent=o.image[PARENT_RVA:PARENT_RVA+PARENT_SIZE];assert digest(parent)==PARENT_SHA
    pi=list(md.disasm(parent,BASE+PARENT_RVA));assert sum(i.size for i in pi)==PARENT_SIZE
    assert [i.address for i in pi if i.mnemonic=='call' and i.operands[0].type==CS_OP_IMM and i.operands[0].imm==BASE+RVA]==ORIGINAL_CALLS
    extents={'_g_menuRasterContext':32,'_g_menuStartupTables':64,'_g_menuCarCameraCoefficients':24}
    operands=[]
    for i in seq:
        if i.mnemonic=='call':
            assert i.operands[0].type==CS_OP_IMM and i.imm_size==4
            n,=[n for n,a in CALLS.items() if a==i.operands[0].imm]
            operands.append((i.address-(BASE+RVA)+i.imm_offset,n,0,20))
        elif i.group(1):assert i.operands[0].type==CS_OP_IMM and BASE+RVA<=i.operands[0].imm<BASE+RVA+SIZE
        for op in i.operands:
            if op.type==CS_OP_MEM:a=op.mem.disp&0xffffffff;off=i.disp_offset;size=i.disp_size
            elif op.type==CS_OP_IMM and not i.group(1) and i.mnemonic!='call':a=op.imm&0xffffffff;off=i.imm_offset;size=i.imm_size
            else:continue
            if not BASE<=a<BASE+o.size:continue
            names=[(n,v) for n,v in o.bindings.items() if v<=a<v+extents.get(n,4)];assert len(names)==1 and size==4
            n,v=names[0];at=i.address-(BASE+RVA)+off;assert struct.unpack_from('<I',code,at)[0]==a;operands.append((at,n,a-v,6))
    assert {n for _,n,_,k in operands if k==6}==set(o.bindings)
    modes=list(struct.unpack('<6I',o.image[0x7dc30:0x7dc30+24]));inputs=[];excluded=[]
    scenarios=o.scenarios()+[dict(car=i) for i in [102,103,104,106,107,108,109]]
    for i,c in enumerate(scenarios):
        if any(k in c for k in ['mode','placements','camera','models','visible','cw','depth','sticky','result','update_result','scene_result']) or c.get('mode_index',0) not in [0,1,2]:excluded.append(i);continue
        assert o.capture(None,c)['final']['outcome']=='returned'
        mode=c.get('mode_index',0);w,h=c.get('dims',modes[mode*2:mode*2+2]);d=c.get('distance',struct.unpack('<Q',struct.pack('<d',1.01))[0])
        inputs.append(dict(car=c.get('car',100),delta=c.get('delta',15),distance=d,cx=c.get('cx',78),cy=c.get('cy',158),mode=mode,width=w,height=h,angle=c.get('angle',3590),ids=c.get('ids',list(range(100,111)))))
    def nums(vals):return ','.join('0x%08xu'%(n&0xffffffff) for n in vals)
    lines=['/* Authenticated original instructions and raw native inputs; private only. */',
        'static const unsigned char original_function[] = {'+nums(code)+'};',
        'static const ReferenceOperand operands[] = {'+','.join('{'+str(at)+',(const void *)&'+n[1:]+','+str(add)+','+str(k)+'}' for at,n,add,k in operands)+'};',
        'static const unsigned char original_coefficients[] = {'+nums(o.image[0x79288:0x79288+24])+'};',
        'typedef struct CarInput {uint32_t car,delta,distance_lo,distance_hi,cx,cy,mode,width,height,angle,ids[11];} CarInput;',
        'static const CarInput inputs[] = {']
    for c in inputs:lines.append('{'+nums([c['car'],c['delta'],c['distance']&0xffffffff,c['distance']>>32,c['cx'],c['cy'],c['mode'],c['width'],c['height'],c['angle']])+',{'+nums(c['ids'])+'}},')
    lines+=['};','#define CAR_BASE_CASES '+str(len(inputs)),'#define CAR_TOTAL_CASES (CAR_BASE_CASES*3*4*2)','']
    return '\n'.join(lines),dict(original=o.target['sha256'].lower(),function=dict(rva=RVA,bytes=SIZE,sha256=SHA,operands=operands),original_parent=dict(rva=PARENT_RVA,bytes=PARENT_SIZE,sha256=PARENT_SHA,calls=ORIGINAL_CALLS),base_cases=len(inputs),total_cases=len(inputs)*24,inputs_sha256=digest(json.dumps(inputs,sort_keys=True,separators=(',',':')).encode()),excluded_scenarios=excluded,
        limits='Native normally returning real spatial-update, scene and raster-wrapper providers. Scene passes disabled, memory-touch counter0 and empty command list; no rendered pixel verdict. Bad roots, aliases, synthetic provider/root changes and nonstandard modes are separate model coverage. Measured game CALL/cleanup with guarded raw argument frame, not full frame routing or argument construction.')
