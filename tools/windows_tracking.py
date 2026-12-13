"""Windows inventory and byte-matching evidence; legacy results remain historical."""
import hashlib
import json
import re
import sqlite3
import struct
from contextlib import contextmanager
from datetime import datetime, timezone
from pathlib import Path
from tempfile import NamedTemporaryFile
from windows_code_ranges import attach_ranges, fingerprint, RANGE_HASH
ROOT = Path(__file__).resolve().parents[1]
SCHEMA_VERSION = '3'
STAGES = ('unidentified', 'named', 'analyzed', 'reconstructed')
KINDS = ('compilation', 'raw_bytes', 'instructions', 'linked', 'emulation', 'native')

def inside(root, relative):
    path = (root / relative).resolve()
    if Path(relative).is_absolute() or not path.is_relative_to(root.resolve()):
        raise ValueError('Path must remain inside repository')
    return path

def canonical(value):
    return json.dumps(value, sort_keys=True, separators=(',', ':'), ensure_ascii=False)

def sha(data):
    return hashlib.sha256(data).hexdigest()

def utc_now():
    return datetime.now(timezone.utc).isoformat(timespec='seconds')

def load_target(root=ROOT):
    target = json.loads((root/'decomp/target.json').read_text(encoding='utf-8-sig'))
    data = inside(root, target['binary']).read_bytes()
    from decomp_doctor import inspect_target
    if not inspect_target(root, target)['verified']:
        raise ValueError('Authentic binary does not match target manifest')
    return target, data

def pe_inventory(data):
    """Read file-backed executable FPO extents, rejecting invalid/duplicate records."""
    from decomp_doctor import pe_summary
    header = pe_summary(data)
    nt = struct.unpack_from('<I', data, 60)[0]
    opt = nt+24
    optional_size = struct.unpack_from('<H', data, nt+20)[0]
    if optional_size < 152 or struct.unpack_from('<I', data, opt+92)[0] < 7:
        raise ValueError('PE has no debug data-directory slot')
    sections = []
    for i in range(header['sections']):
        offset = opt+optional_size+40*i
        vs, rva, raw_size, raw_offset = struct.unpack_from('<IIII', data, offset+8)
        flags = struct.unpack_from('<I', data, offset+36)[0]
        if raw_offset+raw_size > len(data):
            raise ValueError('Truncated raw section')
        sections.append({'name': data[offset:offset+8].rstrip(b'\0').decode('ascii'),
                         'rva': rva, 'virtual_size': vs, 'raw_size': raw_size,
                         'raw_offset': raw_offset, 'executable': bool(flags & 0x20000000)})
    def offset_of(rva, size):
        for section in sections:
            delta = rva-section['rva']
            if delta >= 0 and delta+size <= section['raw_size']:
                return section['raw_offset']+delta
        raise ValueError('RVA extent is not file-backed')
    debug_rva, debug_size = struct.unpack_from('<II', data, opt+144)
    if not debug_size or debug_size % 28:
        raise ValueError('Missing or invalid debug directory')
    debug_offset = offset_of(debug_rva, debug_size)
    records = {}
    for offset in range(debug_offset, debug_offset+debug_size, 28):
        kind, size, address, pointer = struct.unpack_from('<IIII', data, offset+12)
        if kind != 3:
            continue
        if size % 16 or pointer+size > len(data):
            raise ValueError('Truncated FPO data')
        for rva, length, locals_, parameters, flags in struct.iter_unpack('<IIIHH', data[pointer:pointer+size]):
            if length <= 0 or rva in records:
                raise ValueError('Invalid or duplicate FPO extent')
            if not any(s['executable'] and s['rva'] <= rva and rva+length <= s['rva']+s['virtual_size'] for s in sections):
                raise ValueError('FPO extent leaves an executable section')
            raw = offset_of(rva, length)
            records[rva] = {'rva': rva, 'byte_size': length, 'routine_sha256': sha(data[raw:raw+length])}
    if not records:
        raise ValueError('No FPO records')
    return [records[rva] for rva in sorted(records)], sections

