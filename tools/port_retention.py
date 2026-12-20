"""Read-only inventory, lossless vault planner, and safe pruner for proof and build directories."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

from port_records import ROOT
from port_evidence import locations, read_receipt

_SMOKE_RE = re.compile(r'build/(?:p|port-proofs)/([0-9a-f]{40})/(run-[^/\s"\']+)')
_BUILD_REF_RE = re.compile(r'build/([A-Za-z0-9_./-]+)')
_PROTECTED_TOP_DIRS = frozenset({
    'port-proofs', 'p', 'port-receipts', 'port-cache-backups',
    'play', 'play-original', 'play-wine', 'ghosts', 'game-smoke',
})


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


def _tag_trees(root):
    trees = set()
    try:
        tags = subprocess.check_output(
            ['git', '--no-optional-locks', 'tag', '-l'],
            cwd=root, text=True, stderr=subprocess.DEVNULL).splitlines()
    except (OSError, subprocess.CalledProcessError):
        return trees
    for tag in tags:
        if not tag:
            continue
        try:
            tree = subprocess.check_output(
                ['git', '--no-optional-locks', 'rev-parse', '--verify', f'{tag}^{{tree}}'],
                cwd=root, text=True, stderr=subprocess.DEVNULL).strip()
            trees.add(tree)
        except subprocess.CalledProcessError:
            pass
    return trees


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


def _collect_protected_build_paths(root):
    """Collect direct + transitive build/ references from docs, README, decomp, and behavior reviews."""
    build_root = (root/'build').resolve()
    direct_files = set()
    direct_dirs = set()
    proof_runs = set()

    scan_files = []
    if (root/'README.md').is_file():
        scan_files.append(root/'README.md')
    for area in ('docs', 'decomp'):
        base = root/area
        if base.is_dir():
            for p in base.rglob('*'):
                if p.is_file() and p.suffix in ('.md', '.json', '.jsonl', '.txt', '.c', '.h'):
                    scan_files.append(p)

    queue = []
    seen_rel = set()
    for p in scan_files:
        try:
            text = p.read_text(errors='replace')
        except OSError:
            continue
        for match in _BUILD_REF_RE.finditer(text):
            rel = match.group(1).rstrip('.,;:)"\'`')
            if not rel or rel in seen_rel:
                continue
            seen_rel.add(rel)
            parts = Path(rel).parts
            if not parts or '..' in parts:
                continue
            if parts[0] in ('port-proofs', 'p'):
                if len(parts) >= 3 and parts[2].startswith('run-'):
                    run_dir = (build_root/parts[0]/parts[1]/parts[2]).resolve()
                    if run_dir.exists():
                        proof_runs.add(run_dir)
                continue
            target = (build_root/rel)
            if target.exists() and not target.is_symlink():
                resolved = target.resolve()
                if not resolved.is_relative_to(build_root):
                    continue
                if resolved.is_dir():
                    direct_dirs.add(resolved)
                elif resolved.is_file():
                    direct_files.add(resolved)
                    queue.append(resolved)

    # Follow transitive build/... paths referenced inside doc-linked JSON/md/txt files.
    while queue:
        src = queue.pop()
        try:
            if src.suffix not in ('.json', '.md', '.txt') or src.stat().st_size > 10_000_000:
                continue
            text = src.read_text(errors='replace')
        except OSError:
            continue
        for match in _BUILD_REF_RE.finditer(text):
            rel = match.group(1).rstrip('.,;:)"\'`')
            if not rel or rel in seen_rel:
                continue
            seen_rel.add(rel)
            parts = Path(rel).parts
            if not parts or '..' in parts:
                continue
            if parts[0] in ('port-proofs', 'p'):
                if len(parts) >= 3 and parts[2].startswith('run-'):
                    run_dir = (build_root/parts[0]/parts[1]/parts[2]).resolve()
                    if run_dir.exists():
                        proof_runs.add(run_dir)
                continue
            target = build_root/rel
            if target.exists() and not target.is_symlink():
                resolved = target.resolve()
                if not resolved.is_relative_to(build_root):
                    continue
                if resolved.is_dir():
                    direct_dirs.add(resolved)
                elif resolved.is_file():
                    direct_files.add(resolved)
                    queue.append(resolved)

    # Keep the 448 review.result JSON files themselves (without their sibling smoke.exe dirs).
    for rel in _review_referenced_runs(root):
        parts = Path(rel).parts
        if len(parts) >= 2 and parts[0] == 'build' and '..' not in parts:
            target = root/rel
            if target.is_file() and not target.is_symlink():
                resolved = target.resolve()
                if resolved.is_relative_to(build_root):
                    direct_files.add(resolved)

    return direct_files, direct_dirs, proof_runs


def _protected_proof_runs(root):
    """Return resolved set of proof run directories that must be retained."""
    protected = set()
    heads = _worktree_head_trees(root)
    active_trees = set(heads.values()) | _tag_trees(root)
    receipts = _collect_receipts(root)
    for proof_dir, rec_list in receipts.items():
        # Check if any receipt referencing this proof belongs to an active HEAD or tagged tree.
        for rec_rel in rec_list:
            rec_path = root/rec_rel
            try:
                raw = json.loads(rec_path.read_bytes())
                if raw.get('tree') in active_trees or raw.get('proof_tree') in active_trees:
                    protected.add(proof_dir)
            except (OSError, ValueError, json.JSONDecodeError):
                continue
    # Also protect any proof run referenced in docs/game_smoke.md or transitively in docs.
    for tree, run_name in _doc_referenced_trees(root):
        for layout in ('port-proofs', 'p'):
            candidate = root/'build'/layout/tree/run_name
            if candidate.exists() and not candidate.is_symlink():
                protected.add(candidate.resolve())
    _, _, doc_runs = _collect_protected_build_paths(root)
    protected |= doc_runs
    return protected, heads, receipts


def analyze(root=ROOT):
    """Classify every run-* proof directory without modifying or deleting files."""
    protected_runs, heads, receipts = _protected_proof_runs(root)
    head_trees = set(heads.values())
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
                if resolved in protected_runs and tree in head_trees and rec_list:
                    category = 'active_head'
                elif resolved in protected_runs:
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


def _path_allocated_bytes(path):
    if path.is_symlink():
        return 0
    if path.is_file():
        return path.lstat().st_blocks * 512
    if path.is_dir():
        return _dir_allocated_bytes(path)
    return 0


def _is_under(path, ancestors):
    return any(path == a or a in path.parents for a in ancestors)


def _is_ancestor_of(path, targets):
    return any(path in t.parents for t in targets)


def plan_prune(root=ROOT, *, measure=True):
    """Build a list of unreferenced proof runs, build/* trial entries, and dangling receipts to remove."""
    root = Path(root).resolve()
    build_root = root/'build'
    if not build_root.is_dir():
        return dict(delete_paths=[], protected_runs=[], estimated_bytes=0, categories={})

    protected_runs, _, _ = _protected_proof_runs(root)
    keep_files, keep_dirs, _ = _collect_protected_build_paths(root)
    keep_all = keep_files | keep_dirs

    to_delete = []
    cat_bytes = {}

    def mark(path, category):
        size = _path_allocated_bytes(path) if measure else 0
        to_delete.append((path, category, size))
        cat_bytes[category] = cat_bytes.get(category, 0) + size

    # 1. Historical / orphan proof runs under build/port-proofs and build/p.
    for layout in ('port-proofs', 'p'):
        base = build_root/layout
        if not base.is_dir() or base.is_symlink():
            continue
        for tree_dir in sorted(base.iterdir()):
            if tree_dir.is_symlink() or not tree_dir.is_dir():
                continue
            for run_dir in sorted(tree_dir.iterdir()):
                if run_dir.is_symlink():
                    continue
                if run_dir.is_dir() and run_dir.name.startswith('run-'):
                    if run_dir.resolve() not in protected_runs:
                        mark(run_dir, 'historical_proof_run')

    # 2. Dangling receipts (and history receipts) whose proof directory is not protected.
    receipts_dir = build_root/'port-receipts'
    if receipts_dir.is_dir() and not receipts_dir.is_symlink():
        for rec_path in sorted(receipts_dir.glob('*.json')):
            if rec_path.is_symlink():
                continue
            try:
                rec = read_receipt(rec_path)
                proof = Path(rec['proof']).resolve()
            except (OSError, ValueError, KeyError, json.JSONDecodeError):
                proof = None
            if proof is None or proof not in protected_runs:
                mark(rec_path, 'dangling_receipt')
                html = rec_path.with_suffix('.html')
                if html.is_file() and not html.is_symlink():
                    mark(html, 'dangling_receipt')
        history_dir = receipts_dir/'history'
        if history_dir.is_dir() and not history_dir.is_symlink():
            for entry in sorted(history_dir.iterdir()):
                if entry.is_symlink():
                    continue
                if entry.is_dir():
                    keep_entry = False
                    for rec_path in entry.glob('*.json'):
                        try:
                            rec = read_receipt(rec_path)
                            if Path(rec['proof']).resolve() in protected_runs:
                                keep_entry = True
                                break
                        except (OSError, ValueError, KeyError, json.JSONDecodeError):
                            pass
                    if not keep_entry:
                        mark(entry, 'dangling_receipt_history')

    # 3. Unreferenced non-proof build/* entries (preserving review.result JSONs, docs refs, and play/smoke dirs).
    def walk_prune(directory):
        for entry in sorted(directory.iterdir()):
            if entry.is_symlink():
                continue
            resolved = entry.resolve()
            if _is_under(resolved, keep_all):
                continue
            if resolved.is_dir() and _is_ancestor_of(resolved, keep_all):
                walk_prune(entry)
            else:
                mark(entry, 'unreferenced_build_artifact')

    for entry in sorted(build_root.iterdir()):
        if entry.is_symlink() or entry.name in _PROTECTED_TOP_DIRS:
            continue
        resolved = entry.resolve()
        if _is_under(resolved, keep_all):
            continue
        if resolved.is_dir() and _is_ancestor_of(resolved, keep_all):
            walk_prune(entry)
        else:
            mark(entry, 'unreferenced_build_artifact')

    return dict(
        delete_paths=to_delete,
        protected_runs=sorted(str(p) for p in protected_runs),
        estimated_bytes=sum(size for _, _, size in to_delete),
        categories=cat_bytes,
    )


def _remove_empty_parents(start_dir, stop_dir):
    cur = start_dir
    while cur != stop_dir and cur.is_dir() and not cur.is_symlink():
        try:
            next(cur.iterdir())
            break
        except StopIteration:
            cur.rmdir()
            cur = cur.parent


def prune(root=ROOT):
    """Execute plan_prune(root) safely without following symlinks."""
    root = Path(root).resolve()
    build_root = root/'build'
    before_bytes = None
    scanner_cmd = None
    try:
        from workspace_storage import scanner_command
        scanner_cmd = scanner_command(root.parent)
        out = subprocess.check_output([*scanner_cmd, str(build_root)], text=True, timeout=120)
        before_bytes = int(out.splitlines()[0].split('\t', 1)[0])
    except (ImportError, OSError, ValueError, IndexError, subprocess.SubprocessError):
        pass
    plan = plan_prune(root, measure=before_bytes is None)
    removed = 0
    reclaimed = 0
    cat_counts = {}
    for path, category, size in plan['delete_paths']:
        if path.is_symlink() or not path.exists():
            continue
        if not path.resolve().is_relative_to(build_root):
            raise ValueError(f'Refusing to delete outside build/: {path}')
        if path.is_dir():
            shutil.rmtree(path)
        else:
            path.unlink()
        removed += 1
        reclaimed += size
        cat_counts[category] = cat_counts.get(category, 0) + 1
        _remove_empty_parents(path.parent, build_root)
    if before_bytes is not None and scanner_cmd is not None:
        try:
            out = subprocess.check_output([*scanner_cmd, str(build_root)], text=True, timeout=120)
            after_bytes = int(out.splitlines()[0].split('\t', 1)[0])
            reclaimed = max(0, before_bytes - after_bytes)
        except (OSError, ValueError, IndexError, subprocess.SubprocessError):
            pass
    return dict(
        removed_entries=removed,
        reclaimed_bytes=reclaimed,
        categories=plan['categories'] if before_bytes is None else cat_counts,
        protected_runs=plan['protected_runs'],
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--json', action='store_true')
    parser.add_argument('--prune', action='store_true',
                        help='Delete unreferenced historical proof runs, trial build dirs, and dangling receipts')
    args = parser.parse_args()
    if args.prune:
        result = prune(ROOT)
        if args.json:
            print(json.dumps(result, indent=2))
            return 0
        print(f"Pruned {result['removed_entries']} entries; reclaimed {result['reclaimed_bytes']/1e9:.2f} GB")
        for cat, val in sorted(result['categories'].items()):
            print(f"  {cat:28s}: {val}")
        print(f"Protected proof runs: {len(result['protected_runs'])}")
        for run in result['protected_runs']:
            print("  keep:", run)
        return 0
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
