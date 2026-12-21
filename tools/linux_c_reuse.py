"""Probe unchanged Windows C owners with native Clang. No linking or parity credit."""
from collections import Counter
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from linux_inventory import inventory, ROOT


def probe(owner, folder):
    source = f'decomp/src/{owner}.c'
    obj = folder / f'{owner}.o'
    result = subprocess.run(['clang', '-std=c11', '-fms-extensions', '-fno-strict-aliasing',
                             '-fwrapv', '-Werror=pointer-to-int-cast', '-Werror=int-to-pointer-cast',
                             '-Idecomp/include', '-c', source, '-o', obj],
                            cwd=ROOT, text=True, capture_output=True)
    if result.returncode:
        error = next((line for line in result.stderr.splitlines() if 'error:' in line), None)
        if not error:
            raise RuntimeError(result.stderr)
        if 'negative size' in error:
            reason = 'layout check'
        elif 'file not found' in error:
            reason = 'missing include'
        elif 'pointer' in error:
            reason = 'pointer conversion'
        else:
            reason = 'other error'
        return reason, error.replace('\t', ' ')
    symbols = subprocess.check_output(['nm', '-u', obj], text=True)
    return 'compiled', ' '.join(line.split()[-1] for line in symbols.splitlines())


def main():
    owners = Counter(row[1] for row in inventory())
    summary = Counter()
    print('host', subprocess.check_output(['clang', '-dumpmachine'], text=True).strip(), file=sys.stderr)
    print('owner', 'functions', 'compile probe', 'first diagnostic or undefined symbols', sep='\t')
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as scratch:
        for owner, count in sorted(owners.items()):
            state, detail = probe(owner, Path(scratch))
            print(owner, count, state, detail, sep='\t')
            summary[state] += 1
    print(len(owners), 'owners', dict(summary), file=sys.stderr)


if __name__ == '__main__':
    main()
