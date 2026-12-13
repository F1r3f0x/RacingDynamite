"""Reject numeric, alias, relocation and alignment damage to the shared score view."""
from pathlib import Path
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from matching_core import Coff, sha
import ghost_scores_storage as scores
from workflow import check_ghost_scores


def numeric_object(flags=0xc0000040, gap=False, wrong=False, duplicate=False, legacy=False, reloc=False):
    data = bytearray(scores.render())
    if gap:
        data[28:28] = bytes(4)
    if wrong:
        data[24:32] = struct.pack('<d', 1.25)
    symbols = [(scores.SYMBOL, 0)]
    if duplicate:
        symbols.append(symbols[0])
    if legacy:
        symbols.append((scores.LEGACY_VIEW, 28))
    names = bytearray(bytes(4))
    table = bytearray()
    for name, value in symbols:
        offset = len(names)
        names += name.encode() + b'\0'
        table += struct.pack('<IIIhHBB', 0, offset, value, 1, 0, 2, 0)
    struct.pack_into('<I', names, 0, len(names))
    refs = struct.pack('<IIH', 24, 0, 6) if reloc else b''
    header = struct.pack('<HHIIIHH', 0x14c, 1, 0, 60 + len(data) + len(refs), len(symbols), 0, 0)
    section = b'.data\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, len(data), 60,
                  60 + len(data) if refs else 0, 0, int(reloc), 0, flags)
    return bytes(header + section + data + refs + table + names)


class GhostScoreStorageTests(unittest.TestCase):
    def test_style3_high_word_is_the_rank_zero_score(self):
        raw = scores.compiled_span(Coff(numeric_object()))
        self.assertEqual(struct.unpack_from('<4d', raw), (1.0, 1.15, 1.3, 1.3))
        self.assertEqual(struct.unpack_from('<9i', raw, 28),
                         (0x3ff4cccc, 10, 7, 5, 3, 2, 1, 3, 7))

    def test_readonly_code_and_bss_contributions_rejected(self):
        for flags in (0x40000040, 0xe0000040, 0xc0000060, 0xc00000c0):
            with self.subTest(flags=flags), self.assertRaises(ValueError):
                scores.compiled_span(Coff(numeric_object(flags=flags)))

    def test_real_compiler_alignment_gap_is_not_ignored(self):
        with self.assertRaisesRegex(ValueError, 'physical overlap'):
            scores.compiled_span(Coff(numeric_object(gap=True)))

    def test_changed_grip_cannot_silently_change_rank_zero(self):
        with self.assertRaisesRegex(ValueError, 'initializer'):
            scores.compiled_span(Coff(numeric_object(wrong=True)))

    def test_missing_or_duplicate_owner_rejected(self):
        with self.assertRaisesRegex(ValueError, 'ambiguous'):
            scores.compiled_span(Coff(numeric_object(duplicate=True)))
        coff = Coff(numeric_object())
        coff.symbols.clear()
        with self.assertRaisesRegex(ValueError, 'Missing'):
            scores.compiled_span(coff)

    def test_separate_score_backing_cannot_duplicate_the_overlap(self):
        with self.assertRaisesRegex(ValueError, 'duplicate backing'):
            scores.compiled_span(Coff(numeric_object(legacy=True)))

    def test_numeric_span_cannot_contain_pointer_relocations(self):
        with self.assertRaisesRegex(ValueError, 'pointer relocations'):
            scores.compiled_span(Coff(numeric_object(reloc=True)))

    def test_native_consumer_requires_exact_dir32_addend(self):
        source = scores.SOURCE
        valid = SimpleNamespace(function=lambda name: (struct.pack('<I', 28), [(0, scores.SYMBOL, 6)]))
        self.assertEqual(scores.compiled_consumer(valid, source), 1)
        for addend, target, kind in [(0, scores.SYMBOL, 6), (28, scores.SYMBOL, 20),
                                     (0, scores.LEGACY_VIEW, 6)]:
            coff = SimpleNamespace(function=lambda name: (struct.pack('<I', addend), [(0, target, kind)]))
            with self.subTest(addend=addend, target=target, kind=kind), self.assertRaises(ValueError):
                scores.compiled_consumer(coff, source)

    def test_gate_binds_the_actual_complete_manifest(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            header = root / scores.HEADER
            header.parent.mkdir(parents=True)
            header.write_text('/* adopted storage */\n')
            with self.assertRaisesRegex(ValueError, 'one complete build manifest'):
                check_ghost_scores(root, {'artifacts': {}})
            path = root / 'build/matching/current/build.json'
            path.parent.mkdir(parents=True)
            path.write_text('{}')
            report = {'artifacts': {path.relative_to(root).as_posix(): sha(path.read_bytes())}}
            with patch('ghost_scores_storage.validate', return_value={'initialized_bytes': 64, 'native_references': 14}) as validate:
                check_ghost_scores(root, report)
                validate.assert_called_once_with(root, manifest_path=path)
                self.assertEqual(report['ghost_scores']['native_references'], 14)
            path.write_text('{"changed": true}')
            with self.assertRaisesRegex(ValueError, 'manifest differs'):
                check_ghost_scores(root, report)


if __name__ == '__main__':
    unittest.main()
