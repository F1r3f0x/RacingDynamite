"""Compare all six Windows intro clips against the committed production image."""
import argparse
import json
from pathlib import Path
import struct
import sys

import pefile
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import BASE, CdpOracle, DECODE, FRAME, OFFSETS, OPEN, PIXELS, SAVED, STREAM, SYMBOLS, TABLE
from port_evidence import artifact, find_receipt, read_receipt, verify_artifacts
from port_smoke import DISC_SHA256
from port_status import status
from table_init.contract import STACK, STOP, VALUES, PRESERVED, digest, read_word, words
from vendor_runtime import game_map
from windows_assets import IgnitionDisc


def play(oracle, payload, image, addresses):
    entry_open, entry_frame, decode, table, saved = addresses
    file = 0x760000
    e = oracle.mapped((STREAM,), None)
    if image is not None:
        e.mem_unmap(BASE, oracle.size)
        assert image.OPTIONAL_HEADER.ImageBase == BASE
        e.mem_map(BASE, image.OPTIONAL_HEADER.SizeOfImage)
        e.mem_write(BASE, image.get_memory_mapped_image())
    assert saved == table + 1024
    assert e.mem_read(table, 1028) == words(*(decode + x for x in OFFSETS), 0)
    e.mem_map(STREAM, 4096)
    e.mem_map(PIXELS, 65536)
    e.mem_map(file, (len(payload) + 4095) & ~4095)
    e.mem_write(PIXELS + 64000, b'\xcc' * 1536)
    e.mem_write(file, payload)
    e.mem_write(STREAM, words(file, PIXELS))
    frames, loop, w, h = struct.unpack_from('<4H', payload, 6)
    assert (loop, w, h) == (0, 320, 200)
    out = []
    for i in range(frames + 1):
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.emu_start(entry_frame if i else entry_open, STOP, count=2500000)
        assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert e.mem_read(STACK, 8) == words(STOP, STREAM)
        assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
        ret = e.reg_read(UC_X86_REG_EAX)
        assert ret == (i != frames)
        assert e.mem_read(PIXELS + 64000, 1536) == b'\xcc' * 1536
        assert struct.unpack('<H', e.mem_read(STREAM + 20, 2))[0] == i % frames
        if i == frames:
            assert read_word(e, STREAM + 30) == file + 784
        out.append((ret, bytes(e.mem_read(STREAM, 34)).hex(), read_word(e, saved),
                    digest(e.mem_read(PIXELS, 64000))))
    assert e.mem_read(file, len(payload)) == payload
    return out


def compare(disc_path, executable):
    if not __debug__:
        raise RuntimeError('Clip comparison requires Python assertions')
    disc = IgnitionDisc(disc_path)
    assert disc.sha256 == DISC_SHA256
    oracle = CdpOracle(ROOT, None, 0)
    symbols = game_map(executable.with_name('link.map').read_text())
    image = pefile.PE(str(executable))
    names = (*SYMBOLS, '_g_menuCdpDispatchTable', '_g_menuCdpDecodeStream')
    addresses = [symbols[name]['address'] for name in names]
    lengths = {}
    for name, item in sorted(disc.children(disc.lookup('baltazar/data')).items()):
        if not name.endswith('.CDP'):
            continue
        payload = disc.read(item['lba'] * 2048, item['size'])
        original = play(oracle, payload, None, (OPEN, FRAME, DECODE, TABLE, SAVED))
        rebuilt = play(oracle, payload, image, addresses)
        for i, (actual, expected) in enumerate(zip(rebuilt, original, strict=True)):
            assert actual == expected, (name, i, actual, expected)
        lengths[name] = len(original) - 1
        print(name, lengths[name], digest(json.dumps(original).encode()), flush=True)
    assert len(lengths) == 6 and sum(lengths.values()) == 522


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('disc', type=Path)
    args = parser.parse_args()
    current = status(ROOT)
    if current['qualification'] != 'verified':
        parser.error('A qualified local HEAD is required')
    receipt = read_receipt(find_receipt(ROOT, current['tree']))
    verify_artifacts(receipt)
    link = json.loads(Path(receipt['production_link']).read_bytes())
    print(current['commit'], link['image_sha256'])
    compare(args.disc, artifact(receipt, link['image']))
