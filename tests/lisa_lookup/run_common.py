"""Run one reviewed entry, its scoped mutation and both real native game callers."""
import argparse
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
import port_leaf_contract as leaf
from lisa_left_clamp import native_binding  # production COFF packet-loop publication
from port_behavior import build_contract_owner
from table_init.contract import digest
from dispatch import (Dispatch, ENTRIES, OWNER, CHILDREN, HUB, POINT, LOOKUP, CLEAR,
                      TRIANGLE, ROWS, LEFT, RIGHT, check_link)
from oracle import Oracle

SPECS = {
    POINT: ('lisa-palette-point-v1', (
        'lookup = (uint32_t)(uintptr_t)g_lisaRasterCommandLookup + (color << 8) + shade;',
        'color << 8', 'color << 7')),
    LOOKUP: ('lisa-lookup-point-v1', (
        'lookup = page | (color << 8) | *(volatile uint8_t *)(uintptr_t)output;',
        'color << 8', 'color << 7')),
    CLEAR: ('lisa-rectangle-clear-v1', ('block[1] = fill;', 'fill', 'fill ^ 1u')),
    TRIANGLE: ('lisa-lookup-triangle-v1', (
        'work->lookup_word = (lookup & 0xffff00ffu) | (color << 8);', 'color << 8', 'color << 7')),
    ROWS: ('lisa-lookup-rows-v1', (
        'lookup = work->lookup_word & 0xffffff00u;', '0xffffff00u', '0xfffffe00u')),
    LEFT: ('lisa-lookup-left-v1', (
        'g_lisaRasterLookupTriangleWork.left_x16_16 = start + fraction * LISA_LOOKUP_SAR8(step);',
        'start', '(start + 65536u)')),
    RIGHT: ('lisa-lookup-right-v1', (
        'g_lisaRasterLookupTriangleWork.right_x16_16 = start + fraction * LISA_LOOKUP_SAR8(step);',
        'start', '(start + 65536u)')),
}


def header(inputs):
    def array(values):
        return '{' + ','.join(f'0x{x & 0xffffffff:x}u' for x in values) + '}'

    lines = ['static const Reference cases[] = {']
    for case, status, work, pixels in inputs:
        assert 0 < len(case['packets']) <= 5 and all(len(cmd) <= 9 for cmd in case['packets'])
        lines.append('{' + array(case['clip']) + ',' + str(len(case['packets'])) + ',{')
        lines.extend(array(cmd) + ',' for cmd in case['packets'])
        lines.append('},' + f'0x{status:x}u,' + array(struct.unpack('<18I', work)) + ',{')
        for off in range(0, len(pixels), 32):
            lines.append(','.join(map(str, pixels[off:off + 32])) + ',')
        lines.append('}},')
    lines.append('};')
    return '\n'.join(lines) + '\n'


def native_lists(oracle, native):
    def compare(out, variants, report, fixture, *args):
        inputs = oracle.native_inputs
        assert inputs
        expected = header(inputs)
        (out / 'reference.h').write_text(expected)
        driver = out / 'caller.c'
        driver.write_bytes(fixture.read_bytes())
        results = native(out, variants, report, driver, *args)
        for name, result in results.items():
            folder = out / name
            evidence = check_link(folder / 'smoke.exe', folder / 'smoke.map', oracle.dispatch.names)
            log = (folder / 'run.log').read_text().splitlines()
            if name == 'candidate':
                assert result['exit_code'] == 0 and log == [f'menu {len(inputs)} race {len(inputs)}'], log
            else:
                assert name == 'negative' and result['exit_code'] == 181
                assert log in (['raster mismatch 0 0 1 0'], ['raster mismatch 0 0 1 1']), log
            result.update(dispatch=evidence, production=oracle.dispatch.production_check, log=log,
                          reference_sha256=digest(expected.encode()), fixture_sha256=digest(driver.read_bytes()),
                          references=[dict(commands=c['packets'], bounds=c['clip'], status=status,
                                           pixels=digest(pixels), work=digest(work))
                                      for c, status, work, pixels in inputs])
        return results
    return compare


def execute(rva):
    parser = argparse.ArgumentParser(add_help=False)
    parser.add_argument('--owner-manifest', type=Path)
    parser.add_argument('--production-link', type=Path, required=True)
    opts, _ = parser.parse_known_args()
    manifest = opts.owner_manifest or build_contract_owner(ROOT, OWNER)
    if not opts.owner_manifest:
        sys.argv.extend(['--owner-manifest', str(manifest)])
    dispatch = Dispatch.production(ROOT, manifest, json.loads(opts.production_link.read_bytes()))
    oracle = Oracle(dispatch, rva)
    contract, mutation = SPECS[rva]
    caller = dispatch.names[TRIANGLE if rva in CHILDREN else HUB]
    native = leaf.native
    try:
        leaf.native = native_lists(oracle, native)
        leaf.run(contract, OWNER, OWNER, caller, Path(__file__).with_name('caller.c'), oracle,
                 {'negative': mutation}, emulated_entry=ENTRIES[rva],
                 targets=dispatch.calls[rva], data_targets=dispatch.data[rva])
    finally:
        leaf.native = native
