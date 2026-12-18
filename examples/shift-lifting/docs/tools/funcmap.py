#!/usr/bin/env python3
"""Scan des prologues LINK dans une plage VMA — identifie les entry points de
fonction + la taille probable (jusqu'au prochain LINK ou RTS trailing).

Pour chaque fonction trouvée, liste :
- VMA + taille (jusqu'au prochain prologue)
- Nombre de CALLp 24-bit sortants (candidats sous-appels)
- Nombre de CALL abs32 sortants + leurs cibles
- Nombre de LDP32 sortants
- Instruction UNLINK + RTS détectée (fin propre)
"""
import struct, sys
from reco import parse_blocks, build_image, read_at


def scan_range(chunks, lo, hi):
    """Trouve tous les prologues LINK dans [lo, hi). Un prologue LINK = bytes
    [imm_lo 0xE8 imm_hi 0x00] avec imm_lo != 0x01 (qui serait UNLINK)."""
    data = read_at(chunks, lo, hi - lo)
    links = []
    o = 0
    while o + 4 <= len(data):
        if data[o+1] == 0xE8 and data[o+3] == 0x00 and data[o] != 0x01:
            links.append(lo + o)
        # On avance byte-par-byte, faux positifs filtrés en post
        o += 2
    return links


def func_info(chunks, vma, end):
    """Analyse une fonction [vma, end) : CALLs, LDP32, UNLINK+RTS."""
    data = read_at(chunks, vma, end - vma)
    calls_abs = []
    callp_24 = 0
    ldp32 = []
    has_unlink_rts = False
    rts_at = None
    o = 0
    n = len(data)
    while o + 2 <= n:
        w0 = struct.unpack_from('<H', data, o)[0]
        if w0 == 0x0010:  # RTS
            rts_at = vma + o
            if o >= 4 and struct.unpack_from('<H', data, o-4)[0] == 0xe801:
                has_unlink_rts = True
            o += 2
            continue
        if w0 == 0xde00 and o + 8 <= n:
            w1, w2 = struct.unpack_from('<HH', data, o+2)
            tgt = (w1 << 16) | w2
            calls_abs.append((vma + o, tgt))
            o += 8
            continue
        if (w0 & 0xfc00) == 0xd800 and o + 8 <= n:
            w1, w2 = struct.unpack_from('<HH', data, o+2)
            v = (w1 << 16) | w2
            ldp32.append((vma + o, v, w0 >> 8))
            o += 8
            continue
        # CALLp 24-bit : prefix 0xe300
        if (w0 & 0xff00) == 0xe300 and o + 4 <= n:
            callp_24 += 1
            o += 4
            continue
        # 32-bit catch-all
        if (w0 & 0xc000) == 0xc000 and (w0 & 0xff00) != 0xf800 and o + 4 <= n:
            o += 4
            continue
        o += 2
    return dict(calls_abs=calls_abs, callp_24=callp_24, ldp32=ldp32,
                has_unlink_rts=has_unlink_rts, rts_at=rts_at)


def main():
    src = sys.argv[1]
    D = open(src, 'rb').read()
    chunks = build_image(D)

    lo = int(sys.argv[2], 16) if len(sys.argv) > 2 else 0x8f00a000
    hi = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0x8f00d000

    links_raw = scan_range(chunks, lo, hi)
    # Déduplique faux positifs : un prologue LINK vrai est soit à offset 0 d'une fonction,
    # soit précédé immédiatement par RTS ou UNLINK d'une fonction précédente.
    # On va simplement lister TOUS les LINK candidats puis filtrer ceux qui suivent un RTS.
    data = read_at(chunks, lo, hi - lo)

    # 1ère passe : collect LINK candidates. True entry = LINK at [prev was RTS / UNLINK+RTS / aligned start].
    links = []
    for v in links_raw:
        o = v - lo
        if o == 0:
            links.append(v); continue
        prev2 = struct.unpack_from('<H', data, o-2)[0]
        if prev2 == 0x0010:  # RTS juste avant
            links.append(v); continue
        # Parfois il y a NOP alignment après RTS
        if o >= 4:
            prev4 = struct.unpack_from('<H', data, o-4)[0]
            if prev4 == 0x0010 and prev2 == 0x0000:
                links.append(v); continue
    # Dédoublonne et trie
    links = sorted(set(links))

    print(f"# {len(links)} fonction(s) détectée(s) dans [0x{lo:x}..0x{hi:x})\n")
    for i, v in enumerate(links):
        end = links[i+1] if i+1 < len(links) else hi
        size = end - v
        info = func_info(chunks, v, end)
        callabs_str = ""
        if info['calls_abs']:
            tgts = sorted(set(tgt for _, tgt in info['calls_abs']))
            callabs_str = " calls:" + ",".join(f"0x{t:x}" for t in tgts[:4])
            if len(tgts) > 4:
                callabs_str += f"+{len(tgts)-4}"
        uinfo = "u+rts" if info['has_unlink_rts'] else ("rts" if info['rts_at'] else "?")
        print(f"  0x{v:08x}  size={size:4d}  {uinfo:5s}  "
              f"callp={info['callp_24']:2d}  callabs={len(info['calls_abs']):2d}  "
              f"ldp32={len(info['ldp32']):3d}{callabs_str}")

if __name__ == '__main__':
    main()
