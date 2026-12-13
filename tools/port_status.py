"""Inspect the frozen port inventory and resume notes without any private game inputs."""
import argparse
import json
from port_behavior import cpp_owners, records, tracked_functions
from port_records import ROOT, read_rows


def status(root, number=None):
    meta = json.loads((root/'tracking/import.json').read_bytes())
    notes = json.loads((root/'tracking/handoffs/import-notes.json').read_bytes())
    if meta['snapshot'] != notes['snapshot']:
        raise ValueError('Resume records belong to a different import')
    handoffs = {r['rva']:r for r in read_rows(root/'tracking/handoffs/blockers.jsonl')}
    rows = read_rows(root/'tracking/baseline.jsonl')
    accepted = records(root)
    current = tracked_functions(root)
    cpp = cpp_owners(current)
    if number is not None:
        row = next((r for r in rows if r['rva']==number),None)
        if row is None:
            raise ValueError(f'RVA outside the imported inventory: {number:#x}')
        return dict(baseline=row,cpp_migration_owner=cpp.get(number),handoff=handoffs.get(number),
                    behavioral_verdict=accepted[number]['verdict'] if number in accepted else 'unreviewed',
                    behavioral_record=accepted.get(number))
    return dict(legacy_commit=meta['commit'],snapshot=meta['snapshot'],states=meta['states'],
                accepted_byte_union=meta['accepted_byte_union'],forms=meta['source_forms'],
                cpp_migration_targets=[dict(rva=hex(r), symbol=current[r]['symbol_name'], owner=cpp[r]) for r in sorted(cpp)],
                behavioral_acceptances=len(accepted),historical_blocker_warnings=notes['warnings'])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--rva',type=lambda value:int(value,0))
    print(json.dumps(status(ROOT,parser.parse_args().rva),indent=2))
