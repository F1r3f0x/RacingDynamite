"""Replay Race_MirrorViewportH and its function-scoped control."""
from replay import run


if __name__ == "__main__":
    run('viewport-mirror-v1', 'Race_MirrorViewportH', 'mirror-caller.c',
        'decomp/src/race.c', None, '_MirrorFixture',
        ('int32_t x = 0;', '0', '1'))
