/* silent scroll: the two calls that need the registers by hand. No instruction of the firmware is in this file. */
.text
.align 2

/* In the unit's hand-over of a knob: R7 the knob, R6 the turn. Called over the firmware's own three instructions (the object
 * that takes knobs, and two moves); the firmware goes on with P1 and R0 the object, R1 the knob. */
.global silent_scroll_turn_place
.type silent_scroll_turn_place, STT_FUNC
silent_scroll_turn_place:
    [--SP] = RETS;
    SP += -12;
    R0 = R7;
    CALL silent_scroll_taker;
    SP += 12;
    RETS = [SP++];
    P1 = R0;
    R1 = R7;
    RTS;
.size silent_scroll_turn_place, .-silent_scroll_turn_place

/* In the unit's hand-over of a key that goes down with shift held: R7 its record. The same three instructions. */
.global silent_scroll_key_place
.type silent_scroll_key_place, STT_FUNC
silent_scroll_key_place:
    [--SP] = RETS;
    SP += -12;
    R0 = R7;
    CALL silent_scroll_key;
    SP += 12;
    RETS = [SP++];
    P1 = R0;
    R1 = R7;
    RTS;
.size silent_scroll_key_place, .-silent_scroll_key_place

/* In the drawing of the list: P3 its screen, R4 0 or 1. Called over the unit's last three instructions before it draws the
 * picture, which show the ground of the first selection or not. The firmware goes on with P1 that ground, and R1 1 when R4 is 0:
 * both are made here, last. */
.global silent_scroll_look_place
.type silent_scroll_look_place, STT_FUNC
silent_scroll_look_place:
    [--SP] = RETS;
    SP += -12;
    R0 = P3;
    CALL silent_scroll_look;
    SP += 12;
    RETS = [SP++];
    CC = R4 == 0;
    R1 = CC;
    P1 = [P3 + 0x7c];
    RTS;
.size silent_scroll_look_place, .-silent_scroll_look_place

/* The bytes the unit reads to choose the words under the list, ours in place of its own: two behind the first address, one
 * behind the second. In the pack's body: the loader takes no other target for the load of an address. */
.section .data
.balign 4
.global silent_scroll_words
.type silent_scroll_words, STT_OBJECT
silent_scroll_words:
    .byte 0, 0, 0, 0
.global silent_scroll_words_2
silent_scroll_words_2:
    .byte 0, 0, 0, 0
.global silent_scroll_words_3
silent_scroll_words_3:
    .byte 0, 0, 0, 0
.size silent_scroll_words, .-silent_scroll_words

.section .bss
.balign 4
.global silent_scroll_up_room
.type silent_scroll_up_room, STT_OBJECT
silent_scroll_up_room:
    .space 16
.size silent_scroll_up_room, 16
