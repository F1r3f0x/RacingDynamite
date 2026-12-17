"""Audit one private port receipt and measure identical files without modifying proof."""
import argparse
from collections import defaultdict
import gzip
import hashlib
import io
import json
import os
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


def proof_layout(root):
    # The longest current native input adds 189 bytes under port-proofs.
    # LINK.EXE accepted 256 bytes but failed at 257 on the pinned host.
    return 'compact' if len(os.fsencode(root)) + 189 > 256 else 'standard'


def proof_parent(root, tree, layout):
    # Both formats retain the full tree ID and a unique run directory.
    if layout not in ('standard', 'compact'):
        raise ValueError('Unknown proof layout')
    return root/'build'/('p' if layout == 'compact' else 'port-proofs')/tree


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
    directory = proof_parent(receipts.parents[1], path.stem, receipt.get('proof_layout', 'standard'))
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


_AUX_NAMES = ('model-cases.json.gz', 'cases.json.gz', 'smoke.map.gz')


def _verify_gzip_entry(root, proof):
    """Validate a gzip-compressed proof artifact and return its decoded bytes."""
    name = Path(proof['result'])
    if name.is_absolute() or '..' in name.parts:
        raise ValueError('Replay result outside proof')
    raw = (root/name).read_bytes()
    if hashlib.sha256(raw).hexdigest() != proof['sha256']:
        raise ValueError('Qualified replay evidence changed')
    if proof.get('encoding') != 'gzip' or name.suffix != '.gz':
        raise ValueError('Unexpected replay encoding')
    size = proof['original_bytes']
    if type(size) is not int or size <= 0:
        raise ValueError('Invalid replay length')
    with gzip.GzipFile(fileobj=io.BytesIO(raw)) as stream:
        data = stream.read(size + 1)
    if len(data) != size or hashlib.sha256(data).hexdigest() != proof['original_sha256']:
        raise ValueError('Original replay evidence changed')
    return data


def replay_bytes(root, proof):
    """Validate the stored bytes and, for compressed results, the original JSON too."""
    name = Path(proof['result'])
    if name.is_absolute() or '..' in name.parts:
        raise ValueError('Replay result outside proof')
    if name.suffix != '.gz' and 'encoding' not in proof:
        raw = (root/name).read_bytes()
        if hashlib.sha256(raw).hexdigest() != proof['sha256']:
            raise ValueError('Qualified replay evidence changed')
        return raw
    if name.name != 'result.json.gz':
        raise ValueError('Unexpected replay encoding')
    return _verify_gzip_entry(root, proof)


def _compress_single_file(root, target):
    """Losslessly gzip-compress one fresh, unshared auxiliary output file."""
    if (target.is_symlink() or not target.is_file() or target.stat().st_nlink != 1
            or not target.resolve().is_relative_to(root.resolve())):
        raise ValueError(f'Expected a fresh local auxiliary output: {target}')
    data = target.read_bytes()
    if not data:
        return None
    original = hashlib.sha256(data).hexdigest()
    packed = gzip.compress(data, compresslevel=1, mtime=0)
    if len(packed) >= len(data):
        return None
    output = target.with_name(target.name + '.gz')
    name = output.relative_to(root).as_posix()
    entry = dict(result=name, sha256=hashlib.sha256(packed).hexdigest(),
                 encoding='gzip', original_sha256=original, original_bytes=len(data))
    with output.open('xb') as stream:
        stream.write(packed)
        stream.flush()
        os.fsync(stream.fileno())
    if _verify_gzip_entry(root, entry) != data or target.read_bytes() != data:
        raise ValueError(f'Lossless auxiliary verification failed: {target}')
    if os.name == 'posix':
        fd = os.open(output.parent, os.O_DIRECTORY | os.O_RDONLY)
        try:
            os.fsync(fd)
        finally:
            os.close(fd)
    target.unlink()
    return entry


