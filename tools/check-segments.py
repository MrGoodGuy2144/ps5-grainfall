#!/usr/bin/env python3
"""Fail if a PT_LOAD segment's file offset and address disagree modulo its alignment.
The PS5 loader refuses such an eboot ("segment #N of eboot.bin is not page aligned")."""
import struct, sys
d = open(sys.argv[1], 'rb').read()
phoff, = struct.unpack_from('<Q', d, 0x20)
phentsize, phnum = struct.unpack_from('<HH', d, 0x36)
bad = 0
for i in range(phnum):
    p_type, _, off, vaddr, _, filesz, _, align = struct.unpack_from('<IIQQQQQQ', d, phoff + i * phentsize)
    if p_type == 1 and align > 1 and off % align != vaddr % align:
        print(f'segment #{i}: offset {off:#x} vs address {vaddr:#x} (align {align:#x})', file=sys.stderr)
        bad = 1
sys.exit(bad)
