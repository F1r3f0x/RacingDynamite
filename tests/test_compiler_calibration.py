"""Calibration uses fingerprinted assembly-free cases and complete production owners."""
from copy import deepcopy
import json
from pathlib import Path
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import compiler_calibration as calibration
from matching_core import sha


class CompilerCalibrationTests(unittest.TestCase):
    def test_existing_declaration_order_changes_only_two_adjacent_externs(self):
        text='extern volatile int32_t first; /* one */\nextern uint32_t second; /* two */\nint Foo(void){return first;}\n'
        changed, proof=calibration.adjacent_externs(text)
        self.assertEqual(changed, text.splitlines(True)[1]+text.splitlines(True)[0]+text.splitlines(True)[2])
        self.assertEqual(proof['first_line'],1)
        for source in ['int a=1;\nint b=2;\n', 'extern int a;\n#define X 1\nextern int b;\n', 'extern int a(void);\nextern int b(void);\n']:
            self.assertIsNone(calibration.adjacent_externs(source)[0])

    def test_corpus_rejects_assembly_foreign_and_unfingerprinted_cases(self):
        import tempfile
        with tempfile.TemporaryDirectory()as temporary:
            root=Path(temporary);(root/'decomp').mkdir();(root/'evidence.md').write_text('evidence')
            cases=[dict(rva=i,symbol='Fn'+str(i),source='decomp/src/test.c',family='integer',byte_size=1,
                        original_sha256=sha(b'x'),evidence='evidence.md')for i in range(12)]
            functions=[dict(rva=c['rva'],symbol_name=c['symbol'],source_path=c['source'],analysis_stage='reconstructed',
                            code_ranges=[dict(rva=c['rva'],byte_size=1)],routine_sha256=c['original_sha256'])for c in cases]
            recipe=dict(schema_version=1,target_sha256=sha(b'original'),cases=cases)
            image=SimpleNamespace(get_data=lambda rva,size:b'x')
            with patch.object(calibration,'load_target',return_value=({},b'original')), \
                    patch.object(calibration,'inventory',return_value=functions), \
                    patch.object(calibration,'implementation_forms',return_value={c['rva']:dict(form='c')for c in cases}) as forms, \
                    patch.object(calibration.pefile,'PE',return_value=image):
                path=root/calibration.RECIPE
                path.write_text(json.dumps(recipe));self.assertEqual(len(calibration.corpus(root)[0]),12)
                for fault in ['count','duplicate','fingerprint','source','fields']:
                    bad=deepcopy(recipe)
                    if fault=='count':bad['cases']=bad['cases'][:9]
                    elif fault=='duplicate':bad['cases'][1]=bad['cases'][0]
                    elif fault=='fingerprint':bad['cases'][0]['original_sha256']='0'*64
                    elif fault=='source':bad['cases'][0]['source']='decomp/src/other.c'
                    else:bad['cases'][0]['function_slice']=True
                    path.write_text(json.dumps(bad))
                    with self.subTest(fault=fault),self.assertRaises(ValueError):calibration.corpus(root)
                path.write_text(json.dumps(recipe));forms.return_value[0]['form']='hybrid'
                with self.assertRaises(ValueError):calibration.corpus(root)

    def test_twenty_five_cases_include_cpp_and_reject_a_valid_twenty_sixth(self):
        import tempfile
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / 'decomp').mkdir()
            (root / 'evidence.md').write_text('authenticated cases')
            cases = [dict(rva=i, symbol='Fn'+str(i),
                          source='decomp/src/core.cpp' if i < 2 else 'decomp/src/owner.c',
                          family='table' if i < 2 else 'integer', byte_size=1,
                          original_sha256=sha(b'x'), evidence='evidence.md') for i in range(26)]
            functions = [dict(rva=c['rva'], symbol_name=c['symbol'], source_path=c['source'],
                              analysis_stage='reconstructed', code_ranges=[dict(rva=c['rva'], byte_size=1)],
                              routine_sha256=c['original_sha256']) for c in cases]
            recipe = dict(schema_version=1, target_sha256=sha(b'original'), cases=cases[:25])
            with patch.object(calibration, 'load_target', return_value=({}, b'original')), \
                    patch.object(calibration, 'inventory', return_value=functions), \
                    patch.object(calibration, 'implementation_forms', return_value={c['rva']: dict(form='c') for c in cases}), \
                    patch.object(calibration.pefile, 'PE', return_value=SimpleNamespace(get_data=lambda rva, size: b'x')):
                path = root / calibration.RECIPE
                path.write_text(json.dumps(recipe))
                accepted = calibration.corpus(root)[0]
                self.assertEqual(len(accepted), 25)
                self.assertEqual([c['source'] for c in accepted[:2]], ['decomp/src/core.cpp'] * 2)
                recipe['cases'] = cases
                path.write_text(json.dumps(recipe))
                with self.assertRaisesRegex(ValueError, '10–25'):
                    calibration.corpus(root)

    def test_experiments_are_explicit_bounded_compiler_controls(self):
        self.assertEqual(calibration.EXPERIMENTS,(('size','/O1'),('global-optimization-off','/Og-'),('i386','/G3')))
        self.assertEqual(calibration.FRONTENDS,(('frontend-c','/TC'),('frontend-cpp','/TP')))

    def test_frontend_controls_replace_mode_without_changing_source_linkage_or_other_flags(self):
        command=['wine','cl.exe','/c','/TC','/O2','/Gy','/G5','/Foout.obj','owner.c']
        flags=calibration.experiment_flags(command,'/TP')
        self.assertEqual(flags,['wine','cl.exe','/c','/O2','/Gy','/G5','/TP'])
        self.assertEqual(calibration.frontend(flags),'C++')
        self.assertEqual(calibration.experiment_flags(command,'/O1'),command[:-2]+['/O1'])
        self.assertEqual(calibration.frontend(command),'C')
        for modes in [[],['/TC','/TP']]:
            with self.subTest(modes=modes),self.assertRaises(ValueError):calibration.frontend(modes)


if __name__=='__main__':unittest.main()
