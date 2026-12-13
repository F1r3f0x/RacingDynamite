"""Control-flow boundaries and safe offline dashboard embedding."""
import copy
import json
import re
import sys
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from windows_dashboard import control_flow, render_dashboard


class DashboardTests(unittest.TestCase):
    def test_source_form_and_matching_are_independent_in_export(self):
        data = dict(target=dict(image_base='0x400000'), snapshot_id='test', scope='scope',
                    summary={}, functions=[dict(rva=0x1000, symbol_name='Foo',
                    source_path='decomp/src/foo.c', analysis_stage='reconstructed', byte_size=1,
                    code_ranges=[], matching=dict(state='relocation_match'),
                    implementation=dict(form='assembly', label='Assembly body'))])
        page = render_dashboard(data, b'', [])
        payload = json.loads(re.search(r'<script id="dashboard-data" type="application/json">(.*?)</script>',page,re.S)[1])
        self.assertEqual(payload['functions'][0]['implementation']['form'], 'assembly')
        self.assertEqual(payload['functions'][0]['matching']['state'], 'relocation_match')
        self.assertIn('C/C++ MATCHES', page)
        self.assertIn('ASSEMBLY BODY MATCHES', page)
        self.assertIn('Filter implementation form', page)

    def graph(self, code, ranges=None):
        fn = dict(rva=0x1000, code_ranges=ranges if ranges is not None else
                  [dict(rva=0x1000, byte_size=len(code))])
        sections = [dict(rva=0x1000, raw_offset=0, raw_size=len(code),
                         virtual_size=len(code), executable=True)]
        return control_flow(code, sections, fn, 0x400000)

    def test_conditional_branch_and_backward_loop(self):
        # test eax,eax; je return; dec eax; jmp entry; ret
        graph = self.graph(bytes.fromhex('85c0740348ebf9c3'))
        blocks = graph['blocks']
        self.assertEqual([b['rva'] for b in blocks], [0x1000, 0x1004, 0x1007])
        self.assertEqual(blocks[0]['edges'], [
            dict(target=0x1007, label='taken', external=False),
            dict(target=0x1004, label='not taken', external=False)])
        self.assertEqual(blocks[1]['edges'], [dict(target=0x1000, label='jump', external=False)])
        self.assertEqual(blocks[2]['edges'], [])

    def test_indirect_jump_stays_unresolved(self):
        block = self.graph(bytes.fromhex('ffe0'))['blocks'][0]
        self.assertEqual(block['edges'], [dict(target=None, label='jump', external=True)])

    def test_external_branch_is_not_connected_internally(self):
        block = self.graph(bytes.fromhex('eb7f'))['blocks'][0]
        self.assertTrue(block['edges'][0]['external'])
        self.assertEqual(block['edges'][0]['target'], 0x1081)

    def test_calls_do_not_split_basic_blocks(self):
        graph = self.graph(bytes.fromhex('e80000000090c3'))
        self.assertEqual(len(graph['blocks']), 1)
        self.assertEqual(len(graph['blocks'][0]['instructions']), 3)

    def test_disjoint_extents_do_not_invent_fallthrough(self):
        graph = self.graph(bytes.fromhex('90ccccccc3'), [
            dict(rva=0x1000, byte_size=1), dict(rva=0x1004, byte_size=1)])
        self.assertEqual(len(graph['blocks']), 2)
        self.assertEqual(graph['blocks'][0]['edges'], [dict(target=0x1001, label='next', external=True)])

    def test_missing_and_undecodable_ranges(self):
        self.assertTrue(self.graph(b'', [])['notes'])
        self.assertTrue(self.graph(b'\x0f')['notes'])
        self.assertFalse(self.graph(b'\x0f')['blocks'])

    def test_noninstruction_branch_target_stays_external(self):
        # jump into its own displacement byte
        graph = self.graph(bytes.fromhex('ebffc3'))
        self.assertTrue(graph['blocks'][0]['edges'][0]['external'])

    def test_recorded_code_in_nonexecutable_section_is_visible_with_note(self):
        graph = control_flow(b'\xc3', [dict(rva=0x1000, raw_offset=0,
            raw_size=1, virtual_size=1, executable=False)],
            dict(rva=0x1000, code_ranges=[dict(rva=0x1000, byte_size=1)]), 0x400000)
        self.assertEqual(graph['blocks'][0]['instructions'][0]['text'], 'ret')
        self.assertIn('non-executable', graph['notes'][0])

    def test_unsafe_symbols_cannot_close_data_script(self):
        name = '</script><script>alert(1)</script>'
        data = dict(target=dict(image_base='0x400000'), snapshot_id='test', scope=name,
                    summary={}, functions=[dict(rva=0x1000, symbol_name=name,
                    source_path=None, analysis_stage='named', byte_size=None,
                    code_ranges=[], matching=dict(state='unreviewed'))])
        original = copy.deepcopy(data)
        page = render_dashboard(data, b'', [])
        self.assertNotIn(name, page)
        self.assertIn('\\u003c/script\\u003e', page)
        self.assertNotIn('/*DASHBOARD_DATA*/', page)
        payload = re.search(r'<script id="dashboard-data" type="application/json">(.*?)</script>',
                            page, re.S).group(1)
        decoded = json.loads(payload)
        self.assertEqual(decoded['scope'], name)
        self.assertEqual(decoded['functions'][0]['name'], name)
        self.assertEqual(data, original)


if __name__ == '__main__':
    unittest.main()
