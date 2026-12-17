"""Read-only inventory and lossless Zstandard vault planner for proof directories."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys

from port_records import ROOT
from port_evidence import locations, read_receipt

_SMOKE_RE = re.compile(r'build/(?:p|port-proofs)/([0-9a-f]{40})/(run-[^/\s"\']+)')


def _dir_allocated_bytes(directory):
    seen = set()
    total = 0
    for path in directory.rglob('*'):
        if path.is_symlink():
            continue
        st = path.lstat()
        inode = (st.st_dev, st.st_ino)
        if inode in seen:
            continue
        seen.add(inode)
        total += st.st_blocks * 512
    return total


def _worktree_head_trees(root):
    heads = {}
    for loc in locations(root):
        try:
            tree = subprocess.check_output(
                ['git', '--no-optional-locks', 'rev-parse', '--verify', 'HEAD^{tree}'],
                cwd=loc, text=True, stderr=subprocess.DEVNULL).strip()
            heads[loc] = tree
        except subprocess.CalledProcessError:
            pass
    return heads


def _collect_receipts(root):
    receipts = {}
    receipts_dir = root/'build/port-receipts'
    if not receipts_dir.is_dir():
        return receipts
    candidates = list(receipts_dir.glob('*.json'))
    history = receipts_dir/'history'
    if history.is_dir():
        candidates.extend(history.glob('*/*.json'))
    for path in sorted(candidates):
        try:
            receipt = read_receipt(path)
        except (OSError, ValueError, KeyError, json.JSONDecodeError):
            continue
        proof = Path(receipt['proof']).resolve()
        receipts.setdefault(proof, []).append(str(path.relative_to(root)))
    return receipts


def _review_referenced_runs(root):
    refs = {}
    behavior_dir = root/'tracking/behavior'
    if behavior_dir.is_dir():
        for path in sorted(behavior_dir.glob('*.json')):
            try:
                record = json.loads(path.read_bytes())
                res = record.get('review', {}).get('result')
                if res:
                    refs.setdefault(res, []).append(path.name)
            except (OSError, ValueError, json.JSONDecodeError):
                continue
    return refs


def _doc_referenced_trees(root):
    trees = {}
    smoke = root/'docs/game_smoke.md'
    if smoke.is_file():
        for match in _SMOKE_RE.finditer(smoke.read_text(errors='replace')):
            trees.setdefault((match.group(1), match.group(2)), []).append('docs/game_smoke.md')
    return trees


def analyze(root=ROOT):
    """Classify every run-* proof directory without modifying or deleting files."""
    heads = _worktree_head_trees(root)
    head_trees = set(heads.values())
    receipts = _collect_receipts(root)
    review_refs = _review_referenced_runs(root)
    doc_refs = _doc_referenced_trees(root)

    entries = []
    totals = {}
    for layout in ('port-proofs', 'p'):
        base = root/'build'/layout
        if not base.is_dir():
            continue
        for tree_dir in sorted(base.iterdir()):
            if not tree_dir.is_dir() or tree_dir.is_symlink():
                continue
            tree = tree_dir.name
            for run_dir in sorted(tree_dir.iterdir()):
                if not run_dir.is_dir() or run_dir.is_symlink() or not run_dir.name.startswith('run-'):
                    continue
                resolved = run_dir.resolve()
                allocated = _dir_allocated_bytes(run_dir)
                rec_list = receipts.get(resolved, [])
                doc_hits = doc_refs.get((tree, run_dir.name), [])
                if tree in head_trees and rec_list:
                    category = 'active_head'
                elif doc_hits:
                    category = 'referenced_by_review_or_doc'
                elif rec_list:
                    category = 'historical_receipt_only'
                else:
                    category = 'orphan_run'
                entries.append(dict(
                    path=run_dir.relative_to(root).as_posix(),
                    tree=tree,
                    run=run_dir.name,
                    layout=layout,
                    category=category,
                    allocated_bytes=allocated,
                    receipts=rec_list,
                    references=doc_hits,
                ))
                totals[category] = totals.get(category, 0) + allocated

    vault_candidates = [e for e in entries if e['category'] in ('historical_receipt_only', 'orphan_run')]
    suggested = []
    for item in sorted(vault_candidates, key=lambda e: -e['allocated_bytes'])[:10]:
        name = f"proof-{item['tree'][:12]}-{item['run']}"
        suggested.append(
            f"python3.14 -B ../run-build-scratch.py -- python3.14 -B ../archival/vault.py {name} "
            f"inventory --source {ROOT.name}/{item['path']}"
        )
    return dict(
        root=str(root),
        worktree_heads={str(k): v for k, v in heads.items()},
        review_count=len(review_refs),
        run_count=len(entries),
        category_bytes=totals,
        total_allocated_bytes=sum(totals.values()),
        vault_eligible_bytes=sum(e['allocated_bytes'] for e in vault_candidates),
        runs=entries,
        suggested_vault_commands=suggested,
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--json', action='store_true')
    args = parser.parse_args()
    report = analyze(ROOT)
    if args.json:
        print(json.dumps(report, indent=2))
        return 0
    print(f"Proof runs scanned: {report['run_count']}, total allocated: {report['total_allocated_bytes']/1e9:.2f} GB")
    for cat, size in sorted(report['category_bytes'].items()):
        cnt = sum(1 for r in report['runs'] if r['category'] == cat)
        print(f"  {cat:28s}: {cnt:4d} runs | {size/1e9:7.2f} GB")
    print(f"Vault-eligible (read-only proposal): {report['vault_eligible_bytes']/1e9:.2f} GB")
    for cmd in report['suggested_vault_commands'][:3]:
        print(" ", cmd)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
