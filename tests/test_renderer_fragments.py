"""Check whole semantic assembler provenance and strict orphan-span retention."""
from copy import deepcopy
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import renderer_fragments as rf
from matching_core import Coff
from windows_tracking import load_target


class RendererFragmentTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.bundle = rf.build()
        cls.manifest = rf.validate_bundle(cls.bundle)
        cls.raw = (rf.ROOT / cls.manifest['raw_object']).read_bytes()
        cls.ordered = (rf.ROOT / cls.manifest['object']).read_bytes()
        cls.original = load_target()[1]

    def test_two_fresh_assemblies_reproduce_all_complete_source_instructions(self):
        second = rf.validate_bundle(rf.build())
        self.assertEqual(self.raw, (rf.ROOT / second['raw_object']).read_bytes())
        self.assertEqual(self.ordered, (rf.ROOT / second['object']).read_bytes())
        parts = rf.contributions(self.ordered, ordered=True)
        self.assertEqual(parts, rf.contributions((rf.ROOT / second['object']).read_bytes(), ordered=True))
        self.assertEqual([len(data) for _, data in parts], [97, 78])
        self.assertEqual(parts[0][1][19:], parts[1][1])
        self.assertEqual(self.manifest['validation']['instruction_bytes'], 175)
        self.assertEqual(self.manifest['validation']['callable_function_matches'], 0)
        self.assertFalse(self.manifest['validation']['original_instruction_bytes_used'])
        self.assertFalse(self.manifest['validation']['exact_executable_equality'])

    def test_source_rejects_instruction_payloads_includes_padding_and_fake_return(self):
        source = (rf.ROOT / rf.SOURCE).read_text()
        for line in ('.byte 0x90', '.long 0x90909090', '.incbin "original.exe"',
                     '.include "payload.asm"', '.p2align 4', '.org 1000', '.zero 10',
                     '.fill 20', 'ret'):
            with self.subTest(line=line), self.assertRaises(ValueError):
                rf.validate_source(source + '\n' + line)

    def test_metadata_adapter_preserves_entire_assembler_unit(self):
        self.assertEqual(rf.contributions(self.raw), rf.contributions(self.ordered, ordered=True))
        self.assertEqual([s['data'] for s in Coff(self.raw).sections],
                         [s['data'] for s in Coff(self.ordered).sections])
        self.assertEqual(rf.orderable_object(self.raw), self.ordered)

    def test_extra_storage_and_extra_instructions_are_rejected(self):
        pointer = struct.unpack_from('<I', self.raw, 20 + 3 * 40 + 20)[0]
        for index in (0, 1, 2):
            raw = bytearray(self.raw)
            struct.pack_into('<II', raw, 20 + index * 40 + 16, 1, pointer)
            with self.subTest(section=index), self.assertRaises(ValueError):
                rf.contributions(bytes(raw))

    def test_short_padded_or_writable_fragment_sections_are_rejected(self):
        for value, offset in ((96, 16), (98, 16), (0xe0100020, 36), (0x40100040, 36)):
            raw = bytearray(self.raw)
            struct.pack_into('<I', raw, 20 + 3 * 40 + offset, value)
            with self.subTest(value=value, field=offset), self.assertRaises(ValueError):
                rf.contributions(bytes(raw))

    def test_public_labels_cannot_be_callable_shifted_undefined_or_duplicated(self):
        pointer = struct.unpack_from('<I', self.raw, 8)[0]
        for fault in ('function', 'shift', 'undefined', 'duplicate', 'storage'):
            raw = bytearray(self.raw)
            if fault == 'function': struct.pack_into('<H', raw, pointer + 14, 0x20)
            elif fault == 'shift': struct.pack_into('<I', raw, pointer + 8, 1)
            elif fault == 'undefined': struct.pack_into('<h', raw, pointer + 12, 0)
            elif fault == 'duplicate': raw[pointer:pointer + 8] = raw[pointer + 18:pointer + 26]
            elif fault == 'storage': raw[pointer + 16] = 3
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                rf.contributions(bytes(raw))

    def test_comdat_selection_is_metadata_and_must_remain_exact(self):
        pointer, count = struct.unpack_from('<II', self.ordered, 8)
        self.assertEqual(count, 6)
        raw = bytearray(self.ordered)
        raw[pointer + 18 + 14] = 2
        with self.assertRaises(ValueError): rf.contributions(bytes(raw), ordered=True)
        raw = bytearray(self.ordered)
        records = [self.ordered[pointer + i * 18:pointer + (i + 1) * 18] for i in range(6)]
        raw[pointer:pointer + 6 * 18] = b''.join(records[i] for i in (2, 5, 0, 1, 3, 4))
        with self.assertRaisesRegex(ValueError, 'precede'):
            rf.contributions(bytes(raw), ordered=True)

    def test_instruction_tampering_fails_complete_original_comparison(self):
        parts = rf.contributions(self.ordered, ordered=True)
        for index in (0, 1):
            changed = list(parts)
            row, data = changed[index]
            changed[index] = (row, data[:-1] + bytes([data[-1] ^ 1]))
            with self.subTest(span=index), self.assertRaises(ValueError):
                rf.authenticate(changed, self.original)

    def test_bundle_rejects_stale_source_inputs(self):
        with patch('renderer_fragments.input_hashes', return_value={}):
            with self.assertRaisesRegex(ValueError, 'Stale'): rf.validate_bundle(self.bundle)

    def test_bundle_rejects_forged_commands_missing_artifacts_and_claims(self):
        path = self.bundle.parent / ('negative-' + uuid.uuid4().hex + '.json')
        try:
            for fault in ('commands', 'artifacts', 'tools', 'validation', 'object'):
                data = deepcopy(self.manifest)
                if fault == 'commands': data['commands'][0].insert(1, '-O2')
                elif fault == 'artifacts': data['artifacts'].pop(next(iter(data['artifacts'])))
                elif fault == 'tools': data['tools']['as']['sha256'] = '0' * 64
                elif fault == 'validation': data['validation']['callable_function_matches'] = 2
                elif fault == 'object': data['object'] = data['raw_object']
                path.write_text(json.dumps(data))
                with self.subTest(fault=fault), self.assertRaises(ValueError): rf.validate_bundle(path)
        finally:
            path.unlink(missing_ok=True)

    def test_tools_require_authenticated_host_and_binary_hashes(self):
        lock = json.loads((rf.ROOT / 'decomp/toolchain.lock.json').read_text())
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory); (root / 'decomp').mkdir()
            for fault in ('host', 'missing', 'hash', 'runtime_hash'):
                data = deepcopy(lock)
                if fault == 'host': data['renderer_fragments']['host_platform'] = 'unsupported'
                elif fault == 'missing': data['renderer_fragments']['tools']['as']['path'] = str(root / 'missing-as')
                elif fault == 'hash': data['renderer_fragments']['tools']['as']['sha256'] = '0' * 64
                elif fault == 'runtime_hash':
                    name = next(iter(data['renderer_fragments']['runtime_files']))
                    data['renderer_fragments']['runtime_files'][name] = '0' * 64
                (root / 'decomp/toolchain.lock.json').write_text(json.dumps(data))
                with self.subTest(fault=fault), self.assertRaises(ValueError): rf.locked_tools(root)

    def test_coverage_requires_fresh_whole_span_provenance_and_does_not_certify_image(self):
        import code_coverage
        original_only = code_coverage.validate()
        self.assertEqual(original_only['byte_categories']['unproduced_renderer_fragment'], 175)
        compiled = code_coverage.validate(renderer_bundle=self.bundle)
        self.assertEqual(compiled['byte_categories']['unproduced_renderer_fragment'], 0)
        self.assertEqual(compiled['byte_categories']['source_renderer_fragment'], 175)
        self.assertFalse(compiled['all_instruction_bytes_source_built'])
        self.assertFalse(compiled['exact_executable_equality'])
