/* Base 86: the two places where the disk mode shortens a name for a tape (form "call", profiles/op1f-1.7.3.json, group
 * base). The logic is in module/build_b86_tape_names.cpp. The eight bytes of each are three whole instructions, and no jump
 * lands inside them. Each stub makes the arguments, calls ours with twelve bytes of argument space, and leaves what the
 * code behind goes on with. R7 and the frame are kept by the compiled callee; no flag is read behind either place.
 *
 * 0x8fcbbe16, where the tape of a folder is asked for: the text object to make is in R7, the name in R1 already; behind the
 * call the firmware puts 16 into R5, which it compares a text's room with.
 * 0x8fcbbcde, where a folder is given a new name: the name's text object is in R6 (R0 too), the one to make 28 bytes behind
 * it, and the folder's behaviour in R7, its own text at +4. The firmware sets R6 anew right behind the place.
 */
.text
.align 2

.global op1f_tape_folder_stub
.type op1f_tape_folder_stub, STT_FUNC
op1f_tape_folder_stub:
    [--SP] = RETS;
    SP += -12;                          /* the argument space of the call */
    R0 = R7;                            /* the text object to make */
    CALL op1f_tape_folder_name;
    SP += 12;
    RETS = [SP++];
    R5 = 16 (X);                        /* the displaced load: the room from which a text stands in a block */
    RTS;
.size op1f_tape_folder_stub, .-op1f_tape_folder_stub

.global op1f_tape_rename_stub
.type op1f_tape_rename_stub, STT_FUNC
op1f_tape_rename_stub:
    [--SP] = RETS;
    SP += -12;                          /* the argument space of the call */
    R1 = R6;                            /* the new name */
    R0 = R6;
    R0 += 28;                           /* the text object to make */
    R2 = R7;
    R2 += 4;                            /* the name the folder's tape has */
    CALL op1f_tape_new_name;
    SP += 12;
    RETS = [SP++];
    RTS;
.size op1f_tape_rename_stub, .-op1f_tape_rename_stub
