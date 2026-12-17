"""Fast reusable Unicorn harness and clean native caller runner for v2 behavioral contracts."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import uuid

from unicorn import (
    Uc,
    UcError,
    UC_ARCH_X86,
    UC_MODE_32,
    UC_HOOK_CODE,
    UC_HOOK_MEM_INVALID,
    UC_HOOK_MEM_WRITE,
    UC_PROT_ALL,
)
from unicorn.x86_const import (
    UC_X86_REG_EBP,
    UC_X86_REG_EBX,
    UC_X86_REG_EDI,
    UC_X86_REG_EFLAGS,
    UC_X86_REG_EIP,
    UC_X86_REG_ESI,
    UC_X86_REG_ESP,
    UC_X86_REG_FPCW,
    UC_X86_REG_FPSW,
    UC_X86_REG_FPTAG,
)

from build_link_host import verified_host
from lisa_port_contract import compiler_environment, digest, mutate_statement, read
from matching_build import toolchain, windows_path
from matching_core import Coff
from port_behavior import CONTRACTS, build_contract_owner, owner_evidence
from port_leaf_contract import bind_body, check_linked_call, compile_control
from port_records import ROOT
from vendor_runtime import rename_imports

PAGE_SIZE = 4096
DEFAULT_BASE = 0x400000
DEFAULT_STACK = 0x900800
DEFAULT_STOP = 0x920000
DEFAULT_CANDIDATE = 0x740000
PRESERVED = (UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP)
VALUES = (0x11223344, 0x55667788, 0x99aabbcc, 0xddeeff00)


class RegionDigest:
    """Compute exact full-range SHA-256 by re-reading only dirty 4 KiB pages from Unicorn."""

    def __init__(self, base, initial_bytes, block_size=131072):
        self.base = base
        self.size = len(initial_bytes)
        self.block_size = block_size
        self._initial = memoryview(bytes(initial_bytes))
        self._blocks = [
            self._initial[off:min(self.size, off + block_size)]
            for off in range(0, self.size, block_size)
        ]
        self._dirty_pages = set()

    def mark_dirty(self, address, width):
        if width <= 0 or self.size <= 0:
            return
        rel_lo = address - self.base
        rel_hi = rel_lo + width
        if rel_hi <= 0 or rel_lo >= self.size:
            return
        lo = max(0, rel_lo)
        hi = min(self.size, rel_hi)
        first_page = lo // PAGE_SIZE
        last_page = (hi - 1) // PAGE_SIZE
        for page in range(first_page, last_page + 1):
            self._dirty_pages.add(page)

    def reset(self):
        self._dirty_pages.clear()

    def hexdigest(self, engine):
        checksum = hashlib.sha256()
        if not self._dirty_pages:
            for block in self._blocks:
                checksum.update(block)
            return checksum.hexdigest()
        dirty_by_block = {}
        for page in self._dirty_pages:
            page_off = page * PAGE_SIZE
            b_idx = page_off // self.block_size
            dirty_by_block.setdefault(b_idx, []).append(page)
        for b_idx, clean_block in enumerate(self._blocks):
            pages = dirty_by_block.get(b_idx)
            if not pages:
                checksum.update(clean_block)
                continue
            buf = bytearray(clean_block)
            b_start = b_idx * self.block_size
            for page in pages:
                p_start = page * PAGE_SIZE
                p_end = min(self.size, p_start + PAGE_SIZE)
                if p_end <= p_start:
                    continue
                data = engine.mem_read(self.base + p_start, p_end - p_start)
                if len(data) != p_end - p_start:
                    raise ValueError(f'Short emulator read at {self.base + p_start:#x}')
                local_off = p_start - b_start
                buf[local_off:local_off + (p_end - p_start)] = data
            checksum.update(buf)
        return checksum.hexdigest()


class ReusableEmulator:
    """Single Unicorn x86-32 VM reused across cases via dirty-page restoration."""

    def __init__(self, base, image_bytes, extra_regions=(), *, stack_addr=DEFAULT_STACK,
                 stack_size=PAGE_SIZE, candidate_addr=DEFAULT_CANDIDATE, candidate_size=PAGE_SIZE):
        self.uc = Uc(UC_ARCH_X86, UC_MODE_32)
        self.base = base
        self._clean_pages = {}
        self._dirty_pages = set()
        self._digests = []
        self._hooks = []

        self._map_region(base, image_bytes, UC_PROT_ALL)
        for addr, initial, perms in extra_regions:
            self._map_region(addr, initial, perms)
        stack_page = stack_addr & ~(PAGE_SIZE - 1)
        self.stack_addr = stack_addr
        self.stack_page = stack_page
        self.stack_size = ((stack_size + PAGE_SIZE - 1) // PAGE_SIZE) * PAGE_SIZE
        self._map_region(stack_page, b'\x00' * self.stack_size, UC_PROT_ALL)
        self.candidate_addr = candidate_addr
        self.candidate_size = ((candidate_size + PAGE_SIZE - 1) // PAGE_SIZE) * PAGE_SIZE
        self._map_region(candidate_addr, b'\x00' * self.candidate_size, UC_PROT_ALL)

        self.uc.reg_write(UC_X86_REG_ESP, stack_addr)
        self.uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        self.uc.reg_write(UC_X86_REG_FPCW, 0x37f)
        self.uc.reg_write(UC_X86_REG_FPSW, 0)
        self.uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, val in zip(PRESERVED, VALUES):
            self.uc.reg_write(reg, val)
        self._clean_context = self.uc.context_save()
        self._hooks.append(self.uc.hook_add(UC_HOOK_MEM_WRITE, self._on_write))

    def _map_region(self, addr, initial_bytes, perms):
        aligned_addr = addr & ~(PAGE_SIZE - 1)
        offset = addr - aligned_addr
        padded_len = ((offset + len(initial_bytes) + PAGE_SIZE - 1) // PAGE_SIZE) * PAGE_SIZE
        self.uc.mem_map(aligned_addr, padded_len, perms)
        buf = bytearray(padded_len)
        buf[offset:offset + len(initial_bytes)] = initial_bytes
        self.uc.mem_write(aligned_addr, bytes(buf))
        for page_off in range(0, padded_len, PAGE_SIZE):
            self._clean_pages[aligned_addr + page_off] = bytes(buf[page_off:page_off + PAGE_SIZE])

    def track_digest(self, addr, initial_bytes):
        tracker = RegionDigest(addr, initial_bytes)
        self._digests.append(tracker)
        return tracker

    def _on_write(self, _uc, _access, address, width, _value, _user):
        self.mark_dirty(address, width)

    def mark_dirty(self, address, width):
        if width <= 0:
            return
        first = address & ~(PAGE_SIZE - 1)
        last = (address + width - 1) & ~(PAGE_SIZE - 1)
        for page in range(first, last + 1, PAGE_SIZE):
            if page in self._clean_pages:
                self._dirty_pages.add(page)
        for tracker in self._digests:
            tracker.mark_dirty(address, width)

    def write(self, address, data):
        self.uc.mem_write(address, data)
        self.mark_dirty(address, len(data))

    def reset(self):
        for page in self._dirty_pages:
            self.uc.mem_write(page, self._clean_pages[page])
        self._dirty_pages.clear()
        for tracker in self._digests:
            tracker.reset()
        self.uc.context_restore(self._clean_context)
        self.uc.reg_write(UC_X86_REG_ESP, self.stack_addr)
        self.uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        self.uc.reg_write(UC_X86_REG_FPCW, 0x37f)
        self.uc.reg_write(UC_X86_REG_FPSW, 0)
        self.uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, val in zip(PRESERVED, VALUES):
            self.uc.reg_write(reg, val)


def add_scoped_code_hooks(engine, handlers_by_address):
    """Attach UC_HOOK_CODE strictly to exact target addresses instead of all instructions."""
    handles = []
    for address, callback in handlers_by_address.items():
        handles.append(engine.hook_add(UC_HOOK_CODE, callback, begin=address, end=address))
    return handles


def execute_reusable(engine, entry, stop=DEFAULT_STOP, max_insns=2000000):
    """Execute one case inside a ReusableEmulator and return memory faults if any."""
    faults = []

    def on_fault(_uc, code, address, width, _value, _data):
        faults.append((code, address, width))
        return False

    handle = engine.hook_add(UC_HOOK_MEM_INVALID, on_fault)
    try:
        try:
            engine.emu_start(entry, stop, count=max_insns)
        except UcError:
            if not faults:
                raise
    finally:
        engine.hook_del(handle)
    return faults


def _logged(command, log_path, env, timeout=180):
    with log_path.open('wb') as log:
        subprocess.run(command, cwd=log_path.parent, env=env, stdout=log,
                       stderr=subprocess.STDOUT, check=True, timeout=timeout)


def _native_v2(output, variants, report, fixture, owner, caller_owner, caller_symbol, symbol,
               compiler, env, targets, data_targets, runtime, *, check_linked_hook=None):
    host, _ = verified_host(ROOT, compiler)
    image = Path(report['image'])
    if report['state'] != 'linked_vendor_unverified' or digest(image.read_bytes()) != report['image_sha256']:
        raise ValueError('Expected authenticated production link inputs')
    support = image.parent
    hashes = report['artifact_hashes']
    arguments = support / 'arguments.json'
    argument_bytes = arguments.read_bytes()
    if digest(argument_bytes) != hashes[str(arguments)]:
        raise ValueError('Production linker arguments changed')
    production_args = json.loads(argument_bytes)
    section_merges = [arg for arg in production_args if arg.startswith('/MERGE:')]
    inputs = [arg for arg in production_args
              if not arg.startswith('/') and arg.lower().endswith(('.obj', '.lib'))]
    leaf_obj = Path(owner).with_suffix('.obj').name
    caller_obj = Path(caller_owner).with_suffix('.obj').name
    if not {leaf_obj, caller_obj} <= set(inputs) or any(Path(arg).name != arg for arg in inputs):
        raise ValueError('Expected local production link inputs with both complete owners')

    driver = output / 'driver.obj'
    command = ['wine', str(compiler / 'bin/CL.EXE'), '/nologo', '/c', '/TC', '/O2', '/Gy',
               '/I' + windows_path(ROOT / 'decomp/include'), '/Fo' + windows_path(driver),
               windows_path(fixture)]
    _logged(command, output / 'driver-compiler.log', env)
    (output / 'driver.json').write_text(json.dumps(dict(
        command=command,
        source_sha256=digest(fixture.read_bytes()),
        object_sha256=digest(driver.read_bytes()),
    ), indent=2) + '\n')

    checker = check_linked_hook or check_linked_call
    results = {}
    for name, raw in variants.items():
        directory = output / name
        directory.mkdir()
        bound, _ = rename_imports(raw)
        if Coff(bound).function(symbol) != Coff(raw).function(symbol):
            raise ValueError('Binding changed the tested leaf')
        for arg in inputs:
            if arg == leaf_obj:
                data = bound
            else:
                data = (support / arg).read_bytes()
                if digest(data) != hashes[str(support / arg)]:
                    raise ValueError('Production linker input changed: ' + arg)
            (directory / arg).write_bytes(data)
        shutil.copyfile(driver, directory / 'driver.obj')
        args = ['/NOLOGO', '/ENTRY:mainCRTStartup', '/SUBSYSTEM:CONSOLE', '/MACHINE:I386',
                '/OPT:REF', '/INCREMENTAL:NO', '/OUT:smoke.exe', '/MAP:smoke.map',
                *section_merges, 'driver.obj', *inputs]
        (directory / 'smoke.rsp').write_text(''.join(f'"{a}"\n' for a in args), encoding='cp1252')
        _logged([str(host), str(compiler / 'bin/LINK.EXE'), '@smoke.rsp'], directory / 'link.log', env)
        smoke = directory / 'smoke.exe'
        addresses = checker(smoke, directory / 'smoke.map', Coff(raw).function(symbol),
                            (directory / caller_obj).read_bytes(), caller_symbol, symbol,
                            targets, data_targets, runtime)
        run_res = subprocess.run(['wine', str(smoke)], cwd=directory, env=env, capture_output=True, timeout=60)
        (directory / 'run.log').write_bytes(run_res.stdout + run_res.stderr)
        results[name] = dict(exit_code=run_res.returncode, image_sha256=digest(smoke.read_bytes()), **addresses)
    return results


def run_contract_v2(contract_id, owner, caller_owner, caller_symbol, fixture, oracle, mutations, *,
                    emulated_entry=0, targets=None, data_targets=None, runtime=None,
                    check_linked_hook=None, native_variants=('candidate', 'negative')):
    """Run a v2 behavioral contract without redundant model-cases.json duplication."""
    if not __debug__:
        raise RuntimeError('Differential checks require Python assertions')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--production-link', type=Path, required=True)
    parser.add_argument('--owner-manifest', type=Path)
    args = parser.parse_args()
    if not os.environ.get('RACING_BUILD_SCRATCH'):
        parser.error('Use the workspace storage launcher')

    targets = {} if targets is None else targets
    data_targets = {} if data_targets is None else data_targets
    runtime = {} if runtime is None else runtime
    if not runtime.keys() <= targets.keys():
        raise ValueError('A compiler helper needs an approved call target')

    spec = CONTRACTS[contract_id]
    compiler = toolchain(ROOT)
    env = compiler_environment(compiler)
    output = ROOT / spec.evidence_dir / uuid.uuid4().hex
    output.mkdir(parents=True)
    print('Contract evidence:', output, flush=True)

    source = (ROOT / owner).read_bytes()
    controls = {name: mutate_statement(source, spec.coff_symbol[1:], *mutation)
                for name, mutation in mutations.items()}
    manifest_path = args.owner_manifest.resolve() if args.owner_manifest else build_contract_owner(ROOT, owner)
    candidate_receipt = owner_evidence(ROOT, manifest_path, owner, spec.rva)
    manifest = read(manifest_path)
    if manifest['inputs'][owner] != digest(source):
        raise ValueError('Owner changed during compilation')
    candidate = manifest['objects'][owner]
    compiled_controls = {name: compile_control(output, name, owner, candidate, text, env)
                         for name, text in controls.items()}
    variants = {}
    for name, item in dict(candidate=candidate, **compiled_controls).items():
        raw = (ROOT / item['object']).read_bytes()
        if digest(raw) != item['sha256']:
            raise ValueError('Changed complete owner object')
        variants[name] = raw
    bodies = {name: bind_body(Coff(raw).function(spec.coff_symbol), emulated_entry, targets, data_targets)
              for name, raw in variants.items()}
    if any(code == bodies['candidate'] for name, code in bodies.items() if name != 'candidate'):
        raise ValueError('Mutation produced identical instructions')

    cases = oracle.compare(bodies)
    link = args.production_link.read_bytes()
    native_results = _native_v2(
        output, {name: variants[name] for name in native_variants},
        json.loads(link), fixture, owner, caller_owner, caller_symbol,
        spec.coff_symbol, compiler, env, targets, data_targets, runtime,
        check_linked_hook=check_linked_hook,
    )
    result = dict(
        target=oracle.target['sha256'].lower(),
        sources=dict(candidate=digest(source), **{name: digest(text) for name, text in controls.items()}),
        cases=cases,
        native=native_results,
        candidate_comparison=candidate_receipt,
        control_compilations=compiled_controls,
        production_link_sha256=digest(link),
    )
    (output / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
    failures = [row['case'] for row in cases if not all(
        row['comparisons']['candidate'][key] for key in ('final_equal', 'ordered_writes_equal'))]
    detections = sum(not row['comparisons']['negative']['final_equal'] for row in cases)
    if failures or not detections or {n: v['exit_code'] for n, v in native_results.items()} != {
            'candidate': 0, 'negative': spec.negative_exit}:
        raise ValueError(f'Failures {failures}; mutation detections {detections}; native {native_results}')
    print(f'{len(cases)} cases passed, {detections} detected the mutation, and the native caller passed.')
    return cases
