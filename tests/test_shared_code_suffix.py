import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from shared_code_suffix import function_parts


class SharedSuffixTests(unittest.TestCase):
    def setUp(self):
        self.owner = dict(source_path='strings.c', analysis_stage='reconstructed',
                          symbol_name='copy', rva=100, code_ranges=[
                              dict(rva=100, byte_size=7), dict(rva=213, byte_size=127)])
        self.fn = dict(self.owner, symbol_name='append', rva=116,
                       code_ranges=[dict(rva=116, byte_size=224)])
        self.functions = [self.fn, self.owner]
        self.config = dict(object_regions={'0x64': ['_copy', '_tail']},
                           shared_suffixes={'0x74': dict(owner_rva=100, symbol='_tail')})

    def parts(self):
        return function_parts(self.fn, self.functions, self.config)

    def test_full_original_extent(self):
        self.assertEqual(self.parts(), [('_append', dict(rva=116, byte_size=97), False),
                                        ('_tail', dict(rva=213, byte_size=127), True)])

    def test_one_byte_short(self):
        self.owner['code_ranges'][1]['byte_size'] -= 1
        with self.assertRaises(ValueError):
            self.parts()

    def test_foreign_owner(self):
        self.owner['source_path'] = 'other.c'
        with self.assertRaises(ValueError):
            self.parts()
