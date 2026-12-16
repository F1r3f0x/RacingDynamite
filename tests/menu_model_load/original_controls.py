"""Independent original facts, plus coverage counters for the reviewed cases."""
from oracle import DATA


def check(case, observation):
    kind, mode, count, size_a, size_b, fail, alignment = case
    final = observation['final']
    state = final['state_values']
    requests = final['allocations']
    controls = {'original_case': 1}
    if mode == 'pool-fail':
        assert final['result'] == 0xffffffff and final['pool'] == 0xffffffff
        assert not requests and not final['helpers']
        assert state[6:22] == list(range(0x98760001, 0x98760011))
        controls['pool_failure_before_input_reads'] = 1
    if final['termination'] == 'fault':
        assert len(final['faults']) == 1
        controls['first_fault'] = 1
    if mode == 'sprite-next-fault':
        assert state[6:22] == list(range(1, 17))
        assert not requests and final['faults'][0][1:] == (DATA + 4096, 4)
        controls['seventeenth_sprite_word_fault'] = 1
    if mode == 'normal':
        copied = min(count, 16)
        assert state[6:22] == [0x87650001+i if i < copied else 0x98760001+i
                               for i in range(16)]
        controls['sprite_prefix_and_retained_tail'] = 1
    if kind == 'leading' and mode == 'normal' and not fail:
        assert final['result'] == 3 and final['normalized_presequence_fields'] == 2
        assert requests == [[7, 6], [7, 24], [7, 16], [7, 36]]
        assert [r[0] for r in final['helpers']] == [
            'size-a', 'size-b', 'size-a', 'size-a', 'descriptors']
        controls['leading_descriptor_and_allocation_order'] = 1
    if kind == 'mixed' and mode == 'normal' and not fail:
        assert requests == [[7, 28], [7, 32], [7, 6], [7, 24], [7, 16], [7, 36]]
        assert [r[0] for r in final['helpers']] == [
            'size-a', 'li02', 'size-b', 'size-a', 'li03', 'size-a', 'descriptors']
        controls['all_tag_families_and_child_order'] = 1
    if kind in ('li02', 'li03') and fail == 1:
        assert final['result'] == 0 and len(requests) == 5
        assert state[5 if kind == 'li02' else 2] == 0
        controls['child_failure_ignored'] = 1
    if fail and kind in ('empty', 'model', 'leading', 'normal'):
        assert final['result'] == 0xffffffff and len(requests) == fail
        assert state[[3, 23, 4, 0][fail-1]] == 0
        assert not any(r[0] == 'descriptors' for r in final['helpers'])
        controls['partial_workspace_failure'] = 1
    if mode == 'pool-refresh':
        assert final['result'] == 0 and final['pool'] == 0xffffffff
        assert requests == [[0xffffffff, n] for n in (6, 24, 16, 0)]
        controls['cached_pool_result_then_live_allocations'] = 1
    if mode == 'alloc-refresh':
        assert requests == [[7, 6], [23, 44], [23, 18], [23, 0]]
        assert (final['pool'], state[22], state[1]) == (23, 44, 18)
        controls['live_capacities_and_pool_after_allocation'] = 1
    if kind == 'empty' and mode == 'normal' and not fail:
        signed = size_a if size_a < 0x80000000 else size_a-0x100000000
        quotient = (abs(signed)//4) * (-1 if signed < 0 else 1)
        assert requests == [[7, quotient & 0xffffffff], [7, size_a], [7, size_b], [7, 0]]
        assert (state[22], state[1]) == (size_a, size_b)
        controls['signed_quarter_and_no_capacity_reset'] = 1
    if mode == 'backward':
        assert final['result'] == 1 and requests == [[7, 6], [7, 24], [7, 16], [7, 12]]
        assert final['normalized_presequence_fields'] == 2
        controls['backward_modular_traversal'] = 1
    if mode == 'bounded':
        assert final['termination'] == 'bounded' and not requests
        assert len(final['helpers']) == 8
        controls['semantic_bounded_cycle'] = 1
    if mode == 'child-header-change':
        assert final['result'] == 0xffffffff
        assert not any(r[0] == 'descriptors' for r in final['helpers'])
        controls['header_reloaded_after_child'] = 1
    return controls
