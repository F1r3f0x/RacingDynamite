"""Coverage is exhaustive evidence, never certification of unproduced instructions."""
from pathlib import Path
import sys
import unittest

import pefile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import code_coverage as coverage
from windows_tracking import load_target


class TextCoverageTests(unittest.TestCase):
    def test_partition_keeps_leading_internal_and_trailing_gaps(self):
        rows = [dict(rva=14, byte_size=3), dict(rva=20, byte_size=5)]
        self.assertEqual(coverage.partition(10, 20, list(reversed(rows))),
                         [dict(rva=10, byte_size=4), dict(rva=17, byte_size=3), dict(rva=25, byte_size=5)])
        self.assertEqual(coverage.partition(10, 20, []), [dict(rva=10, byte_size=20)])
        self.assertEqual(coverage.partition(10, 20, [dict(rva=10, byte_size=20)]), [])

    def test_duplicate_overlapping_invalid_and_cross_boundary_spans_fail(self):
        for rows in [[dict(rva=9, byte_size=2)], [dict(rva=29, byte_size=2)], [dict(rva=12, byte_size=0)],
                     [dict(rva=12, byte_size=8), dict(rva=19, byte_size=1)], [dict(rva=12, byte_size=1)] * 2]:
            with self.subTest(rows=rows), self.assertRaises(ValueError): coverage.partition(10, 20, rows)

    def test_unknown_gap_bytes_fail_instead_of_becoming_padding(self):
        self.assertEqual(coverage.classify(0x1000, b'\xcc' * 7)[0]['kind'], 'int3_gap')
        for data in [b'', b'\0', b'\xcc\x90', b'\xc3', b'\x90' * 16]:
            with self.subTest(data=data), self.assertRaises(ValueError): coverage.classify(0x1000, data)

    def test_renderer_fragments_are_complete_and_explicitly_unproduced(self):
        _, original = load_target(); pe = pefile.PE(data=original)
        for rva, (size, _) in coverage.FRAGMENTS.items():
            data = pe.get_data(rva, size)
            result = coverage.classify(rva, data + b'\xcc' * 3)
            self.assertEqual([r['byte_size'] for r in result], [size, 3])
            self.assertEqual(result[0]['kind'], 'unproduced_renderer_fragment')
            for corrupted in [data[:-1], data[:-1] + bytes([data[-1] ^ 1]), data + b'\0']:
                with self.subTest(rva=rva), self.assertRaises(ValueError): coverage.classify(rva, corrupted)

    def test_crt_alignment_requires_its_whole_producer_and_has_no_gap_fallback(self):
        _, original = load_target(); pe = pefile.PE(data=original)
        for rva, size in ((0x6f6a5, 11), (0x77487, 9)):
            with self.subTest(rva=rva), self.assertRaises(ValueError):
                coverage.classify(rva, pe.get_data(rva, size))

    def test_real_text_partition_reports_unfinished_work_without_match_claims(self):
        proof = coverage.validate()
        self.assertEqual(sum(proof['byte_categories'].values()), proof['virtual_bytes'])
        self.assertEqual(proof['byte_categories']['unproduced_renderer_fragment'], 175)
        self.assertNotIn('unproduced_assembler_alignment', proof['byte_categories'])
        self.assertEqual(proof['byte_categories']['compiler_library_marker'], 8)
        self.assertFalse(proof['all_instruction_bytes_source_built'])
        self.assertFalse(proof['exact_executable_equality'])
