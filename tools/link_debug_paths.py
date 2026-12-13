"""Give the primary LINK process the recorded Windows output paths and clock."""
from contextlib import contextmanager
import os
from pathlib import Path
import subprocess
import sys
import tempfile


IMAGE_NAME = r'd:\projects\ignition/Ign_win.exe'
PDB_NAME = r'd:\projects\ignition\Ign_win.pdb'


@contextmanager
def output_environment(directory, environment, timestamp):
    if os.name == 'nt':
        yield environment
        return
    if sys.platform == 'linux':
        with tempfile.TemporaryDirectory(dir=directory, prefix='output-drive-') as scratch:
            drive = Path(scratch)
            (drive / 'projects').mkdir()
            (drive / 'projects/ignition').symlink_to(directory, target_is_directory=True)
            # The loader requires a space-free path for this process-local wall clock.
            with tempfile.TemporaryDirectory(prefix='ignition-link-clock-', dir='/tmp') as clock_dir:
                library = Path(clock_dir) / 'clock.so'
                subprocess.run(['cc', '-shared', '-fPIC', f'-DIGNITION_LINK_TIMESTAMP={timestamp}',
                                str(Path(__file__).with_name('link_clock.c')), '-o', str(library)], check=True)
                yield dict(environment, WIBO_MAPPED_DRIVE='d', WIBO_MAPPED_ROOT=str(drive),
                           TZ='UTC', LD_PRELOAD=str(library))
        return
    # Each link owns this D: mapping. The existing compiler prefix and the
    # host's drives must remain usable by concurrent tools.
    with tempfile.TemporaryDirectory(dir=directory, prefix='output-drive-') as scratch:
        root = Path(scratch)
        prefix = root / 'prefix'
        source = Path(environment['WINEPREFIX']).resolve()
        prefix.mkdir()
        files = [path for path in source.iterdir() if path.name != 'dosdevices']
        subprocess.run(['cp', '-a', '--reflink=auto', '--', *files, prefix], check=True)
        devices = prefix / 'dosdevices'
        devices.mkdir()
        (devices / 'c:').symlink_to(prefix / 'drive_c', target_is_directory=True)
        (devices / 'z:').symlink_to('/', target_is_directory=True)
        drive = root / 'drive'
        (drive / 'projects').mkdir(parents=True)
        (drive / 'projects' / 'ignition').symlink_to(directory, target_is_directory=True)
        alias = devices / 'd:'
        alias.symlink_to(drive, target_is_directory=True)
        env = dict(environment, WINEPREFIX=str(prefix))
        try:
            yield env
        finally:
            subprocess.run(['wineserver', '-k'], env=env, check=False)
            subprocess.run(['wineserver', '-w'], env=env, check=True)
