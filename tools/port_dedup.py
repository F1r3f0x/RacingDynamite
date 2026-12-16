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


def seal(receipt):
    """Share only replay copies backed by separate authenticated production files."""
    root = Path(receipt['proof'])
    before = snapshot(root)
    link = json.loads(Path(receipt['production_link']).read_bytes())
    vendor = Path(link['image']).parent
    groups = defaultdict(list)
    for proof in receipt['behavioral_proofs']:
        for variant in ('candidate', 'negative'):
            directory = (root/proof['result']).parent/variant
            if not directory.resolve().is_relative_to(root.resolve()):
                raise ValueError('Native input directory outside proof')
            for path in directory.iterdir():
                if path.suffix.lower() not in ('.obj', '.lib'):
                    continue
                recorded = str(vendor/path.name)
                expected = link['artifact_hashes'].get(recorded)
                if not expected or before[path.relative_to(root).as_posix()] != expected:
                    continue  # Drivers, mutations and other distinct objects stay independent.
                production = artifact(receipt, recorded)
                if before[production.relative_to(root).as_posix()] != expected:
                    raise ValueError('Changed production input: ' + recorded)
                info = path.stat()
                if info.st_nlink != 1 or path == production:
                    raise ValueError('Expected independent replay input: ' + str(path))
                groups[production, stat.S_IMODE(info.st_mode)].append(path)

    count = saved = 0
    for (production, mode), copies in groups.items():
        if len(copies) < 2:
            continue
        first = copies[0]
        if first.read_bytes() != production.read_bytes():
            raise ValueError('Replay copy differs from production')
        first.chmod(mode & ~0o222)
        for path in copies[1:]:
            size = path.stat().st_blocks * 512
            share(first, path)
            count += 1
            saved += size
    if snapshot(root) != before:
        raise ValueError('Proof changed during deduplication')
    return dict(sha256=digest(before), shared_copies=count, allocated_bytes_saved=saved)
