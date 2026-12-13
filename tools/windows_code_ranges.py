"""Authenticated Windows code ranges; contiguous legacy fingerprints stay stable."""
import hashlib
import json


RAW_HASH = 'sha256-bytes'
RANGE_HASH = 'sha256-code-ranges-v1'


def validate_ranges(entry, ranges):
    if type(entry) is not int or not 0 <= entry < 0x100000000:
        raise ValueError('Invalid entry RVA')
    result, previous_end = [], -1
    for item in ranges:
        rva, size = item['rva'], item['byte_size']
        if (type(rva) is not int or type(size) is not int or rva < 0 or
                size <= 0 or rva + size > 0x100000000 or rva < previous_end):
            raise ValueError('Code ranges must be positive, ordered and nonoverlapping')
        result.append(dict(rva=rva, byte_size=size))
        previous_end = rva + size
    if not result or not any(r['rva'] <= entry < r['rva'] + r['byte_size'] for r in result):
        raise ValueError('Code ranges must contain the entry RVA')
    return result


def fingerprint(data, sections, entry, ranges, explicit=False, allow_nonexecutable=False):
    ranges = validate_ranges(entry, ranges)
    descriptors = []
    for item in ranges:
        rva, size = item['rva'], item['byte_size']
        section = next((s for s in sections if
            (s['executable'] or allow_nonexecutable) and s['rva'] <= rva and
            rva + size <= s['rva'] + min(s['virtual_size'], s['raw_size'])), None)
        if section is None:
            raise ValueError('Code range must be file-backed; non-executable requires opt-in')
        offset = section['raw_offset'] + rva - section['rva']
        raw = data[offset:offset + size]
        if len(raw) != size:
            raise ValueError('Truncated code range')
        descriptors.append(dict(item, sha256=hashlib.sha256(raw).hexdigest()))
    if not explicit:
        if len(ranges) != 1 or ranges[0]['rva'] != entry:
            raise ValueError('Disjoint or earlier code requires explicit ranges')
        return descriptors[0]['sha256']
    payload = json.dumps(dict(entry_rva=entry, ranges=descriptors),
                         sort_keys=True, separators=(',', ':')).encode('utf-8')
    return hashlib.sha256(b'IGN_WIN.EXE code ranges v1\0' + payload).hexdigest()


def attach_ranges(conn, functions):
    """Attach canonical ranges and hash formats to independent SQL record copies."""
    indexed = {fn['id']: fn for fn in functions}
    explicit = {}
    for row in conn.execute('SELECT function_id,ordinal,rva,byte_size FROM function_ranges '
                            'ORDER BY function_id,ordinal'):
        function_id, ordinal, rva, size = row
        if function_id not in indexed:
            raise ValueError('Orphan code range')
        items = explicit.setdefault(function_id, [])
        if ordinal != len(items):
            raise ValueError('Code range ordinals must be contiguous from zero')
        items.append(dict(rva=rva, byte_size=size))
    for fn in functions:
        ranges = explicit.get(fn['id'])
        if ranges is not None:
            ranges = validate_ranges(fn['rva'], ranges)
            if sum(r['byte_size'] for r in ranges) != fn['byte_size']:
                raise ValueError('Code range total disagrees with function size')
            fn['code_ranges'], fn['routine_hash_format'] = ranges, RANGE_HASH
        elif fn['byte_size'] is not None:
            fn['code_ranges'] = validate_ranges(fn['rva'], [dict(rva=fn['rva'], byte_size=fn['byte_size'])])
            fn['routine_hash_format'] = RAW_HASH
        else:
            fn['code_ranges'], fn['routine_hash_format'] = [], None
    return functions
