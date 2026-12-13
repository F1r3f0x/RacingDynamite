"""Source-form accounting never turns assembly, macros or stale claims into C progress."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
from source_forms import forms_from_texts, enforce_c_first, revision_forms, summarize
from windows_tracking import union_size


class SourceFormTests(unittest.TestCase):
    def form(self, text, headers=None, name='Foo'):
        functions = [dict(rva=1, symbol_name=name, source_path='decomp/src/foo.c')]
        return forms_from_texts(functions, {'decomp/src/foo.c': text, **(headers or {})})[1]['form']

    def test_plain_comments_and_strings_do_not_claim_assembly(self):
        self.assertEqual(self.form('int Foo(void) { /* __asm */ puts("_asm"); return 1; }'), 'c')

    def test_inline_and_empty_barriers_are_hybrid(self):
        for body in ('__asm { mov eax, 1 }', '_asm nop', '__asm { }'):
            self.assertEqual(self.form('int Foo(void) { '+body+' return 1; }'), 'hybrid')

    def test_naked_attributes_are_adjacent_not_borrowed_from_previous_function(self):
        self.assertEqual(self.form('__declspec(naked)\nint Foo(void) { __asm ret }'), 'assembly')
        self.assertEqual(self.form('__declspec(naked) int Foo(void) { __asm ret }'), 'assembly')
        self.assertEqual(self.form('__declspec(naked) int Other(void) { __asm ret }\nint Foo(void) { return 1; }'), 'c')
        self.assertEqual(self.form('__declspec(naked)\n/* comment\n */\n__declspec(noinline)\nint Foo(void) { __asm ret }'), 'assembly')

    def test_transitive_and_conditional_macros_cannot_hide_assembly(self):
        headers = {'decomp/include/test.h': '#define ASM_BODY() __asm { }\n#define BRIDGE() ASM_BODY()\n'}
        self.assertEqual(self.form('int Foo(void) { BRIDGE(); return 1; }', headers), 'hybrid')
        self.assertEqual(self.form('#define NATIVE __declspec(naked)\nNATIVE int Foo(void) { __asm ret }'), 'assembly')
        self.assertEqual(self.form('#if 0\n#define BRIDGE() __asm nop\n#else\n#define BRIDGE() 0\n#endif\nint Foo(void) { return BRIDGE(); }'), 'hybrid')

    def test_inline_helpers_propagate_but_out_of_line_calls_do_not(self):
        self.assertEqual(self.form('static __inline int Helper(void) { __asm nop return 1; }\nint Foo(void) { return Helper(); }'), 'hybrid')
        self.assertEqual(self.form('__declspec(naked) int Helper(void) { __asm ret }\nint Foo(void) { return Helper(); }'), 'c')

    def test_unknown_duplicate_and_assembly_owners(self):
        self.assertEqual(self.form('int Other(void) { return 1; }'), 'unknown')
        self.assertEqual(self.form('int Foo(void) {return 1;}\nint Foo(void) {return 2;}'), 'unknown')
        rows = [dict(rva=1, symbol_name='Foo', source_path='decomp/src/foo.asm')]
        self.assertEqual(forms_from_texts(rows, {'decomp/src/foo.asm': 'Foo PROC\nret\nFoo ENDP'})[1]['form'], 'assembly')

    def test_only_current_matches_count_and_range_unions_are_not_summed(self):
        rows = [dict(implementation=dict(form=form), matching=dict(state=state),
                     code_ranges=[dict(rva=rva, byte_size=8)]) for form,state,rva in
                [('c','relocation_match',10),('c','relocation_match',12),('hybrid','different',20),
                 ('assembly','relocation_match',10),('unknown','unreviewed',30)]]
        result = summarize(rows, union_size)
        self.assertEqual(result['c']['matching_functions'], 2)
        self.assertEqual(result['c']['matched_code_bytes'], 10)
        self.assertEqual(result['assembly']['matched_code_bytes'], 8)
        self.assertEqual(result['hybrid']['matching_functions'], 0)

    def test_c_recovery_is_monotonic_without_waiving_byte_matches(self):
        for old in ('c','hybrid','assembly'):
            for new in ('c','hybrid','assembly','unknown'):
                if ['c','hybrid','assembly','unknown'].index(new) > ['c','hybrid','assembly'].index(old):
                    with self.subTest(old=old,new=new), self.assertRaises(ValueError):
                        enforce_c_first({1:dict(form=old)}, {1:dict(form=new)})
                else:
                    enforce_c_first({1:dict(form=old)}, {1:dict(form=new)})
        with self.assertRaises(ValueError): enforce_c_first({1:dict(form='c')}, {})

    def test_revision_baseline_reads_committed_sources_and_headers(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary); source = root/'decomp/src/foo.c'; source.parent.mkdir(parents=True)
            source.write_text('int Foo(void) {return 1;}\n')
            def git(*args):
                return subprocess.check_output(['git','-C',str(root),*args],stderr=subprocess.DEVNULL)
            git('init'); git('add','decomp/src/foo.c')
            git('-c','user.name=Fixture','-c','user.email=fixture@example.invalid','commit','-m','fixture')
            source.write_text('__declspec(naked) int Foo(void) { __asm ret }\n')
            functions=[dict(rva=1,symbol_name='Foo',source_path='decomp/src/foo.c')]
            self.assertEqual(revision_forms(root,'HEAD',functions)[1]['form'],'c')


if __name__ == '__main__': unittest.main()
