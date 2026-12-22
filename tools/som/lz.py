"""lz.py: the game's compression (unpacker at C1:4C30).

A block starts with a control byte and a third byte 0, then its unpacked
size, high byte first. Then items: a byte below $80 is a run of that many
plus one literal bytes; one from $80 on is a copy. In a copy the low bits
the control byte's mask leaves are the high bits of the distance, the bits
above them, less the top one, the length less 3, and the next byte the
distance's low 8 bits less 1.
"""
MASKS = (0x1F, 0x0F, 0x07, 0x03, 0x01, 0x00)


def unpack(d, o, end=False):
    mask, size = MASKS[d[o]], d[o + 2] << 8 | d[o + 3]
    shift = mask.bit_length()
    out, o = bytearray(), o + 4
    while len(out) < size:
        c = d[o]; o += 1
        if c < 0x80:
            out += d[o:o + c + 1]; o += c + 1
        else:
            n, back = ((c & 0x7F) >> shift) + 3, ((c & mask) << 8 | d[o]) + 1; o += 1
            for _ in range(n):
                out.append(out[-back])
    assert len(out) == size, (len(out), size)
    return (bytes(out), o) if end else bytes(out)


def pack(raw, control=1):
    """The packer the game's makers used: at each place the longest copy, the
    nearest of equals, three bytes at least."""
    mask = MASKS[control]
    shift = mask.bit_length()
    most, far = (0x7F >> shift) + 3, (mask + 1) << 8
    out, lit, seen, i = bytearray([control, 0, len(raw) >> 8, len(raw) & 255]), bytearray(), {}, 0

    def flush():
        for k in range(0, len(lit), 128):
            out.append(len(lit[k:k + 128]) - 1)
            out.extend(lit[k:k + 128])
        lit.clear()

    def learn(a, b):
        for k in range(a, b):
            seen.setdefault(raw[k:k + 3], []).append(k)
    while i < len(raw):
        n, at = 0, 0
        for s in reversed(seen.get(raw[i:i + 3], ())):
            if i - s > far:
                break
            k = 3
            while k < most and i + k < len(raw) and raw[s + k] == raw[i + k]:
                k += 1
            if k > n:
                n, at = k, s
                if n == most:
                    break
        if n >= 3 and i + 3 <= len(raw):
            flush()
            out += bytes((0x80 | (n - 3) << shift | (i - at - 1) >> 8, (i - at - 1) & 255))
        else:
            n = 1
            lit.append(raw[i])
        learn(i, i + n)
        i += n
    flush()
    return bytes(out)
