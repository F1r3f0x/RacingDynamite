"""Audit one private port receipt and measure identical files without modifying proof."""
import argparse
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
import gzip
import hashlib
import io
import json
import os
from pathlib import Path
import subprocess
import zlib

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


BEHAVIOR_POLICIES = ('behavior-v1', 'behavior-v2')


def read_receipt(path):
    receipt = json.loads(path.read_bytes())
    if receipt['tree'] != path.stem:
        raise ValueError('Qualification receipt belongs to another tree')
    if receipt.get('port_policy') not in BEHAVIOR_POLICIES:
        return receipt
    # Resolve both moved worktrees, reused non-decomp receipts, and pre-existing non-namespace receipts.
    receipts = path.parent
    if receipts.parent.name == 'history' and receipts.parents[1].name == 'port-receipts':
        receipts = receipts.parents[1]
    if 'proof_tree' in receipt:
        proof_tree = receipt['proof_tree']
        if (not isinstance(proof_tree, str) or len(proof_tree) != 40
                or any(ch not in '0123456789abcdef' for ch in proof_tree)):
            raise ValueError('Invalid proof tree digest in qualification receipt')
    else:
        proof_tree = path.stem
    directory = proof_parent(receipts.parents[1], proof_tree, receipt.get('proof_layout', 'standard'))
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
_CHUNK_BYTES = 262_144
_STREAM_METADATA_THRESHOLD = 2_097_152
_MAX_ELIDED_JSON_BYTES = 8_388_608
_CASES_START = b'\n  "cases": [\n'
_CASES_END = b'\n  ]'


def _stream_verify_gzip(root, proof, *, on_chunk=None):
    """Validate a gzip proof artifact in bounded chunks without full-buffer retention."""
    name = Path(proof['result'])
    if name.is_absolute() or '..' in name.parts:
        raise ValueError('Replay result outside proof')
    path = root / name
    size = proof.get('original_bytes')
    limit = size + 1 if type(size) is int and size > 0 else None
    comp_sha = hashlib.sha256()
    decomp_sha = hashlib.sha256()
    total = 0
    bad_stream = False
    decomp = zlib.decompressobj(16 + zlib.MAX_WBITS)
    in_member = False
    with path.open('rb') as raw_stream:
        while raw_chunk := raw_stream.read(_CHUNK_BYTES):
            comp_sha.update(raw_chunk)
            if bad_stream or (limit is not None and total > size):
                continue
            buf = raw_chunk
            while buf:
                in_member = True
                try:
                    out = decomp.decompress(buf, _CHUNK_BYTES)
                except zlib.error:
                    bad_stream = True
                    break
                if out:
                    total += len(out)
                    decomp_sha.update(out)
                    if on_chunk is not None and (limit is None or total <= size):
                        on_chunk(out)
                    if limit is not None and total > size:
                        break
                if decomp.eof:
                    in_member = False
                    buf = decomp.unused_data
                    decomp = zlib.decompressobj(16 + zlib.MAX_WBITS)
                else:
                    buf = decomp.unconsumed_tail
    if not bad_stream and (limit is None or total <= size):
        try:
            tail = decomp.flush()
            if tail:
                total += len(tail)
                decomp_sha.update(tail)
                if on_chunk is not None and (limit is None or total <= size):
                    on_chunk(tail)
            if in_member and not decomp.eof:
                bad_stream = True
        except zlib.error:
            bad_stream = True
    if comp_sha.hexdigest() != proof['sha256']:
        raise ValueError('Qualified replay evidence changed')
    if proof.get('encoding') != 'gzip' or name.suffix != '.gz':
        raise ValueError('Unexpected replay encoding')
    if type(size) is not int or size <= 0:
        raise ValueError('Invalid replay length')
    if bad_stream or total != size or decomp_sha.hexdigest() != proof['original_sha256']:
        raise ValueError('Original replay evidence changed')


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


def _compare_large_output(root, proof, path, data):
    """Check both files byte for byte against the verified input before retiring it."""
    expected = memoryview(data)
    offset = 0
    with path.open('rb') as original:
        def compare(chunk):
            nonlocal offset
            end = offset + len(chunk)
            if chunk != expected[offset:end] or chunk != original.read(len(chunk)):
                raise ValueError(f'Lossless verification failed: {path}')
            offset = end

        _stream_verify_gzip(root, proof, on_chunk=compare)
        if offset != len(data) or original.read(1):
            raise ValueError(f'Lossless verification failed: {path}')


