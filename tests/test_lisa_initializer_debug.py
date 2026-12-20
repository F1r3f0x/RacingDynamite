"""Complete native initializers and narrowly qualified non-runtime FPO omissions."""
from copy import deepcopy
import json
from pathlib import Path
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import pefile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import lisa_initializer_debug as debug
from matching_core import Coff
from windows_debug import FPO, active_fpo_sections, debug_overlay
from windows_tracking import load_target


def fpo_fixture(entries=None, *, flags=debug.FPO_FLAGS, kind=7):
    # Metadata only; contains no original or synthetic game instructions.
    entries = entries if entries is not None else list(debug.REGIONS.items())
    count = len(entries)
    start = 20 + 40*count
    strings, headers, payloads, symbols = bytearray(b'\0'*4), [], [], []
    for index, (name, (_, size)) in enumerate(entries):
        offset = len(strings); strings.extend(name.encode()+b'\0')
        headers.append(b'.debug$F' + struct.pack('<IIIIIIHHI', 0, 0, 16,
                       start+26*index, start+26*index+16, 0, 1, 0, flags))
        payloads.append(FPO.pack(0, size, 0, 3, 0) + struct.pack('<IIH', 0, index, kind))
        symbols.append(struct.pack('<IIIhHBB', 0, offset, 0, 0, 0x20, 2, 0))
    struct.pack_into('<I', strings, 0, len(strings))
    return (struct.pack('<HHIIIHH', 0x14c, count, 0, start+26*count, count, 0, 0)
            + b''.join(headers+payloads+symbols) + bytes(strings))


class LisaInitializerDebugTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.data = debug.recipe()
        cls.spans = debug.original_spans(cls.original, cls.data)
        cls.image = pefile.PE(data=cls.original)
        cls.frames = list(FPO.iter_unpack(debug_overlay(cls.original)[2]))

    def test_all_complete_original_bodies_and_absences_are_authenticated(self):
        self.assertEqual(len(self.spans), 10)
        self.assertEqual(sum(map(len, self.spans.values())), 617)
        coff = SimpleNamespace(function=lambda name: (self.spans[name], []))
        debug.verify_bodies(coff, self.original, self.data)
        for symbol in debug.REGIONS:
            for body in [self.spans[symbol][:-1], bytes([self.spans[symbol][0] ^ 1])+self.spans[symbol][1:]]:
                changed = SimpleNamespace(function=lambda name: (body if name == symbol else self.spans[name], []))
                with self.subTest(symbol=symbol, size=len(body)), self.assertRaisesRegex(ValueError, 'complete matching'):
                    debug.verify_bodies(changed, self.original, self.data)
        with self.assertRaisesRegex(ValueError, 'authenticated target'):
            debug.original_spans(self.original[:-1], self.data)
        data = deepcopy(self.data); data['entries'][0]['routine_sha256'] = '0'*64
        with self.assertRaisesRegex(ValueError, 'fingerprint'):
            debug.original_spans(self.original, data)

    def test_any_overlapping_original_fpo_record_rejects_omission(self):
        for name in debug.ABSENT:
            rva, size = debug.REGIONS[name]
            for start, extent in [(rva, size), (rva-1, 2), (rva+size-1, 2)]:
                with self.subTest(rva=rva, start=start), patch.object(
                        debug, 'debug_overlay', return_value=(None, None,
                        b''.join(FPO.pack(*row) for row in self.frames)+FPO.pack(start, extent, 0, 0, 0))), \
                        self.assertRaisesRegex(ValueError, 'FPO presence or fields'):
                    debug.original_spans(self.original, self.data)

    def test_three_present_original_frames_cannot_be_missing_or_have_other_fields(self):
        for name in debug.PRESENT:
            rva, size = debug.REGIONS[name]
            for replacement in [None, (rva, size, 0, 3, 0), (rva, size, 1, 0, 0), (rva, size, 0, 0, 1)]:
                frames = [row for row in self.frames if row[0] != rva]
                if replacement is not None: frames.append(replacement)
                with self.subTest(symbol=name, frame=replacement), patch.object(debug, 'debug_overlay',
                        return_value=(None, None, b''.join(FPO.pack(*row) for row in frames))), \
                        self.assertRaisesRegex(ValueError, 'FPO presence or fields'):
                    debug.original_spans(self.original, self.data)

    def test_recipe_rejects_broader_scope_changed_abi_and_missing_evidence(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root/debug.RECIPE).parent.mkdir(parents=True)
            (root/debug.EVIDENCE).parent.mkdir(parents=True)
            (root/debug.EVIDENCE).write_text('test evidence fixture')
            for fault in ['scope', 'fingerprint', 'arity', 'boolean', 'target', 'extra', 'order', 'evidence']:
                data = deepcopy(self.data)
                if fault == 'scope': data['entries'][0]['symbol'] = '_Lisa_InitRasterizerWorkspacePrimary'
                elif fault == 'fingerprint': data['entries'][0]['routine_sha256'] = 'invalid'
                elif fault == 'arity': data['entries'][0]['compiler_fpo'][3] = 0
                elif fault == 'boolean': data['entries'][0]['compiler_fpo'][0] = False
                elif fault == 'target': data['target_sha256'] = '0'*64
                elif fault == 'extra': data['entries'].append(deepcopy(data['entries'][0]))
                elif fault == 'order': data['entries'].reverse()
                else: data['entries'][0]['evidence'] = 'missing.md'
                (root/debug.RECIPE).write_text(json.dumps(data))
                with self.subTest(fault=fault), self.assertRaises(ValueError): debug.recipe(root)
            (root/debug.RECIPE).write_text(json.dumps(self.data))
            self.assertEqual(debug.recipe(root), self.data)
            (root/debug.EVIDENCE).unlink()
            with self.assertRaisesRegex(ValueError, 'evidence is missing'): debug.recipe(root)

    def test_binding_changes_only_seven_flags_and_three_parameter_count_bytes(self):
        raw = fpo_fixture()
        with patch.object(debug, 'verify_bodies') as verify:
            marked = debug.bind_fpo_records(raw, self.original)
            verify.assert_called_once()
        self.assertEqual(len(raw), len(marked))
        c = Coff(raw)
        expected = set()
        for entry in self.data['entries']:
            index = debug.fpo_slot(c, entry, False)
            expected.add(57+40*index if entry['symbol'] in debug.ABSENT else
                         struct.unpack_from('<I', raw, 20+40*index+20)[0]+12)
        self.assertEqual({i for i, (a, b) in enumerate(zip(raw, marked)) if a != b},
                         expected)
        self.assertEqual(len(expected), 10)
        a, b = Coff(raw), Coff(marked)
        self.assertEqual(a.symbols, b.symbols)
        for entry in self.data['entries']:
            i = debug.fpo_slot(b, entry, True)
            before, after = a.sections[i], b.sections[i]
            if entry['symbol'] in debug.ABSENT:
                self.assertEqual(after, {**before, 'flags': debug.FPO_FLAGS | debug.LNK_REMOVE})
            else:
                self.assertEqual(after, {**before, 'data': FPO.pack(0, entry['byte_size'], 0, 0, 0)})
        with patch.object(debug, 'verify_bodies'):
            active = list(active_fpo_sections(b, self.original, debug.SOURCE))
            self.assertEqual(len(active), 3)
            self.assertTrue(all(s['data'] == FPO.pack(0, FPO.unpack(s['data'])[1], 0, 0, 0)
                                for _, s in active))

    def test_altered_missing_duplicate_or_previously_discarded_placeholders_fail(self):
        cases = [fpo_fixture(flags=debug.FPO_FLAGS | debug.LNK_REMOVE), fpo_fixture(kind=6),
                 fpo_fixture(entries=list(debug.REGIONS.items())[:-1]),
                 fpo_fixture(entries=list(debug.REGIONS.items())+[next(iter(debug.REGIONS.items()))])]
        raw = bytearray(fpo_fixture()); start = 20+40*len(debug.REGIONS)
        struct.pack_into('<H', raw, start+12, 0); cases.append(bytes(raw))
        raw = bytearray(fpo_fixture()); struct.pack_into('<I', raw, start+8, 1); cases.append(bytes(raw))
        for raw in cases:
            with self.subTest(size=len(raw)), patch.object(debug, 'verify_bodies'), self.assertRaises(ValueError):
                debug.bind_fpo_records(raw, self.original)

    def test_partial_or_discarded_present_frame_bindings_are_rejected(self):
        for entry in self.data['entries']:
            if entry['symbol'] not in debug.PRESENT: continue
            raw = bytearray(fpo_fixture()); coff = Coff(raw); index = debug.fpo_slot(coff, entry, False)
            payload = struct.unpack_from('<I', raw, 20+40*index+20)[0]
            struct.pack_into('<H', raw, payload+12, 0)
            with self.subTest(symbol=entry['symbol']), patch.object(debug, 'verify_bodies'), self.assertRaises(ValueError):
                debug.bind_fpo_records(bytes(raw), self.original)
            struct.pack_into('<I', raw, 20+40*index+36, debug.FPO_FLAGS | debug.LNK_REMOVE)
            with patch.object(debug, 'verify_bodies'), self.assertRaisesRegex(ValueError, 'unqualified'):
                debug.verify_discarded_fpo(Coff(bytes(raw)), index, self.original, debug.SOURCE)

    def test_foreign_owners_and_unqualified_workspace_rows_cannot_be_discarded(self):
        raw = fpo_fixture(flags=debug.FPO_FLAGS | debug.LNK_REMOVE)
        with self.assertRaisesRegex(ValueError, 'foreign source'):
            list(active_fpo_sections(Coff(raw), self.original, 'decomp/src/menu.c'))
        for name in ['_Lisa_InitRasterizerWorkspacePrimary', '_Lisa_InitRasterizerDispatch', '_foreign']:
            raw = fpo_fixture(entries=[(name, (0, 56))], flags=debug.FPO_FLAGS | debug.LNK_REMOVE)
            with self.subTest(symbol=name), patch.object(debug, 'verify_bodies'), self.assertRaises(ValueError):
                list(active_fpo_sections(Coff(raw), self.original, debug.SOURCE))

    def test_changed_existing_global_correspondences_fail(self):
        changed = dict(debug.BINDINGS); changed['_g_lisaRowOffsets'] += 4
        with self.assertRaisesRegex(ValueError, 'correspondence'):
            debug.verify_object(SimpleNamespace(), self.original, changed)

    def test_linked_absences_require_all_correct_function_owners(self):
        symbols = {name: dict(address=0x400000+rva, function=True, owner='lisa3d.obj')
                   for name, (rva, _) in debug.REGIONS.items()}
        symbols[debug.PUBLIC_BRIDGE] = dict(address=0x400000 + debug.PUBLIC_BRIDGE_RVA,
                                             function=True, owner='lisa3d.obj')
        result = debug.verify_linked(self.original, self.original, symbols)
        self.assertEqual(result['functions'], 10); self.assertEqual(result['omitted_debug_bytes'], 112)
        self.assertEqual(result['absent_records'], 7); self.assertEqual(result['corrected_parameter_records'], 3)
        entry = next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type == 3)
        for name, (rva, size) in debug.REGIONS.items():
            altered = bytearray(self.original)
            FPO.pack_into(altered, entry.PointerToRawData, rva-1, size+1, 0, 0, 0)
            with self.subTest(symbol=name), self.assertRaisesRegex(ValueError, 'FPO presence or fields'):
                debug.verify_linked(self.original, bytes(altered), symbols)
            for fault in ['missing', 'owner', 'function']:
                changed = deepcopy(symbols)
                if fault == 'missing': del changed[name]
                elif fault == 'owner': changed[name]['owner'] = 'other.obj'
                else: changed[name]['function'] = False
                with self.subTest(symbol=name, fault=fault), self.assertRaisesRegex(ValueError, 'owner differs'):
                    debug.verify_linked(self.original, self.original, changed)


if __name__ == '__main__': unittest.main()
