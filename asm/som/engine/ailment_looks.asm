; What an actor's ailments make of its look: the shape of its body and of what it holds.

; @routine C8:E52F StatusLookSetBody
; WHAT IT DOES: Gives an actor the shape that goes with its ailments.
; HOW: The character: $EC petrified and $EE with bit 5, one more if tiny; $E4 and his number dead; his own
; shape plus $70 as a moogle, $73 as a tiny one, $76 tiny; else his own. Another actor keeps its shape when
; dead, has $83 with bit 5, and with bit 11 one of eight by lot, for which its values and what it holds are
; worked out anew; else its own. A changed shape is marked in $E1FA.
; WAITS: no.
; Entry: A's high byte, handed through, the actor record's offset (also at $0385), and Y, handed through.
; Exit: A, of which only the high byte means anything, the offset, and Y; the new values change them.
    %at($C8E52F, $CA728E)
StatusLookSetBody:
    stz.b rules_scratch
    lda.w actor_condition_now+1,x
    bit.b #$02
    beq .L1
    inc.b rules_scratch
.L1:
    lda.w actor_marks,x
    bmi .L2
    jmp.w .L11
.L2:
    lda.w actor_condition_now,x
    bit.b #$40
    beq .L3
    lda.b #$EC
    clc
    adc.b rules_scratch
    bra .L9
.L3:
    bit.b #$20
    beq .L4
    lda.b #$EE
    clc
    adc.b rules_scratch
    bra .L9
.L4:
    lda.w actor_condition_now+1,x
    bpl .L5
    lda.b rules_second_number
    clc
    adc.b #$E4
    jmp.w .L9
.L5:
    bit.b #$10
    beq .L7
    lda.w actor_name,x
    clc
    adc.b #$70
    sta.b rules_scratch_second
    lda.b rules_scratch
    beq .L6
    lda.b rules_scratch_second
    clc
    adc.b #$03
    sta.b rules_scratch_second
.L6:
    lda.b rules_scratch_second
    bra .L9
.L7:
    lda.b rules_scratch
    beq .L8
    lda.w actor_name,x
    clc
    adc.b #$76
    bra .L9
.L8:
    lda.w actor_name,x
.L9:
    cmp.w object_body_kind,x
    beq .L10
    sta.w object_body_kind,x
    lda.w actor_changes,x
    ora.b #$01
    sta.w actor_changes,x
.L10:
    rts
.L11:
    lda.w actor_condition_now+1,x
    bpl .L12
    rts
.L12:
    lda.w actor_condition_now,x
    bit.b #$20
    beq .L13
    lda.b #$83
    bra .L9
.L13:
    lda.w actor_condition_now+1,x
    bit.b #$08
    beq .L8
    sep #$20
    jsl StatusRandomByteFar
    rep #$20
    and.w #$0007
    tax
    sep #$20
    lda.l changed_enemy_shapes,x
    ldx.b rules_second
    sta.w object_body_kind,x
    lda.w actor_changes,x
    ora.b #$07
    sta.w actor_changes,x
    jsl StatusActorUpdate
    lda.w actor_first_weapon,x
    sta.b rules_scratch
    lda.w actor_weapon_in_hand+1,x
    bpl .L14
    lda.w actor_second_weapon,x
    sta.b rules_scratch
.L14:
    lda.b rules_scratch
    sta.w actor_weapon_in_hand,x

; @routine C8:E5F2 StatusLookNothing
; WHAT IT DOES: Nothing: the end of the two routines on either side of it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C8E5F2, $CA7351)
StatusLookNothing:
    rts

; @routine C8:E5FB StatusLookSetHeldFar
; WHAT IT DOES: Gives an actor the held thing that goes with its ailments; the far way in.
; HOW: A call. The high byte of A, which that routine hands through, is wanted by nobody here.
; WAITS: no.
; Entry: the actor record's offset. Exit: nothing.
    %at($C8E5FB, $CA735A)
StatusLookSetHeldFar:
    jsr.w StatusLookSetHeld
    rtl

; @routine C8:E5FF StatusLookSetHeld
; WHAT IT DOES: Gives an actor the number of what it holds, or of the picture that stands in its place, by
; its ailments.
; HOW: Numbers of $F1 and up stand for ailments; one set is for characters and special enemies, another or
; none for the rest. A character who has just died gets $FF, and $1E in $E1B9 as a delay after which the
; timers give him $F1. With bit 8 there are three pictures by the level at $039D, below 4, below 8 and
; above. Without any such ailment it is $FA for a tiny actor, else the actor's weapon, the second of two if
; the top bit of $E1E4 is set. An actor with bit 6 of $E1FB, or a dead special enemy, keeps what it has. A
; changed number is marked in $E1FA.
; WAITS: no.
; Entry: A's high byte, handed through, and the actor record's offset. Exit: A, of which only the high byte
; means anything; it becomes the high byte of the ailments where they are looked at as a word.
    %at($C8E5FF, $CA735E)
StatusLookSetHeld:
    lda.w actor_marks,x
    bit.b #$40
    bne StatusLookNothing
    stz.b rules_scratch
    lda.w actor_condition_now+1,x
    bpl .L3
    lda.w actor_marks,x
    bpl .L2
    lda.b rules_ailments_begun+1
    beq .L1
    lda.b #$1E
    sta.w actor_look_timer,x
    stz.w actor_show_number,x
    lda.b #$FF
    jmp.w .L17
.L1:
    lda.b #$F1
    jmp.w .L17
.L2:
    bit.b #$01
    bne .L6
    lda.b #$00
    jmp.w .L17
.L3:
    bit.b #$02
    beq .L4
    inc.b rules_scratch
.L4:
    bit.b #$40
    beq .L7
    lda.w actor_marks,x
    bit.b #$81
    bne .L5
    lda.b #$F6
    jmp.w .L17
.L5:
    lda.b #$FD
    clc
    adc.b rules_scratch
    jmp.w .L17
.L6:
    rts
.L7:
    bit.b #$01
    beq .L10
    lda.b #$F7
    sta.b rules_scratch_second
    lda.w actor_marks,x
    bit.b #$81
    bne .L8
    lda.b #$F2
    sta.b rules_scratch_second
.L8:
    stz.b rules_scratch
    lda.b magic_level
    cmp.b #$04
    bcc .L9
    inc.b rules_scratch
    cmp.b #$08
    bcc .L9
    inc.b rules_scratch
.L9:
    lda.b rules_scratch
    clc
    adc.b rules_scratch_second
    bra .L17
.L10:
    rep #$20
    lda.w actor_condition_now,x
    bit.w #$1060
    sep #$20
    beq .L12
    lda.w actor_marks,x
    bit.b #$81
    bne .L11
    lda.b #$00
    bra .L17
.L11:
    lda.b #$F1
    bra .L17
.L12:
    lda.w actor_condition_now+1,x
    bit.b #$04
    beq .L14
    lda.w actor_marks,x
    bit.b #$81
    bne .L13
    lda.b #$F5
    bra .L17
.L13:
    lda.b #$FB
    clc
    adc.b rules_scratch
    bra .L17
.L14:
    lda.b rules_scratch
    beq .L15
    lda.b #$FA
    bra .L17
.L15:
    lda.w actor_weapon_in_hand+1,x
    bpl .L16
    lda.w actor_second_weapon,x
    bra .L17
.L16:
    lda.w actor_first_weapon,x
.L17:
    cmp.w actor_weapon_in_hand,x
    beq .L18
    sta.w actor_weapon_in_hand,x
    lda.b #$04
    ora.w actor_changes,x
    sta.w actor_changes,x
.L18:
    rts
