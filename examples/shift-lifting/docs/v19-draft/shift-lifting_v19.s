/* shift-lifting v19 — hook DROP sélectif
 *
 * Entré via le JUMP que le loader écrit @ 0x8f00a9a0 (site unique CALLp do_drop
 * dans l'orchestrateur audio_clipboard::drop @ 0x8f00a4cc).
 *
 * Registres en entrée (préparés par l'orchestrateur juste avant le CALLp d'origine) :
 *   R0 = src_ch
 *   R1 = dst_ch
 *   R2 = start (position dans la tape où do_drop écrirait les frames)
 *   R3 = framecount (= stash_sec_len pour un DROP structuré)
 *
 * Sortie : état tape mis à jour via 1..N appels do_drop (0x8f021038), puis
 * JUMP absolu vers 0x8f00a9a8 (= site original + 8 = juste après le CALLp
 * remplacé). Le code original reprend à R0 = R7.
 *
 * Variables globales à exposer par shift-lifting.cpp v19 (extern "C") :
 *   volatile u32 shift_lifting_stash_armed;
 *   volatile u32 shift_lifting_stash_count[4];   // nb clips par piste
 *   volatile struct { u32 start_rel; u32 len; } shift_lifting_stash_clips[4][32];
 *
 * do_drop natif @ 0x8f021038 est appelé via CALL abs32 (8 octets).
 *
 * ATTENTION : cette version suppose copies=0 côté profile.json. Si le framework
 * boot_table refuse copies=0, il faudra copies=8 avec le room contenant les 8
 * bytes d'origine + re-encodage manuel du CALLp (target 0x8f021038) + jump back.
 */

.text
.align 2

.global op1f_shift_lifting_drop_hook
.type op1f_shift_lifting_drop_hook, STT_FUNC
op1f_shift_lifting_drop_hook:
    /* Save callee-saved + args. Stack frame local pour nos variables. */
    LINK 0x10;
    [--SP] = (R7:4, P5:3);

    /* Recrée le spill dst_ch perdu par le patch (écrasé par notre jump).
     * L'orchestrateur attend [SP+0xc] = dst_ch après notre retour. */
    [FP + 0xc] = R1;

    /* Sauve les 4 args originaux dans R4-R7 (callee-saved, préservés
     * à travers nos CALL abs32 vers do_drop). */
    R4 = R0;        /* src_ch */
    R5 = R1;        /* dst_ch */
    R6 = R2;        /* start_base */
    R7 = R3;        /* framecount */

    /* Lit shift_lifting_stash_armed. Si 0 → fallback = 1 seul do_drop. */
    P1.H = shift_lifting_stash_armed;
    P1.L = shift_lifting_stash_armed;
    R0 = [P1];
    CC = R0 == 0;
    IF CC JUMP .Lfallback;

    /* Lit nb clips pour cette piste = shift_lifting_stash_count[src_ch] */
    P1.H = shift_lifting_stash_count;
    P1.L = shift_lifting_stash_count;
    P2 = R4;                        /* src_ch */
    P2 = P2 << 2;                   /* × sizeof(u32) */
    P1 = P1 + P2;
    R0 = [P1];
    CC = R0 == 0;
    IF CC JUMP .Lfallback;          /* pas de clip pour cette piste → fallback */

    /* Setup loop : R7 = clip count, P2 = &shift_lifting_stash_clips[src_ch][0] */
    R7 = R0;                        /* nb clips (compteur) */
    P1.H = shift_lifting_stash_clips;
    P1.L = shift_lifting_stash_clips;
    /* offset = src_ch * sizeof(clips_per_ch) = src_ch * 32 * 8 = src_ch << 8 */
    P2 = R4;
    P2 = P2 << 8;                   /* × 256 (32 clips × 8 octets/clip) */
    P2 = P1 + P2;                   /* P2 = &clips[src_ch][0] */

.Lloop:
    /* Prépare args do_drop : (src_ch, dst_ch, start_base + clip.start_rel, clip.len) */
    R0 = R4;                        /* src_ch */
    R1 = R5;                        /* dst_ch */
    R2 = [P2 + 0x0];                /* clip.start_rel */
    R2 = R6 + R2;                   /* start = start_base + clip.start_rel */
    R3 = [P2 + 0x4];                /* clip.len */

    /* Spill dst_ch sur stack comme le ferait l'orchestrateur (requis par
     * convention locale de audio_clipboard::drop ? À confirmer). */
    [SP + 0xc] = R1;

    /* CALL abs32 vers do_drop @ 0x8f021038 */
    CALL 0x8f021038;

    /* Incrémente le pointeur clip (8 octets par clip) et décrémente le compteur */
    P2 += 8;
    R7 += -1;
    CC = R7 == 0;
    IF !CC JUMP .Lloop;

    JUMP .Lresume;

.Lfallback:
    /* Comportement natif : 1 seul do_drop avec les args d'origine. */
    R0 = R4;
    R1 = R5;
    R2 = R6;
    R3 = R7;
    [SP + 0xc] = R1;
    CALL 0x8f021038;

.Lresume:
    /* Restore + sortie */
    (R7:4, P5:3) = [SP++];
    UNLINK;

    /* JUMP absolu vers 0x8f00a9a8 = site original + 8 octets = juste après
     * le CALLp que notre jump a remplacé. L'orchestrateur reprend à R0 = R7. */
    P1.H = 0x8f00;
    P1.L = 0xa9a8;
    JUMP (P1);

.size op1f_shift_lifting_drop_hook, .-op1f_shift_lifting_drop_hook
