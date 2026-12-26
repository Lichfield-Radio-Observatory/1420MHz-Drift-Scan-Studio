"""Writes pow5_128.inc: the 128-bit truncated powers of five 5^q, q = -342 .. 308, used by the Eisel-Lemire
conversion in ezra_engines.asm (the same table as the fast_float library; script after its table_generation.py)."""
import os


def entries():
    out = []
    for q in range(-342, 0):
        p5 = 5 ** -q
        z = 0
        while (1 << z) < p5:
            z += 1
        if q >= -27:
            b = z + 127
            c = 2 ** b // p5 + 1
        else:
            b = 2 * z + 2 * 64
            c = 2 ** b // p5 + 1
            while c >= (1 << 128):
                c //= 2
        out.append((q, c))
    for q in range(0, 308 + 1):
        p5 = 5 ** q
        while p5 < (1 << 127):
            p5 *= 2
        while p5 >= (1 << 128):
            p5 //= 2
        out.append((q, p5))
    return out


if __name__ == '__main__':
    lines = ['; 128-bit truncated powers of five 5^q for q = -342 .. 308 (high qword, low qword) - made by make_pow5_table.py']
    for q, c in entries():
        lines.append('          dq 0x%016x, 0x%016x   ; 5^%d' % (c >> 64, c & ((1 << 64) - 1), q))
    open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'pow5_128.inc'), 'w').write('\n'.join(lines) + '\n')
    print(len(lines) - 1, 'entries')
