"""Conservative 300 GB project budget; this is not a filesystem quota."""
import argparse
import json
from pathlib import Path
import os
import signal
import subprocess
import sys

LIMIT_BYTES = 300_000_000_000
HEADROOM_BYTES = 5_000_000_000
MONITOR_SECONDS = 10
RETAINED_ROOTS_FILE = '.racing-retained-storage.json'


class StorageLimitError(ValueError):
    pass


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
    # One invocation counts shared hard links once, includes nested mounts, and
    # does not follow directory symlinks. Count external scratch explicitly.
    for attempt in range(3):
        try:
            result = subprocess.run(['du', '-s', '-B1', '--', *map(str, roots)],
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
    return dict(allocated_bytes=sum(sizes.values()), roots=sizes,
                limit_bytes=LIMIT_BYTES, headroom_bytes=HEADROOM_BYTES,
                admission_limit_bytes=LIMIT_BYTES - HEADROOM_BYTES,
                kernel_quota_enforced=False,
                limits='du allocated-byte accounting; periodic launcher guard cannot constrain other writers or instantaneous bursts')


def check_storage(workspace, scratch_parent=None):
    report = measure(workspace, scratch_parent)
    if report['allocated_bytes'] >= LIMIT_BYTES - HEADROOM_BYTES:
        raise StorageLimitError('Project storage guard: %d bytes; refuse at %d bytes to reserve %d bytes below the 300 GB ceiling. '
                                'Preserve evidence; do not delete or pack without lossless validation.' %
                                (report['allocated_bytes'], LIMIT_BYTES - HEADROOM_BYTES, HEADROOM_BYTES))
    return report


def run_guarded(command, environment, workspace, scratch_parent):
    """Monitor only our foreground process group; never kill unrelated workers."""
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
                    check_storage(workspace, scratch_parent)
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
    args = parser.parse_args()
    try:
        report = check_storage(args.workspace, args.scratch_parent)
    except (ValueError, OSError, subprocess.SubprocessError) as exc:
        print(str(exc), file=sys.stderr)
        return 75
    print(json.dumps(report, indent=2))
    return 0


if __name__ == '__main__':
    sys.exit(main())
