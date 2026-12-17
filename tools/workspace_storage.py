"""Conservative 300 GB project budget; this is not a filesystem quota."""
import argparse
import hashlib
import json
from pathlib import Path
import os
import signal
import subprocess
import sys
import tempfile

LIMIT_BYTES = 300_000_000_000
HEADROOM_BYTES = 5_000_000_000
MONITOR_SECONDS = 10
RETAINED_ROOTS_FILE = '.racing-retained-storage.json'
SCANNER_SOURCE = Path(__file__).with_name('workspace_usage.cpp')


class StorageLimitError(ValueError):
    pass


def scanner_dir(workspace):
    digest = hashlib.sha256(SCANNER_SOURCE.read_bytes()).hexdigest()
    return workspace/'runtime/workspace-usage'/digest


def scanner_command(workspace):
    fallback = ['du', '-s', '-B1', '--']
    if sys.platform != 'linux' or not SCANNER_SOURCE.is_file():
        return fallback
    directory = scanner_dir(workspace)
    if not directory.exists():
        return fallback
    scanner = directory/'scan'
    if (directory.is_symlink() or scanner.is_symlink()
            or hashlib.sha256(scanner.read_bytes()).hexdigest() != (directory/'sha256').read_text().strip()):
        raise ValueError('Storage scanner digest mismatch')
    return [str(scanner)]


def install_scanner(workspace):
    """Build outside Git under the existing guard and check against GNU du before use."""
    if sys.platform != 'linux' or not os.environ.get('RACING_BUILD_SCRATCH'):
        raise ValueError('Install the Linux scanner under the workspace launcher')
    destination = scanner_dir(workspace)
    if destination.exists():
        return scanner_command(workspace)
    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=destination.parent) as stage:
        scanner = Path(stage)/'scan'
        subprocess.run(['c++', '-std=c++17', '-pthread', '-O2', '-Wall', '-Wextra',
                        str(SCANNER_SOURCE), '-o', str(scanner)], check=True)
        with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
            a, b = Path(tmp)/'one', Path(tmp)/'two'
            a.mkdir()
            b.mkdir()
            (a/'nested').mkdir()
            source = a/'nested/data'
            source.write_bytes(b'fixture' * 10000)
            os.link(source, b/'shared')
            (b/'symlink').symlink_to(a, target_is_directory=True)
            with (b/'sparse').open('wb') as stream:
                stream.truncate(10**7)
            if (subprocess.check_output([scanner, a, b], timeout=10) !=
                    subprocess.check_output(['du', '-s', '-B1', '--', a, b], timeout=10)):
                raise ValueError('Storage scanner disagrees with GNU du')
        if destination != scanner_dir(workspace):
            raise ValueError('Scanner source changed during compilation')
        (Path(stage)/'sha256').write_text(hashlib.sha256(scanner.read_bytes()).hexdigest())
        Path(stage).rename(destination)
    return scanner_command(workspace)


def measure(workspace, scratch_parent=None):
    roots = [Path(workspace).resolve()]
    if scratch_parent is not None:
        scratch = Path(scratch_parent).resolve()
        if scratch.exists() and not scratch.is_relative_to(roots[0]):
            if roots[0].is_relative_to(scratch):
                raise ValueError('Scratch root must not contain the workspace')
            roots.append(scratch)
    config = roots[0] / RETAINED_ROOTS_FILE
    if config.exists() or config.is_symlink():
        if not config.is_file():
            raise ValueError('Retained storage inventory must be a file: ' + str(config))
        settings = json.loads(config.read_text())
        if (not isinstance(settings, dict) or set(settings) != {'roots'}
                or not isinstance(settings['roots'], list)
                or any(not isinstance(item, str) or not item for item in settings['roots'])):
            raise ValueError('Invalid retained storage roots in ' + str(config))
        protected = tuple(roots)
        for item in settings['roots']:
            path = Path(item)
            if not path.is_absolute():
                raise ValueError('Retained storage root must be absolute: ' + item)
            path = path.resolve(strict=True)
            if any(path.is_relative_to(root) for root in roots):
                continue
            if any(root.is_relative_to(path) for root in protected):
                raise ValueError('Retained storage root must not contain workspace or scratch: ' + item)
            roots = [root for root in roots if not root.is_relative_to(path)]
            roots.append(path)
    command = scanner_command(roots[0])
    # One invocation counts shared hard links once, includes nested mounts, and
    # does not follow directory symlinks. Count external scratch explicitly.
    for attempt in range(3):
        try:
            result = subprocess.run([*command, *map(str, roots)],
                                    capture_output=True, text=True, check=True, timeout=60)
            break
        except subprocess.CalledProcessError:
            # A foreground compiler can rename temporary files during traversal.
            # Retry the complete measurement, never accept a partial du result.
            if attempt == 2:
                raise
    rows = result.stdout.splitlines()
    if len(rows) != len(roots):
        raise ValueError('Incomplete workspace storage measurement')
    sizes = {}
    for root, row in zip(roots, rows):
        size, name = row.split('\t', 1)
        if name != str(root) or not size.isdecimal():
            raise ValueError('Invalid workspace storage measurement')
        sizes[str(root)] = int(size)
    return dict(allocated_bytes=sum(sizes.values()), roots=sizes, scanner=command[0],
                limit_bytes=LIMIT_BYTES, headroom_bytes=HEADROOM_BYTES,
                admission_limit_bytes=LIMIT_BYTES - HEADROOM_BYTES,
                kernel_quota_enforced=False,
                limits='Allocated-byte accounting. The periodic guard cannot constrain other writers or instantaneous bursts.')


