"""Replay Gfx_FlushResourceDrawQueue and its function-scoped control."""
from replay import run


if __name__ == '__main__':
    run('gfx-scene-queue-v1', 'Gfx_FlushResourceDrawQueue', '_ProbeQueue',
        ('*output = 0;', '0', '1'))
