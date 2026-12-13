"""Authenticated external-library identities; never reconstructed source owners."""
import json

from matching_core import sha
from windows_tracking import inside

RECIPE = 'decomp/runtime_providers.json'


def load(root):
    path = root / RECIPE
    if not path.exists():
        return None
    data = json.loads(path.read_text())
    target = json.loads((root / 'decomp/target.json').read_text())
    if (set(data) != {'schema_version', 'target_sha256', 'evidence', 'functions', 'physical_regions'} or
            data['schema_version'] != 1 or data['target_sha256'] != target['sha256'].lower() or
            not inside(root, data['evidence']).is_file()):
        raise ValueError('External runtime evidence differs from the authenticated target')
    return data


def annotate(functions, root):
    data = load(root)
    if data is None:
        return functions
    indexed = {f['rva']: f for f in functions}
    seen = set()
    for provider in data['functions']:
        rva = provider['rva']
        row = indexed.get(rva)
        if (rva in seen or row is None or row['classification'] != 'crt' or
                row['analysis_stage'] != 'analyzed' or row['source_path'] is not None or
                any(row[key] != value for key, value in provider.items() if key != 'member_evidence') or
                not inside(root, provider['member_evidence']).is_file()):
            raise ValueError('External runtime identity, ABI, range or ownership differs')
        row['runtime_provider'] = provider['member_evidence']
        seen.add(rva)
    if seen != {row['rva'] for row in functions if row['classification'] == 'crt'}:
        raise ValueError('Every CRT routine requires external library ownership')
    return functions


def physical_regions(root, original):
    import pefile
    data = load(root)
    if data is None:
        return []
    if sha(original) != data['target_sha256']:
        raise ValueError('External runtime coverage target differs')
    image = pefile.PE(data=original)
    result = []
    previous = -1
    for row in data['physical_regions']:
        rva, size = row['rva'], row['byte_size']
        section = image.get_section_by_rva(rva)
        if (set(row) != {'rva', 'byte_size', 'sha256', 'symbol'} or
                type(rva) is not int or type(size) is not int or size <= 0 or rva < previous or
                section is None or section.Name.rstrip(b'\0') != b'.text' or
                section.Characteristics != 0x60000020 or
                rva + size > section.VirtualAddress + section.Misc_VirtualSize or
                sha(image.get_data(rva, size)) != row['sha256']):
            raise ValueError('External runtime physical coverage differs')
        result.append(dict(rva=rva, byte_size=size, symbol=row['symbol']))
        previous = rva + size
    return result
