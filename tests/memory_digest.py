"""SHA-256 of an entire stopped emulator memory range, in address order."""
import hashlib


def memory_digest(engine, address, size):
    # The Unicorn Python binding allocates a buffer, then copies it into a
    # bytearray. Bound both allocations and feed that bytearray directly to
    # SHA-256. Keep one digest per original range, including untouched bytes.
    if size < 0:
        raise ValueError('Negative memory range')
    checksum = hashlib.sha256()
    while size:
        count = min(size, 128 * 1024)
        block = engine.mem_read(address, count)
        if len(block) != count:
            raise ValueError(f'Short emulator read at {address:#x}')
        checksum.update(block)
        address += count
        size -= count
    return checksum.hexdigest()
