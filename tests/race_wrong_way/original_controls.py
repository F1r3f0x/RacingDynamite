"""Generate private original reference instructions and returning native inputs."""
import json,struct
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM,CS_OP_REG
from matching_core import Coff
from windows_tracking import load_target
from table_init.contract import digest
from oracle import Oracle,RVA,SIZE,SHA,BINDINGS,CALLS,bits
PARENT_RVA,PARENT_SIZE,PARENT_SHA=0x172b0,2664,'cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2'
SCALAR_RVA,SCALAR_SIZE,SCALAR_SHA=0x46390,113,'ed8a35d7e7a37ebc74cb672c06c30d71549ced0825e3e1f7721c2c9d21a8b578'
def caller_boundary(raw):
    code,refs=Coff(raw).function('_Game_StateDispatcher');md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;ins=list(md.disasm(code,0))
    assert sum(i.size for i in ins)==len(code)
    off,=[off for off,n,k in refs if (n,k)==('_Race_UpdateWrongWayWarning',20)]
    j,=[j for j,i in enumerate(ins) if i.address==off-1]
    assert ins[j].mnemonic=='call' and code[off+4:off+7]==bytes.fromhex('83c40c')
    reloc={off:(n,k) for off,n,k in refs};choices=[]
    for n in range(3,min(13,j+1)):
        regs={};pushes=[];sp=0;window=ins[j-n:j];valid=True
        def value(i,op):
            if op.type==CS_OP_REG:return regs.get(i.reg_name(op.reg))
            if op.type!=CS_OP_MEM or op.size!=4:return None
            if i.reg_name(op.mem.base)=='esp' and not op.mem.index:return ('stack',op.mem.disp+sp)
            if not op.mem.base and not op.mem.index and reloc.get(i.address+i.disp_offset)==('_g_ActiveVehicleIndex',6):return ('index',)
            return None
        for i in window:
            if i.mnemonic=='mov' and i.operands[0].type==CS_OP_REG and i.reg_name(i.operands[0].reg) in ('eax','ecx','edx'):
                v=value(i,i.operands[1]);regs[i.reg_name(i.operands[0].reg)]=v
                if v is None:valid=False;break
            elif i.mnemonic=='push':
                v=value(i,i.operands[0]);pushes.append(v);sp-=4
                if v is None:valid=False;break
            else:valid=False;break
        if valid and len(pushes)==3 and pushes[2]==('index',) and pushes[0][0]==pushes[1][0]=='stack' and pushes[0][1]==pushes[1][1]+4:
            lo,hi=pushes[1][1],pushes[0][1]
            assert lo>=4 and lo%4==0 and hi<=256 and sp==-12
            choices.append(dict(entry=window[0].address,operand=off,continuation=off+7,low_offset=lo,high_offset=hi,
                frame_bytes=max(32,(hi+15)//16*16),window=[dict(offset=i.address,bytes=i.bytes.hex(),operation=i.mnemonic,operands=i.op_str) for i in window+[ins[j],ins[j+1]]]))
            break
    assert len(choices)==1,'Need a reviewed semantic argument span for the actual caller'
    return choices[0]
def native_inputs(root):
    qdefaults=dict(track=bits(1.5707963267949),reverse=bits(1.5707963267949),heading=bits(3),delta=bits(1))
    def practical(v):
        mag=v&0x7fffffffffffffff
        return bool(mag&0xfffffffffffff) if mag>>52==0x7ff else mag<=bits(1000)
    selected=[];excluded=[];seen=set()
    for c in Oracle(root).base_cases()+[dict(heading=bits(0),timer=1,delta=bits(2))]:
        q={k:c.get(k,v) for k,v in qdefaults.items()};q.update(timer=c.get('timer',10)&0xffffffff,segment=c.get('segment',0)&0xffffffff)
        if not all(practical(q[k]) for k in ('track','reverse','heading')):excluded.append(c);continue
        key=json.dumps(q,sort_keys=True)
        if key not in seen:seen.add(key);selected.append(q)
    assert any(c['heading']==bits(0) and c['timer']==0xffffffff and c['delta']==0x7ff0000000000043 for c in selected)
    assert any(c['heading']==bits(0) and c['timer']==0 and c['delta']==1 for c in selected)
    return selected,excluded
def render(root,caller_raw):
    target,raw=load_target(root);assert digest(raw)==target['sha256'].lower();p=pefile.PE(data=raw);code=p.get_data(RVA,SIZE);assert digest(code)==SHA
    md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;ins=list(md.disasm(code,0x400000+RVA));assert sum(i.size for i in ins)==SIZE
    refs=[];calls=[]
    for i in ins:
        if i.mnemonic=='call':
            assert i.operands[0].type==CS_OP_IMM and i.operands[0].imm in CALLS.values() and i.imm_size==4
            name,=[n for n,at in CALLS.items() if at==i.operands[0].imm];refs.append((i.address-(0x400000+RVA)+i.imm_offset,name,0,20));calls.append(i.operands[0].imm)
        elif i.group(1):assert 0x400000+RVA<=i.operands[0].imm<0x400000+RVA+SIZE
        for op in i.operands:
            if op.type!=CS_OP_MEM or not i.disp_size:continue
            a=op.mem.disp&0xffffffff
            if not 0x400000<=a<0x400000+p.OPTIONAL_HEADER.SizeOfImage:continue
            names=[(n,at) for n,at in BINDINGS.items() if a==at or n=='_g_raceWrongWayAngles' and at<=a<at+32]
            assert len(names)==1 and i.disp_size==4
            name,at=names[0];off=i.address-(0x400000+RVA)+i.disp_offset;assert struct.unpack_from('<I',code,off)[0]==a;refs.append((off,name,a-at,6))
    assert calls==[CALLS['_Math_WrapRange']]*2+[CALLS['__ftol']]*2
    assert {n for _,n,_,k in refs if k==6}==set(BINDINGS)
    parent=p.get_data(PARENT_RVA,PARENT_SIZE);assert digest(parent)==PARENT_SHA
    parent_ins=list(md.disasm(parent,0x400000+PARENT_RVA));assert sum(i.size for i in parent_ins)==PARENT_SIZE
    assert [i.address for i in parent_ins if i.mnemonic=='call' and i.operands[0].type==CS_OP_IMM and i.operands[0].imm==0x400000+RVA]==[0x41779d]
    boundary=caller_boundary(caller_raw);cases,excluded=native_inputs(root);angles=p.get_data(0x7a888,32)
    lines=['/* Authenticated original, private fixture only; never production. */',
        'static const unsigned char original_function[] = {'+','.join(map(str,code))+'};',
        'static const ReferenceOperand operands[] = {'+','.join('{'+str(off)+',(const void *)&'+n[1:]+','+str(delta)+','+str(k)+'}' for off,n,delta,k in refs)+'};',
        'static const unsigned char original_angles[] = {'+','.join(map(str,angles))+'};',
        'static const Boundary boundary = {'+','.join(str(boundary[k]) for k in ('entry','operand','continuation'))+'};',
        '#define WRONGWAY_FRAME_BYTES '+str(boundary['frame_bytes']),
        '#define WRONGWAY_FRAME_WORDS '+str(boundary['frame_bytes']//4),
        '#define WRONGWAY_DELTA_LOW_WORD '+str((boundary['low_offset']-4)//4),
        '#define WRONGWAY_DELTA_HIGH_WORD '+str((boundary['high_offset']-4)//4),
        'static const WrongWayInput wrongway_inputs[] = {']
    for c in cases:lines.append('{'+','.join('{0x%08xu,0x%08xu}'%(c[k]&0xffffffff,c[k]>>32) for k in ('track','reverse','heading','delta'))+',0x%08xu,0x%08xu},'%(c['timer'],c['segment']))
    lines+=['};','#define WRONGWAY_OVERSHOOT_BASE '+str(next(i for i,c in enumerate(cases) if c['heading']==bits(0) and c['timer']==1 and c['delta']==bits(2))),'#define WRONGWAY_BASE_CASES '+str(len(cases)),'#define WRONGWAY_TOTAL_CASES (WRONGWAY_BASE_CASES*3*4*2*5)','']
    return '\n'.join(lines),dict(original=target['sha256'].lower(),function=dict(rva=RVA,bytes=SIZE,sha256=SHA,operands=refs),parent=dict(rva=PARENT_RVA,bytes=PARENT_SIZE,sha256=PARENT_SHA,call=0x41779d),boundary=boundary,
        base_cases=len(cases),total_cases=len(cases)*120,inputs_sha256=digest(json.dumps(cases,sort_keys=True,separators=(',',':')).encode()),excluded_angles=excluded,
        limits='Native angle magnitudes up to1000 and NaNs; long/possibly nonreturning finite/infinite angle normalization stays in separately bounded differential cases. Delta exceptional/huge/subnormal values remain included. Empty/two-value FP stacks, threePC/fourRC/fiveindices.')
