"""A predeclared move compares both complete owners and binds every inventory field."""
import json
from pathlib import Path
import sqlite3
import shutil
import hashlib
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from port_records import export, write_rows
import experiment_review as review
from matching_core import sha
from test_matching import coff
from test_experiment_review import spec
from test_matching_targets import function, snapshot


class OwnershipMoveTests(unittest.TestCase):
    old = 'decomp/src/race.c'
    new = 'decomp/src/track_placements.c'
    root_rva = 0x19BD0

    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.git('init', '-q')
        self.put('decomp/target.json', {'sha256': 'abc'})
        self.put('decomp/matching.json', {})
        self.put('database/decomp.db', b'')
        self.db = sqlite3.connect(self.root/'database/decomp.db')
        self.addCleanup(self.db.close)
        schema = Path(__file__).resolve().parents[1]/'database/schema.sql'
        self.put('database/schema.sql',schema.read_bytes())
        self.db.executescript(schema.read_text())
        self.db.executescript("""
            INSERT INTO modules VALUES (1,'race.c','decomp/src/race.c'), (2,'track_placements.c','decomp/src/track_placements.c');
            INSERT INTO metadata VALUES ('schema_version','3'),('target_sha256','abc');
        """)
        for number,symbol,module,path in ((self.root_rva,'test',1,self.old),(0x20090,'other',2,self.new)):
            self.db.execute('INSERT INTO functions(rva,byte_size,symbol_name,module_id,source_path,extent_origin) '
                            'VALUES (?,6,?,?,?,?)',(number,symbol,module,path,'test fixture'))
        self.db.commit()
        baseline = self.root/'tracking/baseline.jsonl'
        write_rows(baseline,[dict(rva=r,ranges=[dict(rva=r,byte_size=6)]) for r in (self.root_rva,0x20090)])
        self.put('tracking/import.json',dict(baseline_sha256=hashlib.sha256(baseline.read_bytes()).hexdigest(),
                                             states={'different':1,'relocation_match':1}))
        self.put(self.old, b'original owner'); self.put(self.new, b'destination')
        self.fn = dict(rva=self.root_rva, symbol_name='test', analysis_stage='reconstructed',
                       module_id=1, source_path=self.old, code_ranges=[dict(rva=self.root_rva,byte_size=6)])
        self.sibling = dict(self.fn,rva=0x20090,module_id=2,source_path=self.new,symbol_name='other')
        self.rows = [self.fn, self.sibling]
        self.spec = spec()
        self.spec.update(owners=[self.old,self.new], allowed_input_changes=[self.old,self.new],
                         root_rva=self.root_rva, ownership_moves=[{'rva':self.root_rva,'from':self.old,'to':self.new}])
        self.spec['prediction'].update(rva=self.root_rva,kind='match')
        self.spec['first_mismatch']['rva'] = self.root_rva
        for path in review.evidence_paths(self.spec):
            self.put(path,b'evidence')
        self.put('build/spec.json', self.spec)

    def git(self,*args):
        return subprocess.check_output(['git',*args],cwd=self.root,text=True).strip()

    def put(self,name,data):
        p=self.root/name; p.parent.mkdir(exist_ok=True,parents=True)
        p.write_bytes(data if isinstance(data,bytes) else json.dumps(data).encode())

    def freeze(self,ref):
        records = self.root/'tracking/records'
        if records.exists():
            shutil.rmtree(records)
        export(self.db,records)
        self.git('add','--','database/schema.sql','tracking','decomp')
        tree=self.git('write-tree')
        self.git('update-ref',ref,tree,'0'*40)
        return ref

    def inputs(self,*_):
        return {p:review.digest(self.root,p) for p in (self.old,self.new,'decomp/matching.json')}

    def manifest(self, label, objects, states):
        data={}; hashes={}
        for owner,payload in objects.items():
            stem='build/'+label+'/'+Path(owner).stem
            obj,log=stem+'.obj',stem+'.log'
            self.put(obj,payload);self.put(log,b'log')
            hashes.update({obj:sha(payload),log:sha(b'log')})
            data[owner]=dict(object=obj,log=log,sha256=sha(payload),exit_code=0,
                             command=['cl','/TC','/Fo'+review.windows_path(self.root/obj),review.windows_path(self.root/owner)])
        name='build/'+label+'/build.json'
        self.put(name,dict(objects=data,inputs=self.inputs()))
        hashes[name]=review.digest(self.root,name)
        report=dict(inputs=self.inputs(),artifacts=hashes,inventory_sha256=sha(review.canonical(self.rows).encode()),
                    functions=[dict(rva=f['rva'],state=state) for f,state in zip(self.rows,states)])
        self.put('build/'+label+'/comparison.json',report)
        return self.root/name,report

    def prepare(self):
        ref=self.freeze('refs/candidates/base')
        obj=coff()
        path,_=self.manifest('base',{self.old:obj,self.new:obj.replace(b'_test',b'_stay')},
                             ['different','relocation_match'])
        with patch.object(review,'inventory',return_value=self.rows), patch.object(review,'input_hashes',self.inputs), \
                patch('workflow.audit',return_value=snapshot(function(self.root_rva,6))):
            return review.prepare(self.root,'build/spec.json',path,ref,'build/plan.json')

    def test_exact_move_and_complete_owner_regression(self):
        self.prepare()
        self.rows=review.moved_inventory(self.root,self.rows,self.spec['ownership_moves'])
        self.db.execute('UPDATE functions SET source_path=?,module_id=2 WHERE rva=?',(self.new,self.root_rva));self.db.commit()
        self.put(self.old,b'changed source');self.put(self.new,b'changed destination')
        ref=self.freeze('refs/candidates/moved')
        obj=coff()
        path,report=self.manifest('moved',{self.old:obj.replace(b'_test',b'_left'),self.new:coff(code=b'\xc3')},
                                  ['relocation_match','different'])
        with patch.object(review,'inventory',return_value=self.rows),patch.object(review,'input_hashes',self.inputs), \
                patch.object(review,'build',return_value=path) as build,patch('verify_matching.run',return_value=report) as compare:
            result=review.execute(self.root,'build/plan.json',ref,'build/review.json')
        build.assert_called_once_with(self.root,[self.old,self.new])
        compare.assert_called_once_with(self.root,[self.root_rva,0x20090],path,False)
        self.assertEqual(result['owner_regressions'],[0x20090])
        self.assertTrue(result['prediction']['met'])
        self.assertFalse(result['prediction']['effective_signature_identical'])
        self.assertEqual(result['ownership_moves'][0]['functions'][0]['symbol'],'_test')

    def test_unapplied_or_unrelated_changes_never_compile(self):
        self.prepare()
        moved=review.moved_inventory(self.root,self.rows,self.spec['ownership_moves'])
        for rows in (self.rows,[dict(moved[0],module_id=1),moved[1]],
                     [moved[0],dict(moved[1],symbol_name='unplanned')]):
            with patch.object(review,'inventory',return_value=rows),patch.object(review,'build') as build:
                with self.assertRaisesRegex(ValueError,'Inventory changed'):
                    review.execute(self.root,'build/plan.json','unused','build/review.json')
                build.assert_not_called()

    def test_rejects_ambiguous_and_unlisted_owners(self):
        move=self.spec['ownership_moves'][0]
        for invalid in ([move,move],[dict(move,to=self.old)],[dict(move,to='missing.c')]):
            with self.assertRaisesRegex(ValueError,'unique RVA'):
                review.validate_spec(dict(self.spec,ownership_moves=invalid))
        with self.assertRaisesRegex(ValueError,'disagrees with baseline'):
            review.moved_inventory(self.root,self.rows,[dict(move,to=self.old,**{'from':self.new})])
