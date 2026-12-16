"""Independent retail defaults,DF overwrites,opaque bytes and every store fault."""
from collections import Counter
import struct
SETTINGS=0x4bf580
# Frozen numeric observations from the authenticated 578-byte retail initializer.
# Offsets are relative to the existing 1431-byte serialized object.
FORWARD_STORES=(
    (0x0,4,0x1e),
    (0x4,4,0x0),
    (0x8,4,0x0),
    (0xc,4,0x0),
    (0x10,4,0x1),
    (0x14,4,0x1),
    (0x18,4,0x1),
    (0x1c,4,0x0),
    (0x24,4,0x3),
    (0x20,4,0x2),
    (0x34,4,0x8),
    (0x38,4,0x8),
    (0x3c,4,0x0),
    (0x40,4,0x0),
    (0x44,4,0x0),
    (0x28,4,0x4),
    (0x2c,4,0x5),
    (0x30,4,0x7),
    (0x48,4,0x1),
    (0x4c,4,0x1),
    (0x50,4,0x1),
    (0x54,4,0x1),
    (0x58,4,0x1),
    (0x5c,4,0x1),
    (0x60,4,0x1),
    (0x64,4,0x1),
    (0x68,4,0x1),
    (0x6f,1,0x0),
    (0x6c,1,0x50),
    (0xe4,1,0x50),
    (0x6d,1,0x4c),
    (0xe7,1,0x0),
    (0xf3,4,0x0),
    (0xf7,4,0x0),
    (0xfb,4,0x1),
    (0x6e,1,0x31),
    (0xe5,1,0x4c),
    (0x107,4,0x0),
    (0x10b,4,0x0),
    (0x15b,4,0x0),
    (0x10f,4,0x0),
    (0x113,4,0x1),
    (0x117,4,0x1),
    (0x11b,4,0x2),
    (0x11f,4,0x2),
    (0x123,4,0x0),
    (0x127,4,0x0),
    (0x12b,4,0x0),
    (0x12f,4,0x0),
    (0xe6,1,0x32),
    (0xff,4,0xa),
    (0x103,4,0x3),
    (0x133,4,0x0),
    (0x137,4,0x1),
    (0x13b,4,0x2),
    (0x13f,4,0x3),
    (0x143,4,0x4),
    (0x147,4,0x5),
    (0x14b,4,0x6),
    (0x14f,4,0x7),
    (0x157,4,0x0),
    (0x15f,4,0x0),
    (0x153,4,0x1),
    (0x163,4,0x1),
    (0x167,4,0x1),
    (0x16b,4,0x1),
    (0x16f,4,0x1),
    (0x173,4,0x1),
    (0x177,4,0x1),
    (0x17b,4,0x1),
    (0x17f,1,0xcb),
    (0x180,1,0xcd),
    (0x181,1,0xc8),
    (0x182,1,0xd0),
    (0x183,1,0x35),
    (0x184,1,0x34),
    (0x185,1,0x36),
    (0x186,1,0x28),
    (0x187,1,0x2e),
    (0x188,1,0x30),
    (0x189,1,0x21),
    (0x18a,1,0x2f),
    (0x18b,1,0x2b),
    (0x18f,4,0x0),
    (0x193,4,0x0),
    (0x18c,1,0x2a),
    (0x19d,1,0x0),
    (0x19c,1,0x31),
    (0x1aa,1,0x31),
    (0x18d,1,0x2c),
    (0x1ac,1,0x0),
    (0x57f,4,0x0),
    (0x583,4,0x0),
    (0x587,4,0x0),
    (0x58b,4,0x0),
    (0x58f,4,0x0),
    (0x593,4,0x0),
    (0x18e,1,0x1f),
    (0x19b,1,0x47),
    (0x1ab,1,0x32),
)
SPANS=((18, 72, 9), (63, 355, 7))

def check(case,observation):
    counts=Counter(original_case=1);expected=list(FORWARD_STORES)
    if case.get('df'):
        for at,offset,count in SPANS:
            expected[at:at+count]=[(offset-4*i,4,1) for i in range(count)]
    stop=case.get('stop_after',100);returned=stop==100
    writes=[e for e in observation['accesses'] if e[0]=='write']
    assert not any(e[0] not in ('write','protection') for e in observation['accesses'])
    observed=[(e[1]-SETTINGS,e[2],e[3]) for e in writes]
    assert observed==expected[:100 if returned else stop+1]
    image=bytearray((case.get('seed',0x37)+13*(i+16))&255 for i in range(1431))
    for offset,width,value in expected[:stop]:image[offset:offset+width]=value.to_bytes(width,'little')
    final=observation['final'];assert bytes.fromhex(final['settings'])==image
    counts['all_original_store_values_widths_and_order']=1
    counts['entire_object_and_opaque_bytes']=1
    if case.get('df'):counts['backward_overwrites_preserved']=1
    if returned:
        assert final['outcome']=='returned' and not final['faults'] and final['df']==bool(case.get('df'))
        depth=case.get('depth',0)
        assert final['fp'][:3]==[case.get('cw',0x37f),6<<11 if depth else 0,0x0fff if depth else 0xffff]
        assert len(final['fp'])==3+depth
        assert tuple(tuple(value) for value in final['fp'][3:])==(((0xc000000000000000,0x3fff),(0xc000000000000000,0x4000)) if depth else ())
        counts['all100_stores_returned']=1;counts['defined_fp_preserved']=1
        assert image[0:4]==struct.pack('<I',30) and image[0x6c:0x70]==b'PL1\0' and image[0xe4:0xe8]==b'PL2\0'
        assert image[0x17f:0x18f]==bytes.fromhex('cbcdc8d0353436282e30212f2b2a2c1f')
        assert image[0x19b:0x19e]==b'G1\0' and image[0x1aa:0x1ad]==b'12\0'
        counts['original_version_names_and_key_values']=1
    else:
        offset,width,value=expected[stop]
        assert final['outcome']=='fault' and final['faults']==[[22,SETTINGS+offset,width]]
        assert final['fp'] is None and final['df'] is None
        protection=[e for e in observation['accesses'] if e[0]=='protection']
        assert protection==[['protection',SETTINGS&~4095,4096,1]]
        counts['exact_write_fault_and_partial_bytes']=1
    return counts
