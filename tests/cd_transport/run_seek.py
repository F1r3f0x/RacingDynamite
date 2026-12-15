"""Replay Audio_SeekCDTrack and its deliberate failure control."""
from replay import run


if __name__ == "__main__":
    run('cd-seek-v1', 'Audio_SeekCDTrack',
        ('return 1;', '1', '0'))
