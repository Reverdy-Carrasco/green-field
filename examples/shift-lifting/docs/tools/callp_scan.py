#!/usr/bin/env python3
"""Scan des CALLp 24-bit (prefix 0xe300) ciblant do_drop/do_lift/autres cibles."""
import struct, sys
from reco import build_image, read_at

TARGETS = {
    0x8f021038: "do_drop (VRAI)",
    0x8f0209f0: "do_lift (VRAI)",
    0x8f00c1a8: "do_drop wrapper asserts",
    0x8f00c00c: "do_lift wrapper asserts",
    0x8f00a4cc: "big func A (drop top-level cand.)",
    0x8f00b7b0: "big func B (lift top-level cand.)",
}

def main():
    src = sys.argv[1]
    D = open(src, 'rb').read()
    chunks = build_image(D)

    hits = {t: [] for t in TARGETS}
    total_callp = 0

    for base, data in chunks:
        o = 0
        n = len(data)
        while o + 4 <= n:
            w0 = struct.unpack_from('<H', data, o)[0]
            if (w0 & 0xff00) == 0xe300 and o + 4 <= n:
                w1 = struct.unpack_from('<H', data, o+2)[0]
                imm = ((w0 & 0xff) << 16) | w1
                if imm & 0x800000:
                    imm -= 0x1000000
                pc = base + o
                tgt = pc + 2 * imm
                total_callp += 1
                if tgt in TARGETS:
                    hits[tgt].append(pc)
                o += 4
                continue
            # 64-bit instrs (prefix 0xd000) that could contain false e300 matches
            if (w0 & 0xd000) == 0xd000 and (w0 & 0xff00) != 0xf800 and o + 8 <= n:
                o += 8
                continue
            # other 32-bit
            if (w0 & 0xc000) == 0xc000 and (w0 & 0xff00) != 0xf800 and o + 4 <= n:
                o += 4
                continue
            o += 2

    print(f"# {total_callp} CALLp 24-bit scannés")
    for tgt in sorted(TARGETS):
        cs = hits[tgt]
        print(f"\n## 0x{tgt:08x} {TARGETS[tgt]} : {len(cs)} caller(s) pcrel")
        for c in cs[:20]:
            print(f"   appelé depuis 0x{c:08x}")

if __name__ == '__main__':
    main()
