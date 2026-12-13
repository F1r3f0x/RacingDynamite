"""Require distinct, relocated import jumps at their evidenced .text entries."""
import json
import sys
from pathlib import Path
import unittest
import pefile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import import_thunks as thunks
from windows_tracking import ROOT, load_target


class ImportThunkTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.pe = pefile.PE(data=cls.original)
        cls.definitions = json.loads((ROOT / 'decomp/matching.json').read_text())['global_symbols']
        names = {v['va']: k for k, v in cls.definitions.items() if '@' in k and not k.startswith('__imp_')}
        cls.slots = {}
        for start, count in thunks.GROUPS:
            for rva in range(start, start + count * 6, 6):
                slot = cls.pe.get_dword_at_rva(rva + 2) - cls.pe.OPTIONAL_HEADER.ImageBase
                cls.slots['__imp_' + names[cls.pe.OPTIONAL_HEADER.ImageBase + rva]] = slot
        cls.rows = thunks.authenticate(cls.original, cls.slots, cls.definitions)
        cls.symbols = {r['symbol']: dict(address=cls.pe.OPTIONAL_HEADER.ImageBase + r['rva'],
                                        function=True, owner='ordered:library')
                       for r in cls.rows}

    def test_complete_groups_and_independent_slot_binding(self):
        proof = thunks.verify_linked(self.original, self.symbols, self.rows, self.rows, 0)
        self.assertEqual((proof['verified_thunks'], proof['verified_bytes']), (114, 684))
        with self.assertRaisesRegex(ValueError, 'target differs'):
            thunks.verify_linked(self.original, self.symbols, self.rows, self.rows, 4)
        missing = self.slots.copy()
        missing.popitem()
        with self.assertRaisesRegex(ValueError, 'original import thunk target'):
            thunks.authenticate(self.original, missing, self.definitions)

    def test_opcode_relocation_and_extent_are_required(self):
        rva = self.rows[0]['rva']
        with self.assertRaisesRegex(ValueError, 'HIGHLOW'):
            thunks.jump_slot(self.pe, rva, set())
        changed = bytearray(self.original)
        changed[self.pe.get_offset_from_rva(rva)] ^= 1
        with self.assertRaisesRegex(ValueError, 'indirect JMP'):
            thunks.authenticate(bytes(changed), self.slots, self.definitions)
        collision = dict(symbol='_neighbor', rva=rva + 5, byte_size=1)
        with self.assertRaisesRegex(ValueError, 'overlaps'):
            thunks.merged_regions(dict(regions=[collision]), self.rows)
        with self.assertRaisesRegex(ValueError, 'order'):
            thunks.verify_linked(self.original, self.symbols, self.rows[::-1], self.rows, 0)
