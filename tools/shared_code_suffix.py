"""Resolve complete COFF contributions for functions with a shared code suffix."""


def function_parts(fn, functions, config):
    ranges = fn['code_ranges']
    names = config.get('object_regions', {}).get(hex(fn['rva']), ['_' + fn['symbol_name']])
    if len(names) != len(ranges) or len(set(names)) != len(names):
        raise ValueError('Object mapping must cover all complete original ranges with unique whole COMDATs')
    parts = [(name, region, False) for name, region in zip(names, ranges)]
    shared = config.get('shared_suffixes', {}).get(hex(fn['rva']))
    if shared is None:
        return parts
    owner = next((f for f in functions if f['rva'] == shared['owner_rva']), None)
    if (len(parts) != 1 or owner is None or owner['analysis_stage'] != 'reconstructed' or
            owner['source_path'] != fn['source_path'] or owner['rva'] == fn['rva'] or
            hex(owner['rva']) in config['shared_suffixes']):
        raise ValueError('Expected another complete same-unit owner of the shared suffix')
    suffixes = [(name, region) for name, region, _ in function_parts(owner, functions, config)
                if name == shared['symbol']]
    if len(suffixes) != 1:
        raise ValueError('Missing complete shared suffix contribution')
    symbol, suffix = suffixes[0]
    region = ranges[0]
    prefix_size = suffix['rva'] - region['rva']
    if (symbol == names[0] or prefix_size <= 0 or
            prefix_size + suffix['byte_size'] != region['byte_size']):
        raise ValueError('Shared suffix must exactly cover the original function after its prefix')
    return [(names[0], dict(rva=region['rva'], byte_size=prefix_size), False),
            (symbol, suffix, True)]
