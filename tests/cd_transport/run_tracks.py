"""Replay Audio_InitCDTracks and its deliberate failure control."""
from replay import run


if __name__ == "__main__":
    run('cd-tracks-v1', 'Audio_InitCDTracks',
        ('end += (uint32_t)*(volatile int32_t *)lengths;', '+=', '-='))
