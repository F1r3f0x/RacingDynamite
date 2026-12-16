"""Complete original callback and bounded native consumer inputs."""
import importlib.util,itertools,json,struct
from pathlib import Path
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM
import pefile
from windows_tracking import load_target
from table_init.contract import digest

def render(root):
    root=Path(root);path=Path(__file__).with_name('native_reference_base.py')
    spec=importlib.util.spec_from_file_location('key_original_reference',path);module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    header,record=module.render(root)
    _,raw=load_target(root);pe=pefile.PE(data=raw);body=pe.get_data(0x10d80,1940)
    rows=[json.loads(s) for p in(root/'tracking/records/functions').glob('*.jsonl') for s in p.read_text().splitlines()]
    original,=[r for r in rows if r['rva']==0x10d80];assert digest(body)==original['routine_sha256']
    md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(body,0x410d80));sites=[]
    for i,ins in enumerate(seq[:-3]):
        if ins.mnemonic=='call' and ins.operands[0].type!=CS_OP_IMM and seq[i+1].mnemonic=='add' and seq[i+1].op_str=='esp, 8' and seq[i+2].mnemonic=='cmp' and seq[i+2].op_str=='eax, 0x441':
            sites.append(dict(va=ins.address,bytes=ins.bytes.hex(),text=ins.op_str,return_comparison_va=seq[i+2].address,return_branch=seq[i+3].mnemonic))
    assert len(sites)==1 and sites[0]['return_branch']=='je'
    keys=('kind','scan','action','credit_low','credit_high','network_mode','network_count','own','other_count')
    inputs=[]
    def add(kind,scan,action,credit=0.,network_mode=0,network_count=1,own=23,other_count=3):
        low,high=struct.unpack('<II',struct.pack('<d',credit));inputs.append(dict(zip(keys,(kind,scan,action,low,high,network_mode,network_count,own,other_count))))
    for scan,action,credit in itertools.product((0,28,255),(-128,-6,0,3,6,127),(1080.,1080.25,float('inf'))):add(0,scan,action,credit)
    for scan,credit in itertools.product((0,28,255),(-0.,.5,-.5,float('nan'))):add(1,scan,0,credit)
    for scan,action,mode,count in itertools.product((28,255),(-6,6,3),(0,3,4),(-1,0,1)):
        if(action,mode,count)!=(6,3,1):add(2,scan,action,network_mode=mode,network_count=count,own=8)
    for own,other_count,action in itertools.product((13,14),(0,1,3),(0,3,-6)):
        for scan in ((40,42,44) if own==13 else (43,39,41)):add(3,scan,action,own=own,other_count=other_count)
    assert len(inputs)==172
    header+='typedef struct PageInput {uint32_t '+','.join(keys)+';} PageInput;\nstatic const PageInput inputs[]={\n'
    header+=''.join('{'+','.join('0x%08xu'%(c[k]&0xffffffff) for k in keys)+'},\n' for c in inputs)+'};\n'
    header+='#define KEY_BASE_CASES '+str(len(inputs))+'\n#define KEY_TOTAL_CASES (KEY_BASE_CASES*24)\n'
    record.update(caller=dict(rva=0x10d80,bytes=1940,sha256=digest(body),indirect_calls=sites),base_cases=len(inputs),total_cases=len(inputs)*24,inputs_sha256=digest(json.dumps(inputs,sort_keys=True,separators=(',',':')).encode()),native_scope='Complete real production Menu_ProcessControls with its actual page-key callback and 441 comparison. Real consume/save/cheats/matcher/sound/viewdistance children. Empty character ring,audio disabled,boundedcredit/network/duplicate/zeroaction contexts. Two original phases thenC across24maskedFP modes/stacks. Scene,CDP,fileloading,fullmenu/graphics/audio output and malformedexclusion native paths excluded;direct model remains separate.')
    return header,record
