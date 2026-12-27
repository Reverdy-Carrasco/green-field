/* Made for OS 1.7.3 from this source's OS 1.7.0 form; every address the code uses is 1.7.3's; an address in a comment that the code does not use may still be 1.7.0's. */
/* Step R21, base 43: the entry at one function of the firmware for a pack's drum engine (OS 1.7.3+0). The logic is in
 * the drum unit (module/build_r21_drum.cpp). The base's table puts a JUMP.a to the entry over the first eight bytes of
 * the function, with a trampoline the loader makes in the room named beside it: those eight bytes copied from the
 * running firmware (whole instructions, none relative to its own place), and a jump back behind them. A jump to the
 * room is the firmware's function as it always was; a call of the room is the same function returning to its caller.
 *
 *   op1f_drum_pick_entry   D1, the drum's engine pick, 0x8d4eb160; R0 the catalog id picked, R1 the drum slot. With no
 *                          drum engine registered (op1f_drum_awake 0), the room at once; else op1f_drum_pick_do(id,
 *                          slot, from), which calls the room itself when the firmware's pick is to be made, and back to
 *                          the pick's caller. `from` is RETS as it came, the pick's return: the drum unit tells the
 *                          list's pick by it (the list calls the pick at 0x8c0b706c, so its return is 0x8c0b7074).
 *
 * The registers, as at the synth's pick (module/build_r6_engines.s, E2), whose first eight bytes are the same: the entry
 * is a function's first instruction, reached by a call of compiled code (the drum's engine list and MIDI): R0 to R2 are
 * the function's arguments, and R3, P0 to P2 and ASTAT hold nothing the caller keeps. So the entry decides with R3, P0
 * and CC, and calls nothing before it has decided; on the way at rest it leaves every other register, RETS, SP and the
 * caller's stack as they came. On the way through the base's function it pushes what it gives back and gives the
 * compiled code its twelve bytes of argument space. The stack it takes at its deepest: 0 bytes at rest, 28 on the way
 * through (RETS, R0, R1, R2 and the twelve bytes).
 */
.section .text
.align 2

.global op1f_drum_pick_entry
.type op1f_drum_pick_entry, STT_FUNC
op1f_drum_pick_entry:
    P0.H = op1f_drum_awake;
    P0.L = op1f_drum_awake;
    R3 = [P0];
    CC = R3 == 0;
    IF !CC JUMP .Lpick_awake;
    JUMP.L op1f_drum_pick_room;             /* at rest: the firmware's own way at once */
.Lpick_awake:
    [--SP] = RETS;
    [--SP] = R0;
    [--SP] = R1;
    [--SP] = R2;
    R2 = RETS;                              /* from: the pick's return, the caller's own */
    SP += -12;
    CALL op1f_drum_pick_do;                 /* (id, slot, from), id and slot as they came: it calls the room itself */
    SP += 12;
    R2 = [SP++];
    R1 = [SP++];
    R0 = [SP++];
    RETS = [SP++];
    RTS;
.size op1f_drum_pick_entry, .-op1f_drum_pick_entry

/* The trampoline's room, in the pack's zeroed data: the eight bytes it copies, and eight for the jump back. */
.section .bss
.balign 4
.global op1f_drum_pick_room
.type op1f_drum_pick_room, STT_OBJECT
op1f_drum_pick_room:
    .space 16
.size op1f_drum_pick_room, .-op1f_drum_pick_room

/* The entry at the drum list's opening row, 0x8d4f7ba2 (drum_kit_id); R0 the drum slot, R1 the byte to write
 * (found). With no drum engine registered, the room at once; else op1f_drum_row_do(slot, found), which answers the
 * engine's row while the sound rides one and calls the room itself otherwise, and back to the caller with its answer
 * in R0. The registers as at the pick's entry above: R0 and R1 are the function's arguments, R2, R3, P0 to P2 and
 * ASTAT hold nothing the caller keeps. The stack it takes at its deepest: 0 bytes at rest, 16 on the way through
 * (RETS and the twelve bytes).
 */
.section .text
.align 2

.global op1f_drum_row_entry
.type op1f_drum_row_entry, STT_FUNC
op1f_drum_row_entry:
    P0.H = op1f_drum_awake;
    P0.L = op1f_drum_awake;
    R3 = [P0];
    CC = R3 == 0;
    IF !CC JUMP .Lrow_awake;
    JUMP.L op1f_drum_row_room;              /* at rest: the firmware's own way at once */
.Lrow_awake:
    [--SP] = RETS;
    SP += -12;
    CALL op1f_drum_row_do;                  /* (slot, found), as they came: answers the row in R0 */
    SP += 12;
    RETS = [SP++];
    RTS;
.size op1f_drum_row_entry, .-op1f_drum_row_entry

/* The trampoline's room: the fourteen bytes it copies, and eight for the jump back. */
.section .bss
.balign 4
.global op1f_drum_row_room
.type op1f_drum_row_room, STT_OBJECT
op1f_drum_row_room:
    .space 22
.size op1f_drum_row_room, .-op1f_drum_row_room
