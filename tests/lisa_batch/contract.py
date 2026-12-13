"""Compare complete callback returns in a closed x86 fixture with checked COFF bindings."""

import hashlib
import json
from pathlib import Path
import struct
import sys

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (
    UC_X86_REG_ESP,
    UC_X86_REG_EIP,
    UC_X86_REG_EBP,
    UC_X86_REG_ESI,
    UC_X86_REG_EDI,
    UC_X86_REG_EBX,
    UC_X86_REG_FPCW,
    UC_X86_REG_FPTAG,
)

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / "tools"))
from matching_core import Coff
from verify_matching import address_correspondences
from windows_tracking import load_target, inventory

read = lambda path: json.loads(Path(path).read_bytes())
sha = lambda raw: hashlib.sha256(raw).hexdigest()
target, raw = load_target(root)
assert sha(raw) == target["sha256"].lower()
pe = pefile.PE(data=raw, fast_load=True)
base = pe.OPTIONAL_HEADER.ImageBase
image = pe.get_memory_mapped_image()
image_size = (pe.OPTIONAL_HEADER.SizeOfImage + 4095) & ~4095
functions = inventory(root)
entry = base + 0x4BB90
mapped = address_correspondences(
    root, target, functions, read(root / "decomp/matching.json")["global_symbols"]
)
address = lambda name: mapped["_g_lisa" + name]
candidate_entry = 0x740000
owner = "decomp/src/lisa3d.c"
sym = "_Lisa_EmitTexturedPolygonBatch"


def linked_body(raw):
    obj = Coff(raw)
    body, refs = obj.function(sym)
    buf = bytearray(body)
    names = {**mapped, **obj.code_labels(sym, candidate_entry)}
    for off, name, kind in refs:
        assert kind in (6, 20) and name in names
        addend = struct.unpack_from("<I", buf, off)[0]
        v = addend + names[name] - (candidate_entry + off + 4 if kind == 20 else 0)
        struct.pack_into("<I", buf, off, v & 0xFFFFFFFF)
    return bytes(buf)


# The fixture covers the whole writable PE image and the full non-stack arena.
arena = 0x800000
heap_size = 0x20000
vertices, polys, obj, cursor, packets, mips, buckets = [
    arena + n for n in (0x1000, 0x2000, 0x3000, 0x4000, 0x5000, 0x6020, 0x8000)
]
stack = 0x8FE000
stop = 0x8FFFF0
shapes = {
    "visible": [(256, 256), (256, 1280), (1280, 256)],
    "partial": [(-256, 256), (256, 1280), (1280, 256)],
    "left": [(-1024, 256), (-1024, 1280), (-256, 256)],
    "right": [(4352, 256), (4352, 1280), (5120, 256)],
    "top": [(256, -1280), (256, -256), (1280, -1280)],
    "bottom": [(256, 4352), (256, 5120), (1280, 4352)],
    "reverse": [(256, 256), (1280, 256), (256, 1280)],
}


