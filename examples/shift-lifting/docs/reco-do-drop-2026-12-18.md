# Reco `do_drop` + chemin DROP audio_clipboard — 2026-12-18

Base : `os.ldr` stock 1.7.3+0, SHA256 `d134eb1ac7ad88e8370d988329cd5d7419f016005b1d269034f9cf7166fad0ec`, 2 079 016 o.
Objectif : identifier le site d'appel de `do_drop` depuis `audio_clipboard::drop` top-level, pour intercepter le write et ne reposer que les tranches audio des clips (silences intacts).

## 1. Corrections par rapport à la memory initiale

| Memory initiale | Réalité confirmée |
|---|---|
| `audio_clipboard::drop top-level @ 0x8f00ac78 (248 o)` | **FAUX**. 0x8f00ac78 est un basic block interne (prologue `LINK 0x0` récurrent dans la zone, mais pas une entry). |
| `drop top-level @ 0x8f00ac78`, CALL slite_commit @ 0x8f00ac0c | Le CALL slite_commit à 0x8f00ac0c est **à l'intérieur** de la grosse fonction @ 0x8f00a4cc (2564 o), qui est le vrai drop top-level. |
| `audio_clipboard::lift top-level @ 0x8f00aaf0` | Pas une entry non plus. L'entry lift est aussi dans 0x8f00a4cc (do_lift appelé depuis 0x8f00a6a2). |

**Conséquence** : `audio_clipboard::drop` top-level ET `audio_clipboard::lift` top-level sont **la même fonction** @ 0x8f00a4cc, qui dispatche selon un argument d'entrée (R0/R1/R2). C'est un orchestrateur unique lift/drop.

## 2. Architecture confirmée

### 2.a Orchestrateur lift/drop @ `0x8f00a4cc` (≥ 2564 o)

Prologue :
```
8f00a4cc  00 e8 00 00              LINK 0x0
8f00a4d0  60 05                    [--SP] = (R7:4)
8f00a4d2  30 30                    R6 = R0         ; sauve R0 arg
8f00a4d4  01 30                    R0 = R1
8f00a4d6  29 30                    R5 = R1
8f00a4dc  3a 30                    R7 = R2         ; sauve R2 arg
8f00a4de  ff e3 b9 ff              CALLp vers 0x8f00a450 (Clips::instance helper)
```

Signature inférée : `drop_or_lift(R0=?, R1=?, R2=?, R3=?)` — dispatche ensuite selon état interne ou arguments.

### 2.b Site d'appel `do_drop` — `0x8f00a9a4`

Scan global : **1 seul CALLp 24-bit vers 0x8f021038** dans toute l'image. Pas de wrapper intermédiaire pour le drop audio.

Contexte amont (préparation des 4 args) :
```
8f00a98a  f8 a1                    R0 = [FP + 0x1c]      ; arg1
8f00a98c  b9 a1                    R1 = [FP + 0x18]      ; arg2
8f00a98e  00 0c                    CC = R0 == 0 ?        ; early-out check
8f00a990  24 10                    IF !CC JUMP imm2=+24  ; skip si invalide
8f00a992  7b a1                    R3 = [FP + 0x14]      ; arg4 (= framecount)
8f00a994  04 cc 0b 42              ?32 cc04 420b         ; arith (dsp shift)
8f00a998  7a a1                    R2 = [FP + 0x14]      ; arg3 (= start)
8f00a99a  f8 a0                    R0 = [FP + 0xc]       ; re-set R0 (src_ch)
8f00a99c  82 ce 07 c2              ?32 ce82 c207
8f00a9a0  f1 b0                    [SP + 0xc] = R1       ; spill dst_ch sur stack
8f00a9a2  00 00                    NOP
8f00a9a4  00 e3 4a b3              CALLp 24b → do_drop @ 0x8f021038
8f00a9a8  07 30                    R0 = R7
8f00a9aa  82 ce 06 c2              ?32 ce82 c206
8f00a9ae  7a a1                    R2 = [FP + 0x14]
8f00a9b2  ff e3 8d fd              CALLp 24b → RÉCURSION vers 0x8f00a4cc (piste suivante)
8f00a9b8  ab 17                    IF !CC JUMP arrière (fin de boucle)
8f00a9cc  01 e8 00 00              UNLINK
8f00a9d0  10 00                    RTS
```

