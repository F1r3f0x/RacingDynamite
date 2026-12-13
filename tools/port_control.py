"""Validate the frozen LISA parent with a fresh complete-owner compilation in gate scratch."""
import hashlib
import json
from pathlib import Path
from port_handoff import recover
from port_records import ROOT, read_rows


def signature(obj, symbol):
    code, refs = obj.function(symbol)
    return {'code_sha256': hashlib.sha256(code).hexdigest(),
            'references_sha256': hashlib.sha256(json.dumps(refs,separators=(',',':')).encode()).hexdigest(),
            'bytes':len(code)}


def replay():
    from matching_build import build
    from matching_core import Coff
    from verify_matching import run
    expected = json.loads((ROOT/'tracking/handoffs/control.json').read_bytes())
    owner = ROOT/expected['owner']
    production = owner.read_bytes()
    candidate = recover(ROOT,'selected')
    try:
        owner.write_bytes(candidate)
        path = build(ROOT,[expected['owner']])
        manifest = json.loads(path.read_bytes())
        obj = Coff((ROOT/manifest['objects'][expected['owner']]['object']).read_bytes())
        if signature(obj,expected['symbol']) != expected['signature']:
            raise ValueError('LISA selected parent instructions or relocations differ')
        rows = [r for r in read_rows(ROOT/'tracking/baseline.jsonl') if r['owner']==expected['owner']]
        report = run(ROOT,[r['rva'] for r in rows],path)
        got = {r['rva']:r['state'] for r in report['functions']}
        if got.get(0x4bb90) != 'different' or any(got.get(r['rva']) != r['state']
                for r in rows if r['state']=='relocation_match'):
            raise ValueError('LISA control outcome or protected siblings changed')
        return dict(signature=expected['signature'],state=got[0x4bb90],owner_functions=len(got),
                    protected=sum(r['state']=='relocation_match' for r in rows))
    finally:
        owner.write_bytes(production)