def one(
    body, sequence, z=(2501, 2600, 2611), mode=0, material=0, uv=2, mask=0, cw=0x037F, early=False
):
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    u.mem_map(base, image_size)
    u.mem_write(base, image)
    u.mem_map(arena, heap_size)
    u.mem_write(arena, b"\xa5" * heap_size)
    u.mem_map(0x8F0000, 0x10000)
    if body is not None:
        u.mem_map(candidate_entry, 0x1000)
        u.mem_write(candidate_entry, body)

    def put(a, v):
        u.mem_write(a, struct.pack("<I", v & 0xFFFFFFFF))

    def get(a):
        return int.from_bytes(u.mem_read(a, 4), "little")

    for name, value in {
        "SceneVertices": vertices,
        "ScenePolygon": polys,
        "SceneCommandCursor": cursor,
        "SceneActiveObject": obj,
        "SceneMipBinding": mips,
        "DepthBuckets": buckets,
        "SceneResetState": mode,
        "SceneOrientationMask": mask,
        "RasterClipLeftFixed": 0,
        "RasterClipTopBound": 0,
        "RasterClipRightBound": 4096,
        "RasterClipBottomBound": 4096,
        "ScenePolygonsRemaining": len(sequence) + (2 if early else 0),
    }.items():
        put(address(name), value)
    # Each bucket starts with a distinct old head. This exposes wrong-link or wrong-bucket writes.
    u.mem_write(buckets, b"".join(struct.pack("<I", 0xB0000000 + i * 4) for i in range(6000)))
    for i in range(-5, 0):
        put(mips + 4 * i, 0x12340000 + 0x100 * (5 + i))
    put(cursor, packets)
    put(stack, stop)
    u.mem_write(obj + 30, struct.pack("<h", material))
    for i, s in enumerate(sequence):
        poly = polys + 44 * i
        put(poly, 17)
        for j, ((x, y), depth) in enumerate(zip(shapes[s], z)):
            idx = 3 * i + j
            put(poly + 4 + 4 * j, idx)
            for k, v in enumerate((x, y, depth)):
                put(vertices + 12 * idx + 4 * k, v)
        for j, v in enumerate((0, 0, 0, uv * 256, uv * 256, 0)):
            put(poly + 16 + 4 * j, v)
        put(poly + 40, 0x34 + i)
    put(polys + 44 * len(sequence), 3 if early else 17)
    u.reg_write(UC_X86_REG_ESP, stack)
    u.reg_write(UC_X86_REG_FPCW, cw)
    u.reg_write(UC_X86_REG_FPTAG, 0xFFFF)
    regs = [UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP]
    for n, r in enumerate(regs):
        u.reg_write(r, 0x11111000 + n)
    writes = []

    def onwrite(engine, kind, addr, size, value, unused):
        if base <= addr < base + image_size or arena <= addr < arena + heap_size:
            writes.append((addr, size, value & ((1 << (size * 8)) - 1)))
        elif not (0x8F0000 <= addr < 0x900000):
            raise ValueError(f"unexpected external write at {addr:#x}")

    u.hook_add(UC_HOOK_MEM_WRITE, onwrite)
    u.emu_start(entry if body is None else candidate_entry, stop, count=25000)
    assert u.reg_read(UC_X86_REG_EIP) == stop and u.reg_read(UC_X86_REG_ESP) == stack + 4
    assert [u.reg_read(r) for r in regs] == [0x11111000 + n for n in range(4)]
    assert u.reg_read(UC_X86_REG_FPCW) == cw and u.reg_read(UC_X86_REG_FPTAG) == 0xFFFF
    end = get(address("SceneCommandCursor"))
    n = (end - cursor) // 8
    assert cursor <= end <= cursor + len(sequence) * 8 and end == cursor + n * 8
    assert get(address("ScenePolygon")) == polys + 44 * len(sequence)
    assert get(address("ScenePolygonsRemaining")) == (3 if early else 1)
    summary = dict(
        image=sha(u.mem_read(base, image_size)),
        arena=sha(u.mem_read(arena, heap_size)),
        packets=[get(get(cursor + i * 8)) for i in range(n)],
        cursor_bytes=end - cursor,
        selected_depth=get(address("SceneSelectedDepth")),
        selected_mip=get(address("SceneSelectedMip")),
    )
    return summary, writes, u


def cases():
    basic = [
        ("single-visible", ["visible"]),
        ("left", ["left"]),
        ("right", ["right"]),
        ("top", ["top"]),
        ("bottom", ["bottom"]),
        ("partial", ["partial"]),
        ("backface", ["reverse"]),
        ("visible-visible", ["visible", "visible"]),
        ("culled-culled", ["left", "top"]),
        ("visible-culled-visible", ["visible", "left", "visible"]),
        ("culled-visible-culled", ["right", "visible", "bottom"]),
    ]
    for name, seq in basic:
        yield name, dict(sequence=seq)
    yield "different-next-opcode", dict(sequence=["visible", "partial"], early=True)
    yield "orientation-mask", dict(sequence=["reverse"], mask=-1)
    for depth in [37, 38, 480, 481, 719, 720, 721, 5999, 6000]:
        for m in [0, 200, 210, 302] if depth in (38, 481, 721) else [0]:
            z = (depth * 5 - 3, depth * 5 + 1, depth * 6 + 2)
            yield f"depth-{depth}-material-{m}", dict(sequence=["visible"], z=z, material=m)
    for mode in [0, 1]:
        for uv in [2, 9, 20]:
            for cw in [0x027F, 0x037F]:
                yield (
                    f"mip-{mode}-{uv}-cw-{cw:x}",
                    dict(
                        sequence=["visible", "visible"],
                        mode=mode,
                        uv=uv,
                        cw=cw,
                        z=(2999, 2302, 3428),
                    ),
                )


def compare(variants):
    observations = []
    for label, params in cases():
        original, original_writes, reference = one(None, **params)
        comparisons = {}
        for name, body in variants.items():
            actual, writes, vm = one(body, **params)
            addresses = sorted({a + i for a, n, _ in original_writes + writes for i in range(n)})
            first = next(
                (a for a in addresses if reference.mem_read(a, 1) != vm.mem_read(a, 1)), None
            )
            comparisons[name] = dict(
                final_equal=actual == original,
                ordered_writes_equal=writes == original_writes,
                first_different_byte=hex(first) if first is not None else None,
            )
        observations.append(
            dict(case=label, inputs=params, original=original, comparisons=comparisons)
        )
    return observations
