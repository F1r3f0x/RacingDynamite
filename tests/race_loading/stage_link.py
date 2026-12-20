import struct
import pefile
from vendor_runtime import game_map

ENTRY = '_Race_LoadStage1'


def bind_stage(function, start, calls, data):
    """Resolve the entire stage, including a possible final tail jump."""
    code, refs = function
    body = bytearray(code)
    assert {(s, k) for _, s, k in refs} == ({(s, 20) for s in calls} | {(s, 6) for s in data})
    for offset, name, kind in refs:
        addend, = struct.unpack_from('<i', code, offset)
        if kind == 6:
            value = data[name] + addend
        else:
            assert code[offset-1] == 0xe8 or (name == '_Race_LoadTrackAssets' and
                                               code[offset-1] == 0xe9 and offset+4 == len(code))
            value = calls[name] - start - offset - 4 + addend
        struct.pack_into('<I', body, offset, value & 0xffffffff)
    return bytes(body)


def check_stage(exe, mapping, obj, caller, oracle):
    pe = pefile.PE(str(exe), fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    addresses = {s: v['address'] for s, v in game_map(mapping.read_text()).items()}
    start = addresses[ENTRY]
    code = bind_stage(obj.function(ENTRY), start, {s: addresses[s] for s in oracle.targets},
                      {s: addresses[s] for s in oracle.bindings})
    assert pe.get_data(start-base, len(code)) == code
    dispatcher = '_Game_StateDispatcher'
    _, refs = caller.function(dispatcher)
    site, = [addresses[dispatcher]+offset-1 for offset, name, kind in refs if (name, kind) == (ENTRY, 20)]
    op, delta = struct.unpack('<Bi', pe.get_data(site-base, 5))
    assert op == 0xe8 and site+5+delta == start
    return dict(call_rvas=[site-base], entry_rva=start-base)
