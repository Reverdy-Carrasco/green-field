#!/usr/bin/env python3
"""Scan global des CALL abs32 et LDP32 dans l'image.

Trouve :
- Tous les CALL abs32 (prefix 0x00de) et leurs cibles
- Pour chaque cible-fonction d'intérêt, la liste de ses callers
- Toutes les LDP32 (prefix 0xd8/d9/da/db) qui chargent dans une plage VMA cible
  (pour trouver quelles fonctions touchent s_state audio_clipboard, loop_in etc.)
"""
import struct, sys, hashlib
from reco import parse_blocks, build_image, read_at

TARGETS = {
    0x8f00ac78: "audio_clipboard::drop top-level",
    0x8f00aaf0: "audio_clipboard::lift top-level",
    0x8f00c00c: "do_lift wrapper assert-path",
    0x8f00c1a8: "do_drop wrapper assert-path",
    0x8f021038: "do_drop (VRAI)",
    0x8f0209f0: "do_lift (VRAI)",
    0x8d4ede64: "Clips::slite_lift",
    0x8d4edef8: "Clips::slite_drop",
    0x8d4edf60: "Clips::slite_commit",
}

# VMA ranges d'intérêt pour LDP32
LDP32_ZONES = {
    (0x84bdd800, 0x84bdd900): "clipboard globals (file handle, loop_in?)",
    (0x848ce500, 0x848ce600): "s_state audio_clipboard",
    (0x8401ebe0, 0x8401ebf0): "s_slite_status / s_clips_instance",
    (0x08023200, 0x08023300): "L1 struct Clips::slite_lift",
    (0x848c5000, 0x848cf000): "strings audio_clipboard",
}


def main():
    src = sys.argv[1]
    D = open(src, 'rb').read()
    chunks = build_image(D)

    # 1. Scan all CALL abs32 (prefix 0x00de)
    callers = {tgt: [] for tgt in TARGETS}
    ldp32_hits = {z: [] for z in LDP32_ZONES}

    total_calls = 0
    for base, data in chunks:
        o = 0
        n = len(data)
        while o + 8 <= n:
            w0 = struct.unpack_from('<H', data, o)[0]
            if w0 == 0xde00:
                w1, w2 = struct.unpack_from('<HH', data, o+2)
                tgt = (w1 << 16) | w2
                total_calls += 1
                if tgt in callers:
                    callers[tgt].append(base + o)
                o += 8
                continue
            if (w0 & 0xfc00) == 0xd800:  # LDP32 Rx/Px
                w1, w2 = struct.unpack_from('<HH', data, o+2)
                v = (w1 << 16) | w2
                for (lo, hi), name in LDP32_ZONES.items():
                    if lo <= v < hi:
                        ldp32_hits[(lo, hi)].append((base + o, v, w0 >> 8))
                        break
                o += 8
                continue
            # 32-bit
            if (w0 & 0xc000) == 0xc000 and (w0 & 0xff00) != 0xf800:
                o += 4
                continue
            o += 2

    print(f"# {total_calls} CALL abs32 trouvés dans l'image")
    print("\n## Callers par fonction cible\n")
    for tgt in sorted(TARGETS):
        cs = callers[tgt]
        print(f"- 0x{tgt:08x} {TARGETS[tgt]} : {len(cs)} caller(s)")
        for c in cs[:10]:
            print(f"    appelé depuis 0x{c:08x}")
        if len(cs) > 10:
            print(f"    ... (+{len(cs)-10})")

    print("\n## LDP32 par zone VMA d'intérêt\n")
    for (lo, hi), name in LDP32_ZONES.items():
        hits = ldp32_hits[(lo, hi)]
        print(f"- [0x{lo:x}..0x{hi:x}] {name} : {len(hits)} load(s)")
        # Grouper par VMA chargée
        from collections import Counter
        cnt = Counter(v for _, v, _ in hits)
        for v, c in sorted(cnt.items())[:30]:
            print(f"    0x{v:08x} chargé {c}×")

if __name__ == '__main__':
    main()
