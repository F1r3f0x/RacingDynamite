"""Audit one private port receipt and measure identical files without modifying proof."""
import argparse
from collections import defaultdict
import hashlib
import json
from pathlib import Path
import subprocess

from port_records import ROOT


def locations(root):
    raw = subprocess.check_output(['git', 'worktree', 'list', '--porcelain', '-z'], cwd=root)
    return [root] + [Path(line[9:].decode()) for line in raw.split(b'\0')
                     if line.startswith(b'worktree ') and Path(line[9:].decode()) != root]


def find_receipt(root, tree):
    for location in locations(root):
        path = location/'build/port-receipts'/f'{tree}.json'
        if path.is_file():
            return path
    return None


def read_receipt(path):
    receipt = json.loads(path.read_bytes())
    if receipt['tree'] != path.stem:
        raise ValueError('Qualification receipt belongs to another tree')
    if receipt.get('port_policy') != 'behavior-v1':
        return receipt
    # Resolve both moved worktrees and pre-existing non-namespace receipts.
    receipts = path.parent
    if receipts.parent.name == 'history' and receipts.parents[1].name == 'port-receipts':
        receipts = receipts.parents[1]
    directory = receipts.parent/'port-proofs'/path.stem
    recorded = Path(receipt['proof'])
    if recorded.name.startswith('run-'):
        actual = directory/recorded.name
    else:
        matches = [p.parent for p in directory.glob('run-*/path-map.json')
                   if str(recorded) in json.loads(p.read_bytes())]
        if len(matches) != 1:
            raise ValueError('Missing or ambiguous proof path mapping')
        actual, = matches
    return relocate(receipt, actual)


def relocate(receipt, actual):
    """Move the receipt pointers only. Never edit a hashed link report."""
    original = Path(receipt.get('recorded_root', receipt['proof']))
    link = Path(receipt['production_link']).relative_to(receipt['proof'])
    if '..' in link.parts:
        raise ValueError('Production link outside proof')
    return dict(receipt, proof=str(actual), recorded_root=str(original), production_link=str(actual/link))


def artifact(receipt, name):
    recorded = Path(receipt.get('recorded_root', receipt['proof']))
    return Path(receipt['proof'])/Path(name).relative_to(recorded)


def verify_artifacts(receipt):
    from port_behavior import sha
    link = json.loads(Path(receipt['production_link']).read_bytes())
    for name, digest in link['artifact_hashes'].items():
        path = Path(name)
        if path.is_relative_to(receipt.get('recorded_root', receipt['proof'])):
            path = artifact(receipt, name)
        if sha(path) != digest:
            raise ValueError(f'Changed production artifact: {path}')
    images = 0
    manifests = set()
    for proof in receipt['behavioral_proofs']:
        manifests.update(proof['compiler_manifests'])
        result = Path(receipt['proof'])/proof['result']
        native = json.loads(result.read_bytes())['native']
        for variant in ('candidate', 'negative'):
            image = result.parent/variant/'smoke.exe'
            if sha(image) != native[variant]['image_sha256']:
                raise ValueError(f'Changed native image: {image}')
            images += 1
    for name in manifests:
        manifest = json.loads((Path(receipt['proof'])/name).read_bytes())
        for obj in manifest['objects'].values():
            if sha(Path(receipt['proof'])/obj['object']) != obj['sha256']:
                raise ValueError('Compiled object differs from ' + name)
    return dict(link_artifacts=len(link['artifact_hashes']), native_images=images,
                compiler_manifests=len(manifests))


def storage(directory):
    """Count allocated bytes once per inode and confirm digest matches byte for byte."""
    seen = set()
    groups = defaultdict(list)
    total = files = paths_seen = 0
    for path in directory.rglob('*'):
        if path.is_symlink():
            raise ValueError(f'Unexpected symlink in proof: {path}')
        st = path.stat()
        is_file = path.is_file()
        if is_file:
            paths_seen += 1
        inode = st.st_dev, st.st_ino
        if inode in seen:
            continue
        seen.add(inode)
        total += st.st_blocks * 512
        if is_file:
            files += 1
            if st.st_size:
                groups[st.st_size].append(path)
    copies = duplicate_bytes = 0
    for size, paths in groups.items():
        if len(paths) < 2:
            continue
        representatives = {}
        for path in paths:
            with path.open('rb') as stream:
                digest = hashlib.file_digest(stream, 'sha256').digest()
            other = representatives.setdefault(digest, path)
            if other != path and other.read_bytes() == path.read_bytes():
                copies += 1
                duplicate_bytes += size
    return dict(files=files, file_paths=paths_seen, allocated_bytes=total, identical_copies=copies,
                duplicate_logical_bytes=duplicate_bytes)


def audit(root):
    from port_status import status
    result = status(root)
    if result['qualification'] != 'verified':
        raise ValueError(result['reason'])
    receipt = read_receipt(find_receipt(root, result['tree']))
    if receipt.get('port_policy') != 'behavior-v1':
        raise ValueError('A behavioral qualification is required')
    return dict(tree=result['tree'], proof=receipt['proof'], replay_workers=receipt.get('replay_workers', 1),
                proof_contents=receipt.get('proof_contents'),
                **verify_artifacts(receipt),
                **storage(Path(receipt['proof'])))


if __name__ == '__main__':
    argparse.ArgumentParser(description=__doc__).parse_args()
    print(json.dumps(audit(ROOT), indent=2))
