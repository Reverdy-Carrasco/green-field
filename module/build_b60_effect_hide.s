/* Base 60: the effects hidden. The stub for the place 0x8d4f135a (profiles/op1f-1.7.3.json, group base, form "call");
 * the logic is in module/build_b60_effect_hide.cpp.
 *
 * The place is in the firmware's walk of a catalog list (0x8d4f11b4), once a row, before the row is appended: the
 * eight bytes load the byte that says fazer is unlocked into R0 (through P5, which the walk holds across the place)
 * and, from the walk's frame, the address of the text "fazer" into R1 (SP + 0x30). The walk then compares the row's
 * type with R1's text when R0 is 0, and passes the row by when they are the same. The loader puts a call of
 * op1f_effect_hide_stub over the eight bytes, and the firmware's own RTS of the stub lands behind them. What the stub
 * needs there, read in a listing of the walk (tools/bfin_sweep.py) and of its seven callers (tools/bfin_callers.py on
 * the walk's entry):
 *   - P5, the address of the fazer's byte (callee-saved, so live across compiled code);
 *   - SP + 0x30, the walk's word with the address of the text "fazer", and SP + 0x38, the walk's first argument, the
 *     list's vector (both on the walk's frame, at the stub's entry: a call does not move SP);
 *   - FP - 0x2c, the row's type, a string object on the walk's frame;
 *   - after the eight bytes the walk reads R0, R1 and the registers compiled code keeps (R4 to R7, P3 to P5, FP); it
 *     loads every other register afresh, and the walk saved its own RETS at its start.
 * The stub asks op1f_effect_hide_row(vector, type), compiled code (which asks op1f_seq_hide_row for the rows of the
 * lists of sequencers, base 86): 0, and the stub makes the two loads as they were;
 * else a name, and the stub hands the walk 0 in R0 and the name in R1, so that the walk's own comparison passes the
 * row by. It pushes RETS, gives the compiled code its twelve bytes of argument space (SP += -12 after the push) and
 * takes them back before its pop (SP += 12), so that nothing of the walk's frame is written. The stack it takes: 16
 * bytes; the walk's words are read before the push.
 */
.section .text
.align 2

.global op1f_effect_hide_stub
.type op1f_effect_hide_stub, STT_FUNC
op1f_effect_hide_stub:
    R0 = [SP + 0x38];                       /* the list's vector, the walk's first argument */
    R1 = FP;
    R1 += -0x2c;                            /* the row's type */
    [--SP] = RETS;
    SP += -12;
    CALL op1f_effect_hide_row;              /* (vector, type): a name to pass the row by, or 0 */
    SP += 12;
    RETS = [SP++];
    CC = R0 == 0;
    IF CC JUMP .Las_it_was;
    R1 = R0;                                /* the walk compares the row's type with this name: the same, passed by */
    R0 = 0;
    RTS;
.Las_it_was:
    R0 = B[P5] (Z);                         /* the firmware's two loads */
    R1 = [SP + 0x30];
    RTS;
.size op1f_effect_hide_stub, .-op1f_effect_hide_stub
