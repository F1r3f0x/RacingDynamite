"""Fast scratch-only preflight: compile, link, and replay selected contracts without touching build/."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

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


def run_preflight(root=ROOT, *, rvas=None, owners=None, changed_only=False, use_staged=False, workers=None):
    scratch = os.environ.get('RACING_BUILD_SCRATCH')
    if not scratch or not Path(scratch).is_dir():
        raise ValueError('Run under ../run-build-scratch.py --private-wine')
    workers = workers or int(os.environ.get('RACING_REPLAY_WORKERS', '6'))
    selected = select_contracts(root, rvas=rvas, owners=owners, changed_only=changed_only)
    if not selected:
        print('No matching accepted contracts selected; skipping preflight replay.')
        return dict(selected=0, results=[])

    t0 = time.monotonic()
    with tempfile.TemporaryDirectory(dir=scratch, prefix='preflight-') as tmp:
        copy = Path(tmp)
        _copy_worktree(root, copy, use_staged=use_staged)
        cmd = [
            sys.executable, '-B', '-c',
            (
                'import json, sys; from pathlib import Path; '
                'sys.path.insert(0, "tools"); '
                'from port_behavior import records, replay_contracts; '
                'from port_compile import compile_units_parallel; '
                'from port_link import link_port; '
                'from port_records import ROOT, bootstrap; '
                'from windows_tracking import inventory; '
                'rvas = set(json.loads(sys.argv[1])); '
                'workers = int(sys.argv[2]); '
                'bootstrap(ROOT); '
                'sources = sorted({f["source_path"] for f in inventory(ROOT) if f["analysis_stage"] == "reconstructed"}); '
                'manifest = compile_units_parallel(ROOT, sources, workers=workers); '
                'link = link_port(ROOT, manifest); '
                'acc = {r: rec for r, rec in records(ROOT).items() if r in rvas}; '
                'proofs = replay_contracts(ROOT, acc, manifest, link, workers=workers); '
                'print("PREFLIGHT_RESULT:" + json.dumps([dict(rva=p["rva"], owner=p["owner"], elapsed_ms=p["elapsed_ms"]) for p in proofs]))'
            ),
            json.dumps(sorted(selected)),
            str(workers),
        ]
        out = subprocess.run(cmd, cwd=copy, check=True, text=True, stdout=subprocess.PIPE, stderr=None)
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
    args = parser.parse_args()
    run_preflight(
        ROOT,
        rvas=_parse_rvas(args.rvas),
        owners=args.owners,
        changed_only=args.changed,
        use_staged=args.staged,
        workers=args.workers,
    )
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
