"""Optional comparison on a locally installed Windows IGNITION.FNT."""
import argparse
import json
from pathlib import Path
import struct
import sys
import uuid

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import CANDIDATE, HudOracle, digest
from matching_core import Coff
from port_behavior import owner_evidence
from port_leaf_contract import bind_body

OWNER = 'decomp/src/menu.c'
FONT_SHA = '6553ee61a0da0f4a3bef6246d8ff4c3d6d062b054118ebc09da8a321a766fc6b'


def main():
    if not __debug__:
        raise RuntimeError('Run with assertions enabled')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('font', type=Path)
    parser.add_argument('manifest', type=Path, help='independent menu owner build.json')
    args = parser.parse_args()
    data = args.font.read_bytes()
    assert digest(data) == FONT_SHA and len(data) == 5400
    assert struct.unpack_from('<Hhh', data) == (56, 10, -1)
    assert not any(data[62:198]) and not any(data[454 + 56 * 4:1350])
    assert set(data[1350:]) == {0, 1, 2}
    cursor = 0
    for i, width in enumerate(data[6:62]):
        assert struct.unpack_from('<I', data, 454 + i * 4)[0] == cursor
        cursor += width * 10
    assert cursor == len(data) - 1350
    printable = bytes(c for c in range(32, 127) if data[198 + c] != 255)
    assert {data[198 + c] for c in printable} == set(range(56)) - {54}
    assert data[198 + 153] == 54 and data[198 - 103] == 0

    manifest = args.manifest.resolve()
    evidence = owner_evidence(ROOT, manifest, OWNER, 0x133d0)
    item = json.loads(manifest.read_bytes())['objects'][OWNER]
    raw = (ROOT / item['object']).read_bytes()
    assert digest(raw) == item['sha256']
    code = bind_body(Coff(raw).function('_Menu_DrawHUDText'), CANDIDATE, {}, {})
    oracle = HudOracle(ROOT)
    cases = {}
    for label, inputs in [('debug', {}), ('printable', dict(text=printable, pitch=512)),
                          ('missing', dict(text=b'Aa\x99B')), ('wrap', dict(text=b'XYZ', color=255))]:
        original = oracle.observe(None, label, asset=data, **inputs)
        candidate = oracle.observe(code, label, asset=data, **inputs)
        assert original == candidate and not original['final']['faults']
        cases[label] = original
    output = ROOT / 'build/hud-text-file' / uuid.uuid4().hex
    output.mkdir(parents=True)
    result = dict(font_sha256=FONT_SHA, owner=evidence, manifest_sha256=digest(manifest.read_bytes()),
                  code_sha256=digest(code), cases=cases)
    (output / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
    print('Matched all four installed font cases', output)


if __name__ == '__main__':
    main()