def verify_replay_metadata(root, proof):
    """Verify full replay bytes via streaming and return top-level link/native metadata."""
    name = Path(proof['result'])
    if name.is_absolute() or '..' in name.parts:
        raise ValueError('Replay result outside proof')
    is_plain = name.suffix != '.gz' and 'encoding' not in proof
    if not is_plain and name.name != 'result.json.gz':
        raise ValueError('Unexpected replay encoding')
    if is_plain:
        path = root / name
        if path.stat().st_size <= _STREAM_METADATA_THRESHOLD:
            doc = json.loads(replay_bytes(root, proof))
            return {'production_link_sha256': doc.get('production_link_sha256'), 'native': doc.get('native')}
    elif type(proof.get('original_bytes')) is not int or proof['original_bytes'] <= _STREAM_METADATA_THRESHOLD:
        doc = json.loads(replay_bytes(root, proof))
        return {'production_link_sha256': doc.get('production_link_sha256'), 'native': doc.get('native')}

    # Stream large files while eliding the top-level indent=2 "cases" array body.
    state = 'before'
    kept = bytearray()
    skip_tail = b''
    aborted = False

    def feed(chunk):
        nonlocal state, skip_tail, aborted
        if aborted:
            return
        if state == 'before':
            prev_len = len(kept)
            kept.extend(chunk)
            search_from = max(0, prev_len - len(_CASES_START))
            idx = kept.find(_CASES_START, search_from)
            if idx != -1:
                prefix_end = idx + len(b'\n  "cases": ')
                rem = bytes(kept[idx + len(_CASES_START) - 1:])  # starts at '\n' inside '['
                del kept[prefix_end:]
                kept.extend(b'null')
                state = 'skipping'
                skip_tail = b''
                if rem:
                    feed(rem)
            elif len(kept) > _MAX_ELIDED_JSON_BYTES:
                aborted = True
        elif state == 'skipping':
            buf = skip_tail + chunk
            eidx = buf.find(_CASES_END)
            if eidx != -1:
                after = buf[eidx + len(_CASES_END):]
                kept.extend(after)
                skip_tail = b''
                state = 'after'
                if len(kept) > _MAX_ELIDED_JSON_BYTES:
                    aborted = True
            else:
                skip_tail = buf[-(len(_CASES_END) - 1):]
        else:
            kept.extend(chunk)
            if len(kept) > _MAX_ELIDED_JSON_BYTES:
                aborted = True

    if is_plain:
        path = root / name
        digest = hashlib.sha256()
        with path.open('rb') as stream:
            while chunk := stream.read(_CHUNK_BYTES):
                digest.update(chunk)
                feed(chunk)
        if digest.hexdigest() != proof['sha256']:
            raise ValueError('Qualified replay evidence changed')
    else:
        _stream_verify_gzip(root, proof, on_chunk=feed)

    if not aborted and state in ('before', 'after'):
        try:
            doc = json.loads(kept)
            if 'production_link_sha256' in doc and 'native' in doc:
                return {'production_link_sha256': doc['production_link_sha256'], 'native': doc['native']}
        except ValueError:
            pass
    doc = json.loads(replay_bytes(root, proof))
    return {'production_link_sha256': doc.get('production_link_sha256'), 'native': doc.get('native')}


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
    if len(data) <= _STREAM_METADATA_THRESHOLD:
        if _verify_gzip_entry(root, entry) != data or target.read_bytes() != data:
            raise ValueError(f'Lossless auxiliary verification failed: {target}')
    else:
        _compare_large_output(root, entry, target, data)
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
        _stream_verify_gzip(root, item)
    return entries


def store_replay(root, result, data):
    """Finalize a fresh, unpublished runner output after its checks have passed."""
    if (result.name != 'result.json' or result.is_symlink() or result.stat().st_nlink != 1
            or not result.resolve().is_relative_to(root.resolve())):
        raise ValueError('Expected a fresh local replay result')
    name = result.relative_to(root).as_posix()
    original = hashlib.sha256(data).hexdigest()
    if len(data) <= _STREAM_METADATA_THRESHOLD:
        if result.read_bytes() != data:
            raise ValueError('Runner output changed during verification')
    else:
        with result.open('rb') as stream:
            if hashlib.file_digest(stream, 'sha256').hexdigest() != original:
                raise ValueError('Runner output changed during verification')
    packed = gzip.compress(data, compresslevel=1, mtime=0)
    if len(packed) >= len(data):
        return dict(result=name, sha256=original)
    output = result.with_suffix('.json.gz')
    proof = dict(result=name + '.gz', sha256=hashlib.sha256(packed).hexdigest(),
                 encoding='gzip', original_sha256=original, original_bytes=len(data))
    # An interrupted write never replaces an existing file. Only retire the
    # transient JSON after a separate read from disk and exact verification.
    with output.open('xb') as stream:
        stream.write(packed)
        stream.flush()
        os.fsync(stream.fileno())
    if len(data) <= _STREAM_METADATA_THRESHOLD:
        if replay_bytes(root, proof) != data or result.read_bytes() != data:
            raise ValueError('Lossless replay verification failed')
    else:
        _compare_large_output(root, proof, result, data)
    if os.name == 'posix':
        fd = os.open(output.parent, os.O_DIRECTORY | os.O_RDONLY)
        try:
            os.fsync(fd)
        finally:
            os.close(fd)
    result.unlink()
    return proof


