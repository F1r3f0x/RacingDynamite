"""Manage reviewable port tracking and its disposable SQLite query database."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import sqlite3
from contextlib import closing
import tempfile

ROOT = Path(__file__).resolve().parents[1]
TABLES = ('metadata', 'modules', 'functions', 'function_ranges', 'milestones')
ORDER = ('key', 'id', 'rva', 'function_id,ordinal', 'key')


def encode(value):
    return json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(',', ':'))


def write_rows(path, rows):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(''.join(encode(row) + '\n' for row in rows).encode())


def rows(conn, table):
    conn.row_factory = sqlite3.Row
    order = ORDER[TABLES.index(table)]
    return [dict(r) for r in conn.execute(f'SELECT * FROM {table} ORDER BY {order}')]


def export(conn, dest):
    for table in TABLES:
        data = rows(conn, table)
        if table != 'functions':
            write_rows(dest / (table + '.jsonl'), data)
            continue
        groups = {}
        for row in data:
            groups.setdefault(row['module_id'], []).append(row)
        for module, group in groups.items():
            write_rows(dest / 'functions' / f'{module or 0:03}.jsonl', group)


def read_rows(path):
    return [json.loads(line) for line in path.read_bytes().splitlines()]


def populate(root, conn):
    conn.executescript((root / 'database/schema.sql').read_text())
    data = root / 'tracking/records'
    for table in TABLES:
        paths = sorted((data / 'functions').glob('*.jsonl')) if table == 'functions' else [data / (table + '.jsonl')]
        keys = [r[1] for r in conn.execute(f'PRAGMA table_info({table})')]
        for path in paths:
            for row in read_rows(path):
                if set(keys) != row.keys():
                    raise ValueError(f'Wrong fields in {path.name}')
                if table == 'functions' and path.stem != f"{row['module_id'] or 0:03}":
                    raise ValueError(f'Wrong module for {row["symbol_name"]}')
                params = ','.join('?' for _ in keys)
                conn.execute(f'INSERT INTO {table} VALUES ({params})', [row[k] for k in keys])
    conn.commit()


def validate(root, conn):
    if conn.execute('PRAGMA integrity_check').fetchone()[0] != 'ok' or conn.execute('PRAGMA foreign_key_check').fetchall():
        raise ValueError('Tracking integrity failure')
    from windows_code_ranges import attach_ranges
    functions = {r['rva']: r for r in attach_ranges(conn, rows(conn, 'functions'))}
    base = json.loads((root / 'tracking/import.json').read_bytes())
    if hashlib.sha256((root / 'tracking/baseline.jsonl').read_bytes()).hexdigest() != base['baseline_sha256']:
        raise ValueError('Historical baseline digest differs')
    seen = set()
    for result in read_rows(root / 'tracking/baseline.jsonl'):
        rva = result['rva']
        if rva in seen or rva not in functions:
            raise ValueError(f'Duplicate or missing RVA {rva:#x}')
        seen.add(rva)
        ranges = functions[rva]['code_ranges']
        if ranges != result['ranges']:
            raise ValueError(f'Original extent changed at {rva:#x}')
    if len(seen) != sum(base['states'].values()):
        raise ValueError('Incomplete baseline')
    with tempfile.TemporaryDirectory() as tmp:
        dest = Path(tmp)
        export(conn, dest)
        records = root / 'tracking/records'
        files = lambda d: {p.relative_to(d): p.read_bytes() for p in d.rglob('*.jsonl')}
        if files(records) != files(dest):
            raise ValueError('Tracking records differ from the canonical export. '
                             'For a stale local cache, review edits and run tools/port_records.py refresh')


def bootstrap(root):
    path = root / 'database/decomp.db'
    if path.exists():
        with closing(sqlite3.connect(path.resolve().as_uri() + '?mode=ro', uri=True)) as conn, conn:
            validate(root, conn)
        return
    with tempfile.TemporaryDirectory(dir=path.parent) as temp:
        staged = Path(temp) / 'new.db'
        with closing(sqlite3.connect(staged)) as conn, conn:
            populate(root, conn)
            validate(root, conn)
        # A concurrent initializer must never replace an existing local proof database.
        try:
            os.link(staged, path)
        except FileExistsError:
            bootstrap(root)


def refresh(root):
    """Replace only the authored tables in one transaction. Keep local history."""
    path = root/'database/decomp.db'
    if path.is_symlink():
        raise ValueError('Refusing to refresh a symlinked cache')
    if not path.exists():
        bootstrap(root)
        return
    with tempfile.TemporaryDirectory(dir=path.parent) as tmp:
        fresh = Path(tmp)/'canonical.db'
        with closing(sqlite3.connect(fresh)) as canonical:
            populate(root, canonical)
            validate(root, canonical)
        with closing(sqlite3.connect(path, isolation_level=None)) as db:
            db.execute('PRAGMA foreign_keys=ON')
            db.execute('ATTACH DATABASE ? AS fresh', (str(fresh),))
            db.execute('BEGIN IMMEDIATE')
            try:
                if db.execute('PRAGMA main.integrity_check').fetchone()[0] != 'ok' or list(
                        db.execute('PRAGMA main.foreign_key_check')):
                    raise ValueError('Local database integrity failure')
                if db.execute('SELECT 1 FROM main.verification_runs v '
                              'JOIN main.functions f ON f.id=v.function_id '
                              'LEFT JOIN fresh.functions n ON n.id=f.id '
                              'WHERE n.rva IS NOT f.rva LIMIT 1').fetchone():
                    raise ValueError('Refresh would reassign verification history to another function')
                if all(rows(db, table) == [dict(row) for row in db.execute(
                        f'SELECT * FROM fresh.{table} ORDER BY {order}')]
                       for table, order in zip(TABLES, ORDER)):
                    return
                # Preserve any locally authored edits as well as the two history
                # tables. The writer lock keeps the backup and update consistent.
                directory = root/'build/port-cache-backups'
                directory.mkdir(parents=True, exist_ok=True)
                snapshot = Path(tmp)/'before.db'
                with closing(sqlite3.connect(path.resolve().as_uri()+'?mode=ro', uri=True)) as source, \
                        closing(sqlite3.connect(snapshot)) as backup:
                    source.backup(backup)
                    if backup.execute('PRAGMA integrity_check').fetchone()[0] != 'ok':
                        raise ValueError('Invalid pre-refresh backup')
                digest = hashlib.sha256(snapshot.read_bytes()).hexdigest()
                saved = directory/(digest+'.db')
                try:
                    os.link(snapshot, saved)
                except FileExistsError:
                    if hashlib.sha256(saved.read_bytes()).hexdigest() != digest:
                        raise ValueError('Pre-refresh backup digest mismatch')
                print('Previous cache saved at', saved)
                db.execute('PRAGMA defer_foreign_keys=ON')
                for table in reversed(TABLES):
                    db.execute(f'DELETE FROM main.{table}')
                for table in TABLES:
                    db.execute(f'INSERT INTO main.{table} SELECT * FROM fresh.{table}')
                validate(root, db)
                db.commit()
            finally:
                if db.in_transaction:
                    db.rollback()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('action', choices=['check','bootstrap','refresh','export'])
    p.add_argument('--root', type=Path, default=ROOT)
    p.add_argument('--from-db', type=Path)
    p.add_argument('--to', type=Path)
    args = p.parse_args()
    if args.action == 'export':
        if not args.from_db or not args.to or args.to.exists():
            p.error('export requires --from-db and a new --to directory')
        with closing(sqlite3.connect(args.from_db.resolve().as_uri() + '?mode=ro', uri=True)) as conn, conn:
            export(conn, args.to)
    elif args.action == 'refresh':
        refresh(args.root)
    elif args.action == 'bootstrap':
        bootstrap(args.root)
    else:
        with closing(sqlite3.connect(':memory:')) as conn, conn:
            populate(args.root, conn)
            validate(args.root, conn)


if __name__ == '__main__':
    main()
