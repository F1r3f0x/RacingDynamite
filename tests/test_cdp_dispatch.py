import struct
import sys
import unittest
import tempfile
from copy import deepcopy
from pathlib import Path
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import cdp_dispatch as cdp


class SpanFixture:
    def __init__(self):
        self.symbols = {
            1: dict(name=cdp.TABLE, section=1, value=0, storage=2, type=0),
            2: dict(name=cdp.STREAM, section=1, value=1024, storage=2, type=0),
            3: dict(name=cdp.ENTRY, section=0, value=0, storage=2, type=0),
        }
        self.sections = [dict(flags=0xc0400040, size=1028,
                              data=cdp.render(0),
                              relocations=[(i * 4, cdp.ENTRY, 6) for i in range(256)])]


class CdpDispatchTests(unittest.TestCase):
    def setUp(self):
        self.coff = SpanFixture()

    def reject(self):
        with self.assertRaises(ValueError):
            cdp.compiled_record(self.coff, 0x499abc)

    def test_gate_requires_complete_manifest_when_recipe_is_present(self):
        from workflow import check_cdp_dispatch
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'tools').mkdir()
            (root / 'tools/cdp_dispatch.py').write_text('# adopted check\n')
            with self.assertRaisesRegex(ValueError, 'one complete production manifest'):
                check_cdp_dispatch(root, {'artifacts': {}})

    def test_semantic_opcode_targets_and_null_slot(self):
        values = struct.unpack('<257I', cdp.render(0x499abc))
        self.assertEqual(values[:246], (0x499b54,) * 246)
        self.assertEqual(values[246:256], (0x499ad8, 0x499ae4, 0x499aed, 0x499af6,
                                         0x499aff, 0x499b08, 0x499b18, 0x499b2b,
                                         0x499b3e, 0x499b5d))
        self.assertEqual(values[256], 0)

    def test_complete_compiled_span(self):
        data, placement = cdp.compiled_record(self.coff, 0x499abc)
        self.assertEqual(data, cdp.render(0x499abc))
        self.assertEqual(placement['stream_offset'] - placement['table_offset'], 1024)
        self.assertEqual(placement['pointer_relocations'], 256)

    def literal_fixture(self):
        import pefile
        from windows_tracking import load_target
        names = ('$T28132', '$T28173')
        coff = SimpleNamespace(
            symbols={i: dict(name=name, section=1, value=i * 8, storage=3, type=0)
                     for i, name in enumerate(names)},
            sections=[dict(flags=0x40000040, size=16, data=struct.pack('<dd', 0.0, 0.01),
                           relocations=[])])
        config = dict(global_symbols={names[0]: dict(va=0x479140),
                                      names[1]: dict(va=0x479200)})
        return coff, config, pefile.PE(data=load_target()[1])

    def test_current_private_literals_bind_original_data_and_operands(self):
        coff, config, original = self.literal_fixture()
        bindings = cdp.validate_literals(coff, config, original)
        self.assertEqual([b['symbol'] for b in bindings], ['$T28132', '$T28173'])
        self.assertEqual([b['original_va'] for b in bindings], ['0x479140', '0x479200'])

    def test_private_literal_validation_rejects_changed_identity_or_storage(self):
        coff, config, original = self.literal_fixture()
        for fault in ('stale_name', 'stale_binding', 'value', 'address', 'duplicate',
                      'external', 'storage_class', 'code_type', 'writable',
                      'executable', 'truncated', 'relocation'):
            with self.subTest(fault=fault):
                candidate, recipe = deepcopy(coff), deepcopy(config)
                section = candidate.sections[0]
                if fault == 'stale_name':
                    candidate.symbols[0]['name'] = '$T28122'
                elif fault == 'stale_binding':
                    recipe['global_symbols']['$T28122'] = recipe['global_symbols'].pop('$T28132')
                elif fault == 'value':
                    section['data'] = struct.pack('<dd', 1.0, 0.01)
                elif fault == 'address':
                    recipe['global_symbols']['$T28132']['va'] += 8
                elif fault == 'duplicate':
                    candidate.symbols[2] = dict(candidate.symbols[0])
                elif fault == 'external':
                    candidate.symbols[0]['section'] = -1
                elif fault == 'storage_class':
                    candidate.symbols[0]['storage'] = 2
                elif fault == 'code_type':
                    candidate.symbols[0]['type'] = 0x20
                elif fault == 'writable':
                    section['flags'] |= 0x80000000
                elif fault == 'executable':
                    section['flags'] |= 0x20000020
                elif fault == 'truncated':
                    section['data'] = section['data'][:-1]
                elif fault == 'relocation':
                    section['relocations'] = [(0, '_foreign', 6)]
                with self.assertRaises(ValueError):
                    cdp.validate_literals(candidate, recipe, original)

    def test_changed_handler_addend(self):
        data = bytearray(self.coff.sections[0]['data'])
        struct.pack_into('<I', data, 246 * 4, 29)
        self.coff.sections[0]['data'] = bytes(data)
        self.reject()

    def test_changed_saved_stream_initializer(self):
        self.coff.sections[0]['data'] = self.coff.sections[0]['data'][:-4] + b'\x01\0\0\0'
        self.reject()

    def test_missing_relocation(self):
        self.coff.sections[0]['relocations'].pop()
        self.reject()

    def test_foreign_relocation_target(self):
        self.coff.sections[0]['relocations'][0] = (0, '_foreign', 6)
        self.reject()

    def test_wrong_relocation_kind(self):
        self.coff.sections[0]['relocations'][0] = (0, cdp.ENTRY, 20)
        self.reject()

    def test_relocation_in_saved_stream(self):
        self.coff.sections[0]['relocations'].append((1024, cdp.ENTRY, 6))
        self.reject()

    def test_relocation_crossing_span_boundary(self):
        self.coff.sections[0]['relocations'].insert(0, (-1, cdp.ENTRY, 6))
        self.reject()

    def test_readonly_backing(self):
        self.coff.sections[0]['flags'] &= ~0x80000000
        self.reject()

    def test_executable_backing(self):
        self.coff.sections[0]['flags'] |= 0x20000020
        self.reject()

    def test_bss_or_truncated_payload(self):
        self.coff.sections[0]['data'] = b''
        self.reject()

    def test_nonadjacent_saved_stream(self):
        self.coff.symbols[2]['value'] += 4
        self.reject()

    def test_duplicate_common_saved_stream(self):
        self.coff.symbols[4] = dict(name=cdp.STREAM, section=0, value=4, storage=2, type=0)
        self.reject()

    def test_foreign_interior_symbol(self):
        self.coff.symbols[4] = dict(name='_foreign', section=1, value=4, storage=2, type=0)
        self.reject()

    def test_exact_coff_section_auxiliary_record_is_metadata(self):
        self.coff.symbols[4] = dict(name='.data', section=1, value=0, storage=3, type=0,
                                    aux=struct.pack('<IH', 1028, 256) + bytes(12))
        self.assertEqual(cdp.compiled_record(self.coff, 0x499abc)[0], cdp.render(0x499abc))

    def test_foreign_section_record_cannot_hide_storage(self):
        self.coff.symbols[4] = dict(name='.data', section=1, value=0, storage=3, type=0,
                                    aux=struct.pack('<IH', 1024, 255) + bytes(12))
        self.reject()

    def test_extra_initialized_bytes_are_not_trimmed(self):
        self.coff.sections[0]['size'] += 4
        self.coff.sections[0]['data'] += bytes(4)
        self.reject()

    def test_code_address_view_cannot_provide_storage(self):
        self.coff.symbols[3]['section'] = 1
        self.reject()


if __name__ == '__main__':
    unittest.main()
