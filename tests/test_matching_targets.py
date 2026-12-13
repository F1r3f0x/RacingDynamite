"""Recovery ordering must use authenticated extents and never hide source debt."""
from contextlib import redirect_stdout
import copy
import io
import json
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
from workflow import matching_targets, show_targets


def function(rva, size, *, form='c', state='different', fresh=True):
    return dict(rva=rva, byte_size=size, symbol_name=f'Function_{rva:x}',
                source_path='decomp/src/owner.c',
                code_ranges=[dict(rva=rva, byte_size=size)] if size else [],
                matching=dict(state=state, fresh=fresh, rebuilt_size=1),
                implementation=dict(form=form))


def snapshot(*functions):
    return dict(snapshot_id='test fixture', functions=list(functions))


class MatchingTargetsTests(unittest.TestCase):
    def test_original_size_and_rva_order_ignore_rebuilt_size(self):
        data=snapshot(function(0x2000, 100), function(0x1040, 20), function(0x1000, 20))
        data['functions'][0]['matching']['rebuilt_size']=0
        self.assertEqual([r['rva'] for r in matching_targets(data)['ranked']], [0x1000, 0x1040, 0x2000])

    def test_discontiguous_size_sums_complete_ranges_without_gaps(self):
        first=function(0x1000, 15)
        first['code_ranges']=[dict(rva=0x1000, byte_size=5), dict(rva=0x2000, byte_size=10)]
        result=matching_targets(snapshot(first, function(0x1100, 16)))
        self.assertEqual([(r['rva'],r['original_bytes']) for r in result['ranked']], [(0x1000,15),(0x1100,16)])

    def test_only_fresh_assembly_free_matches_leave_default_backlog(self):
        data=snapshot(*(function(0x1000+32*i, 16, form=form, state='relocation_match')
                        for i,form in enumerate(('c','hybrid','assembly','unknown'))))
        result=matching_targets(data)
        self.assertEqual([r['form'] for r in result['ranked']], ['hybrid','assembly','unknown'])

    def test_stale_or_missing_freshness_cannot_hide_a_target(self):
        stale=function(0x1000, 20, state='relocation_match', fresh=False)
        missing=function(0x1100, 20, state='relocation_match')
        del missing['matching']['fresh']
        self.assertEqual([r['state'] for r in matching_targets(snapshot(stale,missing))['ranked']], ['unreviewed']*2)

    def test_nonmatching_view_includes_blocked_and_unreviewed(self):
        data=snapshot(function(0x1000, 10, form='assembly', state='relocation_match'),
                      function(0x1100, 20, state='blocked'),
                      function(0x1200, 30, state='relocation_match', fresh=False))
        self.assertEqual([r['state'] for r in matching_targets(data,nonmatching_only=True)['ranked']], ['blocked','unreviewed'])

    def test_stale_unranked_target_blocks_milestone_and_all_target_plans_before_limit(self):
        from workflow import target_view
        data = snapshot(function(0x1000, 6), function(0x1010, None, fresh=False))
        with patch('workflow.audit', return_value=data):
            for milestone in (True, False):
                with self.subTest(milestone=milestone), self.assertRaisesRegex(ValueError, '0x1010'):
                    target_view(Path('.'), nonmatching_only=milestone, limit=1, require_fresh=True)

    def test_runtime_provenance_never_becomes_source_work(self):
        vendor=function(0x1000, 10)
        vendor.update(classification='crt',runtime_provider='locked library')
        self.assertEqual(matching_targets(snapshot(vendor))['ranked'], [])

    def test_unknown_extent_visible_without_inventing_a_size(self):
        unknown=function(0x1000, None)
        result=matching_targets(snapshot(unknown,function(0x1100,20)))
        self.assertEqual(len(result['ranked']), 1)
        self.assertIsNone(result['unranked'][0]['original_bytes'])
        self.assertIn('Authenticate', result['unranked'][0]['reason'])

    def test_inconsistent_or_overlapping_ranges_fail_closed(self):
        bad=function(0x1000, 21)
        bad['code_ranges'][0]['byte_size']=20
        with self.assertRaisesRegex(ValueError,'disagree'):
            matching_targets(snapshot(bad))
        bad['code_ranges'].append(dict(rva=0x1001, byte_size=1))
        with self.assertRaisesRegex(ValueError,'nonoverlapping'):
            matching_targets(snapshot(bad))

    def test_milestone_json_resumes_beyond_twenty_targets(self):
        functions = [function(n, 16) for n in range(100, 125)]
        data = snapshot(*functions, function(200, 16, form='assembly', state='relocation_match'))
        with patch('workflow.audit', return_value=data), redirect_stdout(io.StringIO()) as output:
            show_targets(nonmatching_only=True, as_json=True)
        self.assertEqual([f['rva'] for f in json.loads(output.getvalue())['ranked']], list(range(100, 125)))

    def test_limit_is_applied_after_sorting_and_keeps_unranked_visible(self):
        data=snapshot(function(0x2000,30),function(0x1000,20),function(0x3000,None))
        before=copy.deepcopy(data)
        for limit,expected in ((1,[20]),(0,[20,30])):
            with patch('workflow.audit',return_value=data),redirect_stdout(io.StringIO()) as output:
                show_targets(limit=limit,as_json=True)
            result=json.loads(output.getvalue())
            self.assertEqual([r['original_bytes'] for r in result['ranked']],expected)
            self.assertEqual(result['ranked_total'],2)
            self.assertEqual(len(result['unranked']),1)
        self.assertEqual(data,before)
        with self.assertRaisesRegex(ValueError,'nonnegative'):
            show_targets(limit=-1)


if __name__=='__main__':
    unittest.main()
