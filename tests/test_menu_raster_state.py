"""Reject corrupted source-emitted menu storage and linked native-layout fixtures."""
from copy import deepcopy
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
from matching_build import ROOT
from windows_tracking import load_target
import menu_raster_state as state


def object_fixture(payload=bytes(284), fields=None, flags=state.FLAGS, relocation=False):
    fields = fields or [(n, o, 1, 0) for n, o, _, _, _ in state.FIELDS]
    strings = bytearray(bytes(4)); symbols = bytearray()
    for name, value, section, typ in fields:
        symbols += struct.pack('<II', 0, len(strings))
        strings += name.encode() + b'\0'
        symbols += struct.pack('<IhHBB', value, section, typ, 2, 0)
    struct.pack_into('<I', strings, 0, len(strings))
    rel = struct.pack('<IIH', 4, 0, 6) if relocation else b''
    return (struct.pack('<HHIIIHH', 0x14c, 1, 0, 60+len(payload)+len(rel), len(fields), 0, 0) +
            struct.pack('<8sIIIIIIHHI', b'.data$RZ', 0, 0, len(payload), 60,
                        60+len(payload) if rel else 0, 0, int(relocation), 0, flags) +
            payload + rel + symbols + strings)


class MenuRasterTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.original = load_target()[1]
        cls.image = pefile.PE(data=cls.original)
        section = cls.image.get_section_by_rva(state.RVA)
        cls.records = {name: dict(address=0x400000+state.RVA+offset, owner='menu.obj',
            function=False, segment=cls.image.sections.index(section)+1,
            offset=state.RVA+offset-section.VirtualAddress)
            for name, offset, _, _, _ in state.FIELDS}

    def test_native_identity_complete_window_and_eight_typed_witnesses(self):
        proof = state.authenticate(ROOT, self.original)
        self.assertEqual((proof['bytes'], proof['incoming_highlow_operands']), (284, 70))
        # Original-as-linked is only a physical-layout unit fixture, not a build.
        self.assertEqual(state.stored_region(self.original, self.records)['fields'], 8)

    def test_compiled_real_globals_have_exact_native_order_without_alias_object(self):
        proof = state.validate_object(object_fixture())
        self.assertEqual(proof['initialized_bytes'], 284)
        self.assertEqual(proof['strong_real_globals'], 8)
        self.assertEqual(proof['synthetic_alias_objects'], 0)

    def test_every_field_and_byte_array_end_reject_changed_zero_cells(self):
        for offset in (0, 3, 4, 7, 8, 263, 264, 267, 268, 271, 272, 275, 276, 279, 280, 283):
            bad = bytearray(284); bad[offset] = 1
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                state.validate_object(object_fixture(bytes(bad)))
            linked = bytearray(self.original)
            linked[self.image.get_offset_from_rva(state.RVA+offset)] = 1
            with self.subTest(linked_offset=offset), self.assertRaises(ValueError):
                state.stored_region(bytes(linked), self.records)

    def test_compiled_wrong_field_offset_missing_common_or_extra_global_rejected(self):
        fields = [(n, o, 1, 0) for n, o, _, _, _ in state.FIELDS]
        variants = [fields[1:], fields+[('_foreign', 12, 1, 0)],
                    [(fields[0][0], 4, 1, 0), *fields[1:]],
                    [(fields[0][0], 4, 0, 0), *fields[1:]],
                    [(fields[0][0], 0, 1, 0x20), *fields[1:]]]
        for changed in variants:
            with self.subTest(fields=changed), self.assertRaises(ValueError):
                state.validate_object(object_fixture(fields=changed))

    def test_compiled_extent_mutability_or_stored_pointer_rejected(self):
        for data in (object_fixture(bytes(283)), object_fixture(bytes(288)),
                     object_fixture(flags=0x40400040), object_fixture(relocation=True)):
            with self.assertRaises(ValueError):
                state.validate_object(data)

    def test_linked_identity_offset_owner_segment_and_foreign_alias_rejected(self):
        for field, value in [('owner', 'other.obj'), ('function', True),
                             ('address', 0x4bcc48), ('offset', 0), ('segment', 1)]:
            records = deepcopy(self.records)
            records['_g_menuDrawSurface'][field] = value
            with self.subTest(field=field), self.assertRaises(ValueError):
                state.stored_region(self.original, records)
        records = deepcopy(self.records)
        records['_foreign'] = dict(records['_g_menuDrawSurface'])
        with self.assertRaisesRegex(ValueError, 'Foreign'):
            state.stored_region(self.original, records)

    def test_file_backing_cannot_be_replaced_with_loader_zeros_or_readonly_data(self):
        section = self.image.get_section_by_rva(state.RVA)
        for field, value in [(16, state.RVA+283-section.VirtualAddress), (36, 0x40000040)]:
            raw = bytearray(self.original)
            struct.pack_into('<I', raw, section.get_file_offset()+field, value)
            with self.subTest(field=field), self.assertRaises(ValueError):
                state.stored_region(bytes(raw), self.records)

    def test_highlow_overlapping_numeric_storage_or_leading_boundary_rejected(self):
        directory = self.image.OPTIONAL_HEADER.DATA_DIRECTORY[5]
        for offset in (-3, 0, 280):
            raw = bytearray(self.original)
            rva = state.RVA+offset
            cursor = self.image.get_offset_from_rva(directory.VirtualAddress)
            end = cursor+directory.Size
            done = False
            while cursor < end and not done:
                page, size = struct.unpack_from('<II', raw, cursor)
                if page == rva & ~4095:
                    for at in range(cursor+8, cursor+size, 2):
                        if struct.unpack_from('<H', raw, at)[0] >> 12 == 3:
                            struct.pack_into('<H', raw, at, 0x3000 | (rva & 4095))
                            done = True
                            break
                cursor += size
            self.assertTrue(done)
            with self.subTest(offset=offset), self.assertRaisesRegex(ValueError, 'HIGHLOW'):
                state.stored_region(bytes(raw), self.records)

    def test_changed_typed_declaration_or_stale_manifest_is_rejected(self):
        read = Path.read_text
        def altered(path, *args, **kwargs):
            text = read(path, *args, **kwargs)
            return text.replace('g_menuCharRemapTable[256]', 'g_menuCharRemapTable[255]') if path.name == 'menu.h' else text
        with patch.object(Path, 'read_text', altered), self.assertRaises(ValueError):
            state.authenticate(ROOT, self.original)
        with tempfile.TemporaryDirectory() as directory:
            p = Path(directory)/'stale.json'; p.write_text(json.dumps({'inputs': {}}))
            with self.assertRaisesRegex(ValueError, 'Stale'):
                state.validate_manifest(ROOT, p)


if __name__ == '__main__':
    unittest.main()
