"""Seal a finished, unpublished proof. Never share files between runs."""
from collections import defaultdict
import hashlib
import json
import os
from pathlib import Path
import stat
import uuid

from port_evidence import artifact


def snapshot(root):
    """Hash every path and file, including logs and unreferenced auxiliary inputs."""
    entries = {}
    shared = {}
    if root.is_symlink():
        raise ValueError('Symlinked proof root')

    def visit(directory):
        for path in directory.iterdir():
            name = path.relative_to(root).as_posix()
            info = path.lstat()
            mode = info.st_mode
            if stat.S_ISDIR(mode):
                entries[name] = None
                visit(path)
            elif stat.S_ISREG(mode):
                # Cache only known hard links for this traversal. The directory
                # digest still covers each path. Never trust an earlier scan.
                key = (info.st_dev, info.st_ino, info.st_size, info.st_mtime_ns, info.st_ctime_ns)
                if info.st_nlink > 1 and key in shared:
                    entries[name] = shared[key]
                    continue
                with path.open('rb') as stream:
                    entries[name] = hashlib.file_digest(stream, 'sha256').hexdigest()
                    after = os.fstat(stream.fileno())
                if key != (after.st_dev, after.st_ino, after.st_size, after.st_mtime_ns, after.st_ctime_ns):
                    raise ValueError('Proof changed while hashing: ' + name)
                if info.st_nlink > 1:
                    shared[key] = entries[name]
            else:
                raise ValueError('Unexpected proof entry: ' + name)

    visit(root)
    return entries


def digest(entries):
    return hashlib.sha256(json.dumps(entries, sort_keys=True, separators=(',', ':')).encode()).hexdigest()


def verify_contents(receipt):
    # Pre-optimization receipts have no complete directory digest.
    if 'proof_contents' in receipt:
        if digest(snapshot(Path(receipt['proof']))) != receipt['proof_contents']['sha256']:
            raise ValueError('Retained proof paths or contents changed')


def share(source, destination):
    """Atomically replace only an identical copy, leaving both paths on failure."""
    temporary = destination.with_name('.link-' + uuid.uuid4().hex)
    os.link(source, temporary)
    try:
        if temporary.read_bytes() != destination.read_bytes():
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
            share(first, path)
            count += 1
            saved += size
    if snapshot(root) != before:
        raise ValueError('Proof changed during deduplication')
    return dict(sha256=digest(before), shared_copies=count, allocated_bytes_saved=saved)
