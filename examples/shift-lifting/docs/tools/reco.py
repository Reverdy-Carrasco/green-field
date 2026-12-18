#!/usr/bin/env python3
"""Reco do_drop + audio_clipboard::drop — session 2026-12-18.

Parse os.ldr, reconstruit l'image mémoire par VMA, extrait les octets des deux
fonctions et désassemble en ciblant :
- prologue LINK (signature R0/R1/...)
- CALL abs32 (prefix 0xde00) -> target
- LDP32 Rx/Px (prefix 0xD8/D9/DA/DB) -> VMA chargée (strings, globals)
- UNLINK + RTS (fin de fonction)

Ne produit aucun binaire patché.
"""
import struct, sys, hashlib

STOCK_SHA = "d134eb1ac7ad88e8370d988329cd5d7419f016005b1d269034f9cf7166fad0ec"
STOCK_SIZE = 2079016
SIG = 0xAD
FILL_BIT = 0x100
FINAL_BIT = 0x8000

def parse_blocks(D):
    out = []; off = 0
    while off + 16 <= len(D):
        code, addr, cnt, arg = struct.unpack_from('<IIII', D, off)
        if code >> 24 != SIG:
            raise ValueError(f"signature invalide @0x{off:x}")
        fill = bool(code & FILL_BIT)
        out.append(dict(hdr=off, code=code, addr=addr, cnt=cnt, arg=arg,
                        fill=fill, data=off+16, payload=0 if fill else cnt))
        off += 16 + (0 if fill else cnt)
        if code & FINAL_BIT: break
    return out, off

def build_image(D):
    """Dict {vma_start: (bytes, length)} pour chaque bloc DATA."""
    blocks, _ = parse_blocks(D)
    chunks = []
    for b in blocks:
        if b['cnt'] == 0 or b['fill']: continue
        chunks.append((b['addr'], D[b['data']:b['data']+b['cnt']]))
    return chunks

def read_at(chunks, vma, n):
    """Lit n octets consécutifs à partir de vma (traverse chunks si besoin)."""
    out = bytearray()
    want = vma
    remaining = n
    while remaining > 0:
        found = False
        for base, data in chunks:
            if base <= want < base + len(data):
                off = want - base
                take = min(remaining, len(data) - off)
                out += data[off:off+take]
                want += take
                remaining -= take
                found = True
                break
        if not found:
            raise ValueError(f"VMA 0x{want:x} introuvable dans image (voulait {remaining} octets)")
    return bytes(out)

# --- disassembler minimal (Blackfin+) ---
D_REG = ['R%d' % i for i in range(8)]
P_REG = ['P0','P1','P2','P3','P4','P5','SP','FP']

