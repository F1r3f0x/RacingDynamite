"""Compare complete VC4.2 COFF functions or a linked image; never prefix equality."""
import argparse
import json
from pathlib import Path
import sys

import pefile

from shared_code_suffix import function_parts
from matching_core import Coff, compare_function, compare_image, compare_regions, sha
from matching_build import ROOT, build, input_hashes, toolchain, write_json
from windows_tracking import load_target, pe_inventory, inventory, inventory_hash, record_matching, inside, supplied_by_runtime


def address_correspondences(root, target, functions, definitions):
    symbols={}
    for fn in functions:
        # Imported CRT names may already be COFF-decorated. Adding another
        # underscore can silently select a different API (exit versus _exit).
        # A real source definition establishes its C spelling; otherwise require
        # an explicit, evidenced correspondence for this ambiguous name class.
        if (fn.get('classification') == 'crt' and not fn.get('source_path') and not fn.get('runtime_provider') and
                fn['symbol_name'].startswith('_')):
            continue
        name='_'+fn['symbol_name']
        if sum(f['symbol_name']==fn['symbol_name'] for f in functions)==1:
            symbols[name]=int(target['image_base'],16)+fn['rva']
    for name, definition in definitions.items():
        if not inside(root,definition['evidence']).is_file() or name in symbols:
            raise ValueError('Missing evidence or conflicting global correspondence: '+name)
        symbols[name]=definition['va']
    return symbols


def placed_region(coff, name, original_va, original_size, symbols):
    """Link local labels only after complete-region identity/extent checks."""
    rebuilt = coff.function(name)
    mapped = dict(symbols)
    if name in mapped and mapped[name] != original_va:
        raise ValueError('Conflicting range symbol correspondence')
    mapped[name] = original_va
    if len(rebuilt[0]) == original_size:
        for label, address in coff.code_labels(name, original_va).items():
            if label in mapped and mapped[label] != address:
                raise ValueError('Conflicting section-local code label: ' + label)
            mapped[label] = address
    return rebuilt, mapped


def run(root=ROOT, rvas=None, manifest_path=None, record=False):
    target, original = load_target(root)
    _, sections = pe_inventory(original)
    all_functions=inventory(root)
    active=[f for f in all_functions if not supplied_by_runtime(f)]
    selected=[f for f in active if f['rva'] in rvas] if rvas else [f for f in active if f['analysis_stage']=='reconstructed']
    if rvas and set(rvas)-{f['rva'] for f in selected}:
        raise ValueError('Requested RVA is outside active source reconstruction; compiler-provided routines are excluded')
    toolchain(root)
    config=json.loads((root/'decomp/matching.json').read_text(encoding='utf-8'))
    sources={f['source_path'] for f in selected if f['source_path']}
    manifest_path=Path(manifest_path) if manifest_path else build(root, sorted(sources))
    if not manifest_path.resolve().is_relative_to((root/'build/matching').resolve()):
        raise ValueError('Build manifest must be inside build/matching')
    manifest=json.loads(manifest_path.read_text(encoding='utf-8'))
    if manifest['inputs'] != input_hashes(root):
        raise ValueError('Stale build manifest; rebuild current sources')
    if manifest['toolchain_lock'] != sha((root/'decomp/toolchain.lock.json').read_bytes()):
        raise ValueError('Build toolchain differs')
    symbols=address_correspondences(root,target,all_functions,config['global_symbols'])
    report=dict(schema_version=1, target_sha256=sha(original), inputs=input_hashes(root),
                inventory_sha256=inventory_hash(root), artifacts={manifest_path.relative_to(root).as_posix():sha(manifest_path.read_bytes())},
                profile=config['profile'], qualified=config['qualified'], functions=[])
    from vendor_objects import ABI_CHECK, validate_abi_check
    if (root / ABI_CHECK).is_file():
        proof=manifest.get('runtime_abi');validate_abi_check(root,proof)
        report['artifacts'][proof['object']]=proof['sha256']
        report['artifacts'][proof['log']]=proof['log_sha256']
    objects={}
    from source_forms import implementation_forms
    forms = implementation_forms(root, selected)
    for fn in selected:
        result=dict(rva=fn['rva'],symbol=fn['symbol_name'],state='blocked',reason='No complete production source',
                    implementation=forms[fn['rva']])
        item=manifest['objects'].get(fn['source_path'])
        if item:
            log=inside(root,item['log'])
            report['artifacts'][item['log']]=sha(log.read_bytes())
            if item['sha256'] is None:
                result['reason']='Production translation unit does not compile; '+item['log']
            elif not fn['code_ranges'] or ((len(fn['code_ranges'])!=1 or fn['code_ranges'][0]['rva']!=fn['rva']) and hex(fn['rva']) not in config.get('object_regions',{})):
                result['reason']='Multi-range/unknown extent requires an explicit object-range mapping'
            else:
                path=inside(root,item['object'])
                if sha(path.read_bytes())!=item['sha256']:
                    raise ValueError('Object digest differs from build manifest')
                report['artifacts'][item['object']]=item['sha256']
                try:
                    if item.get('producer_kind') == 'vendor_archive':
                        raise ValueError('Archive objects are not source reconstruction inputs')
                    if item['object'] not in objects:
                        objects[item['object']]=Coff(path.read_bytes())
                    parts = function_parts(fn, all_functions, config)
                    original_regions=[]; rebuilt_regions=[]; mapped=dict(symbols)
                    for name, region, _ in parts:
                        rva,size=region['rva'],region['byte_size']
                        section=next((s for s in sections if s['rva']<=rva and rva+size<=s['rva']+s['raw_size']),None)
                        if section is None:
                            raise ValueError('Original extent is not file backed')
                        va=int(target['image_base'],16)+rva
                        rebuilt, mapped = placed_region(objects[item['object']], name, va, size, mapped)
                        offset=section['raw_offset']+rva-section['rva']
                        original_regions.append((va,original[offset:offset+size]))
                        rebuilt_regions.append(rebuilt)
                    if len(original_regions)==1:
                        result.update(compare_function(original_regions[0][1],rebuilt_regions[0][0],original_regions[0][0],rebuilt_regions[0][1],mapped))
                    else:
                        result.update(compare_regions(original_regions,rebuilt_regions,mapped))
                except ValueError as exc:
                    result['reason']=str(exc)
        report['functions'].append(result)
    if record:
        record_matching(report,root)
    output=manifest_path.parent/'comparison.json'
    write_json(output,report)
    print('Comparison report:',output)
    counts={}
    for item in report['functions']:
        counts[item['state']]=counts.get(item['state'],0)+1
    print(json.dumps(counts,sort_keys=True))
    print('Relocation-aware matches by source form:', json.dumps({form: sum(
        r['state']=='relocation_match' and r['implementation']['form']==form for r in report['functions'])
        for form in ('c','hybrid','assembly','unknown')}, sort_keys=True))
    return report


