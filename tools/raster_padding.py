"""Build and verify the writable raster section's inter-entry padding."""
import json
import struct

import pefile

from code_order import raster_section
from import_thunks import relocated_operands
from matching_build import build as compile_source
from matching_core import Coff, sha
from windows_tracking import inside

SOURCE = 'decomp/metadata/raster_padding.c'
OBJECT = 'raster-section.obj'


def producer_bytes(raw):
    coff = Coff(raw)
    exchange, xrefs = coff.function('_Ignition_RasterExchangePadding')
    nop, nrefs = coff.function('_Ignition_RasterNopPadding')
    zeros = [s for s in coff.symbols.values()
             if s['name'] == '_Ignition_RasterBoundaryZeros' and s['section'] > 0]
    if len(zeros) != 1 or zeros[0]['value'] or len(exchange) != 2 or len(nop) != 1 or xrefs or nrefs:
        raise ValueError('Invalid raster padding producer')
    index = zeros[0]['section'] - 1
    section = coff.sections[index]
    if (raw[20 + 40 * index:28 + 40 * index] != b'.rpad\0\0\0' or
            section['data'] != bytes(3) or section['relocations']):
        raise ValueError('Invalid raster boundary zero producer')
    return exchange, nop, section['data']


def authenticate(original, recipe, producer):
    """Derive padding from spacing and producer semantics, then check the original."""
    image = pefile.PE(data=original)
    section = raster_section(image)
    start, end = section.VirtualAddress, section.VirtualAddress + section.Misc_VirtualSize
    rows = [row for row in recipe['regions'] if start <= row['rva'] < end]
    if not rows or rows[0]['rva'] != start or rows[-1]['rva'] + rows[-1]['byte_size'] != end:
        raise ValueError('Incomplete raster padding bounds')
    exchange, nop, zeros = producer
    payloads = []
    for left, right in zip(rows, rows[1:]):
        rva = left['rva'] + left['byte_size']
        size = right['rva'] - rva
        if size == 0:
            continue
        if not 0 < size < 16 or right['rva'] != ((rva + 15) & ~15):
            raise ValueError('Unsupported raster padding extent')
        if left['source'] == right['source']:
            data = exchange * (size // 2) + nop * (size % 2)
        elif rva - start == 0xa7d and size == len(zeros):
            data = zeros
        else:
            raise ValueError('Unsupported raster translation-unit boundary')
        payloads.append((dict(symbol=f'_Ignition_RasterPad_{rva - start:04x}',
                              rva=rva, byte_size=size), data))
    if len(payloads) != 21 or sum(len(data) for _, data in payloads) != 150:
        raise ValueError('Incomplete original raster padding spans')
    check_bytes(image, section, start, payloads)
    return payloads


def check_bytes(image, section, original_start, payloads):
    start = section.VirtualAddress
    relocations = relocated_operands(image)
    for row, data in payloads:
        rva = start + row['rva'] - original_start
        if image.get_data(rva, len(data)) != data or any(
                site in relocations for site in range(rva - 3, rva + len(data))):
            raise ValueError('Raster padding bytes or relocations differ: ' + row['symbol'])
    end = start + section.Misc_VirtualSize
    raw_end = start + section.SizeOfRawData
    if (raw_end < end or image.get_data(end, raw_end - end) != bytes(raw_end - end) or
            any(site in relocations for site in range(end - 3, raw_end))):
        raise ValueError('Raster file-alignment tail differs')


def render(payloads):
    """Package assembled padding and the existing writable section marker."""
    offset = 20 + 40 * (len(payloads) + 1)
    headers = [b'code\0\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, 0, 0, 0, 0, 0, 0, 0xc0100040)]
    symbols, data = [], []
    strings = bytearray()
    for index, (row, body) in enumerate(payloads, 2):
        size = len(body)
        name_offset = len(strings) + 4
        strings.extend(row['symbol'].encode('ascii') + b'\0')
        headers.append(b'.raster\0' + struct.pack('<IIIIIIHHI', 0, 0, size, offset, 0, 0, 0, 0, 0x60101020))
        symbols.append(b'.raster\0' + struct.pack('<IhHBB', 0, index, 0, 3, 1))
        symbols.append(struct.pack('<IHHIhB3x', size, 0, 0, 0, 0, 1))  # NODUPLICATES
        symbols.append(struct.pack('<IIIhHBB', 0, name_offset, 0, index, 0, 2, 0))
        data.append(body)
        offset += size
    header = struct.pack('<HHIIIHH', 0x14c, len(headers), 0, offset, len(symbols), 0, 0)
    return b''.join([header, *headers, *data, *symbols, struct.pack('<I', len(strings) + 4), strings])


def build(root, original, recipe, directory=None):
    manifest = compile_source(root, [SOURCE])
    item = json.loads(manifest.read_text())['objects'][SOURCE]
    if item['exit_code'] or item['sha256'] is None:
        raise ValueError('Raster padding producer failed to compile')
    obj = inside(root, item['object'])
    log = inside(root, item['log'])
    raw = obj.read_bytes()
    if sha(raw) != item['sha256']:
        raise ValueError('Raster padding producer digest differs')
    payloads = authenticate(original, recipe, producer_bytes(raw))
    result = (directory or manifest.parent) / OBJECT
    result.write_bytes(render(payloads))
    manifest = manifest.rename(manifest.with_name('raster-padding-build.json'))
    return result, payloads, (manifest, obj, log, result)


def verify_linked(original, linked, symbols, payloads):
    original_section = raster_section(pefile.PE(data=original, fast_load=True))
    image = pefile.PE(data=linked)
    section = raster_section(image)
    start = image.OPTIONAL_HEADER.ImageBase + section.VirtualAddress
    for row, _ in payloads:
        name = row['symbol']
        record = symbols.get(name)
        if (not record or record['owner'] != OBJECT or record['function'] or
                record['address'] != start + row['rva'] - original_section.VirtualAddress):
            raise ValueError('Linked raster padding owner or position differs: ' + name)
    check_bytes(image, section, original_section.VirtualAddress, payloads)
    return dict(gaps=len(payloads), padding_bytes=sum(len(data) for _, data in payloads),
                file_alignment_bytes=section.SizeOfRawData - section.Misc_VirtualSize)