def classify(data, off):
    """Retourne (nbytes, texte) pour l'instr à data[off:]."""
    if off + 2 > len(data):
        return 0, "<eof>"
    w0 = struct.unpack_from('<H', data, off)[0]

    # 64-bit (LDP32, CALL abs32) : prefix 0xd800/0xd900/0xda00/0xdb00/0xde00
    if off + 8 <= len(data) and (w0 & 0xd000) == 0xd000 and (w0 & 0xff00) != 0xf800:
        w1, w2, w3 = struct.unpack_from('<HHH', data, off+2)
        v = (w1 << 16) | w2
        if w0 == 0xde00:
            return 8, f"CALL 0x{v:08x}"
        if (w0 & 0xff00) == 0xd800:
            grp, reg = 0, w0 & 7  # Rx
            return 8, f"{D_REG[reg]} = 0x{v:08x}"
        if (w0 & 0xff00) == 0xd900:
            reg = w0 & 7
            return 8, f"{D_REG[reg]} = 0x{v:08x}"
        if (w0 & 0xff00) == 0xda00:
            reg = w0 & 7
            return 8, f"{P_REG[reg]} = 0x{v:08x}"
        if (w0 & 0xff00) == 0xdb00:
            reg = w0 & 7
            return 8, f"{P_REG[reg]} = 0x{v:08x}"
        return 8, f"?64 {w0:04x} {w1:04x} {w2:04x} {w3:04x}"

    # 32-bit (prefix 0xc000..0xf000 sauf 0xf800)
    if off + 4 <= len(data) and (w0 & 0xc000) == 0xc000 and (w0 & 0xff00) != 0xf800:
        w1 = struct.unpack_from('<H', data, off+2)[0]
        # LINK / UNLINK : 0xe800 / 0xe801
        if (w0 & 0xfffe) == 0xe800:
            if w0 & 1:
                return 4, "UNLINK"
            return 4, f"LINK 0x{w1*4:x}"
        # CALL pcrel 24-bit : prefix 0xe300..
        if (w0 & 0xff00) == 0xe300:
            # target 24-bit sign-extended
            imm = ((w0 & 0xff) << 16) | w1
            if imm & 0x800000:
                imm -= 0x1000000
            tgt = (off + imm * 2) & 0xffffffff
            return 4, f"CALLp 24b imm2={imm:+x}"
        # JUMP.L 24-bit : prefix 0xe200..
        if (w0 & 0xff00) == 0xe200:
            imm = ((w0 & 0xff) << 16) | w1
            if imm & 0x800000:
                imm -= 0x1000000
            return 4, f"JUMP.L imm2={imm:+x}"
        # Load/store [P + off]
        if (w0 & 0xfc00) == 0xe400:
            W, Z, sz, ptr, reg = (w0 >> 9) & 1, (w0 >> 8) & 1, (w0 >> 6) & 3, (w0 >> 3) & 7, w0 & 7
            soff = w1 - 0x10000 if w1 & 0x8000 else w1
            if sz == 0:
                r = P_REG[reg] if Z else D_REG[reg]
                mem = f"[{P_REG[ptr]} + {soff*4:#x}]"
                return 4, (f"{mem} = {r}" if W else f"{r} = {mem}")
        # LDIMMhalf : prefix 0xe100
        if (w0 & 0xff00) == 0xe100:
            Z, H, S, grp, reg = (w0 >> 7) & 1, (w0 >> 6) & 1, (w0 >> 5) & 1, (w0 >> 3) & 3, w0 & 7
            if grp <= 1:
                r = (D_REG if grp == 0 else P_REG)[reg]
                if H: return 4, f"{r}.H = 0x{w1:x}"
                if S: return 4, f"{r} = {(w1 if w1 < 0x8000 else w1 - 0x10000):#x} (X)"
                if Z: return 4, f"{r} = 0x{w1:x} (Z)"
                return 4, f"{r}.L = 0x{w1:x}"
        return 4, f"?32 {w0:04x} {w1:04x}"

    # 16-bit
    if w0 == 0x0000: return 2, "NOP"
    if w0 == 0x0010: return 2, "RTS"
    if w0 == 0x0014: return 2, "RTI"
    if w0 == 0x0040: return 2, "JUMP (P0)"
    if (w0 & 0xfff8) == 0x0050:
        return 2, f"JUMP ({P_REG[w0 & 7]})"
    if (w0 & 0xfff8) == 0x0060:
        return 2, f"CALL ({P_REG[w0 & 7]})"
    # push/pop multiple : 0x04xx..0x05xx
    if (w0 & 0xfe00) == 0x0400:
        d, p, W = (w0 >> 8) & 1, (w0 >> 7) & 1, (w0 >> 6) & 1
        dr, pr = (w0 >> 3) & 7, w0 & 7
        parts = []
        if d: parts.append(f'R7:{dr}')
        if p: parts.append(f'P5:{pr}')
        r = '(' + ', '.join(parts) + ')'
        return 2, (f"[--SP] = {r}" if W else f"{r} = [SP++]")
    # REGMV : 0x3000
    if (w0 & 0xf000) == 0x3000:
        gd, gs, dst, src = (w0 >> 9) & 7, (w0 >> 6) & 7, (w0 >> 3) & 7, w0 & 7
        if gd <= 1 and gs <= 1:
            a = (D_REG if gd == 0 else P_REG)[dst]
            b = (D_REG if gs == 0 else P_REG)[src]
            return 2, f"{a} = {b}"
    # JUMP.S short : 0x2000
    if (w0 & 0xf000) == 0x2000:
        imm = w0 & 0xfff
        if imm & 0x800: imm -= 0x1000
        return 2, f"JUMP.S imm2={imm:+x}"
    # IF CC JUMP : 0x1000
    if (w0 & 0xf000) == 0x1000:
        T = (w0 >> 11) & 1
        imm = w0 & 0x3ff
        if imm & 0x200: imm -= 0x400
        return 2, f"IF {'' if T else '!'}CC JUMP imm2={imm:+x}"
    # [Pn + offset*4] = Rx  et autres — large famille 0xa000
    if (w0 & 0xe000) == 0xa000:
        W, op, off4, ptr, reg = (w0 >> 12) & 1, (w0 >> 10) & 3, (w0 >> 6) & 15, (w0 >> 3) & 7, w0 & 7
        if op == 0:
            mem = f"[{P_REG[ptr]} + {off4*4:#x}]"
            return 2, (f"{mem} = {D_REG[reg]}" if W else f"{D_REG[reg]} = {mem}")
        if op == 3:
            mem = f"[{P_REG[ptr]} + {off4*4:#x}]"
            return 2, (f"{mem} = {P_REG[reg]}" if W else f"{P_REG[reg]} = {mem}")
    # Load/Store Pn-indexed small : 0x9000
    if (w0 & 0xf000) == 0x9000:
        sz, W, aop, Z, ptr, reg = (w0 >> 10) & 3, (w0 >> 9) & 1, (w0 >> 7) & 3, (w0 >> 6) & 1, (w0 >> 3) & 7, w0 & 7
        if aop < 3 and sz < 3:
            mem = f"{['','W','B'][sz]}[{P_REG[ptr]}{['++','--',''][aop]}]"
            if sz == 0:
                r = P_REG[reg] if Z else D_REG[reg]
                return 2, (f"{mem} = {r}" if W else f"{r} = {mem}")
            if W: return 2, f"{mem} = {D_REG[reg]}"
            return 2, f"{D_REG[reg]} = {mem}"
    return 2, f"?16 {w0:04x}"


