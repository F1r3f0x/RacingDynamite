"""Seal a finished, unpublished proof. Never share files between runs."""
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import stat
import uuid

from port_evidence import artifact


def _hash_snapshot_task(item):
    path_str, rel, key, siblings = item
    with open(path_str, 'rb') as stream:
        digest_hex = hashlib.file_digest(stream, 'sha256').hexdigest()
        after = os.fstat(stream.fileno())
    if key != (after.st_dev, after.st_ino, after.st_size, after.st_mtime_ns, after.st_ctime_ns):
        raise ValueError('Proof changed while hashing: ' + rel)
    for sib_path, sib_rel in siblings:
        sib_info = os.lstat(sib_path)
        if key != (sib_info.st_dev, sib_info.st_ino, sib_info.st_size, sib_info.st_mtime_ns, sib_info.st_ctime_ns):
            raise ValueError('Proof changed while hashing: ' + sib_rel)
    return rel, siblings, digest_hex


def snapshot(root):
    """Hash every path and file, including logs and unreferenced auxiliary inputs."""
    if root.is_symlink():
        raise ValueError('Symlinked proof root')
    entries = {}
    by_inode = {}
    tasks = []
    root_str = str(root)
    stack = [(root_str, '')]
    while stack:
        dir_path, rel_prefix = stack.pop()
        with os.scandir(dir_path) as it:
            for entry in it:
                rel = f'{rel_prefix}/{entry.name}' if rel_prefix else entry.name
                info = entry.stat(follow_symlinks=False)
                mode = info.st_mode
                if stat.S_ISDIR(mode):
                    entries[rel] = None
                    stack.append((entry.path, rel))
                elif stat.S_ISREG(mode):
                    # Cache only known hard links for this traversal. The directory
                    # digest still covers each path. Never trust an earlier scan.
                    key = (info.st_dev, info.st_ino, info.st_size, info.st_mtime_ns, info.st_ctime_ns)
                    if info.st_nlink > 1:
                        by_inode.setdefault(key, []).append((entry.path, rel))
                    else:
                        tasks.append((entry.path, rel, key, ()))
                else:
                    raise ValueError('Unexpected proof entry: ' + rel)

    for key, grp in by_inode.items():
        first_path, first_rel = grp[0]
        tasks.append((first_path, first_rel, key, tuple(grp[1:])))

    if len(tasks) < 64:
        for item in tasks:
            rel, siblings, digest_hex = _hash_snapshot_task(item)
            entries[rel] = digest_hex
            for _, sib_rel in siblings:
                entries[sib_rel] = digest_hex
    else:
        workers = min(12, os.cpu_count() or 4)
        with ThreadPoolExecutor(max_workers=workers) as pool:
            for rel, siblings, digest_hex in pool.map(_hash_snapshot_task, tasks, chunksize=64):
                entries[rel] = digest_hex
                for _, sib_rel in siblings:
                    entries[sib_rel] = digest_hex
    return entries


def digest(entries):
    return hashlib.sha256(json.dumps(entries, sort_keys=True, separators=(',', ':')).encode()).hexdigest()


def verify_contents(receipt):
    # Pre-optimization receipts have no complete directory digest.
    if 'proof_contents' in receipt:
        if digest(snapshot(Path(receipt['proof']))) != receipt['proof_contents']['sha256']:
            raise ValueError('Retained proof paths or contents changed')


def share(source, destination, *, expected_bytes=None):
    """Atomically replace only an identical copy, leaving both paths on failure."""
    temporary = destination.with_name('.link-' + uuid.uuid4().hex)
    os.link(source, temporary)
    try:
        if expected_bytes is None:
            left = temporary.read_bytes()
        else:
            src_info = os.lstat(source)
            tmp_info = os.lstat(temporary)
            if (tmp_info.st_dev, tmp_info.st_ino) != (src_info.st_dev, src_info.st_ino):
                raise ValueError('Replay input changed before deduplication')
            left = expected_bytes
        if left != destination.read_bytes():
            raise ValueError('Replay input changed before deduplication')
        temporary.replace(destination)
    finally:
        temporary.unlink(missing_ok=True)


