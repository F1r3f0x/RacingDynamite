"""Authenticate original instructions, actual caller spans and native inputs."""
import json,struct
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_MEM,CS_OP_IMM
from matching_core import Coff
from oracle import Oracle,BASE
from table_init.contract import digest

def boundary(raw,rva):
    symbol='_sub_00414E40' if rva==0x15ee0 else '_sub_004134E0'
    coff=Coff(raw);code,refs=coff.function(symbol)
    name='_Menu_ComputeTrackCentroid' if rva==0x15ee0 else '_Menu_FindTrackSplineNode'
    off=min(o for o,n,k in refs if (n,k)==(name,20))
    assert code[off-1]==0xe8
    if rva==0x15ee0:entry,continuation=off-1,off+4
    else:
        assert code[off-11:off-1]==bytes.fromhex('6a01575183c30483c502')
        assert code[off+4:off+7]==bytes.fromhex('83c40c')
        entry,continuation=off-11,off+7
    return dict(symbol=symbol,entry=entry,operand=off,continuation=continuation,
        bytes=code[entry:continuation].hex(),full_extent=len(code),full_sha256=digest(code))

def render(root,caller_raw,rva):
    o=Oracle(root,rva);code=o.image[rva:rva+o.spec['bytes']]
    md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;ins=list(md.disasm(code,BASE+rva))
    assert sum(i.size for i in ins)==len(code)
    operands=[]
    for i in ins:
        assert i.mnemonic!='call'
        if i.group(1):assert i.operands[0].type==CS_OP_IMM and BASE+rva<=i.operands[0].imm<BASE+rva+len(code)
        for op in i.operands:
            if op.type==CS_OP_MEM:
                a=op.mem.disp&0xffffffff;off=i.disp_offset;size=i.disp_size
            elif op.type==CS_OP_IMM and not i.group(1):
                a=op.imm&0xffffffff;off=i.imm_offset;size=i.imm_size
            else:continue
            if not BASE<=a<BASE+o.size:continue
            assert size==4 and a in o.bindings.values()
            n,=[n for n,v in o.bindings.items() if v==a]
            at=i.address-(BASE+rva)+off;assert struct.unpack_from('<I',code,at)[0]==a
            operands.append((at,n))
    assert {n for _,n in operands}==set(o.bindings)
    parent_rva,parent_size,parent_sha,call_sites=(0x14e40,4164,'d2c902619b869e37c28ee4b77977ff14f4d1fee6a13d4261d1651f169576747f',[0x4151a6,0x415311,0x4157f4]) if rva==0x15ee0 else (0x134e0,5749,'9cf8ff7e6c23da7206e3013f8b66dbc0e977186cbd335fe9e7cf941d56f40b5e',[0x4137b2])
    parent=o.image[parent_rva:parent_rva+parent_size];assert digest(parent)==parent_sha
    extent=parent_size-16 if rva==0x15ee0 else parent_size
    pi=list(md.disasm(parent[:extent],BASE+parent_rva));assert sum(i.size for i in pi)==extent
    assert [i.address for i in pi if i.mnemonic=='call' and i.operands[0].type==CS_OP_IMM and i.operands[0].imm==BASE+rva]==call_sites
    table=None
    if rva==0x15ee0:
        values=struct.unpack('<4I',parent[extent:]);assert values==(0x414ec7,0x414eef,0x414f09,0x414f09)
        assert all(v in {i.address for i in pi} for v in values)
        dispatch=[i.address for i in pi if i.mnemonic=='jmp' and any(op.type==CS_OP_MEM and op.mem.disp==BASE+parent_rva+extent and op.mem.scale==4 for op in i.operands)]
        assert len(dispatch)==1;table=dict(offset=extent,bytes=16,targets=values,dispatch=dispatch[0])
    b=boundary(caller_raw,rva)
    cases=[];excluded=[]
    for i,c in enumerate(o.cases()):
        if c.get('mode') or c.get('depth',0) or c.get('sticky',0) or any(k.endswith('_root') or k=='model' for k in c):excluded.append(i);continue
        if rva==0x160b0 and (c['args'][2]!=1 or c.get('count',4)<=0 or c.get('count',4)>240):excluded.append(i);continue
        result=o.capture(None,c)
        if result['final']['outcome']!='returned':excluded.append(i);continue
        if rva==0x15ee0:
            n=c.get('vertices',6)
            if n>180:excluded.append(i);continue
            triangles=c.get('triangles',[(0,0,1,2),(0,2,3,4)])
            ts=[]
            for t in triangles:ts.extend([*t,*([0x66666666]*7)])
            coords=[]
            for j in range(max(n,0)):
                xy=c.get('coords',[]);x,z=xy[j%len(xy)] if xy else (j*13-20,j*-19+15)
                coords.extend([x,0xfedcba98,z])
            wx,wz=c.get('world',(17,-29))
            cases.append(dict(vertices=n,triangle_count=c.get('triangle_count',len(triangles)),world=[wx,0x5511,wz],triangles=ts,coords=coords))
        else:
            cases.append(dict(args=c['args'],count=c.get('count',4),track=c.get('track',1),missing=c.get('missing',[]),flags=c.get('flags',[])))
    # Preserve repeat cases from differing branch setup: the input digest is canonical.
    def nums(vals):return ','.join('0x%08xu'%(v&0xffffffff) for v in vals) or '0'
    lines=['/* Private authenticated original/control inputs; never production. */',
        '#define SPLINE_CENTROID '+str(int(rva==0x15ee0)),
        'static const unsigned char original_function[] = {'+nums(code)+'};',
        'static const ReferenceOperand operands[] = {'+','.join('{'+str(off)+',(const void *)&'+n[1:]+'}' for off,n in operands)+'};',
        'static const Boundary boundary = {'+','.join(str(b[k]) for k in ('entry','operand','continuation'))+'};',
        '#define SPLINE_CALLER '+b['symbol'][1:]]
    if rva==0x15ee0:
        lines += ['typedef struct NativeInput {int32_t vertices,triangle_count;uint32_t world[3],triangles[825],coords[540];} NativeInput;','static const NativeInput inputs[] = {']
        for c in cases:lines.append('{'+nums([c['vertices'],c['triangle_count']])+',{'+nums(c['world'])+'},{'+nums(c['triangles'])+'},{'+nums(c['coords'])+'}},')
    else:
        lines += ['typedef struct NativeInput {uint32_t args[3],count,track,nmissing,nflags;int32_t missing[8][2];uint32_t flags[8][3];} NativeInput;','static const NativeInput inputs[] = {']
        for c in cases:
            missing=','.join('{'+nums(v)+'}' for v in c['missing']) or '{0,0}'
            flags=','.join('{'+nums(v)+'}' for v in c['flags']) or '{0,0,0}'
            lines.append('{{'+nums(c['args'])+'},'+nums([c['count'],c['track'],len(c['missing']),len(c['flags'])])+',{'+missing+'},{'+flags+'}},')
    lines += ['};','#define SPLINE_BASE_CASES '+str(len(cases)),'#define SPLINE_TOTAL_CASES (SPLINE_BASE_CASES*3*4*2)','']
    return '\n'.join(lines),dict(rva=rva,original=o.target['sha256'].lower(),function_sha256=o.spec['sha256'],function_bytes=len(code),operands=operands,original_parent=dict(rva=parent_rva,bytes=parent_size,sha256=parent_sha,calls=call_sites,inline_table=table),boundary=b,base_cases=len(cases),total_cases=len(cases)*24,inputs_sha256=digest(json.dumps(cases,sort_keys=True,separators=(',',':')).encode()),excluded_case_indices=excluded,
        limits='Native normally returning supplied records only, one actual game caller span. Separate model covers bad roots, faults, root/cursor injection, both step directions and bounded loops. Whole parent routing/other calls/continuation and all game assets excluded.')