def disasm_vma(chunks, vma, nbytes):
    data = read_at(chunks, vma, nbytes)
    o = 0
    out = []
    while o < nbytes:
        n, t = classify(data, o)
        if n == 0: break
        raw = ' '.join(f"{b:02x}" for b in data[o:o+n])
        out.append((vma + o, raw, t))
        o += n
    return out


def main():
    src = sys.argv[1]
    D = open(src, 'rb').read()
    sha = hashlib.sha256(D).hexdigest()
    print(f"# os.ldr sha256 = {sha}")
    print(f"# size = {len(D)}")
    assert sha == STOCK_SHA, "SHA mismatch"

    chunks = build_image(D)
    print(f"# {len(chunks)} blocs DATA couvrant {sum(len(c[1]) for c in chunks)} octets")

    # Les deux fonctions cibles
    targets = [
        ("audio_clipboard::drop top-level", 0x8f00ac78, 248),
        ("do_drop (vrai, loggue)",           0x8f021038, 336),
        ("do_drop wrapper assert-path",      0x8f00c1a8, 152),  # pour comparaison
    ]
    for name, vma, sz in targets:
        print(f"\n### {name} @ 0x{vma:08x} ({sz} o)")
        try:
            for pc, raw, t in disasm_vma(chunks, vma, sz):
                print(f"  {pc:08x}  {raw:<23}  {t}")
        except Exception as e:
            print(f"  ERREUR : {e}")

if __name__ == '__main__':
    main()
