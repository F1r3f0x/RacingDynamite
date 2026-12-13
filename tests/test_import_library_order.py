"""Check LINK member sort keys without altering archive indexes or COFF payloads."""
import struct
import sys
from pathlib import Path
import unittest
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from build_directplay_imports import archive_records
from import_library_order import order_archive


def member(name, payload):
    header = name.ljust(16) + b' ' * 32 + str(len(payload)).encode().ljust(10) + b'`\n'
    return header + payload + b'\n' * (len(payload) % 2)


def definition(symbol):
    name = symbol.encode() + b'\0'
    header = struct.pack('<HHIIIHH', 0x14c, 1, 0, 64, 1, 0, 0)
    section = struct.pack('<8sIIIIIIHHI', b'.idata$5', 0, 0, 4, 60, 0, 0, 0, 0, 0xc0000040)
    entry = struct.pack('<IIIhHBB', 0, 4, 0, 1, 0, 2, 0)
    return header + section + bytes(4) + entry + struct.pack('<I', len(name) + 4) + name


class ImportLibraryOrderTests(unittest.TestCase):
    def test_names_order_slots_while_requests_order_strings(self):
        recipe = dict(descriptors=[dict(dll='A.dll', name_rva=200, imports=[
            dict(name='LastString', name_rva=300, iat_rva=64), dict(name='FirstString', name_rva=100, iat_rva=68)])])
        members = [member(b'A.dll/', definition(symbol)) for symbol in
                   ('__imp__FirstString@4', '__imp__LastString@8', '\x7fA_NULL_THUNK_DATA')]
        archive = b'!<arch>\n' + member(b'/', b'index') + b''.join(members)
        result, args, slots = order_archive(archive, recipe, [])
        self.assertEqual(args, ['/INCLUDE:__imp__FirstString@4', '/INCLUDE:__IMPORT_DESCRIPTOR_A',
                                '/INCLUDE:__imp__LastString@8'])
        self.assertEqual(slots, {'__imp__FirstString@4': 68, '__imp__LastString@8': 64})
        before, after = list(archive_records(archive)), list(archive_records(result))
        self.assertEqual([(off, data) for off, _, data in before], [(off, data) for off, _, data in after])
        self.assertEqual([name for _, name, _ in after], [b'/', b'A.dll1/', b'A.dll/', b'A.dll2/'])
        for broken in (members[:-1], members[1:], members + members[:1]):
            with self.assertRaises(ValueError):
                order_archive(b'!<arch>\n' + b''.join(broken), recipe, [])