def _bound_owner_objects(root, receipt, before):
    """Map (obj_basename, bound_sha256) -> independent manifest owner object path."""
    manifests = {name for proof in receipt['behavioral_proofs']
                 for name in proof.get('compiler_manifests', ())}
    if not manifests:
        return {}
    from lisa_command_tables import BODY, bind_packet_loop
    from vendor_runtime import rename_imports
    bound_owners = {}
    for rel_manifest in sorted(manifests):
        manifest_path = root/rel_manifest
        if not manifest_path.is_file():
            continue
        manifest = json.loads(manifest_path.read_bytes())
        for owner, item in manifest.get('objects', {}).items():
            obj = root/item['object']
            if not obj.is_file():
                continue
            rel_obj = obj.relative_to(root).as_posix()
            if before.get(rel_obj) != item['sha256']:
                raise ValueError('Changed compiler manifest object: ' + rel_obj)
            raw = obj.read_bytes()
            variants = [rename_imports(raw)[0]]
            if owner == BODY:
                variants.append(rename_imports(bind_packet_loop(raw))[0])
            for bound_bytes in variants:
                bound_digest = hashlib.sha256(bound_bytes).hexdigest()
                bound_owners.setdefault((obj.name, bound_digest), obj)
    return bound_owners


def seal(receipt):
    """Share only replay copies backed by separate authenticated production or owner files."""
    root = Path(receipt['proof'])
    before = snapshot(root)
    if receipt.get('port_policy') == 'behavior-v2':
        return dict(sha256=digest(before), shared_copies=0, allocated_bytes_saved=0)
    link = json.loads(Path(receipt['production_link']).read_bytes())
    vendor = Path(link['image']).parent
    bound_owners = _bound_owner_objects(root, receipt, before)
    groups = defaultdict(list)
    for proof in receipt['behavioral_proofs']:
        run_dir = (root/proof['result']).parent
        if not run_dir.is_dir() or run_dir.is_symlink():
            raise ValueError('Missing replay run directory: ' + str(run_dir))
        for directory in sorted(run_dir.iterdir()):
            if directory.is_symlink() or not directory.is_dir():
                continue
            if not directory.resolve().is_relative_to(root.resolve()):
                raise ValueError('Native input directory outside proof')
            for path in directory.iterdir():
                if path.suffix.lower() not in ('.obj', '.lib'):
                    continue
                rel = path.relative_to(root).as_posix()
                digest_hex = before[rel]
                recorded = str(vendor/path.name)
                expected = link['artifact_hashes'].get(recorded)
                backing = None
                group_key = None
                if expected and digest_hex == expected:
                    production = artifact(receipt, recorded)
                    if before[production.relative_to(root).as_posix()] != expected:
                        raise ValueError('Changed production input: ' + recorded)
                    backing = production
                    group_key = ('prod', production)
                elif directory.name == 'candidate' and (path.name, digest_hex) in bound_owners:
                    owner_obj = bound_owners[(path.name, digest_hex)]
                    backing = owner_obj
                    group_key = ('owner', owner_obj, digest_hex)
                else:
                    continue  # Drivers, mutations and other distinct objects stay independent.
                info = path.stat()
                if info.st_nlink != 1 or path == backing:
                    raise ValueError('Expected independent replay input: ' + str(path))
                groups[(group_key, stat.S_IMODE(info.st_mode))].append((path, backing))

    count = saved = 0
    for (group_key, mode), pairs in groups.items():
        if len(pairs) < 2:
            continue
        first, backing = pairs[0]
        first_bytes = first.read_bytes()
        if group_key[0] == 'prod':
            if first_bytes != backing.read_bytes():
                raise ValueError('Replay copy differs from production')
        else:
            if hashlib.sha256(first_bytes).hexdigest() != group_key[2]:
                raise ValueError('Replay copy differs from authenticated owner build')
        first.chmod(mode & ~0o222)
        for path, _ in pairs[1:]:
            size = path.stat().st_blocks * 512
            share(first, path, expected_bytes=first_bytes)
            count += 1
            saved += size
    if snapshot(root) != before:
        raise ValueError('Proof changed during deduplication')
    return dict(sha256=digest(before), shared_copies=count, allocated_bytes_saved=saved)