**Signature `do_drop` confirmée** : `do_drop(R0 = src_ch, R1 = dst_ch, R2 = start, R3 = framecount)`. R1 est aussi spillé en `[SP+0xc]` juste avant le CALL (ABI / preserve).

**Boucle 4 pistes** : récursion via le CALLp @ 0x8f00a9b2 vers l'entry 0x8f00a4cc — chaque invocation traite une piste puis récurse pour la suivante (avec arguments différents). Pas une boucle for classique, mais fonctionnellement équivalent.

### 2.c `do_drop` (vrai, logge) @ `0x8f021038` (336 o)

Prologue :
```
8f021038  00 e8 09 00              LINK 0x24         ; stack frame 36 o
8f02103c  60 05                    [--SP] = (R7:4)
8f021046  fa b0                    [FP + 0xc] = R2   ; spill start
8f02104e  71 b3                    [SP + 0x34] = R1  ; spill dst_ch
```

Déroulement :
- Check assert sur validité (R0 == 0x11802ff4 compare, branche vers handler si fail)
- CALLp vers helper audio @ 0x8f020cf8 (prépare context)
- CALL abs32 `0x8d501008` (~ sprintf path pour log do_drop)
- CALLp vers writer tape (@ 0x8f021c69 environ, non résolu précisément)
- UNLINK + RTS @ 0x8f021162/0x8f021166

**Pas d'effet de bord sur les Clip structs** : les 9 CALL abs32 sortants ciblent uniquement des helpers audio/log/assert (0x8c051478, 0x8c053a20, 0x8c053a50, 0x8d4e63cc, 0x8d500688, 0x8d501008). Aucun touche `s_clips_instance` ou `m_has_clip`. **Confirmé : `do_drop` est du pur audio I/O vers la tape**.

### 2.d Autres fonctions voisines (pour éviter collisions)

22 fonctions détectées dans [0x8f00a000..0x8f00d000), dont :

| VMA | Taille | Rôle probable |
|---|---|---|
| 0x8f00a40c | 68 | helper Clips (→ 0x8d4edfa0) |
| 0x8f00a450 | 124 | wrapper Clips::instance + autre (→ 0x8d4ed944, 0x8d4eda26) |
| 0x8f00a4cc | 2564 | **drop/lift orchestrateur** (cible du hook) |
| 0x8f00aed0 | 176 | helper par-piste (4 similaires jusqu'à 0x8f00b0cc) |
| 0x8f00b7b0 | 1864 | autre grosse fonction (lift-related ?) |
| 0x8f00bef8 | 276 | helper (→ 0x8c053a50 assert) |
| 0x8f00c00c | 868 | zone wrappers do_lift/do_drop asserts (contient 0x8f00c1a8) |
| 0x8f00c494 | 1472 | autre orchestrateur (audio I/O ?) |
| 0x8f00ca54 | 1452 | idem |

## 3. Zone libre payload

- **`0x8491c7d4`** : bloc FILL 4,2 Mo (confirmé reco shift-lifting précédente).
- Pack shift-lifting v18i actuel réserve déjà des octets dans cette zone pour son frame callback.
- Pour v19 on y ajoute ≈ 128-256 octets de payload supplémentaire — très marginal.

## 4. Hash & garde-fous

- Entrée vérifiée : `d134eb1ac7ad88e8370d988329cd5d7419f016005b1d269034f9cf7166fad0ec`.
- Aucun binaire produit cette session (reconnaissance uniquement).
- Scan CALL abs32 global : 23 173 appels catalogués, 1 seul vers do_drop, 1 seul vers do_lift.
- Scan CALLp 24-bit global : 19 957 appels catalogués, cibles do_drop/do_lift identifiées.
- Scan LDP32 global : loads vers s_state (117), slite_status (28), L1 struct (89), strings audio_clipboard (551).
