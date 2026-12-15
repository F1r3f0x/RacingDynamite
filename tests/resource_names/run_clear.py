"""Replay secondary slot clearing and its function-scoped control."""
from replay import run


if __name__ == '__main__':
    run('gfx-names-clear-v1', 'Gfx_ClearSecondarySlotNative', '_ProbeClear',
        ('offset = (uint32_t)selected * sizeof(uint32_t);', 'selected', '0'))
