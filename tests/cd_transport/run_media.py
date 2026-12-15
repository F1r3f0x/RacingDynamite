"""Replay Audio_CheckCDMediaPresent and its deliberate failure control."""
from replay import run


if __name__ == "__main__":
    run('cd-media-v1', 'Audio_CheckCDMediaPresent',
        ('*(volatile int32_t *)&g_cdDiscChanged = 1;', '1', '0'))
