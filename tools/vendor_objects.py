"""Authenticate whole locked library members for linked-image evidence only."""
import json
import os
from pathlib import Path
import re
import struct

import pefile
from build_directplay_imports import archive_records
from matching_build import toolchain
from matching_core import Coff, compare_function, sha
from windows_tracking import inside, load_target

ABI_CHECK = 'decomp/metadata/windows_runtime_abi.c'
ASSEMBLY_ENTRIES = {'__ftol', '__alldiv', '__allmul', '__aulldiv', '__aullrem'}


def order_assembly(member, recipe):
    """Make one entire relocation-free MASM section orderable; never edit payloads."""
    coff = Coff(member)
    if (len(recipe['functions']) != 1 or recipe['data'] or
            recipe['abi_check'] != ABI_CHECK or not recipe['source_file'].endswith('.asm') or
            len(coff.sections) != 2 or set(coff.symbols) != {0, 2, 4, 6}):
        raise ValueError('Expected one complete standalone compiler assembly member')
    name = recipe['functions'][0]['coff_symbol']
    if name not in ASSEMBLY_ENTRIES:
        raise ValueError('Undocumented compiler-private assembly entry')
    for index, symbol_name, section, kind, storage, aux_size in (
            (0, '.file', -2, 0, 103, 18), (2, '.text', 1, 0, 3, 18),
            (4, '.data', 2, 0, 3, 18), (6, name, 1, 32, 2, 0)):
        s = coff.symbols[index]
        if (s['name'], s['section'], s['value'], s['type'], s['storage'], len(s['aux'])) != (
                symbol_name, section, 0, kind, storage, aux_size):
            raise ValueError('Unexpected assembly symbol metadata or index dependency')
    code, data = coff.sections
    if (code['flags'] not in (0x60300020, 0x60500020) or not code['size'] or
            data['flags'] not in (0xc0300040, 0xc0500040) or data['size'] or
            any(s['relocations'] for s in coff.sections) or
            member[20:28] != b'.text\0\0\0' or member[60:68] != b'.data\0\0\0' or
            coff.symbols[2]['aux'] != struct.pack('<I', code['size']) + bytes(14) or
            coff.symbols[4]['aux'] != bytes(18)):
        raise ValueError('Assembly must have one whole code section and no dependencies/storage')
    if name == '__ftol':
        from capstone import Cs, CS_ARCH_X86, CS_MODE_32
        instructions = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code['data'], 0))
        # These offsets are the C-asserted 12-byte frame, result[0:8], truncate[8:10], saved[10:12].
        expected = [('push', 'ebp'), ('mov', 'ebp, esp'), ('add', 'esp, -0xc'),
            ('wait', ''), ('fnstcw', 'word ptr [ebp - 2]'), ('wait', ''),
            ('mov', 'ax, word ptr [ebp - 2]'), ('or', 'ah, 0xc'),
            ('mov', 'word ptr [ebp - 4], ax'), ('fldcw', 'word ptr [ebp - 4]'),
            ('fistp', 'qword ptr [ebp - 0xc]'), ('fldcw', 'word ptr [ebp - 2]'),
            ('mov', 'eax, dword ptr [ebp - 0xc]'), ('mov', 'edx, dword ptr [ebp - 8]'),
            ('leave', ''), ('ret', '')]
        if ([(i.mnemonic, i.op_str) for i in instructions] != expected or
                sum(i.size for i in instructions) != code['size']):
            raise ValueError('Complete ftol frame/word instructions differ from retained ABI assertions')
    symoff, count = struct.unpack_from('<II', member, 8)
    if count != 7 or any(struct.unpack_from('<H', member, p)[0] for p in (54, 94)):
        raise ValueError('Unsupported assembly symbol or line-number references')
    result = bytearray(member)
    struct.pack_into('<I', result, 56, code['flags'] | 0x1000)
    result[symoff + 3*18 + 14] = 1  # NODUPLICATES; entire contribution, no folding.
    table = bytes(result[symoff:symoff + count*18])
    result[symoff:symoff + count*18] = table[:4*18] + table[6*18:7*18] + table[4*18:6*18]
    ordered = bytes(result)
    after = Coff(ordered)
    if after.function(name) != (code['data'], []):
        raise ValueError('Assembly metadata conversion changed complete code')
    if [s['data'] for s in after.sections] != [s['data'] for s in coff.sections]:
        raise ValueError('Assembly metadata conversion changed a section payload')
    return ordered


