"""Strict i386 COFF function comparison. No disassembly normalization or byte masks."""
import hashlib
import struct


def sha(data):
    return hashlib.sha256(data).hexdigest()


class Coff:
    def __init__(self, data):
        self.data = data
        def take(offset, size):
            if offset < 0 or size < 0 or offset + size > len(data):
                raise ValueError('Truncated COFF')
            return data[offset:offset + size]
        self.take = take
        machine, count, _, symoff, nsym, optional, _ = struct.unpack('<HHIIIHH', take(0, 20))
        if machine != 0x14c or optional:
            raise ValueError('Expected i386 COFF object')
        strings_at = symoff + nsym * 18
        strings_size = struct.unpack('<I', take(strings_at, 4))[0]
        strings = take(strings_at, strings_size)
        self.symbols = {}
        i = 0
        while i < nsym:
            raw = take(symoff + i * 18, 18)
            if raw[:4] == b'\0' * 4:
                off = struct.unpack_from('<I', raw, 4)[0]
                if not 4 <= off < len(strings) or b'\0' not in strings[off:]:
                    raise ValueError('Invalid COFF string')
                name = strings[off:strings.index(b'\0', off)].decode('ascii')
            else:
                name = raw[:8].rstrip(b'\0').decode('ascii')
            value, section, typ, storage, aux = struct.unpack_from('<IhHBB', raw, 8)
            if section > count:
                raise ValueError('Symbol section is outside COFF section table')
            if i + aux >= nsym:
                raise ValueError('Truncated auxiliary symbol')
            self.symbols[i] = dict(name=name, value=value, section=section, type=typ,
                                   storage=storage, aux=take(symoff+(i+1)*18, aux*18))
            i += 1 + aux
        self.sections = []
        for i in range(count):
            header = take(20 + i * 40, 40)
            size, offset, relptr, _, nrel, _, flags = struct.unpack_from('<IIIIHHI', header, 16)
            if nrel == 0xffff:
                raise ValueError('Extended relocation counts unsupported')
            uninitialized = bool(flags & 0x80)
            if uninitialized:
                if flags & 0x60 or offset:
                    raise ValueError('Uninitialized COFF section has code/initialized flags or file payload')
                if nrel:
                    raise ValueError('Uninitialized COFF section relocations unsupported')
                payload = b''
            else:
                if size and offset < 20 + count * 40:
                    raise ValueError('Initialized COFF section overlaps headers')
                payload = take(offset, size) if size else b''
            relocs = []
            for j in range(nrel):
                pos, sym, kind = struct.unpack('<IIH', take(relptr+j*10, 10))
                if pos + 4 > size or sym not in self.symbols:
                    raise ValueError('Invalid COFF relocation')
                relocs.append((pos, self.symbols[sym]['name'], kind))
            # Size is the complete logical extent; BSS has no stored payload.
            self.sections.append(dict(size=size, data=payload, flags=flags, relocations=relocs))

    def function(self, name):
        matches = [s for s in self.symbols.values() if s['name'] == name and s['section'] > 0 and s['type'] & 0x20]
        if len(matches) != 1:
            raise ValueError('Missing or ambiguous function symbol: ' + name)
        symbol = matches[0]
        section = self.sections[symbol['section']-1]
        # /Gy supplies an isolated COMDAT, so the section defines the full extent.
        functions = [s for s in self.symbols.values() if s['section'] == symbol['section'] and s['type'] & 0x20 and s['storage'] in (2, 3)]
        if symbol['value'] or len(functions) != 1 or not section['flags'] & 0x1000 or not section['flags'] & 0x20:
            raise ValueError('Function is not an isolated code COMDAT; recover complete ranges')
        return section['data'], section['relocations']

    def code_labels(self, name, original_va):
        """Resolve referenced COFF labels within one complete placed COMDAT."""
        data, relocations = self.function(name)
        section = next(s['section'] for s in self.symbols.values()
                       if s['name'] == name and s['section'] > 0 and s['type'] & 0x20)
        result = {}
        for target in {n for _, n, _ in relocations}:
            matches = [s for s in self.symbols.values() if s['name'] == target]
            if not any(s['storage'] == 6 and s['section'] == section for s in matches):
                continue
            if len(matches) != 1:
                raise ValueError('Ambiguous section-local code label: ' + target)
            label = matches[0]
            if label['type'] != 0 or not 0 <= label['value'] < len(data):
                raise ValueError('Code label is outside complete COMDAT: ' + target)
            address = original_va + label['value']
            if not 0 <= original_va <= address <= 0xffffffff:
                raise ValueError('Code label placement leaves PE32 address space')
            result[target] = address
        return result


