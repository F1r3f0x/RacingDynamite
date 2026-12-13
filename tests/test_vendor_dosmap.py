"""Real immutable-member/native fixtures and rejected data/reference mutations."""
from copy import deepcopy
from pathlib import Path
import struct
import sys
import unittest
from unittest.mock import patch

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from linked_private import fixups
from matching_build import ROOT
from windows_debug import FPO
from windows_tracking import load_target, inventory
import vendor_dosmap as dosmap


class DosmapTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.original = load_target()[1]
        cls.image = pefile.PE(data=cls.original)
        cls.member = dosmap.member(ROOT)
        cls.records = {}
        for name, address in {dosmap.FUNCTION: 0x400000 + dosmap.RVA, **dosmap.ERRORS}.items():
            section = cls.image.get_section_by_rva(address - 0x400000)
            cls.records[name] = dict(address=address, function=name == dosmap.FUNCTION,
                owner=dosmap.OWNER if name == dosmap.FUNCTION else 'LIBC:crt0dat.obj',
                segment=cls.image.sections.index(section) + 1,
                offset=address - 0x400000 - section.VirtualAddress)

    def verify(self, raw=None, records=None):
        # Using the original as the linked fixture tests the independently
        # authenticated bytes. This is not production-build certification.
        return dosmap.verify_linked(ROOT, self.original,
            self.original if raw is None else raw,
            self.records if records is None else records)

    def write(self, address, data):
        raw = bytearray(self.original)
        offset = self.image.get_offset_from_rva(address - 0x400000)
        raw[offset:offset + len(data)] = data
        return bytes(raw)

    def relocation(self, rva, *, remove=False, replace_in_page=None):
        raw = bytearray(self.original)
        directory = self.image.OPTIONAL_HEADER.DATA_DIRECTORY[5]
        cursor = self.image.get_offset_from_rva(directory.VirtualAddress)
        end = cursor + directory.Size
        while cursor < end:
            page, size = struct.unpack_from('<II', raw, cursor)
            for at in range(cursor + 8, cursor + size, 2):
                word = struct.unpack_from('<H', raw, at)[0]
                if word >> 12 != 3:
                    continue
                site = page + (word & 4095)
                if (remove and site == rva or
                        replace_in_page is not None and page == (rva & ~4095)):
                    struct.pack_into('<H', raw, at, 0 if remove else 0x3000 | (rva & 4095))
                    return bytes(raw)
            cursor += size
        self.fail('Expected authentic relocation fixture was not found')

    def test_complete_native_code_data_and_separate_one_past_provenance(self):
        result = self.verify()
        self.assertEqual(result['table_entries'], 45)
        self.assertEqual(result['source_reconstruction_credit'], 0)
        self.assertEqual(result['archive_objects_extracted_for_linking'], 0)
        self.assertEqual(result['linked']['table_bytes'], 360)
        self.assertEqual(result['linked']['code_highlow_sites'], 8)
        self.assertEqual(result['linked']['interior_operand_vas'], [0x46f8e7, 0x46f919])
        self.assertEqual(result['linked']['one_past_operand_va'], 0x46f8fb)
        self.assertEqual(result['linked']['one_past_value'], 0x4bc378)
        self.assertEqual(result['linked']['frame'], [dosmap.RVA, 105, 0, 1, 0])

    def test_all_table_bytes_including_numeric_zero_bytes_are_checked(self):
        data = self.member.sections[0]['data']
        for offset in (0, data.index(0), len(data) - 1):
            with self.subTest(offset=offset), self.assertRaisesRegex(ValueError, 'table bytes'):
                self.verify(self.write(dosmap.TABLE_VA + offset, bytes([data[offset] ^ 1])))

    def test_branch_and_return_opcodes_cannot_be_changed(self):
        code, _ = self.member.function(dosmap.FUNCTION)
        branch = next(i.address for i in Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, 0)
                      if i.mnemonic in ('je', 'jne', 'jb', 'ja'))
        for offset in (branch, len(code) - 1):
            with self.subTest(offset=offset), self.assertRaisesRegex(ValueError, 'instruction bytes'):
                self.verify(self.write(0x400000 + dosmap.RVA + offset, bytes([code[offset] ^ 1])))

    def test_interior_addends_and_explicit_one_past_operand_are_independent(self):
        for offset, value in ((7, dosmap.TABLE_VA + 8), (57, dosmap.TABLE_VA + 8),
                              (27, dosmap.TABLE_VA + dosmap.TABLE_BYTES - 4)):
            with self.subTest(offset=offset), self.assertRaisesRegex(ValueError, 'base/addend'):
                self.verify(self.write(0x400000 + dosmap.RVA + offset, struct.pack('<I', value)))

    def test_unrelated_ctype_consumers_at_one_past_remain_legal(self):
        table_end = dosmap.TABLE_VA + dosmap.TABLE_BYTES
        sites = [site for site in fixups(self.image, self.original)
                 if dosmap.operand(self.image, site) == table_end]
        self.assertGreater(len(sites), 1)
        records = deepcopy(self.records)
        section = self.image.get_section_by_rva(table_end - 0x400000)
        records['__pctype'] = dict(address=table_end, function=False, owner='LIBC:ctype.obj',
            segment=self.image.sections.index(section) + 1,
            offset=table_end - 0x400000 - section.VirtualAddress)
        self.assertTrue(self.verify(records=records)['explicit_one_past_operand_verified'])

    def test_missing_named_highlow_cannot_be_replaced_by_unchanged_bytes(self):
        for offset in (7, 27, 57):
            with self.subTest(offset=offset), self.assertRaisesRegex(ValueError, 'HIGHLOW inventory'):
                self.verify(self.relocation(dosmap.RVA + offset, remove=True))

    def test_extra_global_interior_reference_is_rejected(self):
        site = next(site for site in sorted(fixups(self.image, self.original))
                    if site < dosmap.RVA and site < dosmap.TABLE_VA - 0x400000 - 4)
        raw = self.write(0x400000 + site, struct.pack('<I', dosmap.TABLE_VA))
        with self.assertRaisesRegex(ValueError, 'incoming operand inventory'):
            self.verify(raw)

    def test_numeric_table_rejects_relocations_crossing_its_boundaries(self):
        for offset in (-3, -1, 0, dosmap.TABLE_BYTES - 1):
            with self.subTest(offset=offset), self.assertRaisesRegex(ValueError, 'overlaps the numeric'):
                self.verify(self.relocation(dosmap.TABLE_VA - 0x400000 + offset,
                                            replace_in_page=True))

    def test_table_requires_full_file_backing_and_writable_permissions(self):
        section = self.image.get_section_by_rva(dosmap.TABLE_VA - 0x400000)
        for fault in ('truncate', 'readonly'):
            raw = bytearray(self.original)
            if fault == 'truncate':
                raw_end = dosmap.TABLE_VA - 0x400000 - section.VirtualAddress + dosmap.TABLE_BYTES - 1
                struct.pack_into('<I', raw, section.get_file_offset() + 16, raw_end)
            else:
                struct.pack_into('<I', raw, section.get_file_offset() + 36,
                                 section.Characteristics & ~0x80000000)
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                self.verify(bytes(raw))

    def test_function_owner_and_segment_and_error_cell_owners_are_checked(self):
        for name in self.records:
            records = deepcopy(self.records)
            records[name]['owner'] = 'LIBC:foreign.obj'
            with self.subTest(name=name), self.assertRaises(ValueError):
                self.verify(records=records)
        records = deepcopy(self.records)
        records[dosmap.FUNCTION]['offset'] += 1
        with self.assertRaisesRegex(ValueError, 'segment/address'):
            self.verify(records=records)

    def test_foreign_identity_cannot_claim_private_table_storage(self):
        records = deepcopy(self.records)
        section = self.image.get_section_by_rva(dosmap.TABLE_VA - 0x400000)
        records['_foreign'] = dict(address=dosmap.TABLE_VA, owner='game.obj', function=False,
            segment=self.image.sections.index(section) + 1,
            offset=dosmap.TABLE_VA - 0x400000 - section.VirtualAddress)
        with self.assertRaisesRegex(ValueError, 'overlaps system-error local data'):
            self.verify(records=records)

    def test_both_error_cell_initializers_and_relocation_bindings_are_checked(self):
        for name, address in dosmap.ERRORS.items():
            with self.subTest(name=name), self.assertRaises(ValueError):
                self.verify(self.write(address, b'\1\0\0\0'))
        records = deepcopy(self.records)
        records['_errno']['address'] += 4
        records['_errno']['offset'] += 4
        with self.assertRaises(ValueError):
            self.verify(records=records)

    def test_complete_fpo_argument_count_is_required(self):
        entry = next(d for d in self.image.DIRECTORY_ENTRY_DEBUG if d.struct.Type == 3)
        at = entry.struct.PointerToRawData
        frames = self.original[at:at + entry.struct.SizeOfData]
        offset = next(i for i in range(0, len(frames), FPO.size)
                      if FPO.unpack_from(frames, i)[0] == dosmap.RVA)
        raw = bytearray(self.original)
        struct.pack_into('<H', raw, at + offset + 12, 2)
        with self.assertRaisesRegex(ValueError, 'FPO/argument'):
            self.verify(bytes(raw))

    def test_runtime_inventory_cannot_be_reclassified_or_partially_bounded(self):
        rows = inventory(ROOT)
        for change in (dict(classification='game'), dict(source_path='decomp/src/menu.c'),
                       dict(code_ranges=[]), dict(abi='void __stdcall (unsigned long)')):
            modified = [dict(row, **change) if row['rva'] == dosmap.RVA else row for row in rows]
            with self.subTest(change=change), patch.object(dosmap, 'inventory', return_value=modified), self.assertRaises(ValueError):
                self.verify()

    def test_locked_complete_member_fingerprint_rejects_any_edit(self):
        raw = bytearray(self.member.data)
        raw[-1] ^= 1
        with self.assertRaisesRegex(ValueError, 'complete locked'):
            dosmap.validate_member(bytes(raw))


if __name__ == '__main__':
    unittest.main()
