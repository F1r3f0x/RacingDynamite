"""Compare backend selection through the original installers and memory startup."""

from itertools import product

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import CANDIDATE, OriginalImage, execute, read_word, row, words

SELECT, STARTUP, SELECT_CALL = 0x456AF0, 0x45B170, 0x45B18B
SURFACE, SPRITE = 0x45B690, 0x456E60
DISPATCH_START, DISPATCH_END = 0x50EB68, 0x50EBF0
FLAGS = (0x4BACE8, 0x4BACE4)
COUNTS = (0x51AA50, 0x51A9CC)
BUFFERS = (0x51AA5C, 0x51AA60, 0x51AA64, 0x51A9D8, 0x51A9DC, 0x51A9E0)
MALLOC = 0x469400
TARGETS = {'_Gfx_InstallSurfaceDispatch': SURFACE, '_Gfx_InstallSpriteDispatch': SPRITE}
EARLY_STARTUP = {
    0x45B4F0: 'Lisa_PrintVersion',
    0x45AD50: 'Mem_InitPools',
    0x45B1F0: 'Mem_InitHandles',
    0x455AB0: 'Input_ResetCallbacks',
    0x45E610: 'Gfx_InitPrimitiveState',
}
INSTALLERS = {
    SURFACE: 'Gfx_InstallSurfaceDispatch',
    SPRITE: 'Gfx_InstallSpriteDispatch',
    0x45D840: 'Gfx_InitSpriteWorkspacePrimary',
    0x45C9F0: 'Gfx_InitSpriteWorkspaceSecondary',
    0x45C7F0: 'Gfx_InitSpriteHandles',
    0x4612E0: 'Gfx_CopySpriteDescriptor',
}
INSTALLER_RETURNS = (SURFACE + 145, SPRITE + 180)


class BackendOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, SELECT, 30, 'd1fcb40ea924f27f8afef2a4b1e804ee70ce3fed2ff4f9e74a376877e7c3c4cd',
                         STARTUP, SELECT_CALL, 41, 'e4026b0791ef97b56f8fa7013dd568dfd4772d64e2638d850a217c9d338ce2b8')

    def observe(self, code, backend, allocated_a, allocated_b, fail_at, startup):
        arguments = () if startup else (backend,)
        engine = self.mapped(arguments, code, caller=startup)
        workspace_cells = (*FLAGS, *COUNTS, *BUFFERS)
        for index, address in enumerate(range(DISPATCH_START, DISPATCH_END, 4)):
            engine.mem_write(address, words(0xAA000000 + index))
        for address, value in zip(workspace_cells, (allocated_a, allocated_b, 17, 29, *range(5, 11))):
            engine.mem_write(address, words(value))
        if startup:
            for address in EARLY_STARTUP:
                engine.mem_write(address, b'\xc3')
        engine.mem_write(MALLOC, b'\xc3')
        events = []
        allocations = 0

        def write(_, kind, address, width, value, user_data):
            if (address in workspace_cells or DISPATCH_START <= address < DISPATCH_END
                    or 0x512C58 <= address < 0x51A99C):
                events.append(('store', address, width, value & 0xFFFFFFFF))

        def call(uc, address, width, user_data):
            nonlocal allocations
            if address == MALLOC:
                allocations += 1
                size = read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
                result = 0 if allocations == fail_at else 0x700000 + allocations * 0x4000
                events.append(('malloc', size, result))
                uc.reg_write(UC_X86_REG_EAX, result)
            elif address in INSTALLER_RETURNS:
                assert uc.mem_read(address, 1) == b'\xc3'
                uc.reg_write(UC_X86_REG_EAX, 0x87654321 if fail_at else 0)
            else:
                events.append(('call', (EARLY_STARTUP | INSTALLERS)[address]))

        engine.hook_add(UC_HOOK_MEM_WRITE, write)
        early_calls = EARLY_STARTUP if startup else ()
        for address in (*INSTALLERS, *INSTALLER_RETURNS, MALLOC, *early_calls):
            engine.hook_add(UC_HOOK_CODE, call, begin=address, end=address)
        entry = STARTUP if startup else (SELECT if code is None else CANDIDATE)
        assert not execute(engine, entry, arguments)
        return dict(final=dict(returned=engine.reg_read(UC_X86_REG_EAX),
                               flags=[read_word(engine, address) for address in FLAGS],
                               counts=[read_word(engine, address) for address in COUNTS],
                               buffers=[read_word(engine, address) for address in BUFFERS],
                               table=[read_word(engine, address) for address in range(DISPATCH_START, DISPATCH_END, 4)]),
                    accesses=events)

    def compare(self, bodies):
        cases = [(False, args) for args in product((0, 1, -1, 2, -0x80000000, 0x7FFFFFFF), (0, 1), (0, 1), (0, 1, 6))]
        cases.extend((True, (0, *args)) for args in product((0, 1), (0, 1), (0, 1, 6)))
        results = []
        for startup, (backend, allocated_a, allocated_b, fail_at) in cases:
            args = backend, allocated_a, allocated_b, fail_at, startup
            original = self.observe(None, *args)
            installs = startup or backend == 0
            assert original['final']['returned'] == (1 if installs else 2)
            names = [name for name in (INSTALLERS[SURFACE], INSTALLERS[SPRITE])]
            calls = [event[1] for event in original['accesses'] if event[0] == 'call' and event[1] in names]
            assert calls == (names if installs else [])
            variants = {role: self.observe(code, *args) for role, code in bodies.items()}
            call_site = 'memory-startup' if startup else 'direct'
            label = f'{call_site}:{backend}:workspace={allocated_a},{allocated_b}:allocation-failure={fail_at}'
            result = row(label, original, variants)
            if installs:
                swapped = result['comparisons']['swapped']
                assert swapped['final_equal'] and not swapped['ordered_writes_equal']
            results.append(result)
        return results