def _file_sha256(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def verify_artifacts(receipt):
    link = json.loads(Path(receipt['production_link']).read_bytes())
    proof_root = Path(receipt['proof'])
    recorded_root = receipt.get('recorded_root', receipt['proof'])

    def check_link_artifact(item):
        name, digest = item
        path = Path(name)
        if path.is_relative_to(recorded_root):
            path = artifact(receipt, name)
        if _file_sha256(path) != digest:
            raise ValueError(f'Changed production artifact: {path}')

    def check_proof_images(proof):
        result = proof_root / proof['result']
        native = verify_replay_metadata(proof_root, proof)['native']
        for variant in ('candidate', 'negative'):
            image = result.parent / variant / 'smoke.exe'
            if _file_sha256(image) != native[variant]['image_sha256']:
                raise ValueError(f'Changed native image: {image}')
        return 2

    def check_manifest_objects(name):
        manifest = json.loads((proof_root / name).read_bytes())
        for obj in manifest['objects'].values():
            if _file_sha256(proof_root / obj['object']) != obj['sha256']:
                raise ValueError('Compiled object differs from ' + name)

    proofs = receipt['behavioral_proofs']
    if receipt.get('port_policy') == 'behavior-v2':
        prod_manifest_rel = receipt['production_manifest']
        prod_manifest_path = proof_root / prod_manifest_rel
        if not prod_manifest_path.is_file() or _file_sha256(prod_manifest_path) != receipt['production_manifest_sha256']:
            raise ValueError('Missing or changed production build manifest: ' + prod_manifest_rel)
        manifest = json.loads(prod_manifest_path.read_bytes())

        def check_prod_obj(obj):
            obj_path = proof_root / obj['object']
            log_path = proof_root / obj['log']
            if _file_sha256(obj_path) != obj['sha256']:
                raise ValueError('Compiled object differs from ' + prod_manifest_rel)
            if not log_path.is_file():
                raise ValueError('Missing compiler log: ' + obj['log'])

        workers = min(12, os.cpu_count() or 4)
        with ThreadPoolExecutor(max_workers=workers) as pool:
            list(pool.map(check_link_artifact, link['artifact_hashes'].items()))
            list(pool.map(check_prod_obj, manifest['objects'].values()))
        abi = manifest.get('runtime_abi')
        if abi is not None:
            if _file_sha256(proof_root / abi['object']) != abi['sha256']:
                raise ValueError('Runtime ABI object differs from ' + prod_manifest_rel)
            if _file_sha256(proof_root / abi['log']) != abi['log_sha256']:
                raise ValueError('Runtime ABI log differs from ' + prod_manifest_rel)
        return dict(link_artifacts=len(link['artifact_hashes']), native_images=0,
                    compiler_manifests=1, production_objects=len(manifest['objects']))

    manifests = sorted({m for proof in proofs for m in proof['compiler_manifests']})
    if len(proofs) >= 8:
        workers = min(12, os.cpu_count() or 4)
        with ThreadPoolExecutor(max_workers=workers) as pool:
            list(pool.map(check_link_artifact, link['artifact_hashes'].items()))
            images = sum(pool.map(check_proof_images, proofs))
            list(pool.map(check_manifest_objects, manifests))
    else:
        for item in link['artifact_hashes'].items():
            check_link_artifact(item)
        images = sum(check_proof_images(proof) for proof in proofs)
        for name in manifests:
            check_manifest_objects(name)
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
    if receipt.get('port_policy') not in BEHAVIOR_POLICIES:
        raise ValueError('A behavioral qualification is required')
    if receipt.get('port_policy') == 'behavior-v2':
        proofs = receipt['behavioral_proofs']
        return dict(tree=result['tree'], proof=receipt['proof'], port_policy='behavior-v2',
                    replay_workers=receipt.get('replay_workers', 1),
                    replayed_contracts=sum(not p.get('reused', False) for p in proofs),
                    reused_contracts=sum(bool(p.get('reused', False)) for p in proofs),
                    compressed_reports=0, original_json_bytes=0, gzip_bytes=0,
                    compressed_aux_files=0, original_aux_bytes=0, gzip_aux_bytes=0,
                    proof_contents=receipt.get('proof_contents'),
                    **verify_artifacts(receipt),
                    **storage(Path(receipt['proof'])))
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