@contextmanager
def connect(root=ROOT, writable=False):
    path = root/'database/decomp.db'
    if not path.is_file():
        raise ValueError('Tracking database is missing; run db.py migrate-windows')
    conn = sqlite3.connect(path.resolve().as_uri()+('?mode=rw' if writable else '?mode=ro'), uri=True)
    conn.row_factory = sqlite3.Row
    conn.execute('PRAGMA foreign_keys=ON')
    meta = dict(conn.execute('SELECT key,value FROM metadata'))
    target = json.loads((root/'decomp/target.json').read_text(encoding='utf-8-sig'))
    if meta.get('schema_version') != SCHEMA_VERSION or meta.get('target_sha256', '').lower() != target['sha256'].lower():
        conn.close()
        raise ValueError('Database is legacy or targets another binary; run migrate-windows')
    try:
        conn.execute('SELECT function_id,ordinal,rva,byte_size FROM function_ranges LIMIT 0')
        with conn:
            yield conn
    finally:
        conn.close()


def migrate(root=ROOT):
    load_target(root)
    with connect(root, True) as conn:
        present = conn.execute("SELECT value FROM metadata WHERE key='matching_schema_version'").fetchone()
        if present:
            if present[0] != '1':
                raise ValueError('Unknown matching schema')
            return False
        conn.execute('CREATE TABLE IF NOT EXISTS matching_runs (id INTEGER PRIMARY KEY, recorded_at TEXT NOT NULL, report_json TEXT NOT NULL)')
        conn.execute("INSERT INTO metadata VALUES ('matching_schema_version','1')")
        conn.execute("INSERT INTO metadata VALUES ('legacy_validation_policy','historical only; never matching evidence')")
    return True


def inventory(root=ROOT):
    with connect(root) as conn:
        functions = attach_ranges(conn, [dict(row) for row in conn.execute('SELECT * FROM functions ORDER BY rva')])
    from runtime_providers import annotate
    return annotate(functions, root)


def supplied_by_runtime(function):
    """Vendor code remains address evidence, outside source reconstruction progress."""
    return function.get('classification') == 'crt' and bool(function.get('runtime_provider'))



def source_inventory(root=ROOT):
    return [function for function in inventory(root) if not supplied_by_runtime(function)]


def inventory_hash(root=ROOT):
    return sha(canonical(inventory(root)).encode())


def record_matching(report, root=ROOT):
    from matching_build import input_hashes
    target, _ = load_target(root)
    if report.get('schema_version') != 1 or report.get('target_sha256') != target['sha256'].lower():
        raise ValueError('Comparison target or report version differs')
    allowed = {f['rva'] for f in source_inventory(root)}
    seen = set()
    for result in report['functions']:
        if (result['rva'] not in allowed or result['rva'] in seen or
                result.get('producer_kind') == 'vendor_archive' or
                result['state'] not in ('blocked','different','relocation_match')):
            raise ValueError('Invalid or duplicated function comparison')
        seen.add(result['rva'])
    for name, digest in report['artifacts'].items():
        path = inside(root,name)
        if not name.startswith('build/matching/') or sha(path.read_bytes()) != digest:
            raise ValueError('Comparison artifact is missing or modified')
    if report['inputs'] != input_hashes(root) or report['inventory_sha256'] != inventory_hash(root):
        raise ValueError('Inputs changed before recording comparison')
    with connect(root, True) as conn:
        conn.execute('INSERT INTO matching_runs(recorded_at,report_json) VALUES (?,?)', (utc_now(),canonical(report)))


def union_size(ranges):
    end = -1
    size = 0
    for start, length in sorted(ranges):
        size += max(0, start+length-max(start,end))
        end = max(end,start+length)
    return size