def image_sections(image, data):
    if not image.sections or len(image.sections) != image.FILE_HEADER.NumberOfSections:
        raise ValueError('Incomplete PE section table')
    sections = {}
    for section in image.sections:
        name = section.Name.rstrip(b'\0')
        offset, size = section.PointerToRawData, section.SizeOfRawData
        if name in sections:
            raise ValueError('Ambiguous PE section name: ' + repr(name))
        if size and (offset < image.OPTIONAL_HEADER.SizeOfHeaders or offset + size > len(data)):
            raise ValueError('Invalid raw extent for PE section: ' + repr(name))
        sections[name] = (dict(rva=section.VirtualAddress, virtual_size=section.Misc_VirtualSize,
                               file_offset=offset, file_size=size, characteristics=section.Characteristics),
                          data[offset:offset + size])
    return sections


def image_header_fields(image):
    structures = [('coff', image.FILE_HEADER), ('optional', image.OPTIONAL_HEADER)]
    structures.extend((entry.name, entry) for entry in image.OPTIONAL_HEADER.DATA_DIRECTORY)
    return {
        f'{name}.{field}': dict(value=getattr(structure, field), file_offset=details['FileOffset'])
        for name, structure in structures
        for field, details in structure.dump_dict().items()
        if field != 'Structure'
    }


def image_header_differences(original, rebuilt):
    left = image_header_fields(original)
    right = image_header_fields(rebuilt)
    changes = []
    for field in dict.fromkeys([*left, *right]):
        old, new = left.get(field), right.get(field)
        if old is None or new is None or old['value'] != new['value']:
            changes.append(dict(field=field, original=old, rebuilt=new))
    return changes


def image_diagnostics(original, rebuilt):
    report = compare_image(original, rebuilt)
    try:
        original_pe = pefile.PE(data=original, fast_load=True)
        rebuilt_pe = pefile.PE(data=rebuilt, fast_load=True)
        left, right = image_sections(original_pe, original), image_sections(rebuilt_pe, rebuilt)
    except (ValueError, pefile.PEFormatError) as exc:
        report['pe_section_error'] = str(exc)
        return report

    rows = []
    for name in dict.fromkeys([*left, *right]):
        original_section, original_bytes = left.get(name, (None, b''))
        rebuilt_section, rebuilt_bytes = right.get(name, (None, b''))
        comparison = compare_image(original_bytes, rebuilt_bytes)
        rows.append(dict(name=name.decode('ascii', errors='backslashreplace'),
                         original=original_section, rebuilt=rebuilt_section,
                         differing_bytes=comparison['differing_bytes'],
                         first_difference=comparison['first_difference']))
    report['pe_header_differences'] = image_header_differences(original_pe, rebuilt_pe)
    report['pe_sections'] = rows
    return report


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    scope=parser.add_mutually_exclusive_group()
    scope.add_argument('--all',action='store_true')
    scope.add_argument('--rva',action='append',type=lambda s:int(s,0))
    scope.add_argument('--image',type=Path,help='Diagnostic whole-file comparison; does not certify build provenance')
    parser.add_argument('--manifest',type=Path)
    parser.add_argument('--record',action='store_true',help='Append genuine comparison evidence to SQLite')
    args=parser.parse_args()
    try:
        if args.image:
            if args.record:
                raise ValueError('Image diagnostics cannot be published as build certification')
            _,original=load_target()
            result=image_diagnostics(original,args.image.read_bytes())
            print(json.dumps(result,indent=2))
            return 0 if result['state']=='exact_image' else 1
        report=run(rvas=args.rva,manifest_path=args.manifest,record=args.record)
        return 0 if all(r['state']=='relocation_match' for r in report['functions']) else 1
    except (ValueError,OSError,KeyError) as exc:
        print('[BLOCKED]',exc,file=sys.stderr)
        return 2

if __name__=='__main__':
    sys.exit(main())
