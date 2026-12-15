"""Original selector scalars and the original textured-batch packet protocol."""
from pathlib import Path
from itertools import product
import struct
from oracle import Oracle,HANDLERS

def generate(root):
    oracle=Oracle(root);roles={address:i for i,address in enumerate(HANDLERS.values())};rows=[]
    for depth,expanded,batch,reset in product((0,1,-1,3,4,0x7fffffff,0x80000000),(0,1,-1,0x13131313,0x80000000),(0,1,-1),(0,1,-1)):
        original=oracle.capture(None,dict(depth=depth,expanded=expanded,batch=batch,reset=reset))
        r=original['final'];assert r['returned'] and not r['faults']
        signed=depth if depth<0x80000000 else depth-0x100000000
        quarter=(signed//4+1)&0xffffffff
        assert (r['quarter'],r['remainder'])==(quarter,(depth-quarter)&0xffffffff)
        rows.append([depth&0xffffffff,expanded&0xffffffff,batch&0xffffffff,reset&0xffffffff,r['quarter'],r['remainder'],roles[r['slot17']],roles[r['slot21']]])
    from lisa_batch import contract
    _,_,reference=contract.one(None,['visible','left','visible'])
    expected=list(struct.unpack('<34I',reference.mem_read(contract.packets,136)))
    return rows,expected

def header(data):
    rows,expected=data
    def values(row):return ','.join('0x%08xu'%v for v in row)
    return ('#ifndef LISA_SELECT_EXPECTED_H\n#define LISA_SELECT_EXPECTED_H\n#include <stdint.h>\n'
        '/* Authenticated original selector results and batch packets; role IDs follow HANDLERS. */\n'
        'static const uint32_t expected[34]={'+values(expected)+'};\n'
        'typedef struct SelectorCase { uint32_t depth,expanded,batch,reset,quarter,remainder,role17,role21; } SelectorCase;\n'
        'static const SelectorCase selector_cases[%d]={\n'%len(rows)+',\n'.join('    {'+values(r)+'}' for r in rows)+'\n};\n#endif\n')

def verify(root):
    data=generate(root)
    assert Path(__file__).with_name('expected.h').read_text()==header(data)
    return data
