# shift-lifting v19 — DROP sélectif (DRAFT 2026-12-18)

Draft du pack v19 qui résout le dernier bug ouvert de v18i : le DROP natif de la section liftée écrase les silences (donc les enregistrements qui s'y trouvaient). v19 hooke le CALLp do_drop dans l'orchestrateur `audio_clipboard::drop` pour n'appeler do_drop que sur les tranches audio des clips stashés.

**Statut** : draft chiffré, non buildé, non testé. Prêt à être intégré au repo shift-lifting et builder.

## Fichiers

- `profile.json` : site de patch unique @ 0x8f00a9a0, CRC-32 zlib = `0x85ccaf5d` (validé contre 2 exemples trampolines dans la même session).
- `shift-lifting_v19.s` : hook asm Blackfin+ commenté. ~60 lignes.

## Intégration dans le pack shift-lifting

Le pack v18i actuel est niveau 2 (frame callback + input function). v19 ajoute un niveau 3 (patch firmware). Deux options :

### Option A — Pack v19 remplace v18i
Mettre à jour `examples/shift-lifting/recipe.json` :
- `version: 22`
- Ajouter `shift-lifting_v19.s` aux sources
- Ajouter `shift-lifting_v19_table.s` (généré par `tools/table_build.py` depuis profile.json)
- Garder le card niveau 2 existant, ajouter `boot_table` pour le niveau 3
- Build via `python tools/pack_build.py build3 --recipe examples/shift-lifting/recipe.json --profile examples/shift-lifting/profile.json --out out/shift-lifting.pack`

### Option B — Pack séparé `shift-lifting-v19` 
Nouveau dossier `examples/shift-lifting-v19/` contenant juste le niveau 3. Déclare `works_with: ["shift-lifting"]` et lit les symboles exportés par v18i.
Problème : v18i n'exporte pas encore `shift_lifting_stash_*`. Il faudrait :
1. Modifier v18i pour exposer `extern "C"` les 3 globales (stash_armed, stash_count[4], stash_clips[4][32])
2. Les déclarer dans `exports` de recipe.json v18i
3. Les importer via `works_with` dans recipe.json v19

**Option A est plus simple** et évite la dépendance inter-pack.

## À faire avant build

1. **Ajouter `extern "C"` à shift-lifting.cpp** pour exposer les symboles au hook asm :
   ```cpp
   extern "C" volatile unsigned int shift_lifting_stash_armed OP1F_NAMED("shift_lifting_stash_armed");
   extern "C" volatile unsigned int shift_lifting_stash_count[4] OP1F_NAMED("shift_lifting_stash_count");
   extern "C" volatile struct { unsigned int start_rel; unsigned int len; } shift_lifting_stash_clips[4][32] OP1F_NAMED("shift_lifting_stash_clips");
   ```
   + peupler ces variables dans `flush_lift` (au moment du STASH armed) et les vider au CYCLE done.

2. **Générer trampolines_table.s** via :
   ```bash
   python tools/table_build.py --profile examples/shift-lifting/profile.json --out examples/shift-lifting/shift-lifting_v19_table.s
   ```

3. **Vérifier l'hypothèse `copies: 0`** — si le framework refuse, il faudra passer à `copies: 8` avec un room de 16 octets contenant les 8 bytes d'origine + jump back. Dans ce cas il faut re-encoder le CALLp `00 e3 4a b3` avec un nouveau imm24 relatif à la position du room (target do_drop = 0x8f021038, pc = room_vma + 4) — `tools/table_build.py` le fait peut-être automatiquement, à vérifier.

4. **Build** :
   ```bash
   python tools/pack_build.py build3 --recipe examples/shift-lifting/recipe.json --profile examples/shift-lifting/profile.json --out out/shift-lifting.pack
   ```

## Tests hardware prudents

1. **Checkpoint 1** : installer v19 et vérifier qu'au boot le log confirme le patch (framework loge "shift-lifting[0]: patched 0x8f00a9a0").
2. **Checkpoint 2** : plain DROP d'un clip clipboard normal (pas de SHIFT+LIFT préalable) → doit être identique à stock (fallback path).
3. **Checkpoint 3** : SHIFT+LIFT section pleine (clips contigus, pas de silence) → DROP doit reposer tous les clips correctement (comportement identique à v18i).
4. **Checkpoint 4** : SHIFT+LIFT section avec silence entre clips, enregistrer un clip dans ce silence (hors de la section), SHIFT+LIFT la section d'origine, DROP ailleurs → l'enregistrement ajouté DOIT PERSISTER (bug v18i résolu).

## Rollback

En cas de problème au boot, débrancher la carte SD, retirer `shift-lifting.pack` de `user/pk/`, remettre v18i. Pas de risque permanent sur le firmware (les patches sont appliqués en RAM au boot, pas écrits sur flash).

## Fichiers de reco en appui

- `docs/reco-do-drop-2026-12-18.md` : cartographie complète des fonctions de la zone
- `docs/plan-patch-v19-2026-12-18.md` : plan détaillé + pseudocode
- `docs/tools/*.py` : 5 scripts Python réutilisables pour désasm et scan
