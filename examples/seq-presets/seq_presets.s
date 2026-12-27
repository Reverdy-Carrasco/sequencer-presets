/* seq presets: the calls that need the registers by hand. No instruction of the firmware is in this file. */
.text
.align 2

/* The list of sequencers opened: called over the firmware's own three instructions (the rows moved into R0, the call
 * of the browser's open, the arguments taken off the stack). R7 the rows, R1 the row to open on, R2 the observer, the
 * fourth and fifth argument on the stack. */
.global seq_presets_open_place
.type seq_presets_open_place, STT_FUNC
seq_presets_open_place:
    R0 = R7;
    [--SP] = RETS;
    SP += -20;
    R3 = [SP + 36];
    [SP + 12] = R3;
    R3 = [SP + 40];
    [SP + 16] = R3;
    CALL seq_presets_open;
    SP += 20;
    RETS = [SP++];
    SP += 20;                           /* the arguments of the firmware's call */
    RTS;
.size seq_presets_open_place, .-seq_presets_open_place

/* The observer's functions that are the unit's own: the same function of the unit's observer, on it. */
.type seq_presets_pass_0, STT_FUNC
seq_presets_pass_0:
    P1.H = seq_presets_real;
    P1.L = seq_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 0];
    JUMP (P1);
.size seq_presets_pass_0, .-seq_presets_pass_0
.type seq_presets_pass_1, STT_FUNC
seq_presets_pass_1:
    P1.H = seq_presets_real;
    P1.L = seq_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 4];
    JUMP (P1);
.size seq_presets_pass_1, .-seq_presets_pass_1
.type seq_presets_pass_2, STT_FUNC
seq_presets_pass_2:
    P1.H = seq_presets_real;
    P1.L = seq_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 8];
    JUMP (P1);
.size seq_presets_pass_2, .-seq_presets_pass_2
.type seq_presets_pass_3, STT_FUNC
seq_presets_pass_3:
    P1.H = seq_presets_real;
    P1.L = seq_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 12];
    JUMP (P1);
.size seq_presets_pass_3, .-seq_presets_pass_3
.type seq_presets_pass_4, STT_FUNC
seq_presets_pass_4:
    P1.H = seq_presets_real;
    P1.L = seq_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 16];
    JUMP (P1);
.size seq_presets_pass_4, .-seq_presets_pass_4
.type seq_presets_pass_5, STT_FUNC
seq_presets_pass_5:
    P1.H = seq_presets_real;
    P1.L = seq_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 20];
    JUMP (P1);
.size seq_presets_pass_5, .-seq_presets_pass_5
.type seq_presets_pass_6, STT_FUNC
seq_presets_pass_6:
    P1.H = seq_presets_real;
    P1.L = seq_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 24];
    JUMP (P1);
.size seq_presets_pass_6, .-seq_presets_pass_6
.type seq_presets_pass_7, STT_FUNC
seq_presets_pass_7:
    P1.H = seq_presets_real;
    P1.L = seq_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 28];
    JUMP (P1);
.size seq_presets_pass_7, .-seq_presets_pass_7
.type seq_presets_pass_8, STT_FUNC
seq_presets_pass_8:
    P1.H = seq_presets_real;
    P1.L = seq_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 32];
    JUMP (P1);
.size seq_presets_pass_8, .-seq_presets_pass_8
.type seq_presets_pass_9, STT_FUNC
seq_presets_pass_9:
    P1.H = seq_presets_real;
    P1.L = seq_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 36];
    JUMP (P1);
.size seq_presets_pass_9, .-seq_presets_pass_9
.type seq_presets_pass_11, STT_FUNC
seq_presets_pass_11:
    P1.H = seq_presets_real;
    P1.L = seq_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 44];
    JUMP (P1);
.size seq_presets_pass_11, .-seq_presets_pass_11
.type seq_presets_pass_12, STT_FUNC
seq_presets_pass_12:
    P1.H = seq_presets_real;
    P1.L = seq_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 48];
    JUMP (P1);
.size seq_presets_pass_12, .-seq_presets_pass_12

.section .rodata
.balign 4
.global seq_presets_observer_table
.type seq_presets_observer_table, STT_OBJECT
seq_presets_observer_table:
    .long seq_presets_pass_0
    .long seq_presets_pass_1
    .long seq_presets_pass_2
    .long seq_presets_pass_3
    .long seq_presets_pass_4
    .long seq_presets_pass_5
    .long seq_presets_pass_6
    .long seq_presets_pass_7
    .long seq_presets_pass_8
    .long seq_presets_pass_9
    .long seq_presets_pick
    .long seq_presets_pass_11
    .long seq_presets_pass_12
    .long seq_presets_delete
.size seq_presets_observer_table, .-seq_presets_observer_table
