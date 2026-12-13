from pathlib import Path
import sys
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))
from lisa_port_contract import mutate_statement
from port_behavior import replay_contracts
from port_status import progress


class MutationTests(unittest.TestCase):
    def test_only_named_definition_and_code_tokens_are_changed(self):
        neighbor = b'void other(void) { command = command->next; }\r\n'
        text = (neighbor + b'void target(void)\r\n{\r\n'
                b'/* command = command->next; */\r\nputs("command = command->next;");\r\n'
                b'command  = command /* retained */ -> next;\r\n}\r\n' + neighbor)
        result = mutate_statement(text, 'target', 'command = command->next;', 'command->', '')
        self.assertEqual(result, text.replace(b'command /* retained */ ->', b' /* retained */ '))

    def test_missing_duplicate_and_member_assignment_fail_closed(self):
        statement = 'a = f(z2);'
        for body in ('/* a = f(z2); */', 'other.a = f(z2);', statement*2):
            with self.subTest(body=body), self.assertRaisesRegex(ValueError, 'mutation site'):
                mutate_statement(('void target(void) {'+body+'}').encode(), 'target', statement, 'z2', 'z1')
        with self.assertRaisesRegex(ValueError, 'definition'):
            mutate_statement(b'void other(void) { a = f(z2); }', 'target', statement, 'z2', 'z1')


class OwnerReplayTests(unittest.TestCase):
    def test_one_fresh_build_per_owner_per_qualification(self):
        records = {i: dict(rva=i, owner=owner) for i, owner in enumerate(('a.c','b.c','a.c'))}
        with patch('port_behavior.build_contract_owner', side_effect=['a1','b1','a2','b2']) as build, \
                patch('port_behavior.replay', side_effect=lambda root, row, prod, link, manifest: manifest) as replay:
            self.assertEqual(replay_contracts(ROOT, records, 'prod', 'link'), ['a1','b1','a1'])
            self.assertEqual(replay_contracts(ROOT, records, 'prod', 'link'), ['a2','b2','a2'])
        self.assertEqual(build.call_count, 4)
        self.assertEqual(replay.call_count, 6)


class ProgressTests(unittest.TestCase):
    def test_union_excludes_cpp_assembly_hybrid_and_unreviewed_c(self):
        forms = ['c','c','c','c','c','hybrid','assembly']
        matches = {0, 1, 4, 5}
        rows = [dict(rva=i, symbol='f'+str(i), implementation=dict(form=form), original_size=i+1,
                     state='relocation_match' if i in matches else 'different') for i, form in enumerate(forms)]
        receipt = dict(cpp_migration_rvas=[4], states=dict(different=3, relocation_match=4), byte_union=11)
        owners = {i:'f.cpp' if i == 4 else 'f.c' for i in range(len(rows))}
        counts, functions = progress(rows, owners, receipt, {1, 2})
        self.assertEqual((counts['verified_pure_c'], counts['pure_c_byte_matches'],
                          counts['behavioral_acceptances'], counts['remaining']), (3, 2, 2, 4))
        self.assertEqual([r['category'] for r in functions],
                         ['verified_c']*3 + ['unreviewed_c','cpp','hybrid','assembly'])
        with self.assertRaisesRegex(ValueError, 'inventory'):
            progress(rows[:-1], owners, receipt, {1, 2})
        with self.assertRaisesRegex(ValueError, 'pure C'):
            progress(rows, owners, receipt, {4})
