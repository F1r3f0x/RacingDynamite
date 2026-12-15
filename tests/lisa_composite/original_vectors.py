"""Regenerate sparse original byte results for aligned native RAM controls."""
from itertools import product
from pathlib import Path
from oracle import Oracle, RAM, AMOUNT, FRAME, LEFT, PACKET, TEXTURE, LOOKUP

def native_cases():
    cases=[dict(widths=[w],frame=FRAME+a) for w,a in product(range(-2,34),range(4))]
    cases.extend(dict(widths=[w],frame=f) for w,f in product((1,2,3,4,7,8,13,31),
        (TEXTURE+0x1220,PACKET+24,LEFT,LOOKUP+0x1220)))
    cases.extend(dict(widths=[0,1,4,13,7,31],stride=s,step=t,column=c) for s,t,c in
        product((0,128,-128),(0,0xffffffff,0x80000000),(0,255)))
    cases.extend(dict(count=n) for n in (0,0xffffffff,0x80000000,0x80000001,65537))
    return cases

def generate(root):
    oracle=Oracle(root); records=[]; patches=[]
    for case in native_cases():
        result=oracle.capture(None,case,raw=True)
        assert result['final']['returned'] and not result['final']['faults'],case
        before,after=result['initial'],result['memory']
        first=len(patches)
        patches.extend((i+24,v) for i,(u,v) in enumerate(zip(before,after)) if u!=v)
        output=list(result['final']['outputs']); mask=0
        for i in (0,1,2,4):
            if RAM<=output[i]<RAM+AMOUNT:
                output[i]-=RAM;mask|=1<<i
        widths=case.get('widths',[13]);assert len(widths)<=6
        records.append([case.get('left',LEFT)-RAM,case.get('packet',PACKET)-RAM,
            case.get('frame',FRAME)-RAM,case.get('count',len(widths))&0xffffffff,
            case.get('step',0x7fff8123),case.get('column',93),case.get('stride',128)&0xffffffff,
            case.get('page',TEXTURE)-RAM,case.get('lookup',LOOKUP)-RAM,case.get('left_x',3)&0xffffffff,
            len(widths),widths+[0]*(6-len(widths)),first,len(patches)-first,mask,output])
    return records,patches

def header(data):
    records,patches=data
    s='/* Authenticated original bytes and six-field outputs; pointer masks use RAM byte offsets. */\n'
    s+='typedef struct SpanBytePatch { uint32_t offset; unsigned char value; } SpanBytePatch;\n'
    s+='typedef struct SpanNativeCase {\n    uint32_t left,packet,frame,count,step,column,stride,page,lookup,left_x,rows;\n    int32_t widths[6];\n    uint32_t first_patch,patches,pointer_mask,outputs[6];\n} SpanNativeCase;\n'
    s+='static const SpanBytePatch span_patches[%d] = {\n'%len(patches)
    s+=',\n'.join('    {%du,%du}'%p for p in patches)+'\n};\n'
    def cvalue(v):
        if isinstance(v,list):return '{'+','.join(cvalue(x) for x in v)+'}'
        return '0x%08xu'%(v&0xffffffff)
    s+='static const SpanNativeCase span_cases[%d] = {\n'%len(records)
    s+=',\n'.join('    '+cvalue(r) for r in records)+'\n};\n'
    return s

def verify(root):
    data=generate(root)
    assert Path(__file__).with_name('expected_vectors.h').read_text()==header(data)
    return data
