"""Experiment diagnostics for reused VC4.2 numeric names in a complete owner."""
from pathlib import Path
from types import SimpleNamespace
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from numeric_bindings import review_bindings


class BindingReviewTests(unittest.TestCase):
    def review(self, symbol='$T28166', changed_value=False, operand=0x402000, addend=0,
               original_size=7, reloc_type=6, data_relocations=(), references=True, ambiguous=False):
        # FLD qword ptr [disp32]; RET. An eight-byte load establishes its width.
        code = b'\xdd\x05' + addend.to_bytes(4, 'little') + b'\xc3'
        payload = b'\0' * addend + bytes(range(8))
        sections = [dict(flags=0x40000040, data=payload, relocations=data_relocations),
                    dict(flags=0x60501020, data=code, relocations=[(2, symbol, reloc_type)] if references else [])]
        symbols = {0: dict(name=symbol, section=1, type=0, storage=3, value=0),
                   1: dict(name='_page', section=2, type=0x20, storage=2, value=0)}
        native = b'\xdd\x05' + (operand + addend).to_bytes(4, 'little') + b'\xc3'
        original = {(0x1000, original_size): native[:original_size],
                    (0x2000 + addend, 8): bytes(8) if changed_value else bytes(range(8))}
        functions = [dict(rva=0x1000, symbol_name='page', source_path='menu.c',
                          code_ranges=[dict(rva=0x1000, byte_size=original_size)])]
        if ambiguous:
            functions.append(dict(functions[0], rva=0x1100, code_ranges=[dict(rva=0x1100, byte_size=7)]))
        result, = review_bindings(SimpleNamespace(sections=sections, symbols=symbols), 'menu.c',
                                  {'global_symbols': {symbol: {'va': 0x402000}}}, functions,
                                  lambda: (0x400000, lambda rva, size: original.get((rva, size))))
        return result

    def test_span_conflicts_visible_even_when_consumer_size_differs(self):
        for symbol in ('$T28166', '$T28573', '$T28572', '$T28570', '$T28568', '$T28567'):
            with self.subTest(symbol=symbol):
                result = self.review(symbol, changed_value=True, original_size=6)
                self.assertEqual((result['symbol'], result['status']), (symbol, 'contradicted'))
                use, = result['consumers']
                self.assertEqual((use['rva'], use['width']), (0x1000, 8))
                self.assertIsNone(use['original_operand'])

    def test_equal_payload_with_wrong_original_operand_is_a_conflict(self):
        self.assertEqual(self.review(operand=0x402008)['status'], 'contradicted')

    def test_dir32_addend_applies_to_both_addresses(self):
        row = self.review(addend=4)
        use, = row['consumers']
        self.assertEqual(use['candidate_bytes'], use['original_bytes'])
        self.assertEqual(use['original_operand'], 0x402004)
        self.assertEqual(row['observed_bytes'], 8)
        self.assertEqual(row['status'], 'unverified')  # Four leading bytes were never read.
        self.assertEqual(self.review()['status'], 'verified')

    def test_unsupported_or_unproven_reads_remain_visible(self):
        for kwargs in (dict(reloc_type=20), dict(data_relocations=[(0, '_pointer', 6)]),
                       dict(references=False), dict(original_size=6), dict(ambiguous=True)):
            with self.subTest(kwargs=kwargs):
                self.assertEqual(self.review(**kwargs)['status'], 'unverified')