def validate_abi_check(root, proof):
    """Retain the old compile-time frame/word assertions without runtime code."""
    from matching_build import windows_path
    if not isinstance(proof, dict) or set(proof) != {
            'source', 'source_sha256', 'toolchain_lock', 'command', 'object', 'sha256', 'log', 'log_sha256'}:
        raise ValueError('Missing complete runtime ABI compiler proof')
    compiler = toolchain(root)
    flags = json.loads((root/'decomp/matching.json').read_text())['flags']
    command = proof['command']
    expected = [str(compiler/'bin/CL.EXE'), *flags, '/I'+windows_path(root/'decomp/include'),
                '/Fo'+windows_path(inside(root, proof['object'])), windows_path(root/ABI_CHECK)]
    # Wine executable is host-specific; the compiler and all compilation arguments are pinned.
    if (not isinstance(command, list) or command[-len(expected):] != expected or
            len(command) != len(expected) + (0 if os.name == 'nt' else 1) or
            proof['source'] != ABI_CHECK or proof['source_sha256'] != sha((root/ABI_CHECK).read_bytes()) or
            proof['toolchain_lock'] != sha((root/'decomp/toolchain.lock.json').read_bytes()) or
            proof['log_sha256'] != sha(inside(root, proof['log']).read_bytes())):
        raise ValueError('Stale or foreign runtime ABI compiler proof')
    raw = inside(root, proof['object']).read_bytes()
    if sha(raw) != proof['sha256']:
        raise ValueError('Runtime ABI compiler object differs')
    coff = Coff(raw)
    for i, section in enumerate(coff.sections):
        name = coff.take(20 + i*40, 8).rstrip(b'\0')
        if section['relocations'] or (section['size'] and
                (name not in (b'.debug$S', b'.debug$T', b'.drectve') or section['flags'] & 0x20)):
            raise ValueError('Runtime ABI check must be code-free and storage-free')
    if any(s['storage'] == 2 and s['section'] > 0 for s in coff.symbols.values()):
        raise ValueError('Runtime ABI check cannot define public runtime symbols')


def is_recipe(source):
    return (isinstance(source, str) and source.startswith('docs/library/') and
            Path(source).suffix == '.json' and '\\' not in source and
            not any(p in ('', '.', '..') for p in source.split('/')))


