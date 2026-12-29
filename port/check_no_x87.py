"""Reject x87 instructions in an x86 SoftExt80 core archive."""
import re
import shutil
import subprocess
import sys


def check(archive):
    objdump = shutil.which('objdump') or shutil.which('llvm-objdump')
    if not objdump:
        raise SystemExit('The SoftExt80 x86 audit requires objdump or llvm-objdump')

    # Match instruction mnemonics, never symbol names, addresses or hex bytes.
    # Skip x86 prefixes, including an isolated fs segment override that can
    # appear when objdump decodes Clang's sanitizer metadata in .text.
    instruction = re.compile(rb'^\s*[0-9a-f]+:\s+'
                             rb'(?:(?:[cdefgs]s|data16|addr32|rex(?:\.[WRXB]+)?)\s+)*'
                             rb'([a-z0-9]+)\b')
    member = archive
    seen = failures = 0
    with subprocess.Popen([objdump, '-d', '--no-show-raw-insn', archive], stdout=subprocess.PIPE) as proc:
        for line in proc.stdout:
            if b'file format' in line:
                member = line.split(b':', 1)[0].decode(errors='replace')
                continue
            match = instruction.match(line)
            if not match or match[1] == b'fs':
                continue
            seen += 1
            mnemonic = match[1]
            # Every x87 mnemonic starts with f except the wait alias for fwait.
            if mnemonic.startswith(b'f') or mnemonic == b'wait':
                if failures < 10:
                    print(f'{member}: {line.strip().decode(errors="replace")}', file=sys.stderr)
                failures += 1
    if proc.returncode or not seen:
        raise SystemExit(f'Could not disassemble {archive}')
    if failures:
        raise SystemExit(f'{archive}: found {failures} x87 instructions')
    print(f'{archive}: no x87 instructions')


if __name__ == '__main__':
    check(sys.argv[1])