def snapshot(root=ROOT, _target=None):
    from matching_build import input_hashes
    target, _ = _target or load_target(root)
    functions = source_inventory(root)
    with connect(root) as conn:
        meta = dict(conn.execute('SELECT key,value FROM metadata'))
        reports = [json.loads(row[0]) for row in conn.execute('SELECT report_json FROM matching_runs ORDER BY id')]
    current_inputs = input_hashes(root)
    inv_hash = inventory_hash(root)
    latest = {}
    for report in reports:
        fresh = report['inputs'] == current_inputs and report['inventory_sha256'] == inv_hash
        if fresh:
            for artifact, digest in report.get('artifacts',{}).items():
                path = inside(root, artifact)
                if not path.is_file() or sha(path.read_bytes()) != digest:
                    fresh = False
        for result in report['functions']:
            latest[result['rva']] = {**result, 'fresh':fresh}
    for fn in functions:
        evidence = latest.get(fn['rva'])
        fn['matching'] = evidence if evidence and evidence['fresh'] else dict(state='unreviewed', reason='No current matching proof')
        fn['historical_matching_state'] = evidence['state'] if evidence and not evidence['fresh'] else None
    from source_forms import implementation_forms, summarize
    forms = implementation_forms(root, functions)
    for fn in functions:
        fn['implementation'] = forms[fn['rva']]
    states = {}
    for fn in functions:
        state=fn['matching']['state']; states[state]=states.get(state,0)+1
    matched = [f for f in functions if f['matching']['state'] in ('relocation_match','exact_function')]
    result = dict(schema_version=4, target=target, metadata=meta, functions=functions,
                  summary=dict(recorded_extent_bytes=union_size([(r['rva'],r['byte_size']) for f in functions for r in f['code_ranges']]), summed_extent_bytes=sum(f['byte_size'] or 0 for f in functions), overlap_bytes=sum(f['byte_size'] or 0 for f in functions)-union_size([(r['rva'],r['byte_size']) for f in functions for r in f['code_ranges']]), reconstructed_extent_bytes=union_size([(r['rva'],r['byte_size']) for f in functions if f['analysis_stage']=='reconstructed' for r in f['code_ranges']]), functions=len(functions), reconstructed=sum(f['analysis_stage']=='reconstructed' for f in functions),
                    matching_states=states, matched_code_bytes=union_size([(r['rva'],r['byte_size']) for f in matched for r in f['code_ranges']]),
                    game_matching_functions=sum(f['classification']=='game' for f in matched),
                    library_matching_functions=sum(f['classification']=='crt' for f in matched)),
                  scope='Source reconstruction only; compiler-provided runtime routines are excluded. Legacy behavioral results remain historical.')
    result['summary']['source_matching_functions'] = len(matched)
    result['summary']['implementation_forms'] = summarize(functions, union_size)
    result['snapshot_id']=sha(canonical(result).encode())
    return result


def audit(root=ROOT, require_fresh=True, data=None):
    target, raw = load_target(root)
    _, sections = pe_inventory(raw)
    from source_audit import definitions
    sources={}
    for fn in inventory(root):
        if fn['code_ranges']:
            digest = fingerprint(raw, sections, fn['rva'], fn['code_ranges'],
                                 explicit=fn['routine_hash_format']==RANGE_HASH, allow_nonexecutable=True)
            if digest != fn['routine_sha256']:
                raise ValueError(f"code range/hash mismatch: {fn['rva']:#x}")
        else:
            try:
                fingerprint(raw, sections, fn['rva'], [dict(rva=fn['rva'],byte_size=1)], allow_nonexecutable=True)
            except ValueError as exc:
                raise ValueError('invalid authenticated entry') from exc
        if fn['analysis_stage']=='reconstructed':
            for key in ('source_path','evidence_path'):
                if not fn[key] or not inside(root, fn[key]).is_file():
                    raise ValueError(f"Missing {key}: {fn['rva']:#x}")
            source=fn['source_path']
            if source not in sources:
                text=inside(root,source).read_text(encoding='utf-8-sig')
                sources[source]=(text,{d['symbol'] for d in definitions(text)})
            text,names=sources[source]
            va=int(target['image_base'],16)+fn['rva']
            annotated=re.search(r'@original\s+'+re.escape(fn['symbol_name'])+r'\s+\(IGN_WIN\.EXE\s*@\s*(0x[0-9a-fA-F]+)',text)
            if fn['symbol_name'] not in names or not annotated or int(annotated[1],16)!=va:
                raise ValueError('Source definition/provenance differs: '+fn['symbol_name'])
    # Find annotations absent from tracking; never silently drop them from the queue.
    known={f['rva'] for f in inventory(root)}
    base=int(target['image_base'],16)
    for path in (root/'decomp/src').glob('*'):
        if path.suffix not in ('.c','.cpp','.asm'):
            continue
        text=path.read_text(encoding='utf-8-sig')
        for address in re.findall(r'@original[^\n]*IGN_WIN\.EXE\s*@\s*(0x[0-9a-fA-F]+)',text):
            if int(address,16)-base not in known:
                raise ValueError('Untracked original annotation: '+address)
    return snapshot(root, _target=(target, raw))