def compare_function(original, rebuilt, original_va, relocations=(), symbols=None):
    """Every relocated operand must resolve to the verified original address + addend."""
    if not original or not rebuilt:
        raise ValueError('Function extents must be nonempty')
    if len(original) != len(rebuilt):
        return dict(state='different', reason='complete extent length differs', original_size=len(original), rebuilt_size=len(rebuilt))
    normalized = bytearray(rebuilt)
    occupied = set()
    for offset, symbol, kind in relocations:
        if offset < 0 or offset + 4 > len(rebuilt) or occupied.intersection(range(offset, offset+4)):
            raise ValueError('Overlapping or out-of-range relocation')
        occupied.update(range(offset, offset+4))
        if symbols is None or symbol not in symbols:
            return dict(state='blocked', reason='Unresolved address correspondence: ' + symbol)
        addend = struct.unpack_from('<I', rebuilt, offset)[0]
        if kind == 6:  # IMAGE_REL_I386_DIR32
            value = symbols[symbol] + addend
        elif kind == 0x14:  # IMAGE_REL_I386_REL32
            value = symbols[symbol] + addend - (original_va + offset + 4)
        else:
            return dict(state='blocked', reason=f'Unsupported relocation type {kind}')
        struct.pack_into('<I', normalized, offset, value & 0xffffffff)
    different = [i for i, (a, b) in enumerate(zip(original, normalized)) if a != b]
    return dict(state='different' if different else 'relocation_match',
                reason='instruction/operand bytes differ' if different else 'complete COFF extent and verified references agree',
                original_size=len(original), rebuilt_size=len(rebuilt),
                differing_bytes=len(different), first_difference=different[0] if different else None,
                original_sha256=sha(original), object_code_sha256=sha(rebuilt))


def compare_image(original, rebuilt):
    equal = original == rebuilt
    first_difference = None
    if not equal:
        first_difference = next((i for i, (a, b) in enumerate(zip(original, rebuilt)) if a != b),
                                min(len(original), len(rebuilt)))
    return dict(state='exact_image' if equal else 'different', original_size=len(original),
                rebuilt_size=len(rebuilt), original_sha256=sha(original), rebuilt_sha256=sha(rebuilt),
                differing_bytes=sum(a != b for a, b in zip(original, rebuilt)) + abs(len(original) - len(rebuilt)),
                first_difference=first_difference)


def compare_regions(original_regions, rebuilt_regions, symbols):
    """Compare every explicit code region; gaps are neither compared nor counted."""
    if not original_regions or len(original_regions) != len(rebuilt_regions):
        raise ValueError('Every original region requires exactly one complete object region')
    results=[]
    for (va, original), (rebuilt, relocations) in zip(original_regions,rebuilt_regions):
        results.append(compare_function(original,rebuilt,va,relocations,symbols))
    state='blocked' if any(r['state']=='blocked' for r in results) else 'different' if any(r['state']=='different' for r in results) else 'relocation_match'
    return dict(state=state, reason='all complete regions agree' if state=='relocation_match' else 'one or more complete regions differ or are unresolved', regions=results,
                original_size=sum(len(code) for _,code in original_regions),rebuilt_size=sum(len(code) for code,_ in rebuilt_regions))
