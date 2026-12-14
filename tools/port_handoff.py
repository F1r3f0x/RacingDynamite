"""Recover one diagnostic LISA source file without editing production or importing old refs."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def recover(root, name):
    rows = [json.loads(line) for line in (root/'tracking/handoffs/lisa.jsonl').read_bytes().splitlines()]
    row = next(r for r in rows if r['name'] == name)
    patch = (root / row['patch']).read_bytes()
    if hashlib.sha256(patch).hexdigest() != row['sha256']:
        raise ValueError('Handoff patch digest differs')
    def blob(data):
        return subprocess.check_output(['git', 'hash-object', '--stdin'], input=data).decode().strip()
    source = (root / row['owner']).read_bytes()
    if blob(source) != row['base_blob']:
        # The owner may have advanced since the import.
        source = subprocess.check_output([
            'git', '-C', os.environ.get('IGNITION_HANDOFF_REPO', str(root)), 'cat-file', 'blob', row['base_blob']])
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / row['owner']
        path.parent.mkdir(parents=True)
        path.write_bytes(source)
        subprocess.run(['git','apply','--whitespace=nowarn','-'], input=patch, cwd=tmp, check=True,
                       env={k:v for k,v in os.environ.items() if not k.startswith('GIT_')} |
                           {'GIT_CEILING_DIRECTORIES':str(Path(tmp).parent)})
        result = path.read_bytes()
    if blob(result) != row['source_blob']:
        raise ValueError('Recovered owner differs from frozen Git blob')
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('name', choices=('selected', 'frameless', 'clip-mask'))
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    data = recover(ROOT, args.name)
    with args.output.open('xb') as handle:
        handle.write(data)
