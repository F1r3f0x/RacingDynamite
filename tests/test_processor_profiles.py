"""Processor candidates cannot select functions or alter compiler definitions."""
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from matching_build import processor_options


class ProcessorProfileTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for directory in ('decomp/src', 'decomp/include', 'docs/ghidra'):
            (self.root / directory).mkdir(parents=True, exist_ok=True)
        self.source = 'decomp/src/scalar_math.c'
        self.evidence = 'docs/ghidra/profile.md'
        (self.root / self.source).write_text('int Math_Test(void) { return 1; }\n')
        (self.root / 'decomp/include/math3d.h').write_text('')
        (self.root / self.evidence).write_text('Complete-unit processor evidence.\n')
        module = dict(source=self.source, header='decomp/include/math3d.h',
                      symbol_prefixes=['Math_'], responsibility='Scalar math',
                      state=['No writable state'], dependencies=['Compiler'],
                      placement_reason='Complete scalar utility family',
                      build_mode='direct', original_source=None)
        (self.root / 'decomp/modules.json').write_text(json.dumps(
            {'schema_version': 1, 'modules': {'scalar_math': module}}))

    def config(self, **changes):
        profile = {'processor': '/G5', 'evidence': self.evidence}
        profile.update(changes)
        return {'translation_units': {self.source: profile}}

    def test_default_has_no_override(self):
        self.assertEqual(processor_options(self.root, {}), {})

    def test_owned_complete_unit_accepts_cpu_candidate(self):
        self.assertEqual(processor_options(self.root, self.config()),
                         {self.source: '/G5'})

    def test_function_key_cannot_select_a_profile(self):
        profile = self.config()['translation_units'][self.source]
        with self.assertRaises(ValueError):
            processor_options(self.root, {'translation_units': {'Math_Test': profile}})

    def test_unowned_file_is_rejected(self):
        (self.root / 'decomp/src/other.c').write_text('int other(void);\n')
        profile = self.config()['translation_units'][self.source]
        with self.assertRaises(ValueError):
            processor_options(self.root, {'translation_units': {'decomp/src/other.c': profile}})

    def test_missing_evidence_is_rejected(self):
        with self.assertRaises(ValueError):
            processor_options(self.root, self.config(evidence='docs/ghidra/missing.md'))

    def test_other_switches_cannot_be_injected(self):
        for option in ('/DFAKE_MATCH=1', '/O1', '/G5 /DFAKE_MATCH=1'):
            with self.subTest(option=option), self.assertRaises(ValueError):
                processor_options(self.root, self.config(processor=option))

    def test_extra_function_configuration_is_rejected(self):
        with self.assertRaises(ValueError):
            processor_options(self.root, self.config(rva='0x46220'))


if __name__ == '__main__':
    unittest.main()
