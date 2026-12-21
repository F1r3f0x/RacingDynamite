"""Run the original or qualified Windows Ignition build with no time limit and collect .GST ghosts."""
import argparse
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

from port_behavior import sha
from port_evidence import artifact, find_receipt, read_receipt, verify_artifacts
from port_records import ROOT
from port_smoke import display, install
from port_status import status
from windows_assets import IgnitionDisc
from windows_target import SHA256 as ORIGINAL_SHA256

DEFAULT_DISC = ROOT.parent / 'instaladores/extraido-linux/data/game.gog'
DEFAULT_CD_CUE = ROOT.parent / 'instaladores/IGNITION.CUE'
GHOST_SIZE = 0x49d4c  # sizeof(RaceGhostSaveImage) == 302412 bytes
GHOST_HEADER = struct.Struct('<hhh4s')


def parse_ghost(path):
    """Validate basic size and unpack the 10-byte RaceGhostSaveImage header."""
    data = path.read_bytes()
    size = len(data)
    info = {
        'file': path.name,
        'bytes': size,
        'sha256': sha(path),
        'valid_size': size == GHOST_SIZE,
    }
    if size >= GHOST_HEADER.size:
        car, track, centiseconds, raw_name = GHOST_HEADER.unpack_from(data, 0)
        name = raw_name.split(b'\0', 1)[0].decode('ascii', errors='replace')
        info.update(car=car, track=track, time_seconds=round(centiseconds / 100.0, 2), name=name)
    return info


def snapshot_ghosts(ghosts_dir):
    """Map lowercased .gst filenames to (actual_path, sha256)."""
    found = {}
    if not ghosts_dir.is_dir():
        return found
    for entry in sorted(ghosts_dir.iterdir()):
        if entry.is_file() and entry.suffix.lower() == '.gst':
            found[entry.name.lower()] = (entry, sha(entry))
    return found


def load_ghosts(src_dir, dst_dir):
    """Copy .GST ghost files from src_dir into the game's GHOSTS/ directory."""
    if not src_dir.is_dir():
        raise ValueError(f'Ghost source directory does not exist: {src_dir}')
    dst_dir.mkdir(parents=True, exist_ok=True)
    copied = []
    for entry in sorted(src_dir.iterdir()):
        if entry.is_file() and entry.suffix.lower() == '.gst':
            target = dst_dir / entry.name.upper()
            shutil.copyfile(entry, target)
            copied.append(target)
    return copied


def harvest_ghosts(before, ghosts_dir, archive_dir):
    """Copy new or modified .GST files out to archive_dir and return metadata records."""
    after = snapshot_ghosts(ghosts_dir)
    saved = []
    for key, (path, digest) in sorted(after.items()):
        if key in before and before[key][1] == digest:
            continue
        archive_dir.mkdir(parents=True, exist_ok=True)
        dest = archive_dir / path.name.upper()
        shutil.copyfile(path, dest)
        info = parse_ghost(dest)
        info['saved_to'] = str(dest)
        saved.append(info)
    return saved


def resolve_executable(target):
    """Return (exe_path, expected_sha256, label) for 'original' or 'build'."""
    if target == 'original':
        exe = Path(os.environ.get('IGNITION_ORIGINAL', ROOT / 'Ignition/Ignition/IGN_WIN.EXE'))
        if not exe.is_file():
            raise ValueError(f'Original executable not found: {exe}')
        actual = sha(exe)
        if actual != ORIGINAL_SHA256:
            raise ValueError(f'Original executable SHA-256 mismatch: {actual} != {ORIGINAL_SHA256}')
        return exe, ORIGINAL_SHA256, 'original IGN_WIN.EXE'

    tree = subprocess.check_output(['git', 'rev-parse', 'HEAD^{tree}'], cwd=ROOT, text=True).strip()
    current = status(ROOT)
    if current['qualification'] != 'verified' or current['tree'] != tree or current['pending_behavioral_rvas']:
        raise ValueError('Current tree needs a complete private receipt before running --target build')
    receipt = read_receipt(find_receipt(ROOT, tree))
    verify_artifacts(receipt)
    link = json.loads(Path(receipt['production_link']).read_bytes())
    exe = artifact(receipt, link['image'])
    return exe, sha(exe), f'qualified build ({tree[:12]})'


def stage_game(dest, disc_path, exe_path, exe_sha, *, restage=False):
    """Stage disc assets once and install/refresh IGN_WIN.EXE in dest."""
    if restage and dest.exists():
        shutil.rmtree(dest)
    if not dest.exists():
        original = Path(os.environ.get('IGNITION_ORIGINAL', ROOT / 'Ignition/Ignition/IGN_WIN.EXE'))
        disc = IgnitionDisc(disc_path, target=original)
        install(disc, dest)
    (dest / 'GHOSTS').mkdir(exist_ok=True)
    target_exe = dest / 'IGN_WIN.EXE'
    shutil.copyfile(exe_path, target_exe)
    if sha(target_exe) != exe_sha:
        raise ValueError('Staged executable hash changed during copy')


