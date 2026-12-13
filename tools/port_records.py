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
            raise ValueError('Tracking records are not canonical')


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


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('action', choices=['check','bootstrap','export'])
    p.add_argument('--root', type=Path, default=ROOT)
    p.add_argument('--from-db', type=Path)
    p.add_argument('--to', type=Path)
    args = p.parse_args()
    if args.action == 'export':
        if not args.from_db or not args.to or args.to.exists():
            p.error('export requires --from-db and a new --to directory')
        with closing(sqlite3.connect(args.from_db.resolve().as_uri() + '?mode=ro', uri=True)) as conn, conn:
            export(conn, args.to)
    elif args.action == 'bootstrap':
        bootstrap(args.root)
    else:
        with closing(sqlite3.connect(':memory:')) as conn, conn:
            populate(args.root, conn)
            validate(args.root, conn)


if __name__ == '__main__':
    main()
