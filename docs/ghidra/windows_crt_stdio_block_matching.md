# Static CRT streams and flush counter

The pinned LIBC member that defines `__iob` also defines `__cflush`
at section offset 640. The original executable places the 20 static
32-byte FILE records at VA 0x4BB170. The next DWORD at VA 0x4BB3F0
starts at zero. The file-opening, temporary-buffer and buffer-allocation
paths increment that counter. In the previous production link the
counter was 1,016 bytes from the start of the stream table.

The only HIGHLOW relocations in these 644 initialized bytes are at
offsets 0 and 8. Both stdin fields point to the same 4,096-byte
zero-filled buffer at VA 0x64AF70. Stdout and stderr use descriptors
1 and 2, and each has the output flag. The other 17 records start
cleared. The link checks both pointer targets, the entire initialized
span, and the counter's address relative to the first record.
