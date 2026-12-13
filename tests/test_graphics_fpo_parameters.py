"""Original debug metadata guards; fixtures contain no game instructions."""
from copy import deepcopy
import json
from pathlib import Path
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import graphics_fpo_parameters as debug
from matching_core import Coff
from windows_debug import FPO, debug_overlay
from windows_tracking import load_target


def fixture(entries=None, *, flags=debug.FPO_FLAGS, kind=7, alias_data=False):
    entries = list(debug.REGIONS.items()) if entries is None else entries
    count = len(entries)+int(alias_data); start = 20+40*count
    strings, headers, payloads, symbols = bytearray(b'\0'*4), [], [], []
    for index, (name, (_, _, before, _)) in enumerate(entries):
        offset = len(strings); strings.extend(name.encode()+b'\0')
        headers.append(b'.debug$F'+struct.pack('<IIIIIIHHI', 0, 0, 16,
                       start+26*index, start+26*index+16, 0, 1, 0, flags))
        payloads.append(FPO.pack(*before)+struct.pack('<IIH', 0, index, kind))
        symbols.append(struct.pack('<IIIhHBB', 0, offset, 0, 0, 0x20, 2, 0))
    if alias_data:
        headers.append(b'.data\0\0\0'+struct.pack('<IIIIIIHHI', 0, 0, 16,
                       start, 0, 0, 0, 0, 0xc0000040))
    struct.pack_into('<I', strings, 0, len(strings))
    return (struct.pack('<HHIIIHH', 0x14c, count, 0, start+26*len(entries), len(entries), 0, 0)
            + b''.join(headers+payloads+symbols)+bytes(strings))


class GraphicsFpoParameterTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.data = debug.recipe()
        cls.spans = debug.original_spans(cls.original, cls.data)
        cls.overlay = debug_overlay(cls.original)
        cls.frames = list(FPO.iter_unpack(cls.overlay[2]))

    def test_complete_original_bodies_target_and_frames_are_required(self):
        self.assertEqual(sum(map(len, self.spans.values())), 49)
        debug.verify_bodies(SimpleNamespace(function=lambda name: (self.spans[name], [])),
                            self.original, self.data)
        for name in self.spans:
            for body in [self.spans[name][:-1], bytes([self.spans[name][0] ^ 1])+self.spans[name][1:]]:
                c = SimpleNamespace(function=lambda target: (body if target == name else self.spans[target], []))
                with self.subTest(symbol=name, size=len(body)), self.assertRaisesRegex(ValueError, 'complete matching'):
                    debug.verify_bodies(c, self.original, self.data)
        with self.assertRaisesRegex(ValueError, 'authenticated target'):
            debug.original_spans(self.original[:-1], self.data)
        data = deepcopy(self.data); data['entries'][0]['routine_sha256'] = '0'*64
        with self.assertRaisesRegex(ValueError, 'fingerprint'):
            debug.original_spans(self.original, data)

    def test_recipe_cannot_expand_scope_change_fields_or_lose_evidence(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory); (root/debug.RECIPE).parent.mkdir(parents=True)
            (root/debug.EVIDENCE).parent.mkdir(parents=True); (root/debug.EVIDENCE).write_text('fixture evidence')
            for fault in ['target', 'source', 'order', 'extra', 'fields', 'boolean', 'fingerprint', 'evidence']:
                data = deepcopy(self.data)
                if fault == 'target': data['target_sha256'] = '0'*64
                elif fault == 'source': data['source'] = 'decomp/src/menu.c'
                elif fault == 'order': data['entries'].reverse()
                elif fault == 'extra': data['entries'].append(deepcopy(data['entries'][0]))
                elif fault == 'fields': data['entries'][0]['original_fpo'][2] = 1
                elif fault == 'boolean': data['entries'][0]['compiler_fpo'][0] = False
                elif fault == 'fingerprint': data['entries'][0]['routine_sha256'] = 'invalid'
                else: data['entries'][0]['evidence'] = 'missing.md'
                (root/debug.RECIPE).write_text(json.dumps(data))
                with self.subTest(fault=fault), self.assertRaises(ValueError): debug.recipe(root)
            (root/debug.RECIPE).write_text(json.dumps(self.data))
            self.assertEqual(debug.recipe(root), self.data)
            (root/debug.EVIDENCE).unlink()
            with self.assertRaisesRegex(ValueError, 'evidence is missing'): debug.recipe(root)

    def test_original_metadata_presence_overlap_and_fields_are_exact(self):
        for entry in self.data['entries']:
            rva, size = entry['rva'], entry['byte_size']
            for replacement in [None, (rva, size, 0, 0, 1), (rva, size, 0, 1, 0)]:
                rows = [row for row in self.frames if row[0] != rva]
                if replacement is not None: rows.append(replacement)
                with self.subTest(symbol=entry['symbol'], replacement=replacement), patch.object(
                        debug, 'debug_overlay', return_value=(None, None, b''.join(FPO.pack(*r) for r in rows))), \
                        self.assertRaisesRegex(ValueError, 'presence or fields'):
                    debug.original_spans(self.original, self.data)
            rows = self.frames+[(rva-1, 2, 0, 0, 0)]
            with patch.object(debug, 'debug_overlay', return_value=(None, None, b''.join(FPO.pack(*r) for r in rows))), \
                    self.assertRaisesRegex(ValueError, 'presence or fields'):
                debug.original_spans(self.original, self.data)

    def test_conversion_changes_only_the_three_parameter_count_bytes(self):
        raw = fixture(); before = Coff(raw)
        with patch.object(debug, 'verify_bodies') as verify:
            changed = debug.bind_parameter_records(raw, self.original)
            verify.assert_called_once()
        self.assertEqual(len(raw), len(changed)); after = Coff(changed); expected = set()
        self.assertEqual(before.symbols, after.symbols)
        for entry in self.data['entries']:
            index = debug.fpo_slot(before, entry, False)
            offset = struct.unpack_from('<I', raw, 20+40*index+20)[0]+12
            expected.add(offset); debug.fpo_slot(after, entry, True)
            self.assertEqual(after.sections[index], {**before.sections[index],
                             'data': FPO.pack(0, *entry['original_fpo'][1:])})
        self.assertEqual({i for i, (a, b) in enumerate(zip(raw, changed)) if a != b}, expected)
        self.assertEqual(len(expected), 3)

    def test_missing_duplicate_discarded_or_altered_placeholders_fail(self):
        entries = list(debug.REGIONS.items())
        cases = [fixture(entries[:-1]), fixture(entries+entries[:1]),
                 fixture(flags=debug.FPO_FLAGS | 0x800), fixture(kind=6)]
        raw = bytearray(fixture()); struct.pack_into('<I', raw, 20+40*len(entries)+8, 1); cases.append(bytes(raw))
        for raw in cases:
            with self.subTest(size=len(raw)), patch.object(debug, 'verify_bodies'), self.assertRaises(ValueError):
                debug.bind_parameter_records(raw, self.original)
        with patch.object(debug, 'verify_bodies'):
            bound = debug.bind_parameter_records(fixture(), self.original)
            with self.assertRaises(ValueError): debug.bind_parameter_records(bound, self.original)

    def test_callee_addresses_cannot_be_guessed(self):
        for name in debug.BINDINGS:
            addresses = dict(debug.BINDINGS); addresses[name] += 4
            with self.subTest(symbol=name), self.assertRaisesRegex(ValueError, 'callee correspondence'):
                debug.verify_object(None, self.original, addresses)

    def test_metadata_cannot_alias_and_modify_runtime_data(self):
        raw = fixture(alias_data=True)
        self.assertEqual(Coff(raw).sections[-1]['data'], FPO.pack(0, 3, 0, 0, 0))
        with patch.object(debug, 'verify_bodies'), self.assertRaisesRegex(ValueError, 'foreign section'):
            debug.bind_parameter_records(raw, self.original)

    def test_linked_owner_and_all_original_frame_fields_are_required(self):
        symbols = {e['symbol']: dict(address=0x400000+e['rva'], function=True,
                                   owner='graphics_resources.obj') for e in self.data['entries']}
        result = debug.verify_linked(self.original, self.original, symbols)
        self.assertEqual(result['corrected_parameter_records'], 3)
        self.assertFalse(result['source_signatures_are_original_abi'])
        for entry in self.data['entries']:
            names = deepcopy(symbols); names[entry['symbol']]['owner'] = 'foreign.obj'
            with self.subTest(symbol=entry['symbol']), self.assertRaisesRegex(ValueError, 'owner differs'):
                debug.verify_linked(self.original, self.original, names)
            rows = [r for r in self.frames if r[0] != entry['rva']]
            bad_overlay = (None, None, b''.join(FPO.pack(*r) for r in rows))
            with patch.object(debug, 'debug_overlay', side_effect=[self.overlay, bad_overlay]), \
                    self.assertRaisesRegex(ValueError, 'Linked graphics FPO presence'):
                debug.verify_linked(self.original, self.original, symbols)


if __name__ == '__main__': unittest.main()