def run_game(game_dir, prefix, backend):
    """Launch IGN_WIN.EXE interactively with no time limit."""
    env = dict(os.environ)
    env['WINEPREFIX'] = str(prefix)
    env.pop('WAYLAND_DISPLAY', None)
    command = ['wine', 'IGN_WIN.EXE']
    if backend == 'wine':
        if not env.get('DISPLAY'):
            raise ValueError('--display wine requires DISPLAY to be set')
        command = ['wine', 'explorer', '/desktop=Ignition,1024x768', 'IGN_WIN.EXE']
        subprocess.run(command, cwd=game_dir, env=env, check=False)
        return

    with tempfile.TemporaryDirectory(prefix='ignition-play-') as tmp:
        log_dir = Path(tmp)
        try:
            with display(log_dir, 'xwayland') as screen:
                env['DISPLAY'] = screen
                subprocess.run(command, cwd=game_dir, env=env, check=False)
        except BaseException:
            xlog = log_dir / 'xwayland.log'
            if xlog.is_file() and xlog.stat().st_size:
                print(xlog.read_text(errors='replace'), file=sys.stderr)
            raise


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--target', choices=('original', 'build'), default='original',
                     help='Run the authenticated original IGN_WIN.EXE (default) or the current qualified build')
    cli.add_argument('--disc', type=Path, default=DEFAULT_DISC,
                     help=f'Path to authenticated game.gog (default: {DEFAULT_DISC})')
    cli.add_argument('--cd-cue', type=Path, default=DEFAULT_CD_CUE if DEFAULT_CD_CUE.is_file() else None,
                     help='Mixed-mode CUE image to mount via CDEmu as Wine D: for CD-DA music')
    cli.add_argument('--no-cd', action='store_true',
                     help='Skip mounting the CDEmu audio CD image into the Wine prefix')
    cli.add_argument('--game-dir', type=Path, default=None,
                     help='Persistent game directory (default: build/play-original or build/play)')
    cli.add_argument('--prefix', type=Path, default=ROOT / 'build/play-wine',
                     help='Dedicated Wine prefix (must not be runtime/wine-msvc420)')
    cli.add_argument('--ghosts-dir', type=Path, default=ROOT / 'build/ghosts',
                     help='Directory where recorded ghosts are archived under <target>/')
    cli.add_argument('--load-ghosts', action='store_true',
                     help='Copy saved original .GST ghosts into GHOSTS/ before launching')
    cli.add_argument('--load-from', type=Path, default=None,
                     help='Custom directory of .GST files to copy into GHOSTS/ before launching')
    cli.add_argument('--display', choices=('xwayland', 'wine'),
                     default='xwayland' if os.environ.get('WAYLAND_DISPLAY') else 'wine',
                     help='Display backend (default: nested xwayland on Wayland, else Wine desktop)')
    cli.add_argument('--restage', action='store_true',
                     help='Delete and re-extract the game directory from the disc before launching')
    cli.add_argument('--stage-only', action='store_true',
                     help='Prepare the directory and verify hashes without launching Wine')
    args = cli.parse_args()

    compiler_prefix = (ROOT.parent / 'runtime/wine-msvc420').resolve()
    prefix = args.prefix.resolve()
    if prefix == compiler_prefix:
        cli.error('Refusing to use the compiler Wine prefix runtime/wine-msvc420 for interactive play')

    if not args.disc.is_file():
        cli.error(f'Disc image not found: {args.disc}')

    game_dir = (args.game_dir or (ROOT / ('build/play-original' if args.target == 'original' else 'build/play'))).resolve()
    # Guard against staging directly inside retained proof directories.
    proof_root = (ROOT / 'build/port-proofs').resolve()
    if game_dir == proof_root or proof_root in game_dir.parents:
        cli.error('Refusing to stage inside build/port-proofs/')

    exe_path, exe_sha, label = resolve_executable(args.target)
    stage_game(game_dir, args.disc.resolve(), exe_path, exe_sha, restage=args.restage)

    ghosts_dir = game_dir / 'GHOSTS'
    archive_dir = args.ghosts_dir.resolve() / args.target

    if args.load_ghosts or args.load_from is not None:
        src = args.load_from.resolve() if args.load_from is not None else (args.ghosts_dir.resolve() / 'original')
        loaded = load_ghosts(src, ghosts_dir)
        print(f'Loaded {len(loaded)} ghost(s) from {src} into {ghosts_dir}')

    existing = snapshot_ghosts(ghosts_dir)
    print(f'Target:   {label}')
    print(f'Game dir: {game_dir}')
    print(f'Prefix:   {prefix}')
    print(f'Ghosts:   {archive_dir} ({len(existing)} .GST currently in game folder)')

    if args.stage_only:
        return 0

    prefix.mkdir(parents=True, exist_ok=True)
    if not args.no_cd and args.cd_cue is not None:
        from port_cd import setup_wine_cd
        cd_info = setup_wine_cd(args.cd_cue, prefix, fallback_dir=game_dir)
        print(f"CD-ROM:   {cd_info['drive']} -> {cd_info['device']} (mount: {cd_info['mount_point']})")
    print('Launching with no time limit. Finish a Time Attack / Ghost race with a best time to save a .GST ghost.')
    print('Quit normally from the game menu (or press Ctrl+C here) to collect newly recorded ghosts.')

    interrupted = False
    try:
        run_game(game_dir, prefix, args.display)
    except KeyboardInterrupt:
        interrupted = True
        print('\nInterrupted; checking for newly saved ghosts...', flush=True)
    finally:
        saved = harvest_ghosts(existing, ghosts_dir, archive_dir)
        if saved:
            print(f'\nCollected {len(saved)} new/updated ghost(s):')
            for info in saved:
                detail = ''
                if 'track' in info:
                    detail = f" | track={info['track']} car={info['car']} time={info['time_seconds']:.2f}s name={info['name']!r}"
                status_tag = 'OK' if info['valid_size'] else f"UNEXPECTED SIZE {info['bytes']} (expected {GHOST_SIZE})"
                print(f"  - {info['saved_to']} [{status_tag}]{detail}")
                print(f"    sha256: {info['sha256']}")
            if args.target == 'original':
                print('\nTo load these ghost(s) in the pure C build:')
                print('  uv run --frozen python tools/port_play.py --target build --load-ghosts')
        else:
            print('\nNo new or modified .GST files found in', ghosts_dir)
    return 130 if interrupted else 0


if __name__ == '__main__':
    sys.exit(main())
