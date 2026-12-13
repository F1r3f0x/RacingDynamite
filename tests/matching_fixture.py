import json, sqlite3, struct
import windows_tracking as tracking
def fixture(root):
    for directory in ['database','decomp/src','docs/tracking','docs/ghidra','Ignition/Ignition']:
        (root/directory).mkdir(parents=True,exist_ok=True)
    (root/'database/schema.sql').write_bytes((tracking.ROOT/'database/schema.sql').read_bytes())
    data=bytearray(1024)
    data[:2]=b'MZ';struct.pack_into('<I',data,60,64);data[64:68]=b'PE\0\0'
    struct.pack_into('<HH',data,68,0x14c,1);struct.pack_into('<H',data,84,224)
    opt=88;struct.pack_into('<H',data,opt,0x10b);struct.pack_into('<I',data,opt+16,0x1080)
    struct.pack_into('<I',data,opt+28,0x400000);struct.pack_into('<I',data,opt+92,16)
    struct.pack_into('<II',data,opt+144,0x1000,28)
    section=312;data[section:section+8]=b'.text\0\0\0'
    struct.pack_into('<IIII',data,section+8,512,0x1000,512,512)
    struct.pack_into('<I',data,section+36,0x60000020)
    struct.pack_into('<IIII',data,512+12,3,32,0x1040,576)
    struct.pack_into('<IIIHH',data,576,0x1080,8,0,0,0)
    struct.pack_into('<IIIHH',data,592,0x1090,8,0,0,0)
    data[640:648]=b'\xb8\x01\x00\x00\x00\xc3\xcc\xcc'
    data[656:664]=b'\x31\xc0\xc3\xcc\xcc\xcc\xcc\xcc'
    (root/'Ignition/Ignition/IGN_WIN.EXE').write_bytes(data)
    manifest={'schema_version':1,'binary':'Ignition/Ignition/IGN_WIN.EXE','sha256':tracking.sha(data),
              'size':len(data),'machine':'0x014c','optional_magic':'0x010b','image_base':'0x00400000','entry_rva':'0x00001080'}
    (root/'decomp/target.json').write_text(json.dumps(manifest))
    fn={'symbol':'Foo','rva':'0x00001080','va':'0x00401080','size':8,
        'routine_sha256':tracking.sha(data[640:648]),'module':'decomp/src/mem.c',
        'abi':'cdecl','extent_confidence':'corroborated','evidence':'docs/ghidra/evidence.md',
        'c_reconstructed':True,'validation':'old reported 30-case result'}
    (root/'docs/tracking/windows_inventory.json').write_text(json.dumps({'target':manifest,'functions':[fn]}))
    (root/'decomp/src/mem.c').write_text('// @original Foo (IGN_WIN.EXE @ 0x00401080, unknown)\n// @fidelity EXACT\nint Foo(void) { return 1; }\n')
    (root/'docs/ghidra/evidence.md').write_text('Independent bounded evidence')
    with sqlite3.connect(root/'database/decomp.db') as conn:
        conn.executescript((root/'database/schema.sql').read_text())
        conn.executemany('INSERT INTO metadata VALUES (?,?)',[('schema_version','3'),('target_sha256',manifest['sha256'])])
        for i,entry in enumerate((0x1080,0x1090)):
            conn.execute("INSERT INTO functions(rva,byte_size,symbol_name,extent_origin,extent_confidence,routine_sha256,analysis_stage,source_path,evidence_path) VALUES (?,?,?,?,?,?,?,?,?)",(entry,8,'Foo' if i==0 else 'Other','fpo','verified',tracking.sha(data[512+entry-0x1000:520+entry-0x1000]),'reconstructed' if i==0 else 'unidentified','decomp/src/mem.c' if i==0 else None,'docs/ghidra/evidence.md'))
    conn.close()
    for name in ('AGENTS.md','decomp/matching.json','decomp/toolchain.lock.json','decomp/modules.json','decomp/imports.json','docs/workflow.md'):
        (root/name).write_text('{}')
    return data
