"""Replay Gfx_AllocTrackedBytes and its function-scoped control."""
from replay import run


if __name__ == '__main__':
    run('gfx-scene-allocation-v1', 'Gfx_AllocTrackedBytes', '_ProbeAllocator',
        ('cursor = (int32_t)table->opaque_prefix[0];', 'opaque_prefix[0]', 'opaque_prefix[1]'))
