"""Compare the distinct race-teardown group cleanup with Windows."""

from menu_groups import contract as groups
from table_init.contract import BASE, CANDIDATE, OriginalImage, row

ALT, TEARDOWN, CALL = 0x401950, 0x420870, 0x420942
CALLS = {'_free': groups.FREE}
DATA = groups.GROUP_DATA


class CleanupOracle(groups.GroupOracle):
    def __init__(self, root):
        # Reuse the unchanged group-state fixture, but authenticate this entry
        # and its distinct real caller independently.
        groups.CLEAR = ALT
        groups.ARG_COUNTS[ALT] = 0
        OriginalImage.__init__(
            self, root, ALT, 243,
            'f497d4ad1e65df881d3854735723307335084360a10d879d1e5d0822c12a8d2d',
            TEARDOWN, CALL, 273,
            '8cc1bf07ce5a3b3fb2b986174694a0f8bdc0205a9ff2bd9cb69900b32e76118b')
        self.function = ALT
        for address in (groups.GROUPS, groups.INDEX, groups.CATALOG, groups.PLC, groups.MSH):
            assert self.image[address - BASE:address - BASE + 4] == bytes(4)

    def compare(self, variants):
        modes = ('normal', 'two-old', 'zero-count', 'negative-count', 'no-table',
                 'empty-group', 'null-group', 'null-items', 'no-fields',
                 'switch-table', 'switch-item', 'shorten')
        return [row(mode, self.observe(None, mode, False),
                    {name: self.observe(code, mode, False) for name, code in variants.items()})
                for mode in modes]
