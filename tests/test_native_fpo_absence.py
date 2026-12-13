"""Fail-closed tests for authenticated link-only native FPO absences."""
from copy import deepcopy
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
import pefile
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import native_fpo_absence as debug
from matching_core import Coff
from windows_debug import FPO, debug_overlay
from windows_tracking import load_target


def metadata_fixture(row, *, flags=debug.FPO_FLAGS, kind=7, duplicate=False, absent=False):
    # Empty code section plus metadata: no game instruction bytes are written.
    count = 0 if absent else 2 if duplicate else 1
    start = 20 + 40*(count+1)
    name = row['symbol'].encode()+b'\0'
    headers = [b'.text\0\0\0'+struct.pack('<IIIIIIHHI', 0, 0, 0, 0, 0, 0, 0, 0, 0x60501020)]
    for i in range(count):
        headers.append(b'.debug$F'+struct.pack('<IIIIIIHHI', 0, 0, 16,
                       start+26*i, start+26*i+16, 0, 1, 0, flags))
    payload = b''.join(FPO.pack(*row['compiler_frame'])+struct.pack('<IIH', 0, 0, kind)
                       for _ in range(count))
    symbol = struct.pack('<IIIhHBB', 0, 4, 0, 1, 0x20, 2, 0)
    return (struct.pack('<HHIIIHH', 0x14c, count+1, 0, start+26*count, 1, 0, 0)
            +b''.join(headers)+payload+symbol+struct.pack('<I', 4+len(name))+name)


class NativeFpoAbsenceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.data = debug.recipe()
        cls.context = debug._context(cls.original, debug.ROOT)
        cls.row = cls.data['entries'][0]
        cls.frames = list(FPO.iter_unpack(debug_overlay(cls.original)[2]))

    def test_complete_original_scope_is_authenticated(self):
        self.assertEqual(len(self.context[0]), 59)
        self.assertEqual(len({r['source'] for r in self.context[0]}), 6)
        self.assertTrue(all((r['source'],r['symbol'],r['rva'],r['byte_size'])
                            in self.context[3] for r in self.context[0]))
        with self.assertRaisesRegex(ValueError, 'authenticated original'):
            debug._context(self.original[:-1], debug.ROOT)
        for field, value, message in [('original_sha256','0'*64,'fingerprint'),
                                       ('byte_size',self.row['byte_size']-1,'complete code region')]:
            data = deepcopy(self.data); data['entries'][0][field] = value
            with self.subTest(field=field), patch.object(debug,'recipe',return_value=data), \
                    self.assertRaisesRegex(ValueError,message):
                debug._context(self.original, debug.ROOT)

    def test_original_overlap_including_preceding_record_rejects_projection(self):
        rva, size = self.row['rva'], self.row['byte_size']
        for start, extent in [(rva,size),(rva-1,2),(rva+size-1,2)]:
            table = b''.join(FPO.pack(*r) for r in self.frames)+FPO.pack(start,extent,0,0,0)
            with self.subTest(start=start), patch('windows_debug.debug_overlay',return_value=(None,None,table)), \
                    self.assertRaisesRegex(ValueError,'FPO'):
                debug._context(self.original,debug.ROOT)

    def test_recipe_cannot_drop_retarget_duplicate_or_broaden_scope(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for path in (debug.RECIPE,debug.TOOL,debug.EVIDENCE):
                (root/path).parent.mkdir(parents=True,exist_ok=True)
                (root/path).write_text('fixture')
            for fault in ['drop','duplicate','retarget','extent','fingerprint','order','frame','boolean','target','extra']:
                data=deepcopy(self.data)
                if fault=='drop':data['entries'].pop()
                elif fault=='duplicate':data['entries'].append(deepcopy(data['entries'][0]))
                elif fault=='retarget':data['entries'][0]['symbol']+='_foreign'
                elif fault=='extent':data['entries'][0]['byte_size']-=1
                elif fault=='fingerprint':data['entries'][0]['original_sha256']='0'*64
                elif fault=='order':data['entries'].reverse()
                elif fault=='frame':data['entries'][0]['compiler_frame'][3]=0x10000
                elif fault=='boolean':data['entries'][0]['compiler_frame'][0]=False
                elif fault=='target':data['target_sha256']='0'*64
                else:data['unexpected']=True
                (root/debug.RECIPE).write_text(json.dumps(data))
                with self.subTest(fault=fault), self.assertRaises(ValueError):debug.recipe(root)
            (root/debug.RECIPE).write_text(json.dumps(self.data))
            self.assertEqual(debug.recipe(root),self.data)
            (root/debug.EVIDENCE).unlink()
            with self.assertRaisesRegex(ValueError,'evidence'):debug.recipe(root)

    def test_slot_rejects_duplicate_fields_flags_and_relocation_kind(self):
        raw=metadata_fixture(self.row)
        self.assertEqual(debug._slot(Coff(raw),self.row,False),1)
        self.assertIsNone(debug._slot(Coff(metadata_fixture(self.row,absent=True)),self.row,False))
        invalid=[metadata_fixture(self.row,duplicate=True),metadata_fixture(self.row,kind=6),
                 metadata_fixture(self.row,flags=debug.FPO_FLAGS|debug.LNK_REMOVE),
                 metadata_fixture(self.row,flags=debug.FPO_FLAGS^0x20)]
        for offset in (4,8,12,14):
            body=bytearray(raw);body[20+80+offset]^=1;invalid.append(bytes(body))
        for data in invalid:
            with self.subTest(hash=debug.sha(data)),self.assertRaises(ValueError):debug._slot(Coff(data),self.row,False)
        missing=Coff(raw);missing.symbols={}
        with self.assertRaisesRegex(ValueError,'one complete function'):debug._slot(missing,self.row,False)
        alias=Coff(raw);alias.symbols[100]={**next(iter(alias.symbols.values())),'name':'_foreign_alias'}
        alias.sections[1]['relocations']=[(0,'_foreign_alias',7)]
        with self.assertRaisesRegex(ValueError,'ownership'):debug._slot(alias,self.row,False)

    def test_every_parent_part_must_match_without_trimming(self):
        row=self.row;image=self.context[1]
        span={'rva':row['rva'],'byte_size':row['byte_size']}
        key=(row['source'],row['symbol'],row['rva'],row['byte_size'])
        # Repeat the complete span under a second name to exercise parent-part coverage.
        parts=[(row['symbol'],span,None),('_another_complete_part',span,None)]
        context=([row],image,{}, {key:[parts]})
        body=image.get_data(span['rva'],span['byte_size']);coff=Coff(metadata_fixture(row))
        for replacement in (body[:-1],bytes([body[0]^1])+body[1:]):
            def place(_coff,name,*_):return ((body if name==row['symbol'] else replacement,[]),{})
            with self.subTest(size=len(replacement)),patch('verify_matching.placed_region',side_effect=place), \
                    self.assertRaisesRegex(ValueError,'complete matching parent'):
                debug._verify(coff,self.original,row['source'],False,context)
        with self.assertRaisesRegex(ValueError,'complete parent'):
            debug._verify(coff,self.original,row['source'],False,([row],image,{},{}))

    def test_projection_changes_only_the_qualified_section_header_flag(self):
        row=self.row;image=self.context[1];span={'rva':row['rva'],'byte_size':row['byte_size']}
        key=(row['source'],row['symbol'],row['rva'],row['byte_size'])
        context=([row],image,{}, {key:[[(row['symbol'],span,None)]]})
        body=image.get_data(span['rva'],span['byte_size'])
        for absent in (False,True):
            raw=metadata_fixture(row,absent=absent)
            with patch.object(debug,'_context',return_value=context), \
                    patch('verify_matching.placed_region',return_value=((body,[]),{})):
                projected,rows=debug.project(raw,self.original,row['source'])
            self.assertEqual(len(raw),len(projected));self.assertEqual(len(rows),1)
            differences={i for i,(a,b) in enumerate(zip(raw,projected)) if a!=b}
            self.assertEqual(differences,set() if absent else {97})
            before,after=Coff(raw),Coff(projected);self.assertEqual(before.symbols,after.symbols)
            self.assertEqual(before.sections[0],after.sections[0])
            if not absent:
                self.assertEqual(after.sections[1],{**before.sections[1],'flags':debug.FPO_FLAGS|debug.LNK_REMOVE})

    def test_linked_absence_rejects_wrong_owner_missing_function_and_present_frame(self):
        symbols={r['symbol']:dict(address=0x400000+r['rva'],function=True,
                   owner=Path(r['source']).with_suffix('.obj').name) for r in self.data['entries']}
        result=debug.verify_linked(self.original,self.original,symbols)
        self.assertEqual(result['regions'],59);self.assertEqual(result['source_reconstruction_credit'],0)
        self.assertFalse(result['exact_executable_equality'])
        for fault in ('missing','owner','function'):
            changed=deepcopy(symbols)
            if fault=='missing':del changed[self.row['symbol']]
            elif fault=='owner':changed[self.row['symbol']]['owner']='foreign.obj'
            else:changed[self.row['symbol']]['function']=False
            with self.subTest(fault=fault),self.assertRaisesRegex(ValueError,'owner'):
                debug.verify_linked(self.original,self.original,changed)
        image=pefile.PE(data=self.original)
        directory=next(e.struct for e in image.DIRECTORY_ENTRY_DEBUG if e.struct.Type==3)
        changed=bytearray(self.original)
        FPO.pack_into(changed,directory.PointerToRawData,self.row['rva'],self.row['byte_size'],0,0,0)
        with self.assertRaisesRegex(ValueError,'FPO absence'):
            debug.verify_linked(self.original,bytes(changed),symbols)

    def test_linked_section_permissions_and_complete_extent_remain_mandatory(self):
        symbols={r['symbol']:dict(address=0x400000+r['rva'],function=True,
                   owner=Path(r['source']).with_suffix('.obj').name) for r in self.data['entries']}
        image=pefile.PE(data=self.original)
        section=image.get_section_by_rva(self.row['rva'])
        changed=bytearray(self.original)
        struct.pack_into('<I',changed,section.get_file_offset()+36,section.Characteristics^0x20000000)
        with self.assertRaisesRegex(ValueError,'section/range'):
            debug.verify_linked(self.original,bytes(changed),symbols)
        # Keep ownership intact but place the function across its native section boundary.
        changed_symbols=deepcopy(symbols)
        changed_symbols[self.row['symbol']]['address']=(0x400000+section.VirtualAddress
            +min(section.Misc_VirtualSize,section.SizeOfRawData)-self.row['byte_size']+1)
        with self.assertRaisesRegex(ValueError,'section/range'):
            debug.verify_linked(self.original,self.original,changed_symbols)



if __name__=='__main__':unittest.main()