def check_storage(workspace, scratch_parent=None):
    report = measure(workspace, scratch_parent)
    if report['allocated_bytes'] >= LIMIT_BYTES - HEADROOM_BYTES:
        raise StorageLimitError('Project storage guard: %d bytes; refuse at %d bytes to reserve %d bytes below the 300 GB ceiling. '
                                'Preserve evidence; do not delete or pack without lossless validation.' %
                                (report['allocated_bytes'], LIMIT_BYTES - HEADROOM_BYTES, HEADROOM_BYTES))
    return report


def full_interval(report):
    """Scale full-workspace scan interval from available budget headroom."""
    if MONITOR_SECONDS < 1 or not isinstance(report, dict) or 'allocated_bytes' not in report:
        return MONITOR_SECONDS
    headroom = (LIMIT_BYTES - HEADROOM_BYTES) - report['allocated_bytes']
    if headroom >= 20_000_000_000:
        return 120.0
    if headroom >= 5_000_000_000:
        return 45.0
    return float(MONITOR_SECONDS)


def _quick_scratch_exceeds(workspace, scratch_parent, last_report):
    """Check disposable scratch growth between full scans without walking 200+ GB."""
    if scratch_parent is None or not isinstance(last_report, dict) or 'roots' not in last_report:
        return True
    ws_resolved = Path(workspace).resolve()
    sp_resolved = Path(scratch_parent).resolve()
    if not sp_resolved.exists() or sp_resolved == ws_resolved or sp_resolved.is_relative_to(ws_resolved):
        return False
    last_scratch = last_report['roots'].get(str(sp_resolved))
    if last_scratch is None:
        return True
    scratch_report = measure(sp_resolved)
    base_bytes = last_report['allocated_bytes'] - last_scratch
    projected = base_bytes + scratch_report['allocated_bytes']
    return projected >= (LIMIT_BYTES - HEADROOM_BYTES) - 1_000_000_000


def run_guarded(command, environment, workspace, scratch_parent):
    """Monitor only our foreground process group; never kill unrelated workers."""
    import time
    child = None
    interrupted = None

    def forward(signum, _frame):
        nonlocal interrupted
        interrupted = interrupted or signum
        if child is not None:
            try:
                os.killpg(child.pid, signum)
            except ProcessLookupError:
                pass

    signals = (signal.SIGINT, signal.SIGTERM)
    handlers = {kind: signal.signal(kind, forward) for kind in signals}
    last_full_time = None
    last_report = None
    try:
        child = subprocess.Popen(command, env=environment, start_new_session=True)
        if interrupted is not None:
            forward(interrupted, None)
        while True:
            try:
                status = child.wait(timeout=MONITOR_SECONDS)
                break
            except subprocess.TimeoutExpired:
                try:
                    now = time.monotonic()
                    need_full = (
                        last_full_time is None
                        or (now - last_full_time) >= full_interval(last_report)
                        or _quick_scratch_exceeds(workspace, scratch_parent, last_report)
                    )
                    if need_full:
                        last_report = check_storage(workspace, scratch_parent)
                        last_full_time = time.monotonic()
                except (ValueError, OSError, subprocess.SubprocessError) as exc:
                    print(f'Build stopped by storage guard: {exc}', file=sys.stderr)
                    forward(signal.SIGTERM, None)
                    try:
                        child.wait(timeout=10)
                    except subprocess.TimeoutExpired:
                        forward(signal.SIGKILL, None)
                        child.wait()
                    return 75
    finally:
        for kind, handler in handlers.items():
            signal.signal(kind, handler)
    if interrupted is not None:
        return 128 + interrupted
    return status if status >= 0 else 128 - status


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--workspace', type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument('--scratch-parent', type=Path)
    parser.add_argument('--install-scanner', action='store_true',
                        help='Build and check the optional Linux host scanner under the launcher')
    args = parser.parse_args()
    try:
        if args.install_scanner:
            print(*install_scanner(args.workspace.resolve()))
            return 0
        report = check_storage(args.workspace, args.scratch_parent)
    except (ValueError, OSError, subprocess.SubprocessError) as exc:
        print(str(exc), file=sys.stderr)
        return 75
    print(json.dumps(report, indent=2))
    return 0


if __name__ == '__main__':
    sys.exit(main())
