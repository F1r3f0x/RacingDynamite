"""Supplementary asset coverage. Take a verified disc and the production POS object."""
import struct

from animation import Animation, CANDIDATE, PREPARE, PLAY, digest
from port_leaf_contract import bind_body
from port_smoke import DISC_SHA256


def compare_tracks(root, disc, owner):
    if disc.sha256 != DISC_SHA256:
        raise ValueError('Expected the reviewed Windows data track')
    prepare = Animation(root, PREPARE)
    play = Animation(root, PLAY)
    initial = bind_body(owner.function('_PosAnim_PrepareKeyframes'), CANDIDATE, {}, prepare.bindings)
    tick = bind_body(owner.function('_PosAnim_UpdatePlayback'), CANDIDATE, play.targets, play.bindings)

    def read(entry):
        return disc.read(entry['lba']*2048, entry['size'])

    def check(oracle, code, count, blob):
        args = ('disc', count, 0, 0, blob)
        expected = oracle.observe(None, *args)
        actual = oracle.observe(code, *args)
        if expected != actual or expected['final']['faults']:
            raise ValueError('Asset replay differs at ' + hex(oracle.entry))
        return dict(storage=actual['final']['storage'], storage_pos=actual['final']['pos'],
                    accesses=actual['accesses'][0],
                    trace=actual['accesses'][1], calls=len(actual['final']['calls']))

    for name, directory in disc.children(disc.lookup('LEVELS')).items():
        if not directory['directory']:
            continue
        files = disc.children(directory)
        blob = read(files[name + '.POS'])
        count, = struct.unpack_from('<i', read(files[name + '.PLC']))
        tracks = {}
        entries = struct.unpack_from('<' + str(count) + 'i', blob)
        for i, relative in enumerate(entries):
            if relative != -1:
                tracks[i] = 4 * (i + relative)

        # Independently calculate every delta from the unmodified coordinates.
        result = bytearray(blob)
        lengths = []
        end = 4 * count
        for start in sorted(tracks.values()):
            length, cursor = struct.unpack_from('<ii', blob, start)
            if start != end or cursor != 0 or length <= 0:
                raise ValueError('Unexpected POS header or gap on ' + name)
            end = start + 8 + 24*length
            lengths.append(length)
            for i in range(length):
                pos = start + 8 + 24*i
                next_pos = start + 8 + 24*((i+1) % length)
                here = struct.unpack_from('<III', blob, pos)
                after = struct.unpack_from('<III', blob, next_pos)
                struct.pack_into('<III', result, pos, *((a-b) & 0xffffffff for a, b in zip(here, after)))
        if end != len(blob):
            raise ValueError('Unaccounted POS bytes on ' + name)

        prepared = check(prepare, initial, count, blob)
        if prepared['storage_pos'] != digest(result):
            raise ValueError('Unexpected cyclic deltas on ' + name)
        first = check(play, tick, count, bytes(result))
        for start in tracks.values():
            struct.pack_into('<I', result, start+4, struct.unpack_from('<I', result, start)[0])
        wrap = check(play, tick, count, bytes(result))
        if first['storage'] != wrap['storage']:
            raise ValueError('Wrapped playhead and first frame disagree on ' + name)
        if first['calls'] != len(tracks) or wrap['calls'] != len(tracks):
            raise ValueError('Unexpected number of grid calls on ' + name)
        yield dict(track=name, size=len(blob), placements=count, indices=list(tracks),
                   lengths=lengths, frames=sum(lengths), original=digest(blob),
                   prepare=prepared, first=first, wrap=wrap)