def dump_sql(root=ROOT):
    """Write a restorable SQL export from a single read-only snapshot."""
    path = root / 'database/dump.sql'
    temporary = None
    try:
        with NamedTemporaryFile(mode='w', encoding='utf-8', newline='\n',
                                dir=path.parent, prefix='.dump-', suffix='.tmp',
                                delete=False) as stream:
            temporary = Path(stream.name)
            with connect(root) as conn:
                conn.execute('BEGIN')
                stream.write('PRAGMA foreign_keys=OFF;\n')
                for line in conn.iterdump():
                    stream.write(line + '\n')
                stream.write('PRAGMA foreign_keys=ON;\n')
        temporary.replace(path)
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)
    return path


def export(root=ROOT, check=False, data=None):
    data = data or audit(root)
    rows=['| RVA | Code ranges | Symbol | Analysis | Source form | Matching | Reason |','|---|---|---|---|---|---|---|']
    for fn in data['functions']:
        m=fn['matching']
        ranges=', '.join(f"0x{r['rva']:X}+{r['byte_size']}" for r in fn['code_ranges'])
        rows.append(f"| 0x{fn['rva']:x} | {ranges} | {fn['symbol_name']} | {fn['analysis_stage']} | {fn['implementation']['label']} | {m['state']} | {m.get('reason','')} |")
    forms = data['summary']['implementation_forms']
    overview = ['| Source form | Functions | Relocation-aware matches | Matched code bytes |', '|---|---:|---:|---:|']
    from source_forms import LABELS
    for form, stats in forms.items():
        overview.append(f"| {LABELS[form]} | {stats['functions']} | {stats['matching_functions']} | {stats['matched_code_bytes']} |")
    markdown=('# Windows matching inventory\n\n'+data['scope']+'\n\n'+
              'Source forms are conservative lexical classifications, including macro/inline assembly and empty barriers. '
              'Assembly-backed matches remain protected; they do not establish recovered high-level source. '
              'Per-form byte unions can overlap and must not be added to obtain whole-image coverage.\n\n'+
              '\n'.join(overview)+'\n\n'+'\n'.join(rows)+'\n')
    from windows_dashboard import render_dashboard
    _, raw = load_target(root)
    _, sections = pe_inventory(raw)
    page = render_dashboard(data, raw, sections)
    files={'docs/tracking/windows_inventory.json':json.dumps(data,indent=2)+'\n','docs/ghidra/functions.md':markdown,
           'dashboard.html':page,'docs/dashboard.html':page}
    for name,text in files.items():
        path=root/name
        if check:
            if not path.is_file() or path.read_text(encoding='utf-8')!=text:
                raise ValueError('Stale generated output: '+name)
        else:
            path.parent.mkdir(parents=True,exist_ok=True)
            path.write_text(text,encoding='utf-8',newline='\n')
    return data
