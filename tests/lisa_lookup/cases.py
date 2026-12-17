"""Deterministic caller memory, edge arithmetic and command lists."""
from itertools import permutations, product
from random import Random

from unicorn import (UC_MEM_READ_PROT, UC_MEM_READ_UNMAPPED, UC_MEM_WRITE_PROT,
                     UC_MEM_WRITE_UNMAPPED, UC_PROT_NONE, UC_PROT_READ)

from dispatch import CHILDREN, CLEAR, LEFT, LOOKUP, MENU, POINT, RACE, RIGHT, ROWS, TRIANGLE

ARENA, END = 0x1000000, 0x10c0000
CONTEXT, LIST, PACKET = ARENA + 0x40, ARENA + 0x200, ARENA + 0x1000
FRAME, PALETTE = ARENA + 0x20000, ARENA + 0x90000
WORK, CLEAR_WORK = 0x4b64f8, 0x4b64e8
RECT, PITCH, OFFSETS = 0x49c9fc, 0x49ca3c, 0x49ca44
VIEW = (0, 0, 63, 63)
MASK = 0xffffffff
DIVIDE = ('divide', 0)


def signed(x):
    return ((x + 0x80000000) & MASK) - 0x80000000


def slope(vertices):
    """Independent, unbounded-integer calculation; IDIV truncates towards zero."""
    x, y, u, v = map(signed, vertices)
    height = (v - y) & MASK
    if height <= 64:
        height = 65 if abs(u - x) <= 65536 else max(3, height)
    numerator, divisor = signed(u - x) * 65536, signed(height)
    step = abs(numerator) // abs(divisor)
    if (numerator < 0) != (divisor < 0):
        step = -step
    if not -0x80000000 <= step <= 0x7fffffff:
        return None
    start = x * 256 + (256 - y % 256) * (step // 256)
    return step & MASK, start & MASK


def edge_cases(rva):
    rng = Random(LEFT)
    xs = [(0, 0), (0, 1), (0, -1), (0, 65536), (65536, 0), (65537, 0), (0, 65537),
          (0x7fffffff, -1), (-0x80000000, 1), (-0x80000000, 0x7fffffff),
          (0x7fffffff, -0x80000000), (0, 98304), (0, -98304)]
    heights = [-0x80000000, -65, -2, -1, 0, 1, 2, 3, 4, 63, 64, 65, 66, 255, 256, 65536, 0x7fffffff]
    samples = [(x, 0, u, height) for (x, u), height in product(xs, heights)]
    samples += [tuple(signed(rng.getrandbits(32)) for _ in range(4)) for _ in range(300)]
    samples += [(0, y, 33001, y + 65) for y in range(256)]
    for i, vertices in enumerate(samples):
        yield f'slope-{i}', dict(packet=vertices, arithmetic=True,
                                 fault=DIVIDE if slope(vertices) is None else None)
    step = WORK + (16 if rva == LEFT else 20)
    sample = (900, 97, 4200, 160)
    yield 'vertex-aliases-step', dict(packet=sample, at=step)
    yield 'unaligned-vertices', dict(packet=sample, at=PACKET + 1)
    yield 'reread-x', dict(packet=sample, replace=(PACKET + 8, 2, 1234))
    yield 'reread-step', dict(packet=sample, replace=(step, 1, 0x8110f123))
    yield 'last-y-unmapped', dict(packet=sample, at=END - 12, fault=(UC_MEM_READ_UNMAPPED, END, 4))
    yield 'protected-step', dict(packet=sample, protect=(WORK, UC_PROT_READ),
                                 fault=(UC_MEM_WRITE_PROT, step, 4))


def point(op, x=3075, y=2308, color=0x35, shade=0x7a, lookup=PALETTE):
    if op == 1:
        return (1, x, y, 0xfeedface, 0xa0b0c000 | color, 0xa5b00012 | (shade << 8))
    return (2, x, y, 0x76540000 | color, lookup | 0xdead)


def point_cases(rva):
    op = 1 if rva == POINT else 2
    edges = (-0x80000000, -257, -1, 0, 1, 255, 256, 63 * 256, 16383, 16384, 0x7fffffff)
    for x, y in product(edges, repeat=2):
        yield f'boundary-{x}-{y}', dict(packet=point(op, x, y), pixel=True)
    rng = Random(rva)
    for i in range(80):
        x, y = rng.randrange(-4, 70) * 256 + i, rng.randrange(-4, 70) * 256 + i
        yield f'color-{i}', dict(packet=point(op, x, y, rng.randrange(256), rng.randrange(256)),
                                 at=PACKET + (i % 4), pixel=True)
    for width, height in ((320, 200), (640, 480)):
        yield f'last-{width}', dict(packet=point(op, width * 256 - 1, height * 256 - 1, 255, 255),
                                    pitch=width, clip=(0, 0, width - 1, height - 1), pixel=True)
    yield 'negative-x', dict(packet=point(op, -1, 256), clip=(-8, 0, 63, 63), pixel=True)
    yield 'reversed', dict(packet=point(op), clip=(48, 0, 12, 63), pixel=True)
    yield 'frame-is-packet', dict(packet=point(op, 0, 0), frame=PACKET + 12)
    yield 'frame-is-lookup', dict(packet=point(op), frame=PALETTE)
    yield 'nonlinear-rows', dict(packet=point(op), offset=(9, 275))
    yield 'live-frame', dict(packet=point(op), replace=(0x49c9f0, 1, FRAME + 11))
    yield 'zero-color', dict(packet=point(op, 0, 0, 0, 0), pixel=True)
    yield 'rejected-short', dict(packet=point(op, -1), at=END - 12)
    yield 'y-before-reject', dict(packet=point(op, -1), at=END - 8, fault=(UC_MEM_READ_UNMAPPED, END, 4))
    yield 'missing-tail', dict(packet=point(op), at=END - 16,
                               fault=(UC_MEM_READ_UNMAPPED, END, 1 if op == 1 else 4))
    yield 'protected-output', dict(packet=point(op), protect=(FRAME, UC_PROT_READ),
                                   fault=(UC_MEM_WRITE_PROT, FRAME + 588, 1))
    yield 'protected-lookup', dict(packet=point(op), protect=(PALETTE + 0x3500, UC_PROT_NONE),
                                   fault=(UC_MEM_READ_PROT, PALETTE + 0x3500 +
                                          (0x7a if op == 1 else frame_byte(588)), 1))
    yield 'unmapped-output', dict(packet=point(op, 0, 0), frame=END,
                                  fault=(UC_MEM_WRITE_UNMAPPED if op == 1 else UC_MEM_READ_UNMAPPED, END, 1))


def frame_byte(i):
    return (13 * i + 3 * (i >> 6) + 57) & 255


def lookup_byte(i):
    return (17 * (i >> 8) + 37 * i + 13) & 255


def clear(color=5, shading=0xf700):
    return 0, 0x31410000 | color, shading


def clear_cases():
    for width, height, pad in product((16, 17, 30, 31, 32, 33, 63, 64), (1, 3, 9), (0, 7)):
        yield f'stripes-{width}-{height}-{pad}', dict(
            packet=clear(width, 0x7f00), clip=(3, 2, width + 2, height + 1), pitch=width + pad,
            rectangle=True)
    for width, height in ((320, 200), (640, 480)):
        yield f'full-{width}', dict(packet=clear(), clip=(0, 0, width - 1, height - 1),
                                   pitch=width, rectangle=True)
    yield 'changing-shade', dict(packet=clear(), clip=(0, 0, 16, 1), four_reads=True)
    yield 'wide-index', dict(packet=clear(0x80, 0x0100c0a5), clip=(0, 0, 31, 2), pitch=64, rectangle=True)
    yield 'overlap-packet', dict(packet=clear(), frame=PACKET, clip=(0, 0, 19, 0))
    yield 'overlap-lookup', dict(packet=clear(), frame=PALETTE + 0x5f7, clip=(0, 0, 30, 1))
    yield 'overlap-rows', dict(packet=clear(), pitch=7, clip=(0, 0, 26, 2), rectangle=True)
    yield 'negative-pitch', dict(packet=clear(), pitch=-37, clip=(0, 0, 28, 4), rectangle=True)
    yield 'skip-reloads', dict(packet=clear(), clip=(0, 0, 16, 1), replace=(CLEAR_WORK + 12, 2, 3))
    yield 'tail-reload', dict(packet=clear(), clip=(0, 0, 16, 1), replace=(CLEAR_WORK + 4, 2, 5))
    for width in (0, 1, 8, 15):
        yield f'block-underflow-{width}', dict(packet=clear(), clip=(0, 0, width - 1, 0),
                                              frame=END - 32, fault=(UC_MEM_WRITE_UNMAPPED, END, 4))
    yield 'row-underflow', dict(packet=clear(), clip=(0, 0, 15, -1), pitch=16, frame=END - 32,
                                fault=(UC_MEM_WRITE_UNMAPPED, END, 4))
    for n in (0, 1, 2, 3, 4, 5):
        yield f'write-fault-{n}', dict(packet=clear(), clip=(0, 0, 18, 0),
                                       frame=END - min(n * 4, 16) - max(0, n - 4),
                                       fault=(UC_MEM_WRITE_UNMAPPED, END, 4 if n < 4 else 1))
    yield 'missing-shade', dict(packet=clear(), at=END - 8, fault=(UC_MEM_READ_UNMAPPED, END, 4))


def rows(y=5, count=4, left=3, right=15, dl=0, dr=0, lookup=PALETTE + 0x7bdd):
    return y, count, left << 16, right << 16, dl, dr, lookup


def row_cases():
    for i, (x0, x1, y, n) in enumerate(product((-5, 1, 3, 17), (-1, 2, 3, 7, 16, 20),
                                               (-3, 2, 6, 9, 10), (1, 7))):
        yield f'clip-{i}', dict(rows=rows(y, n, x0, x1), clip=(2, 2, 15, 8))
    for i, (dl, dr) in enumerate(product((-0x28000, 0, 0x4c800), (-0x2743a, 0, 0x38000))):
        yield f'steps-{i}', dict(rows=rows(-8, 38, 5, 23, dl, dr))
    yield 'pipeline', dict(rows=rows(0, 1, 0, 4))
    yield 'overlap', dict(rows=rows(0, 3, 0, 16), frame=PALETTE + 0x7b00)
    yield 'overlap-shift', dict(rows=rows(0, 3, 0, 16), frame=PALETTE + 0x7b20)
    yield 'nonlinear-offset', dict(rows=rows(), offset=(5, 1234))
    yield 'live-pitch', dict(rows=rows(), replace=(PITCH, 1, 19))
    yield 'live-step', dict(rows=rows(), replace=(WORK + 16, 1, 0x28000))
    yield 'top-sub-overflow', dict(rows=rows(-1, -0x80000000))
    yield 'bottom-equality', dict(rows=rows(64, 1))
    yield 'zero-rows', dict(rows=rows(0, 0), frame=END - 64,
                            fault=(UC_MEM_READ_UNMAPPED, END + 14, 1))
    yield 'protected-frame', dict(rows=rows(), protect=(FRAME, UC_PROT_READ),
                                  fault=(UC_MEM_WRITE_PROT, FRAME + 5 * 64 + 14, 1))
    yield 'prefetch-fault', dict(rows=rows(0, 1, 0, 4), frame=FRAME - 3,
                                  protect=(FRAME - 4096, UC_PROT_NONE),
                                  fault=(UC_MEM_READ_PROT, FRAME - 1, 1))
    yield 'lookup-before-prefetch', dict(rows=rows(0, 1, 0, 4), frame=FRAME - 3,
                                         protect=(FRAME - 4096, UC_PROT_NONE),
                                         also_protect=(PALETTE + 0x7b00, UC_PROT_NONE),
                                         fault=(UC_MEM_READ_PROT, PALETTE + 0x7b00 + frame_byte(0), 1))
    yield 'lookup-fault', dict(rows=rows(0, 1, 0, 8), protect=(PALETTE + 0x7b00, UC_PROT_NONE),
                                fault=(UC_MEM_READ_PROT, PALETTE + 0x7b00 + frame_byte(7), 1))


SHAPES = [
    ((1280, 768), (1792, 11520), (13824, 5888)),
    ((773, 1013), (15501, 2029), (1400, 13127)),
    ((1024, 512), (11520, 512), (2048, 11776)),
    ((14080, 3840), (3072, 13056), (12288, 13056)),
    ((-2304, -1280), (18000, 7424), (7168, 19000)),
    ((1024, 2048), (2048, 2048), (4096, 2048)),
]


def triangle(vertices=SHAPES[0], color=0x7b):
    return (19, *sum(vertices, ()), color | 0x44556600, PALETTE | 0xaddd)


def triangle_cases():
    for i, shape in enumerate(SHAPES):
        for j, order in enumerate(permutations(shape)):
            yield f'order-{i}-{j}', dict(packet=triangle(order))
    rng = Random(TRIANGLE)
    for i in range(54):
        vertices = tuple((rng.randrange(-5, 70) * 256 + rng.randrange(256),
                          (j * 25 + 1) * 256 + rng.randrange(256)) for j in range(3))
        yield f'random-{i}', dict(packet=triangle(vertices, 2 * i + 1), at=PACKET + i % 4)
    for i, x in product(range(3), (-8192001, -8192000, 8192000, 8192001)):
        p = list(triangle())
        p[1 + 2 * i] = x
        yield f'limit-{i}-{x}', dict(packet=p)
    yield 'last-y-reject', dict(packet=triangle(((5, 1), (6, 20), (8, 8192001))))
    yield 'no-first-y-limit', dict(packet=triangle(((5, -8192001), (6, 20), (8, 4500))))
    yield 'same-row', dict(packet=triangle(((12, 257), (5400, 259), (1240, 508))))
    yield 'idiv-fault', dict(packet=triangle(((0, 255), (120000, 256), (1000, 9000))), fault=DIVIDE)
    yield 'lookup-alias', dict(packet=triangle(), frame=PALETTE + 0x7a00)
    yield 'packet-alias', dict(packet=triangle(), frame=PACKET - 197)
    yield 'protected-packet', dict(packet=triangle(), protect=(PACKET, UC_PROT_NONE),
                                   fault=(UC_MEM_READ_PROT, PACKET + 32, 4))
    yield 'protected-work', dict(packet=triangle(), protect=(WORK, UC_PROT_READ),
                                 fault=(UC_MEM_WRITE_PROT, WORK + 24, 4))
    yield 'protected-frame', dict(packet=triangle(), protect=(FRAME, UC_PROT_READ),
                                  fault=(UC_MEM_WRITE_PROT, FRAME + 198, 1))
    for width, height in ((320, 200), (640, 480)):
        large = ((25, 31), (width * 200, 12345), (width * 64, height * 193))
        yield f'wide-{width}', dict(packet=triangle(large), pitch=width, clip=(0, 0, width - 1, height - 1))


def native_lists(rva):
    """64x64 real caller cases. Each first list exercises the scoped mutation."""
    if rva in (*CHILDREN, TRIANGLE):
        for i, shape in enumerate(SHAPES):
            yield f'shape-{i}', VIEW, [triangle(shape)]
            yield f'pair-{i}', (3, 4, 46, 52), [triangle(shape), triangle(shape[::-1], 7)]
    elif rva == CLEAR:
        for i, width in enumerate((32, 16, 17, 18, 31, 45, 48, 55, 60)):
            yield f'clear-{i}', (2, 3, width + 1, 8 + i), [clear(5 + 2 * i)]
    else:
        op = 1 if rva == POINT else 2
        for i, (x, y) in enumerate(((3075, 2308), (0, 0), (16383, 16383), (16384, 0),
                                    (0, -1), (271, 666), (9000, 5000), (0, 16384))):
            yield f'point-{i}', VIEW, [point(op, x, y, 53 + 2 * i)]
    yield 'mixed', VIEW, [clear(), triangle(), point(1), point(2)]
    yield 'reversed', (4, 4, 56, 54), [point(2), point(1), triangle(), clear()]
    yield 'invalid-stop', VIEW, [triangle(), point(1), point(2), (14,), clear()]
    yield 'repeat', VIEW, [point(1), point(2), point(2), triangle(), triangle()]


def cases(rva):
    if rva in (LEFT, RIGHT):
        yield from edge_cases(rva)
    elif rva in (POINT, LOOKUP):
        yield from point_cases(rva)
    elif rva == CLEAR:
        yield from clear_cases()
    elif rva == ROWS:
        yield from row_cases()
    else:
        assert rva == TRIANGLE
        yield from triangle_cases()
    for i, (name, clip, packets) in enumerate(native_lists(rva)):
        for caller in (MENU, RACE):
            yield f'{caller:x}-{name}', dict(caller=caller, clip=clip, packets=packets,
                                              df=int(caller == RACE), depth=2 if caller == RACE and i % 3 else 0)
