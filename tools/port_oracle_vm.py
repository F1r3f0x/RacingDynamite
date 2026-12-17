"""Reusable dirty-page Unicorn VM and exact region SHA-256 tracker for behavioral oracles."""
import hashlib

from unicorn import (
    UC_ARCH_X86,
    UC_HOOK_CODE,
    UC_HOOK_MEM_INVALID,
    UC_HOOK_MEM_READ,
    UC_HOOK_MEM_WRITE,
    UC_MODE_32,
    UC_PROT_ALL,
    UC_PROT_READ,
    Uc,
)

PAGE_SIZE = 4096


class OracleRegionHasher:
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
        self.clean_hexdigest = hashlib.sha256(self._initial).hexdigest()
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
        if not self._dirty_pages:
            return self.clean_hexdigest
        checksum = hashlib.sha256()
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


class CachedOracleVM:
    """Single Unicorn x86-32 VM reused across ordinary cases via dirty-page restoration."""

    def __init__(self, regions, *, readonly_pages=(), read_hook_ranges=(),
                 code_hook_addrs=(), digest_filter=None):
        self.uc = Uc(UC_ARCH_X86, UC_MODE_32)
        self._clean_pages = {}
        self._readonly_pages = set()
        self._dirty_pages = set()
        self._hashers = []
        self.on_mem = None
        self.on_code = None
        self.on_invalid = None

        region_buffers = []
        for addr, initial, perms in regions:
            aligned_addr = addr & ~(PAGE_SIZE - 1)
            offset = addr - aligned_addr
            padded_len = ((offset + len(initial) + PAGE_SIZE - 1) // PAGE_SIZE) * PAGE_SIZE
            self.uc.mem_map(aligned_addr, padded_len, perms)
            buf = bytearray(padded_len)
            buf[offset:offset + len(initial)] = initial
            raw_buf = bytes(buf)
            self.uc.mem_write(aligned_addr, raw_buf)
            for page_off in range(0, padded_len, PAGE_SIZE):
                self._clean_pages[aligned_addr + page_off] = raw_buf[page_off:page_off + PAGE_SIZE]
            region_buffers.append((aligned_addr, padded_len, raw_buf))

        for page in readonly_pages:
            aligned = page & ~(PAGE_SIZE - 1)
            self.uc.mem_protect(aligned, PAGE_SIZE, UC_PROT_READ)
            self._readonly_pages.add(aligned)

        self._clean_context = self.uc.context_save()
        self.tracked_regions = []
        self.region_by_base = {}
        if digest_filter is not None:
            for low, high, perms in self.uc.mem_regions():
                if digest_filter(low, high):
                    size = high - low + 1
                    slice_bytes = self._slice_initial(region_buffers, low, size)
                    hasher = self.add_hasher(low, slice_bytes)
                    self.tracked_regions.append((low, high, perms, hasher))

        self.uc.hook_add(UC_HOOK_MEM_WRITE, self._handle_write)
        for begin, end in read_hook_ranges:
            self.uc.hook_add(UC_HOOK_MEM_READ, self._handle_read, begin=begin, end=end)
        self.uc.hook_add(UC_HOOK_MEM_INVALID, self._handle_invalid)
        for item in code_hook_addrs:
            begin, end = item if isinstance(item, tuple) else (item, item)
            self.uc.hook_add(UC_HOOK_CODE, self._handle_code, begin=begin, end=end)

    @staticmethod
    def _slice_initial(region_buffers, low, size):
        for base, length, buf in region_buffers:
            if base <= low and low + size <= base + length:
                off = low - base
                return buf[off:off + size]
        raise ValueError(f'Region slice {low:#x}..{low + size:#x} outside mapped regions')

    def add_hasher(self, addr, initial_bytes):
        hasher = OracleRegionHasher(addr, initial_bytes)
        self._hashers.append(hasher)
        self.region_by_base[addr] = hasher
        return hasher

    def _mark_dirty(self, address, width):
        if width <= 0:
            return
        first = address & ~(PAGE_SIZE - 1)
        last = (address + width - 1) & ~(PAGE_SIZE - 1)
        for page in range(first, last + 1, PAGE_SIZE):
            if page in self._clean_pages:
                self._dirty_pages.add(page)
        for hasher in self._hashers:
            hasher.mark_dirty(address, width)

    def _handle_read(self, uc, kind, address, size, value, _user):
        fn = self.on_mem
        if fn is not None:
            fn(uc, kind, address, size, value, 'r')

    def _handle_write(self, uc, kind, address, size, value, _user):
        self._mark_dirty(address, size)
        fn = self.on_mem
        if fn is not None:
            fn(uc, kind, address, size, value, 'w')

    def _handle_code(self, uc, address, size, _user):
        fn = self.on_code
        if fn is not None:
            fn(uc, address, size, None)

    def _handle_invalid(self, uc, kind, address, size, value, _user):
        fn = self.on_invalid
        return fn(uc, kind, address, size, value, None) if fn is not None else False

    def is_writable_span(self, addr, size):
        if size <= 0:
            return True
        first = addr & ~(PAGE_SIZE - 1)
        last = (addr + size - 1) & ~(PAGE_SIZE - 1)
        for page in range(first, last + 1, PAGE_SIZE):
            if page not in self._clean_pages or page in self._readonly_pages:
                return False
        return True

    def write(self, address, data):
        self.uc.mem_write(address, data)
        self._mark_dirty(address, len(data))

    def reset(self):
        for page in self._dirty_pages:
            self.uc.mem_write(page, self._clean_pages[page])
        self._dirty_pages.clear()
        for hasher in self._hashers:
            hasher.reset()
        self.uc.context_restore(self._clean_context)

    def memory_tuples(self):
        return [(low, high, perms, h.hexdigest(self.uc)) for low, high, perms, h in self.tracked_regions]

    def region_digest(self, base):
        return self.region_by_base[base].hexdigest(self.uc)
