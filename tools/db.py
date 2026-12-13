#!/usr/bin/env python3
"""CLI for active Windows tracking. Status queries are read-only; exports are explicit."""
import argparse
import json
import sqlite3
import sys
from pathlib import Path
from windows_tracking import ROOT, STAGES, connect, migrate, snapshot, export, dump_sql, audit, inside, load_target, pe_inventory
from windows_code_ranges import validate_ranges, fingerprint, attach_ranges, RANGE_HASH


def code_range(text):
    try:
        rva, size = text.split(':')
        return dict(rva=int(rva, 0), byte_size=int(size, 0))
    except (ValueError, TypeError):
        raise argparse.ArgumentTypeError('Use RVA:SIZE for each code range') from None


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='command',required=True)
    sub.add_parser('migrate-windows',help='Migrate recognized legacy tracking or upgrade Windows schema without resetting evidence')
    sub.add_parser('status',help='Read active Windows progress and current evidence counts')
    update = sub.add_parser('update',help='Generate the JSON inventory, function registry and both dashboards')
    update.add_argument('--check',action='store_true',help='Report generated-output drift without writing')
    sub.add_parser('dashboard',help='Alias of update; all generated outputs stay consistent')
    sub.add_parser('export-markdown',help='Alias of update')
    sub.add_parser('dump-sql',help='Write a restorable SQL snapshot to database/dump.sql')
    sub.add_parser('audit',help='Validate Windows provenance and result freshness')
    add = sub.add_parser('add-candidate', help='Import a fingerprinted executable extent absent from FPO; boundary evidence required')
    add.add_argument('rva', type=lambda x: int(x, 0))
    add_extent = add.add_mutually_exclusive_group()
    add_extent.add_argument('--size', type=lambda x: int(x, 0), help='Contiguous extent; omit extent arguments for an unknown size')
    add_extent.add_argument('--code-range', type=code_range, action='append', help='Repeat ordered RVA:SIZE ranges; gaps are excluded')
    add.add_argument('--evidence', required=True)
    add.add_argument('--confidence', required=True)
    add.add_argument('--allow-nonexecutable', action='store_true', help='Observed call target in a file-backed section lacking PE execute flag; requires explicit evidence')
    stage = sub.add_parser('set-status',help='Set analysis stage by numeric Windows RVA; never marks validation passed')
    stage.add_argument('rva',type=lambda x:int(x,0))
    stage.add_argument('stage',choices=STAGES)
    describe = sub.add_parser('describe',help='Document an existing Windows candidate')
    describe.add_argument('rva',type=lambda x:int(x,0))
    describe.add_argument('--name')
    describe.add_argument('--class',dest='classification',choices=['unknown','game','crt','thunk'])
    describe.add_argument('--source')
    describe.add_argument('--evidence')
    describe.add_argument('--abi')
    describe.add_argument('--notes')
    describe.add_argument('--fidelity',choices=['unknown','EXACT','ADAPTED','EXTENDED','INFRASTRUCTURE'])
    describe.add_argument('--confidence')
    describe_extent = describe.add_mutually_exclusive_group()
    describe_extent.add_argument('--size', type=lambda x: int(x, 0), help='Authenticate a previously unknown contiguous extent')
    describe_extent.add_argument('--code-range', type=code_range, action='append', help='Repeat authenticated RVA:SIZE ranges; established ranges cannot change')
    describe.add_argument('--allow-nonexecutable', action='store_true')
    args = parser.parse_args(argv)
    try:
        if args.command=='migrate-windows':
            print('Migrated authentic Windows inventory.' if migrate() else 'Windows store already active; left existing evidence unchanged.')
        elif args.command=='status':
            data = snapshot()
            print(json.dumps({'target':data['target']['binary'],'binary_sha256':data['target']['sha256'],
                              **data['summary'],'snapshot_id':data['snapshot_id']},indent=2))
            print('Inventory coverage incomplete; these are inventoried extent metrics, not game completion.')
        elif args.command == 'dump-sql':
            print(f'SQL snapshot written to {dump_sql(ROOT)}')
        elif args.command in ('update','dashboard','export-markdown'):
            data = export(check=getattr(args,'check',False))
            print(f"Snapshot {data['snapshot_id'][:12]}: {data['summary']['functions']} Windows candidates; outputs {'current' if getattr(args,'check',False) else 'updated'}.")
        elif args.command=='audit':
            data = audit()
            print(f"PASS: {data['summary']['functions']} Windows extents and recorded source/run provenance.")
        elif args.command == 'add-candidate':
            target, data = load_target()
            _, sections = pe_inventory(data)
            evidence = inside(ROOT, args.evidence)
            if not evidence.is_file() or not args.confidence.strip() or args.rva < 0 or (args.size is not None and args.size <= 0):
                raise ValueError('Positive extent and existing boundary evidence required')
            ranges = validate_ranges(args.rva, args.code_range) if args.code_range else [
                dict(rva=args.rva, byte_size=args.size if args.size is not None else 1)]
            digest = fingerprint(data, sections, args.rva, ranges, explicit=bool(args.code_range),
                                 allow_nonexecutable=args.allow_nonexecutable)
            total = sum(r['byte_size'] for r in ranges) if args.code_range else args.size
            origin = ('authenticated-code-ranges' if args.code_range else
                      'authenticated-file-analysis' if args.size is not None else 'authenticated-entry-analysis')
            with connect(writable=True) as conn:
                if conn.execute('SELECT id FROM functions WHERE rva=?', (args.rva,)).fetchone():
                    raise ValueError('Candidate already exists; use describe')
                cursor = conn.execute('''INSERT INTO functions(rva,byte_size,symbol_name,extent_origin,
                    extent_confidence,routine_sha256,evidence_path) VALUES (?,?,?,?,?,?,?)''',
                    (args.rva, total, f"sub_{int(target['image_base'],16)+args.rva:08X}",
                     origin, args.confidence, digest if total is not None else None, args.evidence))
                if args.code_range:
                    conn.executemany('INSERT INTO function_ranges(function_id,ordinal,rva,byte_size) VALUES(?,?,?,?)',
                        [(cursor.lastrowid, i, r['rva'], r['byte_size']) for i, r in enumerate(ranges)])
            print('Imported candidate only; use describe and set-status to record actual findings.')
        else:
            with connect(writable=True) as conn:
                fn = conn.execute('SELECT * FROM functions WHERE rva=?',(args.rva,)).fetchone()
                if not fn:
                    raise ValueError('Unknown Windows RVA; export/import new candidates from authentic analysis first')
                if args.command=='set-status':
                    conn.execute('UPDATE functions SET analysis_stage=? WHERE id=?',(args.stage,fn['id']))
                else:
                    if args.size is not None or args.code_range:
                        if (args.size is not None and args.size <= 0) or not args.evidence or not args.confidence or not args.confidence.strip():
                            raise ValueError('Positive extent, evidence and confidence required')
                        target, data = load_target()
                        _, sections = pe_inventory(data)
                        if not inside(ROOT, args.evidence).is_file():
                            raise ValueError('Extent evidence must exist')
                        ranges = validate_ranges(args.rva, args.code_range) if args.code_range else [
                            dict(rva=args.rva, byte_size=args.size)]
                        current = next(row for row in attach_ranges(conn, [dict(r) for r in conn.execute('SELECT * FROM functions')])
                                       if row['id'] == fn['id'])
                        if fn['byte_size'] is not None and ranges != current['code_ranges']:
                            raise ValueError('Cannot replace an established extent or code ranges')
                        explicit = current['routine_hash_format'] == RANGE_HASH if fn['byte_size'] is not None else bool(args.code_range)
                        digest = fingerprint(data, sections, args.rva, ranges, explicit=explicit,
                                             allow_nonexecutable=args.allow_nonexecutable)
                        total = sum(r['byte_size'] for r in ranges)
                        origin = fn['extent_origin'] if fn['byte_size'] is not None else (
                            'authenticated-code-ranges' if explicit else 'authenticated-file-analysis')
                        conn.execute('UPDATE functions SET byte_size=?,routine_sha256=?,extent_origin=? WHERE id=?',
                                     (total, digest, origin, fn['id']))
                        if explicit and fn['byte_size'] is None:
                            conn.executemany('INSERT INTO function_ranges(function_id,ordinal,rva,byte_size) VALUES(?,?,?,?)',
                                [(fn['id'], i, r['rva'], r['byte_size']) for i, r in enumerate(ranges)])
                    mapping = {'name':'symbol_name','classification':'classification','source':'source_path','evidence':'evidence_path',
                               'abi':'abi','notes':'notes','fidelity':'fidelity','confidence':'extent_confidence'}
                    for argument,column in mapping.items():
                        value = getattr(args,argument)
                        if value is not None:
                            if argument in ('source','evidence'):
                                inside(ROOT,value)
                            if argument == 'source':
                                module_name = Path(value).name
                                module = conn.execute('SELECT id,source_path FROM modules WHERE name=?',
                                                      (module_name,)).fetchone()
                                if module and module['source_path'] != value:
                                    raise ValueError('Module filename already owns another source path')
                                conn.execute('INSERT OR IGNORE INTO modules(name,source_path) VALUES (?,?)',
                                             (module_name, value))
                                module_id = conn.execute('SELECT id FROM modules WHERE name=?',
                                                         (module_name,)).fetchone()['id']
                                conn.execute('UPDATE functions SET module_id=? WHERE id=?', (module_id, fn['id']))
                            conn.execute(f'UPDATE functions SET {column}=? WHERE id=?',(value,fn['id']))
            print('Updated record; run db.py audit and db.py update to validate/export.')
        return 0
    except (OSError,ValueError,KeyError,sqlite3.Error) as exc:
        print(f'[FAIL] {exc}',file=sys.stderr)
        return 1


if __name__=='__main__':
    sys.exit(main())
