"""Source ownership rejects retired archive-object production modules."""
import json
from pathlib import Path
import sys
import tempfile
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from module_ownership import load, validate
from source_audit import definitions

class HeaderOwnershipTests(unittest.TestCase):
    def source_fixture(self, root, source, duplicate=None):
        (root/'decomp/src').mkdir(parents=True)
        (root/'decomp/include').mkdir()
        (root/'decomp/include/test.h').write_text('int Test_Run(int value);\n')
        text='extern "C" {\nint Test_Run(int value) { return value + 1; }\n}\n'
        (root/source).write_text(text if source.endswith('.cpp') else text.splitlines()[1]+'\n')
        if duplicate:
            (root/duplicate).write_text(text if duplicate.endswith('.cpp') else text.splitlines()[1]+'\n')
        module=dict(source=source,header='decomp/include/test.h',symbol_prefixes=['Test_'],
                    responsibility='Test',state=['No data'],dependencies=['Test input'],
                    placement_reason='Complete source owner',build_mode='direct',original_source=None)
        (root/'decomp/modules.json').write_text(json.dumps(dict(schema_version=1,modules=dict(test=module))))
        return [dict(symbol_name='Test_Run',source_path=source,analysis_stage='reconstructed')]

    @staticmethod
    def parse(text):
        return {definition['symbol'] for definition in definitions(text)}

    def test_cpp_owner_with_c_linkage_is_validated(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);rows=self.source_fixture(root,'decomp/src/test.cpp')
            self.assertEqual(set(validate(root,rows,self.parse)),{'test'})

    def test_cpp_duplicate_cannot_hide_from_c_owner(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);rows=self.source_fixture(root,'decomp/src/test.c','decomp/src/unowned.cpp')
            with self.assertRaises(ValueError) as error:validate(root,rows,self.parse)
            self.assertIn("found ['decomp/src/test.c', 'decomp/src/unowned.cpp']",str(error.exception))

    def test_ambiguous_cpp_definitions_fail_closed(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);rows=self.source_fixture(root,'decomp/src/test.cpp','decomp/src/unowned.cpp')
            with self.assertRaises(ValueError) as error:validate(root,rows,self.parse)
            self.assertIn("found ['decomp/src/test.cpp', 'decomp/src/unowned.cpp']",str(error.exception))

    def test_archive_mode_cannot_reenter_source_ownership(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);(root/'decomp').mkdir()
            module=dict(source='docs/library/test.json',header='decomp/include/test.h',symbol_prefixes=['Test'],
                responsibility='Test',state=['No data'],dependencies=['Pinned library'],
                placement_reason='Test',build_mode='vendor',original_source=None)
            (root/'decomp/modules.json').write_text(json.dumps(dict(schema_version=1,modules=dict(test=module))))
            with self.assertRaisesRegex(ValueError,'direct or extracted'):load(root)

    def test_source_modes_require_repository_headers(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);(root/'decomp').mkdir()
            for mode in ('direct','extracted'):
                for header in (None,'','../outside.h','/outside.h'):
                    module=dict(source='decomp/src/test.c',header=header,symbol_prefixes=['Test'],
                        responsibility='Test',state=['No data'],dependencies=['Pinned library'],
                        placement_reason='Test',build_mode=mode,original_source=None)
                    (root/'decomp/modules.json').write_text(json.dumps(dict(schema_version=1,modules=dict(test=module))))
                    with self.subTest(mode=mode,header=header),self.assertRaises(ValueError):load(root)