def compress_auxiliary_outputs(root, run_dir):
    """Compress bulky auxiliary JSON/map outputs inside a fresh replay directory."""
    if not run_dir.is_dir() or run_dir.is_symlink():
        raise ValueError('Expected a local replay run directory')
    targets = [run_dir/name for name in ('model-cases.json', 'cases.json')]
    for subdir in sorted(run_dir.iterdir()):
        if subdir.is_dir() and not subdir.is_symlink():
            targets.append(subdir/'smoke.map')
    compressed = []
    for target in targets:
        if target.exists() or target.is_symlink():
            entry = _compress_single_file(root, target)
            if entry is not None:
                compressed.append(entry)
    return sorted(compressed, key=lambda item: item['result'])


def verify_auxiliary_outputs(root, proof):
    """Validate all compressed auxiliary outputs recorded for a behavioral proof."""
    entries = proof.get('compressed_aux', ())
    if not entries:
        return []
    run_dir = (root/proof['result']).parent.resolve()
    seen = set()
    for item in entries:
        name = Path(item['result'])
        if name.name not in _AUX_NAMES or item['result'] in seen:
            raise ValueError('Unexpected compressed auxiliary output: ' + item['result'])
        resolved_parent = (root/name).parent.resolve()
        if resolved_parent != run_dir and resolved_parent.parent != run_dir:
            raise ValueError('Auxiliary output outside replay directory: ' + item['result'])
        seen.add(item['result'])
        _verify_gzip_entry(root, item)
    return entries


def store_replay(root, result, data):
    """Finalize a fresh, unpublished runner output after its checks have passed."""
    if (result.name != 'result.json' or result.is_symlink() or result.stat().st_nlink != 1
            or not result.resolve().is_relative_to(root.resolve())):
        raise ValueError('Expected a fresh local replay result')
    name = result.relative_to(root).as_posix()
    original = hashlib.sha256(data).hexdigest()
    if result.read_bytes() != data:
        raise ValueError('Runner output changed during verification')
    packed = gzip.compress(data, compresslevel=1, mtime=0)
    if len(packed) >= len(data):
        return dict(result=name, sha256=original)
    output = result.with_suffix('.json.gz')
    proof = dict(result=name + '.gz', sha256=hashlib.sha256(packed).hexdigest(),
                 encoding='gzip', original_sha256=original, original_bytes=len(data))
    # An interrupted write never replaces an existing file. Only retire the
    # transient JSON after a separate read from disk and exact byte comparison.
    with output.open('xb') as stream:
        stream.write(packed)
        stream.flush()
        os.fsync(stream.fileno())
    if replay_bytes(root, proof) != data or result.read_bytes() != data:
        raise ValueError('Lossless replay verification failed')
    if os.name == 'posix':
        fd = os.open(output.parent, os.O_DIRECTORY | os.O_RDONLY)
        try:
            os.fsync(fd)
        finally:
            os.close(fd)
    result.unlink()
    return proof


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
        native = json.loads(replay_bytes(Path(receipt['proof']), proof))['native']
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
    packed = [p for p in receipt['behavioral_proofs'] if p.get('encoding') == 'gzip']
    aux = [item for p in receipt['behavioral_proofs'] for item in p.get('compressed_aux', ())]
    return dict(tree=result['tree'], proof=receipt['proof'], replay_workers=receipt.get('replay_workers', 1),
                compressed_reports=len(packed), original_json_bytes=sum(p['original_bytes'] for p in packed),
                gzip_bytes=sum((Path(receipt['proof'])/p['result']).stat().st_size for p in packed),
                compressed_aux_files=len(aux),
                original_aux_bytes=sum(a['original_bytes'] for a in aux),
                gzip_aux_bytes=sum((Path(receipt['proof'])/a['result']).stat().st_size for a in aux),
                proof_contents=receipt.get('proof_contents'),
                **verify_artifacts(receipt),
                **storage(Path(receipt['proof'])))


if __name__ == '__main__':
    argparse.ArgumentParser(description=__doc__).parse_args()
    print(json.dumps(audit(ROOT), indent=2))
