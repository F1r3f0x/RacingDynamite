import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from lisa_cull_numeric import object_operands


class CullOperandTests(unittest.TestCase):
    class Consumer:
        def __init__(self, addend, kind, opcode=b'\xdc\x0d'):
            self.addend = addend
            self.kind = kind
            self.opcode = opcode

        def function(self, name):
            return self.opcode + struct.pack('<I', self.addend), [(2, '_g_lisaCullNumeric', self.kind)]

    def test_uses_real_member_addend(self):
        self.assertEqual(object_operands(self.Consumer(8, 6), 'collector', (8,)), [(2, 8)])
        with self.assertRaisesRegex(ValueError, 'operands differ'):
            object_operands(self.Consumer(0, 6), 'collector', (8,))

    def test_relative_relocation_is_rejected(self):
        with self.assertRaisesRegex(ValueError, 'DIR32'):
            object_operands(self.Consumer(8, 20), 'collector', (8,))

    def test_normal_scale_uses_single_precision(self):
        self.assertEqual(object_operands(self.Consumer(36, 6, b'\xd8\x0d'), 'culler', (36,)),
                         [(2, 36)])
        with self.assertRaisesRegex(ValueError, 'precision'):
            object_operands(self.Consumer(36, 6), 'culler', (36,))
        with self.assertRaisesRegex(ValueError, 'precision'):
            object_operands(self.Consumer(8, 6, b'\xd8\x0d'), 'culler', (8,))
