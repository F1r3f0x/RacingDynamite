"""Fast scratch-only preflight: compile, link, and replay selected contracts without touching build/."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time
import uuid

from port_records import ROOT


def _parse_rvas(values):
    out = set()
    for item in values:
        for part in item.split(','):
            part = part.strip()
            if part:
                out.add(int(part, 0))
    return out


def _changed_files(root):
    raw = subprocess.check_output(
        ['git', '--no-optional-locks', 'status', '--porcelain=v1', '-z'],
        cwd=root,
    )
    paths = set()
    entries = raw.split(b'\0')
    i = 0
    while i < len(entries):
        entry = entries[i]
        i += 1
        if not entry:
            continue
        code = entry[:2].decode()
        path = entry[3:].decode()
        paths.add(path)
        if 'R' in code or 'C' in code:
            i += 1
    return paths


def select_contracts(root, *, rvas=None, owners=None, changed_only=False):
    from port_behavior import CONTRACTS, records
    accepted = records(root)
    selected = set(rvas or ())
    if owners:
        owner_set = set(owners)
        for rva, rec in accepted.items():
            if rec['owner'] in owner_set or Path(rec['owner']).name in owner_set:
                selected.add(rva)
    if changed_only or (not selected and not owners):
        changed = _changed_files(root)
        for rva, rec in accepted.items():
            if rec['owner'] in changed or f'tracking/behavior/{rva:#x}.json' in changed:
                selected.add(rva)
                continue
            spec = CONTRACTS[rec['contract']]
            if spec.runner in changed or any(f in changed for f in spec.fixtures):
                selected.add(rva)
    return {rva: accepted[rva] for rva in sorted(selected) if rva in accepted}


def _copy_worktree(root, copy, *, use_staged=False):
    if use_staged:
        subprocess.run(['git', '--no-optional-locks', 'checkout-index', '--all', f'--prefix={copy}/'],
                       cwd=root, check=True)
    else:
        names = subprocess.check_output(['git', '--no-optional-locks', 'ls-files', '-z'], cwd=root).decode().split('\0')[:-1]
        for name in names:
            src = root/name
            if not src.exists():
                continue
            dst = copy/name
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src, dst)
    target = json.loads((copy/'decomp/target.json').read_bytes())['binary']
    original = Path(os.environ.get('IGNITION_ORIGINAL', root/target))
    (copy/target).parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(original, copy/target)


def _db_cache_key(root):
    h = hashlib.sha256()
    paths = [root / 'database/schema.sql', root / 'tracking/import.json', root / 'tracking/baseline.jsonl']
    paths.extend(sorted(p for p in (root / 'tracking/records').rglob('*') if p.is_file()))
    for path in paths:
        if path.is_file():
            h.update(path.relative_to(root).as_posix().encode())
            h.update(b'\0')
            h.update(path.read_bytes())
            h.update(b'\0')
    return h.hexdigest()


def _bootstrap_cached(root, cache_root):
    from port_records import bootstrap
    if cache_root is None:
        bootstrap(root)
        return
    db_dir = cache_root / 'db'
    db_dir.mkdir(parents=True, exist_ok=True)
    key = _db_cache_key(root)
    cached = db_dir / f'{key}.db'
    target = root / 'database/decomp.db'
    if cached.is_file():
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(cached, target)
        return
    bootstrap(root)
    if target.is_file():
        tmp = db_dir / f'.tmp-{uuid.uuid4().hex}.db'
        shutil.copyfile(target, tmp)
        tmp.replace(cached)
        dbs = sorted(db_dir.glob('*.db'), key=lambda p: p.stat().st_mtime)
        while len(dbs) > 4:
            dbs.pop(0).unlink(missing_ok=True)


def _preflight_inner(rvas, workers, cache_root=None):
    from port_behavior import records, replay_contracts
    from port_compile import compile_units_parallel
    from port_link import link_port
    from windows_tracking import inventory

    _bootstrap_cached(ROOT, cache_root)
    sources = sorted({f['source_path'] for f in inventory(ROOT) if f['analysis_stage'] == 'reconstructed'})
    acc = {r: rec for r, rec in records(ROOT).items() if r in rvas}
    selected_owners = {rec['owner'] for rec in acc.values()}
    if cache_root is not None:
        manifest = compile_units_parallel(
            ROOT, sources, workers=workers, build_id='preflight-prod',
            cache_dir=cache_root / 'obj', force_sources=selected_owners,
        )
    else:
        manifest = compile_units_parallel(ROOT, sources, workers=workers)
    link = link_port(ROOT, manifest)
    proofs = replay_contracts(ROOT, acc, manifest, link, workers=workers)
    print('PREFLIGHT_RESULT:' + json.dumps([
        dict(rva=p['rva'], owner=p['owner'], elapsed_ms=p['elapsed_ms']) for p in proofs
    ]))


def run_preflight(root=ROOT, *, rvas=None, owners=None, changed_only=False, use_staged=False, workers=None, use_cache=True):
    from port_behavior import default_replay_workers
    scratch = os.environ.get('RACING_BUILD_SCRATCH')
    if not scratch or not Path(scratch).is_dir():
        raise ValueError('Run under ../run-build-scratch.py --private-wine')
    workers = workers or default_replay_workers()
    selected = select_contracts(root, rvas=rvas, owners=owners, changed_only=changed_only)
    if not selected:
        print('No matching accepted contracts selected; skipping preflight replay.')
        return dict(selected=0, results=[])

    t0 = time.monotonic()
    with tempfile.TemporaryDirectory(dir=scratch, prefix='preflight-') as tmp:
        copy = Path(tmp)
        _copy_worktree(root, copy, use_staged=use_staged)
        env = dict(os.environ)
        env['IGNITION_VC42'] = str(Path(env.get('IGNITION_VC42', root.parent / 'toolchain/msvc420')).resolve())
        scratch_resolved = Path(scratch).resolve()
        scratch_parent = scratch_resolved.parent.parent if scratch_resolved.name == 'work' else scratch_resolved.parent
        use_bwrap_cache = use_cache and sys.platform.startswith('linux') and shutil.which('bwrap')
        if use_bwrap_cache:
            cache_root = scratch_parent / 'preflight-cache'
            (cache_root / 'obj').mkdir(parents=True, exist_ok=True)
            (cache_root / 'db').mkdir(parents=True, exist_ok=True)
            mount_dir = scratch_parent / 'preflight-mount'
            mount_dir.mkdir(exist_ok=True)
            cmd = [
                'bwrap', '--die-with-parent', '--bind', '/', '/', '--dev-bind', '/dev', '/dev',
                '--bind', str(copy), str(mount_dir), '--chdir', str(mount_dir), '--',
                sys.executable, '-B', 'tools/port_preflight.py', '--_inner',
                json.dumps(sorted(selected)), str(workers), str(cache_root),
            ]
            run_cwd = copy
        else:
            cmd = [
                sys.executable, '-B', 'tools/port_preflight.py', '--_inner',
                json.dumps(sorted(selected)), str(workers),
            ]
            run_cwd = copy
        out = subprocess.run(cmd, cwd=run_cwd, env=env, check=True, text=True, stdout=subprocess.PIPE, stderr=None)
        summary = []
        for line in out.stdout.splitlines():
            print(line)
            if line.startswith('PREFLIGHT_RESULT:'):
                summary = json.loads(line.split(':', 1)[1])
        elapsed = round(time.monotonic() - t0, 2)
        print(f'Scratch preflight passed {len(summary)} contracts in {elapsed:.2f}s (build/ untouched).')
        return dict(selected=len(summary), elapsed_s=elapsed, results=summary)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--rvas', action='append', default=[], help='Comma-separated RVAs to replay')
    parser.add_argument('--owners', action='append', default=[], help='Owner source paths/names to replay')
    parser.add_argument('--changed', action='store_true', help='Select contracts touched in working tree')
    parser.add_argument('--staged', action='store_true', help='Copy staged Git index instead of working tree')
    parser.add_argument('--workers', type=int)
    parser.add_argument('--no-cache', action='store_true', help='Disable scratch incremental compile/SQLite cache')
    parser.add_argument('--_inner', nargs='+', help=argparse.SUPPRESS)
    args = parser.parse_args()
    if args._inner:
        rvas = set(json.loads(args._inner[0]))
        workers = int(args._inner[1])
        cache_root = Path(args._inner[2]) if len(args._inner) > 2 else None
        _preflight_inner(rvas, workers, cache_root)
        return 0
    run_preflight(
        ROOT,
        rvas=_parse_rvas(args.rvas),
        owners=args.owners,
        changed_only=args.changed,
        use_staged=args.staged,
        workers=args.workers,
        use_cache=not args.no_cache,
    )
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
