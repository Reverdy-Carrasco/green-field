#!/usr/bin/env python3
"""Désasm ciblé autour de sites précis."""
import sys
from reco import build_image, read_at, disasm_vma

def main():
    src = sys.argv[1]
    D = open(src, 'rb').read()
    chunks = build_image(D)

    sites = [
        ("CALLp do_drop depuis drop top-level", 0x8f00a960, 128),
        ("CALLp do_lift depuis lift top-level (contexte)", 0x8f00a670, 96),
        ("entrée fonction orchestrateur",     0x8f00a4cc, 96),
        ("sortie CALL slite_commit",          0x8f00abf0, 64),
        ("faux candidat 0x8f00ac78 (interne)", 0x8f00ac78, 96),
        ("do_drop VRAI prologue",             0x8f021038, 96),
        ("do_drop VRAI milieu + log",         0x8f021076, 120),
    ]
    for name, vma, sz in sites:
        print(f"\n### {name} @ 0x{vma:08x} ({sz} o)")
        try:
            for pc, raw, t in disasm_vma(chunks, vma, sz):
                print(f"  {pc:08x}  {raw:<23}  {t}")
        except Exception as e:
            print(f"  ERREUR : {e}")

if __name__ == '__main__':
    main()
