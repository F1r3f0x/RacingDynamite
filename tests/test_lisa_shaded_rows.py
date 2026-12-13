"""Native row instructions, five C bridges and their qualified FPO omission."""
from copy import deepcopy
from pathlib import Path
import struct
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import pefile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import lisa_shaded_rows as rows
from matching_core import Coff
from windows_debug import FPO, active_fpo_sections, debug_overlay
from windows_tracking import load_target


def fpo_fixture(record=(0, rows.SIZE, 0, 0, 0), flags=rows.FPO_FLAGS, kind=7):
    name = rows.SYMBOL.encode() + b'\0'
    return (struct.pack('<HHIIIHH', 0x14c, 1, 0, 86, 1, 0, 0)
            + b'.debug$F' + struct.pack('<IIIIIIHHI', 0, 0, 16, 60, 76, 0, 1, 0, flags)
            + FPO.pack(*record) + struct.pack('<IIH', 0, 0, kind)
            + struct.pack('<IIIhHBB', 0, 4, 0, 0, 0x20, 2, 0)
            + struct.pack('<I', 4 + len(name)) + name)


def bridge_fixture():
    # Synthetic ABI instructions; not an original game body or production input.
    group = b'\x60\xbe' + b'\0' * 4 + b'\xe8' + b'\0' * 4 + b'\x61'
    refs = []
    for n in range(5): refs += [(12 * n + 2, rows.PACKET, 6), (12 * n + 7, rows.SYMBOL, 20)]
    return group * 5 + b'\xc3', refs


class LisaShadedRowsTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.image = pefile.PE(data=cls.original)
        cls.code = cls.image.get_data(rows.RVA, rows.SIZE)

    def test_full_native_body_and_original_fpo_absence_are_required(self):
        coff = SimpleNamespace(function=lambda name: (self.code, []))
        rows.verify_body(coff, self.original)
        for code in [self.code[:-1], self.code[:20] + b'\x90' + self.code[21:]]:
            with self.subTest(size=len(code)), self.assertRaisesRegex(ValueError, 'complete matching'):
                rows.verify_body(SimpleNamespace(function=lambda name: (code, [])), self.original)
        with self.assertRaisesRegex(ValueError, 'authenticated target'):
            rows.verify_body(coff, self.original[:-1])

    def test_discard_changes_only_one_nonruntime_header_flag_byte(self):
        raw = fpo_fixture()
        with patch.object(rows, 'verify_body') as verify:
            marked = rows.discard_compiler_fpo(raw, self.original)
            verify.assert_called_once()
        a, b = Coff(raw), Coff(marked)
        self.assertEqual({i for i, (x, y) in enumerate(zip(raw, marked)) if x != y}, {57})
        self.assertEqual(a.symbols, b.symbols); self.assertEqual(a.sections[0]['data'], b.sections[0]['data'])
        self.assertEqual(a.sections[0]['relocations'], b.sections[0]['relocations'])
        self.assertEqual(b.sections[0]['flags'], rows.FPO_FLAGS | rows.LNK_REMOVE)

    def test_altered_or_already_discarded_placeholders_fail(self):
        for raw in [fpo_fixture(record=(0, 484, 0, 0, 0)), fpo_fixture(record=(0, 485, 0, 1, 0)),
                    fpo_fixture(record=(0, 485, 1, 0, 0)), fpo_fixture(kind=6),
                    fpo_fixture(flags=rows.FPO_FLAGS | rows.LNK_REMOVE)]:
            with self.subTest(raw=raw[:20]), patch.object(rows, 'verify_body'), self.assertRaises(ValueError):
                rows.discard_compiler_fpo(raw, self.original)

    def test_other_sources_or_debug_omissions_never_disappear_silently(self):
        raw = fpo_fixture(flags=rows.FPO_FLAGS | rows.LNK_REMOVE)
        with patch.object(rows, 'verify_body') as verify:
            self.assertEqual(list(active_fpo_sections(Coff(raw), self.original, rows.SOURCE)), [])
            verify.assert_called_once()
        with self.assertRaisesRegex(ValueError, 'foreign source'):
            list(active_fpo_sections(Coff(raw), self.original, 'decomp/src/race.c'))
        changed = bytearray(raw); offset = changed.find(rows.SYMBOL.encode()); changed[offset + 1] ^= 1
        with patch.object(rows, 'verify_body'), self.assertRaises(ValueError):
            list(active_fpo_sections(Coff(bytes(changed)), self.original, rows.SOURCE))
        self.assertEqual(len(list(active_fpo_sections(Coff(fpo_fixture()), self.original, rows.SOURCE))), 1)

    def test_all_five_bridges_publish_esi_and_restore_the_complete_c_register_set(self):
        code, refs = bridge_fixture()
        coff = SimpleNamespace(function=lambda name: (code, refs))
        self.assertEqual(rows.verify_bridges(coff)['calls'], 5)
        for fault in ['save', 'restore', 'input', 'addend', 'count', 'kind', 'packet']:
            bad_code, bad_refs = bytearray(code), deepcopy(refs)
            if fault == 'save': bad_code[0] = 0x90
            elif fault == 'restore': bad_code[11] = 0x90
            elif fault == 'input': bad_code[1] = 0xbf
            elif fault == 'addend': bad_code[2] = 4
            elif fault == 'count': bad_refs = bad_refs[:-2]
            elif fault == 'kind': bad_refs[1] = (7, rows.SYMBOL, 6)
            else: bad_refs[0] = (2, '_foreign_packet', 6)
            altered = SimpleNamespace(function=lambda name: (bytes(bad_code), bad_refs))
            with self.subTest(fault=fault), self.assertRaises(ValueError): rows.verify_bridges(altered)

    def test_foreign_or_noncall_code_references_cannot_bypass_the_bridges(self):
        rows.verify_call_owner(rows.SOURCE, rows.PARENT, [(4, rows.SYMBOL, 20)])
        rows.verify_call_owner('other.c', '_other', [])
        for source, name, kind in [('other.c', rows.PARENT, 20),
                                   (rows.SOURCE, '_other', 20), (rows.SOURCE, rows.PARENT, 6)]:
            with self.subTest(source=source, name=name, kind=kind), self.assertRaisesRegex(ValueError, 'reference'):
                rows.verify_call_owner(source, name, [(4, rows.SYMBOL, kind)])

    def test_existing_state_bindings_cannot_be_changed(self):
        changed = dict(rows.BINDINGS); changed[rows.PACKET] += 4
        with self.assertRaisesRegex(ValueError, 'correspondence'):
            rows.verify_object(SimpleNamespace(), self.original, changed)

    def test_linked_native_kernel_has_no_synthetic_fpo_row(self):
        symbols = {rows.SYMBOL: dict(address=0x400000 + rows.RVA, owner='lisa3d.obj', function=True)}
        result = rows.verify_linked(self.original, self.original, symbols)
        self.assertTrue(result['linked_fpo_absent']); self.assertEqual(result['native_bytes'], 485)
        entry = next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type == 3)
        altered = bytearray(self.original)
        FPO.pack_into(altered, entry.PointerToRawData, rows.RVA, rows.SIZE, 0, 0, 0)
        with self.assertRaisesRegex(ValueError, 'Synthetic FPO'):
            rows.verify_linked(self.original, bytes(altered), symbols)
        symbols[rows.SYMBOL]['owner'] = 'foreign.obj'
        with self.assertRaisesRegex(ValueError, 'owner'):
            rows.verify_linked(self.original, self.original, symbols)


if __name__ == '__main__': unittest.main()