def read_recipe(root, source):
    """Validate the whole member, every function and initialized-data contribution."""
    if not is_recipe(source):
        raise ValueError('Expected a registered runtime object recipe')
    recipe = json.loads(inside(root, source).read_text())
    fields = {'schema_version', 'library', 'library_sha256', 'member_sha256',
              'source_file', 'functions', 'data', 'evidence'}
    assembly = isinstance(recipe, dict) and recipe.get('schema_version') in (2, 3)
    integers = isinstance(recipe, dict) and recipe.get('schema_version') == 4
    file_runtime = isinstance(recipe, dict) and recipe.get('schema_version') == 5
    scanning = isinstance(recipe, dict) and recipe.get('schema_version') == 6
    string_compare = isinstance(recipe, dict) and recipe.get('schema_version') == 7
    float_parser = isinstance(recipe, dict) and recipe.get('schema_version') == 8
    small_block = isinstance(recipe, dict) and recipe.get('schema_version') == 9
    output = isinstance(recipe, dict) and recipe.get('schema_version') == 10
    search = isinstance(recipe, dict) and recipe.get('schema_version') == 11
    byte_strings = isinstance(recipe, dict) and recipe.get('schema_version') == 12
    extra = (({'abi_check'} if assembly or integers or file_runtime or scanning or string_compare or float_parser or small_block or output or search or byte_strings else set()) |
             ({'callees'} if integers else set()) | ({'runtime_profile', 'bindings'} if file_runtime or scanning else set()) |
             ({'bindings', 'code_aliases'} if string_compare or float_parser or small_block else set()) |
             ({'bindings'} if output else set()) | ({'runtime_profile','bindings'} if search or byte_strings else set()))
    if (not isinstance(recipe, dict) or set(recipe) != fields | extra or
            type(recipe['schema_version']) is not int or recipe['schema_version'] not in (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12)):
        raise ValueError('Unsupported runtime object recipe')
    for field in ('library_sha256', 'member_sha256'):
        if not isinstance(recipe[field], str) or not re.fullmatch(r'[0-9a-f]{64}', recipe[field]):
            raise ValueError('Runtime archive/member hash is required')
    library = recipe['library']
    if not isinstance(library, str) or not re.fullmatch(r'lib/[A-Za-z0-9_]+\.LIB', library):
        raise ValueError('Runtime library must be a pinned archive basename')
    lock = json.loads((root / 'decomp/toolchain.lock.json').read_text())['files']
    if lock.get(library) != recipe['library_sha256']:
        raise ValueError('Runtime archive is not hash-locked')
    if not isinstance(recipe['evidence'], str) or not inside(root, recipe['evidence']).is_file():
        raise ValueError('Missing runtime ownership evidence')
    archive = toolchain(root) / library
    raw = archive.read_bytes()
    if sha(raw) != recipe['library_sha256']:
        raise ValueError('Runtime archive differs from compiler lock')
    members = [(offset, member) for offset, name, member in archive_records(raw)
               if name not in (b'/', b'//') and sha(member) == recipe['member_sha256']]
    if len(members) != 1:
        raise ValueError('Runtime member must occur exactly once in its locked archive')
    offset, member = members[0]
    coff = Coff(member)
    files = [s['aux'].rstrip(b'\0').decode('ascii') for s in coff.symbols.values() if s['storage'] == 103]
    if files != [recipe['source_file']] or not isinstance(recipe['source_file'], str):
        raise ValueError('Runtime compiler FILE scope differs')
    if (not isinstance(recipe['functions'], list) or not recipe['functions'] or
            any(not isinstance(f, dict) for f in recipe['functions'])):
        raise ValueError('Missing complete runtime functions')
    archive_member = member
    conversion = None
    if byte_strings:
        from vendor_byte_strings import PROFILES, order_object
        p = PROFILES.get(recipe['runtime_profile'])
        if p is None or recipe['abi_check'] != ABI_CHECK or source != p['source']:
            raise ValueError('Byte-string member requires its registered whole owner and ABI proof')
        member, conversion = order_object(member, recipe)
        coff = Coff(member)
    elif search:
        from vendor_search_runtime import PROFILES, order_object
        p = PROFILES.get(recipe['runtime_profile'])
        if p is None or recipe['abi_check'] != ABI_CHECK or source != p['source']:
            raise ValueError('Search member requires its registered complete owner and ABI proof')
        member, conversion = order_object(member, recipe)
        coff = Coff(member)
    elif output:
        from vendor_output_runtime import SOURCE, order_object
        if recipe['abi_check'] != ABI_CHECK or source != SOURCE:
            raise ValueError('Formatter requires its registered owner and code-free ABI proof')
        member, conversion = order_object(member, recipe)
        coff = Coff(member)
    elif small_block:
        from vendor_small_block import SOURCE, order_object
        if recipe['abi_check'] != ABI_CHECK or source != SOURCE:
            raise ValueError('Small-block allocator requires its registered owner and code-free ABI proof')
        member, conversion = order_object(member, recipe)
        coff = Coff(member)
    elif float_parser:
        from vendor_float_parser import SOURCE, order_object
        if recipe['abi_check'] != ABI_CHECK or source != SOURCE:
            raise ValueError('Extended parser requires its registered owner and code-free ABI proof')
        member, conversion = order_object(member, recipe)
        coff = Coff(member)
    elif string_compare:
        from vendor_string_compare import SOURCE, order_object
        if recipe['abi_check'] != ABI_CHECK or source != SOURCE:
            raise ValueError('String comparison requires its registered owner and code-free ABI proof')
        member, conversion = order_object(member, recipe)
        coff = Coff(member)
    elif scanning:
        from vendor_scan_runtime import order_object, PROFILES
        member, conversion = order_object(member, recipe)
        if recipe['abi_check'] != ABI_CHECK or source != PROFILES[recipe['runtime_profile']]['source']:
            raise ValueError('Scanner requires its registered owner and code-free ABI proof')
        coff = Coff(member)
    elif file_runtime:
        from vendor_file_runtime import validate_object
        profile = validate_object(member, recipe)
        if recipe['abi_check'] != ABI_CHECK or source != profile['source']:
            raise ValueError('File runtime requires its registered owner and code-free ABI proof')
    elif integers:
        from vendor_integer_strings import order_object
        if recipe['abi_check'] != ABI_CHECK or recipe['data']:
            raise ValueError('Integer runtime requires its code-free ABI proof and no data')
        member, conversion = order_object(member, recipe['functions'])
        coff = Coff(member)
    elif recipe['schema_version'] == 3:
        from crt_move_layout import order_object
        if (recipe['abi_check'] != ABI_CHECK or len(recipe['functions']) != 1 or recipe['data'] or
                recipe['functions'][0].get('coff_symbol') != '_memmove' or
                recipe['functions'][0].get('rva') != 0x71df0 or recipe['functions'][0].get('byte_size') != 334):
            raise ValueError('Schema3 requires the complete authenticated memmove owner')
        member, conversion = order_object(member)
        coff = Coff(member)
    elif assembly:
        member = order_assembly(member, recipe)
        coff = Coff(member)
    symbols, code_sections, names, rvas = {}, set(), set(), set()
    for function in recipe['functions']:
        if not isinstance(function, dict) or set(function) != {'symbol', 'coff_symbol', 'rva', 'byte_size', 'abi'}:
            raise ValueError('Incomplete runtime function ownership')
        name, rva, size = function['coff_symbol'], function['rva'], function['byte_size']
        spelling = r'_[A-Za-z_]\w*(?:@[0-9]+)?' if integers else r'_[A-Za-z_]\w*'
        if (not isinstance(name, str) or not re.fullmatch(spelling, name, flags=re.ASCII) or
                not isinstance(function['symbol'], str) or not function['symbol'] or
                type(rva) is not int or type(size) is not int or rva < 0 or size <= 0 or
                rva + size > 0x100000000 or name in names or rva in rvas or
                not isinstance(function['abi'], str) or not function['abi'] or
                (not (assembly or integers or file_runtime or scanning or float_parser or small_block or output or search or byte_strings) and not function['abi'].startswith('cdecl '))):
            raise ValueError('Invalid or ambiguous runtime function')
        definitions = [s for s in coff.symbols.values() if s['name'] == name and s['section'] > 0]
        if len(definitions) != 1 or definitions[0]['storage'] != 2:
            raise ValueError('Runtime function must have one public code definition')
        body, _ = coff.function(name)
        if len(body) != size:
            raise ValueError('Runtime function must cover its complete COMDAT')
        names.add(name); rvas.add(rva); code_sections.add(definitions[0]['section'])
        symbols[name] = 0x400000 + rva
    callee_proofs = None
    binding_proofs = None
    if byte_strings:
        from vendor_byte_strings import binding_addresses
        addresses, binding_proofs = binding_addresses(recipe, coff)
        if set(addresses) & symbols.keys():
            raise ValueError('Byte-string native entry binding conflicts with its whole group')
        symbols.update(addresses)
    elif search:
        from vendor_search_runtime import binding_addresses
        addresses, binding_proofs = binding_addresses(root, recipe)
        if set(addresses) & symbols.keys():
            raise ValueError('Search member has conflicting defined-entry correspondences')
        symbols.update(addresses)
    elif output:
        from vendor_output_runtime import binding_addresses
        addresses, binding_proofs = binding_addresses(root, recipe)
        if set(addresses) & symbols.keys():
            raise ValueError('Formatter external binding conflicts with an owned function')
        symbols.update(addresses)
    elif small_block:
        from vendor_small_block import binding_addresses
        addresses, binding_proofs = binding_addresses(root, recipe)
        if set(addresses) & symbols.keys():
            raise ValueError('Small-block external binding conflicts with an owned function')
        symbols.update(addresses)
    elif float_parser:
        from vendor_float_parser import binding_addresses
        addresses, binding_proofs = binding_addresses(root, recipe)
        if set(addresses) & symbols.keys():
            raise ValueError('Extended-parser binding conflicts with an owned function')
        symbols.update(addresses)
    elif string_compare:
        from vendor_string_compare import binding_addresses
        addresses, binding_proofs = binding_addresses(root, recipe)
        if set(addresses) & symbols.keys():
            raise ValueError('String-comparison binding conflicts with an owned function')
        symbols.update(addresses)
    elif scanning:
        from vendor_scan_runtime import binding_addresses
        addresses, binding_proofs = binding_addresses(root, recipe)
        if set(addresses) & symbols.keys():
            raise ValueError('Scanner external binding conflicts with an owned function')
        symbols.update(addresses)
    elif file_runtime:
        from vendor_file_runtime import binding_addresses
        addresses, binding_proofs = binding_addresses(root, recipe)
        if set(addresses) & symbols.keys():
            raise ValueError('File runtime external binding conflicts with its own functions')
        symbols.update(addresses)
    elif integers:
        from vendor_integer_strings import callee_addresses
        addresses, callee_proofs = callee_addresses(root, recipe['callees'])
        if set(addresses) & symbols.keys():
            raise ValueError('Integer callee correspondence conflicts with its own functions')
        symbols.update(addresses)
    elif recipe['schema_version'] == 3:
        from crt_move_layout import local_addresses
        symbols.update(local_addresses(coff, symbols['_memmove']))
    actual = {s['name'] for s in coff.symbols.values() if s['section'] > 0 and s['type'] & 0x20}
    if actual != names:
        raise ValueError('Runtime recipe omitted or added a code definition')
    if not isinstance(recipe['data'], list):
        raise ValueError('Missing complete runtime data ownership')
    data_sections, data_names = set(), set()
    _, original = load_target(root)
    image = pefile.PE(data=original)
    state_proof = None
    if scanning or small_block or output:
        if output:
            from vendor_output_runtime import data_addresses
        elif small_block:
            from vendor_small_block import data_addresses
        else:
            from vendor_scan_runtime import data_addresses
        addresses, data_sections, state_proof = data_addresses(root, recipe, coff)
        if set(addresses) & symbols.keys():
            raise ValueError('Runtime state conflicts with another correspondence')
        symbols.update(addresses)
    for data in ([] if scanning or small_block or output else recipe['data']):
        if not isinstance(data, dict) or set(data) != {'coff_symbol', 'va', 'uint32'}:
            raise ValueError('Unsupported initialized runtime data recipe')
        name, va, values = data['coff_symbol'], data['va'], data['uint32']
        if (not isinstance(name, str) or name in symbols or name in data_names or type(va) is not int or
                not 0x400000 <= va <= 0xffffffff or not isinstance(values, list) or not values or
                any(type(v) is not int or not 0 <= v <= 0xffffffff for v in values)):
            raise ValueError('Invalid runtime numeric initializer or correspondence')
        found = [s for s in coff.symbols.values() if s['name'] == name and s['section'] > 0]
        if len(found) != 1 or found[0]['value'] or found[0]['storage'] != 3 or found[0]['type']:
            raise ValueError('Expected one private runtime data contribution')
        definition = found[0]
        number = definition['section']
        section = coff.sections[number - 1]
        expected = b''.join(struct.pack('<I', v) for v in values)
        native = image.get_section_by_rva(va - 0x400000)
        if (number in data_sections or section['flags'] != 0xc0300040 or section['size'] != len(expected) or
                section['data'] != expected or section['relocations'] or native is None or
                native.Name.rstrip(b'\0') != b'.data' or native.Characteristics != 0xc0000040 or
                image.get_data(va - 0x400000, len(expected)) != expected):
            raise ValueError('Complete runtime data or original writable initializer differs')
        data_names.add(name); data_sections.add(number); symbols[name] = va
    for number, section in enumerate(coff.sections, 1):
        if number in code_sections or number in data_sections or not section['size']:
            continue
        name = member[20 + 40*(number-1):28 + 40*(number-1)].rstrip(b'\0')
        if name not in (b'.debug$F', b'.debug$S', b'.debug$T', b'.drectve') or section['flags'] & 0x20:
            raise ValueError('Unowned runtime code/data contribution')
    comparisons = {}
    for function in recipe['functions']:
        name = function['coff_symbol']
        body, refs = coff.function(name)
        scoped = symbols
        if file_runtime or scanning or float_parser or output:
            from vendor_file_runtime import local_symbols
            scoped = local_symbols(coff, name, symbols[name], symbols)
        compared = compare_function(image.get_data(function['rva'], function['byte_size']), body,
                                    symbols[name], refs, scoped)
        if compared['state'] != 'relocation_match':
            raise ValueError('Complete runtime function differs or has an unresolved reference: ' + name)
        comparisons[name] = compared
    proof = dict(library=library, library_sha256=sha(raw), member_sha256=sha(archive_member),
                 member_offset=offset, source_file=recipe['source_file'], original_comparisons=comparisons)
    if state_proof is not None:
        proof['runtime_data'] = state_proof
    if binding_proofs is not None:
        proof['external_bindings'] = binding_proofs
    if callee_proofs is not None:
        proof['callee_providers'] = callee_proofs
    if conversion is not None:
        proof['metadata_conversion'] = conversion
    elif assembly:
        proof['metadata_conversion'] = dict(kind='whole_assembly_section_comdat',
            derived_object_sha256=sha(member), section_payloads_unchanged=True,
            symbol_record_order=[0, 1, 2, 3, 6, 4, 5], selection='NODUPLICATES')
    return recipe, member, proof, symbols
